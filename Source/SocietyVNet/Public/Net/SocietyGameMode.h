#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Net/SocietyNetTypes.h"
#include "Ruleset/SocietyRuleset.h"
#include "Simulation/SocietySimulation.h"
#include "SocietyGameMode.generated.h"

class ASocietyNetController;

/**
 * Authoritative Server GameMode (runs on both Dedicated Server and Listen Server).
 * Owns the canonical USocietySimulation, enforces per-player Fog-of-War state projection,
 * manages persistent player slot hotjoin/reconnect, turn timers, and command-log persistence.
 */
UCLASS()
class SOCIETYVNET_API ASocietyGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASocietyGameMode();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Handle authenticated client command and broadcast per-player FoW deltas. */
	void HandleClientCommand(ASocietyNetController* Sender, const FSocietyCommand& Command);

	/** Stream a fresh compressed FoW snapshot to a newly joined or reconnected client. */
	void SendSnapshotToController(ASocietyNetController* Target);

	/** Lekmod Reset Turn Timer action. */
	void ResetTurnTimer();

	/** Persist append-only command log to Saved/Matches/ for crash recovery & replays. */
	void SaveMatchCommandLog() const;

	USocietySimulation* GetSimulation() const { return Simulation; }
	USocietyRuleset* GetRuleset() const { return Ruleset; }

protected:
	UPROPERTY()
	TObjectPtr<USocietyRuleset> Ruleset = nullptr;

	UPROPERTY()
	TObjectPtr<USocietySimulation> Simulation = nullptr;

	/** Persistent mapping of AccountKey -> PlayerId so disconnected players hotjoin back into their civ. */
	TMap<FString, int32> AccountToSlotMap;

	/** Currently connected controller per PlayerId. */
	TMap<int32, TWeakObjectPtr<ASocietyNetController>> ConnectedControllers;

	/** Server-cached last projected view per connected PlayerId for minimal delta computation. */
	TMap<int32, FSocietyPlayerView> LastSentViews;

	float TurnTimerRemaining = 90.0f;
	int32 LastObservedTurn = 1;

	FString ResolveAccountKey(APlayerController* PC) const;
	int32 AssignOrReconnectPlayerSlot(APlayerController* PC);
	void BroadcastDeltasToAllClients();
	void SyncPublicGameState();
};
