#include "Net/SocietyGameMode.h"
#include "Net/SocietyGameState.h"
#include "Net/SocietyNetController.h"
#include "SocietyVNetModule.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

ASocietyGameMode::ASocietyGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.25f;
	GameStateClass = ASocietyGameState::StaticClass();
	PlayerControllerClass = ASocietyNetController::StaticClass();
}

void ASocietyGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	Ruleset = NewObject<USocietyRuleset>(this);
	FString RulesetErr;
	if (!Ruleset->LoadDefaultRuleset(RulesetErr))
	{
		UE_LOG(LogSocietyVNet, Warning, TEXT("Server using built-in ruleset fallback: %s"), *RulesetErr);
		Ruleset->LoadBuiltInFallback();
	}

	FMatchInitConfig InitConfig;
	InitConfig.NumPlayers = FMath::Clamp(UGameplayStatics::GetIntOption(Options, TEXT("Players"), 6), 2, 24);
	InitConfig.MapWidth = FMath::Clamp(UGameplayStatics::GetIntOption(Options, TEXT("MapW"), 44), 20, 128);
	InitConfig.MapHeight = FMath::Clamp(UGameplayStatics::GetIntOption(Options, TEXT("MapH"), 28), 14, 80);
	const int32 SeedOpt = UGameplayStatics::GetIntOption(Options, TEXT("Seed"), 20260535);
	InitConfig.Seed = static_cast<int64>(FMath::Max(1, SeedOpt));

	const FString CivOpt = UGameplayStatics::ParseOption(Options, TEXT("Civ"));
	if (!CivOpt.IsEmpty())
	{
		InitConfig.PlayerCivs.Add(FName(*CivOpt));
	}
	const int32 TurnModeOpt = UGameplayStatics::GetIntOption(Options, TEXT("TurnMode"), 0);
	if (TurnModeOpt == 1) InitConfig.Options.TurnMode = ETurnMode::Hybrid;
	else if (TurnModeOpt == 2) InitConfig.Options.TurnMode = ETurnMode::Sequential;
	else InitConfig.Options.TurnMode = ETurnMode::Simultaneous;

	InitConfig.Options.bNoDestructiveRecapture = (UGameplayStatics::GetIntOption(Options, TEXT("NoDestruct"), 1) != 0);
	InitConfig.Options.bRandomizedPlayerActivationOrder = (UGameplayStatics::GetIntOption(Options, TEXT("RandAct"), 1) != 0);

	Simulation = NewObject<USocietySimulation>(this);
	Simulation->InitializeMatch(Ruleset, InitConfig);

	// Mark unoccupied slots as AI until humans join (allows immediate 1-player or multi-player testing)
	for (FPlayerStateSim& P : Simulation->GetMutableWorldState().Players)
	{
		P.bIsHuman = false;
	}

	TurnTimerRemaining = static_cast<float>(Simulation->GetWorldState().Options.TurnTimerSeconds);
	LastObservedTurn = Simulation->GetWorldState().CurrentTurn;
}

FString ASocietyGameMode::ResolveAccountKey(APlayerController* PC) const
{
	if (PC && PC->PlayerState)
	{
		if (PC->PlayerState->GetUniqueId().IsValid())
		{
			return PC->PlayerState->GetUniqueId().ToString();
		}
		if (!PC->PlayerState->GetPlayerName().IsEmpty())
		{
			return PC->PlayerState->GetPlayerName();
		}
	}
	return FString::Printf(TEXT("LocalClient_%d"), ConnectedControllers.Num());
}

