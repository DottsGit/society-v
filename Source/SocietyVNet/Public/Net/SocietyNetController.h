#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Net/SocietyNetTypes.h"
#include "Ruleset/SocietyRuleset.h"
#include "SocietyNetController.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FOnLocalPlayerViewUpdated, const FSocietyPlayerView&);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnCommandAckReceived, const FNetCommandAck&);

/**
 * Networked PlayerController base handling authenticated command submission,
 * chunked Zlib-compressed FoW snapshots for hotjoin/reconnect, and incremental delta sync.
 */
UCLASS()
class SOCIETYVNET_API ASocietyNetController : public APlayerController
{
	GENERATED_BODY()

public:
	ASocietyNetController();

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Persistent match player slot assigned by the Authoritative Server. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "SocietyV|Net")
	int32 AssignedPlayerId = INDEX_NONE;

	/** Client-side Fog-filtered world view (updated only via Server snapshots/deltas). */
	const FSocietyPlayerView& GetLocalView() const { return LocalView; }
	const USocietyRuleset* GetClientRuleset() const { return ClientRuleset; }

	/** Submit a command intent from the local client to the authoritative server. */
	void SubmitLocalCommand(FSocietyCommand Command);

	/** Request a full Fog-filtered snapshot (called on join, hotjoin, reconnect, or revision gap). */
	UFUNCTION(Server, Reliable)
	void Server_RequestFullSnapshot();

	/** Authenticated reliable command submission RPC. */
	UFUNCTION(Server, Reliable)
	void Server_SubmitCommand(const FSocietyCommand& Command);

	/** Lekmod feature: request turn timer reset. */
	UFUNCTION(Server, Reliable)
	void Server_RequestResetTurnTimer();

	/** Receive a compressed chunk of FSocietyPlayerView during join/reconnect. */
	UFUNCTION(Client, Reliable)
	void Client_ReceiveSnapshotChunk(int32 TransferId, int32 ChunkIndex, int32 TotalChunks, int32 UncompressedSize, const TArray<uint8>& ChunkBytes);

	/** Receive an incremental Fog-filtered state delta. */
	UFUNCTION(Client, Reliable)
	void Client_ReceiveStateDelta(const FNetStateDelta& Delta);

	/** Command execution acknowledgement (success or rejection reason). */
	UFUNCTION(Client, Reliable)
	void Client_ReceiveCommandAck(const FNetCommandAck& Ack);

	/** Server helper: serialize, compress, and stream a full FoW snapshot in safe RPC chunks. */
	void ServerSendCompressedSnapshot(const FSocietyPlayerView& View);

	/** Compute minimal Fog-filtered delta between PreviousView and NewView. */
	static FNetStateDelta BuildDelta(const FSocietyPlayerView& PreviousView, const FSocietyPlayerView& NewView);

	FOnLocalPlayerViewUpdated OnLocalViewUpdated;
	FOnCommandAckReceived OnCommandAckReceived;

protected:
	UPROPERTY()
	TObjectPtr<USocietyRuleset> ClientRuleset = nullptr;

	FSocietyPlayerView LocalView;
	int32 NextLocalCommandId = 1;

	// Chunked snapshot reassembly buffer
	int32 ActiveTransferId = 0;
	int32 ExpectedTotalChunks = 0;
	int32 ExpectedUncompressedSize = 0;
	TMap<int32, TArray<uint8>> ReceivedChunks;
	int32 ServerNextTransferId = 1;

	static bool SerializePlayerView(const FSocietyPlayerView& View, TArray<uint8>& OutBytes);
	static bool DeserializePlayerView(const TArray<uint8>& InBytes, FSocietyPlayerView& OutView);
};
