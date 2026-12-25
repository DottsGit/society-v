#include "Net/SocietyNetController.h"
#include "Net/SocietyGameMode.h"
#include "SocietyVNetModule.h"
#include "Misc/Compression.h"
#include "Net/UnrealNetwork.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"

namespace
{
	constexpr int32 SnapshotChunkByteLimit = 20 * 1024; // 20 KB safe reliable RPC chunk
}

ASocietyNetController::ASocietyNetController()
{
	bReplicates = true;
}

void ASocietyNetController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalController())
	{
		ClientRuleset = NewObject<USocietyRuleset>(this);
		FString Err;
		if (!ClientRuleset->LoadDefaultRuleset(Err))
		{
			UE_LOG(LogSocietyVNet, Warning, TEXT("Client ruleset fallback (%s)"), *Err);
			ClientRuleset->LoadBuiltInFallback();
		}
		Server_RequestFullSnapshot();
	}
}

void ASocietyNetController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASocietyNetController, AssignedPlayerId);
}

void ASocietyNetController::SubmitLocalCommand(FSocietyCommand Command)
{
	Command.CommandId = NextLocalCommandId++;
	Command.PlayerId = AssignedPlayerId;
	Command.TurnNumber = LocalView.CurrentTurn;
	Server_SubmitCommand(Command);
}

void ASocietyNetController::Server_RequestFullSnapshot_Implementation()
{
	if (ASocietyGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ASocietyGameMode>() : nullptr)
	{
		GM->SendSnapshotToController(this);
	}
}

void ASocietyNetController::Server_SubmitCommand_Implementation(const FSocietyCommand& Command)
{
	if (ASocietyGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ASocietyGameMode>() : nullptr)
	{
		GM->HandleClientCommand(this, Command);
	}
}

void ASocietyNetController::Server_RequestResetTurnTimer_Implementation()
{
	if (ASocietyGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ASocietyGameMode>() : nullptr)
	{
		GM->ResetTurnTimer();
	}
}

bool ASocietyNetController::SerializePlayerView(const FSocietyPlayerView& View, TArray<uint8>& OutBytes)
{
	OutBytes.Reset();
	FMemoryWriter MemWriter(OutBytes, true);
	FObjectAndNameAsStringProxyArchive ProxyAr(MemWriter, false);
	FSocietyPlayerView& MutableCopy = const_cast<FSocietyPlayerView&>(View);
	FSocietyPlayerView::StaticStruct()->SerializeTaggedProperties(ProxyAr, reinterpret_cast<uint8*>(&MutableCopy), FSocietyPlayerView::StaticStruct(), nullptr);
	return OutBytes.Num() > 0;
}

bool ASocietyNetController::DeserializePlayerView(const TArray<uint8>& InBytes, FSocietyPlayerView& OutView)
{
	if (InBytes.Num() == 0)
	{
		return false;
	}
	OutView = FSocietyPlayerView();
	FMemoryReader MemReader(InBytes, true);
	FObjectAndNameAsStringProxyArchive ProxyAr(MemReader, false);
	FSocietyPlayerView::StaticStruct()->SerializeTaggedProperties(ProxyAr, reinterpret_cast<uint8*>(&OutView), FSocietyPlayerView::StaticStruct(), nullptr);
	return OutView.MapWidth > 0 && OutView.MapHeight > 0;
}

void ASocietyNetController::ServerSendCompressedSnapshot(const FSocietyPlayerView& View)
{
	TArray<uint8> RawBytes;
	if (!SerializePlayerView(View, RawBytes))
	{
		UE_LOG(LogSocietyVNet, Error, TEXT("Failed to serialize FSocietyPlayerView for Player %d"), View.ViewerPlayerId);
		return;
	}

	const int32 UncompressedSize = RawBytes.Num();
	int32 CompressedBound = FCompression::CompressMemoryBound(NAME_Zlib, UncompressedSize);
	TArray<uint8> CompressedBytes;
	CompressedBytes.SetNumUninitialized(CompressedBound);

	int32 CompressedSize = CompressedBound;
	const bool bCompressed = FCompression::CompressMemory(NAME_Zlib, CompressedBytes.GetData(), CompressedSize, RawBytes.GetData(), UncompressedSize);
	if (!bCompressed)
	{
		UE_LOG(LogSocietyVNet, Error, TEXT("Zlib compression failed for snapshot (size=%d)"), UncompressedSize);
		return;
	}
	CompressedBytes.SetNum(CompressedSize);

	const int32 TransferId = ServerNextTransferId++;
	const int32 TotalChunks = FMath::Max(1, (CompressedSize + SnapshotChunkByteLimit - 1) / SnapshotChunkByteLimit);

	UE_LOG(LogSocietyVNet, Log, TEXT("Streaming Snapshot #%d to Player %d: %d bytes raw -> %d bytes zlib (%d chunks) Rev=%lld"),
		TransferId, View.ViewerPlayerId, UncompressedSize, CompressedSize, TotalChunks, View.StateRevision);

	for (int32 ChunkIdx = 0; ChunkIdx < TotalChunks; ++ChunkIdx)
	{
		const int32 Offset = ChunkIdx * SnapshotChunkByteLimit;
		const int32 Len = FMath::Min(SnapshotChunkByteLimit, CompressedSize - Offset);
		TArray<uint8> Chunk;
		Chunk.Append(CompressedBytes.GetData() + Offset, Len);
		Client_ReceiveSnapshotChunk(TransferId, ChunkIdx, TotalChunks, UncompressedSize, Chunk);
	}
}