int32 ASocietyGameMode::AssignOrReconnectPlayerSlot(APlayerController* PC)
{
	const FString Key = ResolveAccountKey(PC);
	if (const int32* ExistingSlot = AccountToSlotMap.Find(Key))
	{
		UE_LOG(LogSocietyVNet, Log, TEXT("Hotjoin/Reconnect: %s reclaimed PlayerSlot %d"), *Key, *ExistingSlot);
		return *ExistingSlot;
	}

	// Find first unassigned slot
	const int32 NumPlayers = Simulation ? Simulation->GetWorldState().Players.Num() : 0;
	for (int32 Slot = 0; Slot < NumPlayers; ++Slot)
	{
		bool bClaimed = false;
		for (const TPair<FString, int32>& Pair : AccountToSlotMap)
		{
			if (Pair.Value == Slot)
			{
				bClaimed = true;
				break;
			}
		}
		if (!bClaimed)
		{
			AccountToSlotMap.Add(Key, Slot);
			return Slot;
		}
	}
	return INDEX_NONE;
}

void ASocietyGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	ASocietyNetController* NetPC = Cast<ASocietyNetController>(NewPlayer);
	if (!NetPC || !Simulation)
	{
		return;
	}

	const int32 SlotId = AssignOrReconnectPlayerSlot(NetPC);
	NetPC->AssignedPlayerId = SlotId;
	if (SlotId != INDEX_NONE && Simulation->GetMutableWorldState().Players.IsValidIndex(SlotId))
	{
		Simulation->GetMutableWorldState().Players[SlotId].bIsHuman = true;
		ConnectedControllers.Add(SlotId, NetPC);
		SendSnapshotToController(NetPC);
	}
	SyncPublicGameState();
}

void ASocietyGameMode::Logout(AController* Exiting)
{
	if (ASocietyNetController* NetPC = Cast<ASocietyNetController>(Exiting))
	{
		if (NetPC->AssignedPlayerId != INDEX_NONE)
		{
			ConnectedControllers.Remove(NetPC->AssignedPlayerId);
			LastSentViews.Remove(NetPC->AssignedPlayerId);
			UE_LOG(LogSocietyVNet, Log, TEXT("PlayerSlot %d disconnected (slot preserved for instant hotjoin reconnect)."), NetPC->AssignedPlayerId);
		}
	}
	SyncPublicGameState();
	Super::Logout(Exiting);
}

void ASocietyGameMode::SendSnapshotToController(ASocietyNetController* Target)
{
	if (!Target || !Simulation || Target->AssignedPlayerId == INDEX_NONE)
	{
		return;
	}
	const FSocietyPlayerView View = Simulation->BuildPlayerView(Target->AssignedPlayerId);
	LastSentViews.Add(Target->AssignedPlayerId, View);
	Target->ServerSendCompressedSnapshot(View);
}

void ASocietyGameMode::HandleClientCommand(ASocietyNetController* Sender, const FSocietyCommand& Command)
{
	if (!Sender || !Simulation)
	{
		return;
	}

	// Authoritative security check: enforce sender's assigned PlayerId regardless of client payload
	FSocietyCommand AuthCmd = Command;
	AuthCmd.PlayerId = Sender->AssignedPlayerId;

	const ESocietyCommandResult Res = Simulation->ApplyCommand(AuthCmd);

	FNetCommandAck Ack;
	Ack.CommandId = Command.CommandId;
	Ack.Result = Res;
	Ack.NewRevision = Simulation->GetWorldState().StateRevision;
	Ack.Message = (Res == ESocietyCommandResult::Success) ? TEXT("OK") : TEXT("Command rejected by authoritative simulation");
	Sender->Client_ReceiveCommandAck(Ack);

	if (Res == ESocietyCommandResult::Success)
	{
		if (Simulation->GetWorldState().CurrentTurn != LastObservedTurn)
		{
			LastObservedTurn = Simulation->GetWorldState().CurrentTurn;
			ResetTurnTimer();
			SaveMatchCommandLog();
		}
		BroadcastDeltasToAllClients();
		SyncPublicGameState();
	}
}

void ASocietyGameMode::BroadcastDeltasToAllClients()
{
	if (!Simulation)
	{
		return;
	}

	for (auto It = ConnectedControllers.CreateIterator(); It; ++It)
	{
		ASocietyNetController* PC = It.Value().Get();
		if (!PC)
		{
			continue;
		}
		const int32 PlayerId = It.Key();
		const FSocietyPlayerView NewView = Simulation->BuildPlayerView(PlayerId);

		if (const FSocietyPlayerView* PrevView = LastSentViews.Find(PlayerId))
		{
			const FNetStateDelta Delta = ASocietyNetController::BuildDelta(*PrevView, NewView);
			PC->Client_ReceiveStateDelta(Delta);
			LastSentViews.Add(PlayerId, NewView);
		}
		else
		{
			LastSentViews.Add(PlayerId, NewView);
			PC->ServerSendCompressedSnapshot(NewView);
		}
	}
}

void ASocietyGameMode::ResetTurnTimer()
{
	if (Simulation)
	{
		TurnTimerRemaining = static_cast<float>(Simulation->GetWorldState().Options.TurnTimerSeconds);
		SyncPublicGameState();
	}
}

void ASocietyGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!Simulation || ConnectedControllers.Num() == 0)
	{
		return;
	}

	const int32 ConfiguredTimer = Simulation->GetWorldState().Options.TurnTimerSeconds;
	if (ConfiguredTimer > 0 && ConnectedControllers.Num() > 1)
	{
		TurnTimerRemaining -= DeltaSeconds;
		if (TurnTimerRemaining <= 0.0f)
		{
			UE_LOG(LogSocietyVNet, Log, TEXT("Turn %d timer expired -> forcing authoritative turn advancement."), Simulation->GetWorldState().CurrentTurn);
			Simulation->ForceAdvanceTurn();
			LastObservedTurn = Simulation->GetWorldState().CurrentTurn;
			ResetTurnTimer();
			SaveMatchCommandLog();
			BroadcastDeltasToAllClients();
		}
		if (ASocietyGameState* GS = GetGameState<ASocietyGameState>())
		{
			GS->TurnTimerRemaining = FMath::Max(0.0f, TurnTimerRemaining);
		}
	}
}

void ASocietyGameMode::SyncPublicGameState()
{
	ASocietyGameState* GS = GetGameState<ASocietyGameState>();
	if (!GS || !Simulation || !Ruleset)
	{
		return;
	}

	const FSocietyWorldState& World = Simulation->GetWorldState();
	GS->RulesetVersion = Ruleset->GetRulesetVersion();
	GS->RulesetHash = Ruleset->GetRulesetHash();
	GS->CurrentTurn = World.CurrentTurn;
	GS->AuthoritativeRevision = World.StateRevision;
	GS->TurnMode = World.Options.TurnMode;
	GS->TurnTimerRemaining = FMath::Max(0.0f, TurnTimerRemaining);

	GS->PlayerSummaries.Reset(World.Players.Num());
	for (const FPlayerStateSim& P : World.Players)
	{
		FNetPlayerSummary Sum;
		Sum.PlayerId = P.PlayerId;
		Sum.DisplayName = P.DisplayName;
		Sum.CivilizationId = P.CivilizationId;
		Sum.bConnected = ConnectedControllers.Contains(P.PlayerId) && ConnectedControllers[P.PlayerId].IsValid();
		Sum.bTurnReady = P.bTurnReady;
		Sum.bIsAlive = P.bIsAlive;
		Sum.Score = P.UnlockedTechs.Num() * 4 + P.CitiesFoundedCount * 8;
		GS->PlayerSummaries.Add(Sum);
	}
}

void ASocietyGameMode::SaveMatchCommandLog() const
{
	if (!Simulation)
	{
		return;
	}
	const FString SaveDir = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Matches"));
	IFileManager::Get().MakeDirectory(*SaveDir, true);
	const FString FilePath = FPaths::Combine(SaveDir, FString::Printf(TEXT("match_%llu_latest.json"), Simulation->GetWorldState().MatchSeed));
	FFileHelper::SaveStringToFile(Simulation->ExportCommandLogJson(), *FilePath);
}