void ASocietyNetController::Client_ReceiveSnapshotChunk_Implementation(
	int32 TransferId, int32 ChunkIndex, int32 TotalChunks, int32 UncompressedSize, const TArray<uint8>& ChunkBytes)
{
	if (TransferId < ActiveTransferId)
	{
		return; // Stale transfer
	}
	if (TransferId > ActiveTransferId)
	{
		ActiveTransferId = TransferId;
		ExpectedTotalChunks = TotalChunks;
		ExpectedUncompressedSize = UncompressedSize;
		ReceivedChunks.Reset();
	}

	ReceivedChunks.Add(ChunkIndex, ChunkBytes);
	if (ReceivedChunks.Num() < ExpectedTotalChunks)
	{
		return;
	}

	TArray<uint8> CompressedFull;
	for (int32 i = 0; i < ExpectedTotalChunks; ++i)
	{
		if (const TArray<uint8>* Piece = ReceivedChunks.Find(i))
		{
			CompressedFull.Append(*Piece);
		}
		else
		{
			Server_RequestFullSnapshot();
			return;
		}
	}
	ReceivedChunks.Reset();

	TArray<uint8> RawBytes;
	RawBytes.SetNumUninitialized(ExpectedUncompressedSize);
	if (!FCompression::UncompressMemory(NAME_Zlib, RawBytes.GetData(), ExpectedUncompressedSize, CompressedFull.GetData(), CompressedFull.Num()))
	{
		UE_LOG(LogSocietyVNet, Error, TEXT("Failed to decompress snapshot #%d, requesting resync"), TransferId);
		Server_RequestFullSnapshot();
		return;
	}

	FSocietyPlayerView NewView;
	if (DeserializePlayerView(RawBytes, NewView))
	{
		LocalView = MoveTemp(NewView);
		UE_LOG(LogSocietyVNet, Log, TEXT("Client applied full snapshot: Player=%d Turn=%d Rev=%lld Tiles=%d Units=%d Cities=%d"),
			LocalView.ViewerPlayerId, LocalView.CurrentTurn, LocalView.StateRevision,
			LocalView.Tiles.Num(), LocalView.VisibleUnits.Num(), LocalView.KnownCities.Num());
		OnLocalViewUpdated.Broadcast(LocalView);
	}
}

FNetStateDelta ASocietyNetController::BuildDelta(const FSocietyPlayerView& PreviousView, const FSocietyPlayerView& NewView)
{
	FNetStateDelta Delta;
	Delta.BaseRevision = PreviousView.StateRevision;
	Delta.NewRevision = NewView.StateRevision;
	Delta.CurrentTurn = NewView.CurrentTurn;
	Delta.SelfPlayer = NewView.SelfPlayer;
	Delta.VisibleUnits = NewView.VisibleUnits;
	Delta.KnownCities = NewView.KnownCities;

	const int32 NumTiles = NewView.Tiles.Num();
	for (int32 i = 0; i < NumTiles; ++i)
	{
		const FPlayerViewTile& Cur = NewView.Tiles[i];
		if (!PreviousView.Tiles.IsValidIndex(i))
		{
			Delta.ChangedTiles.Add(Cur);
			continue;
		}
		const FPlayerViewTile& Old = PreviousView.Tiles[i];
		const bool bChanged =
			Old.Visibility != Cur.Visibility ||
			Old.Terrain != Cur.Terrain ||
			Old.Elevation != Cur.Elevation ||
			Old.Feature != Cur.Feature ||
			Old.ResourceId != Cur.ResourceId ||
			Old.ImprovementId != Cur.ImprovementId ||
			Old.bHasRoad != Cur.bHasRoad ||
			Old.bHasAncientRuin != Cur.bHasAncientRuin ||
			Old.bHasBarbarianCamp != Cur.bHasBarbarianCamp ||
			Old.RiverEdgeMask != Cur.RiverEdgeMask ||
			Old.OwnerPlayerId != Cur.OwnerPlayerId ||
			Old.CityId != Cur.CityId;
		if (bChanged)
		{
			Delta.ChangedTiles.Add(Cur);
		}
	}
	return Delta;
}

void ASocietyNetController::Client_ReceiveStateDelta_Implementation(const FNetStateDelta& Delta)
{
	if (LocalView.StateRevision == 0 || Delta.BaseRevision != LocalView.StateRevision)
	{
		// Automatic self-healing resync on revision mismatch without pausing other players
		UE_LOG(LogSocietyVNet, Warning, TEXT("Revision gap detected (Local=%lld, DeltaBase=%lld) -> requesting clean snapshot"),
			LocalView.StateRevision, Delta.BaseRevision);
		Server_RequestFullSnapshot();
		return;
	}

	LocalView.StateRevision = Delta.NewRevision;
	LocalView.CurrentTurn = Delta.CurrentTurn;
	LocalView.SelfPlayer = Delta.SelfPlayer;
	LocalView.VisibleUnits = Delta.VisibleUnits;
	LocalView.KnownCities = Delta.KnownCities;

	for (const FPlayerViewTile& Changed : Delta.ChangedTiles)
	{
		const int32 Idx = Changed.Coord.Y * LocalView.MapWidth + Changed.Coord.X;
		if (LocalView.Tiles.IsValidIndex(Idx))
		{
			LocalView.Tiles[Idx] = Changed;
		}
	}

	OnLocalViewUpdated.Broadcast(LocalView);
}

void ASocietyNetController::Client_ReceiveCommandAck_Implementation(const FNetCommandAck& Ack)
{
	OnCommandAckReceived.Broadcast(Ack);
}
