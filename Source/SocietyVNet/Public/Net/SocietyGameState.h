#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Net/SocietyNetTypes.h"
#include "SocietyGameState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMatchSummaryUpdated);

/**
 * Replicated public match metadata (safe for all clients: contains zero hidden map/Fog data).
 */
UCLASS()
class SOCIETYVNET_API ASocietyGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	ASocietyGameState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Match")
	FString RulesetVersion;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Match")
	FString RulesetHash;

	UPROPERTY(ReplicatedUsing = OnRep_MatchMeta, BlueprintReadOnly, Category = "Match")
	int32 CurrentTurn = 1;

	UPROPERTY(ReplicatedUsing = OnRep_MatchMeta, BlueprintReadOnly, Category = "Match")
	int64 AuthoritativeRevision = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Match")
	ETurnMode TurnMode = ETurnMode::Simultaneous;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Match")
	float TurnTimerRemaining = 90.0f;

	UPROPERTY(ReplicatedUsing = OnRep_MatchMeta, BlueprintReadOnly, Category = "Match")
	TArray<FNetPlayerSummary> PlayerSummaries;

	UPROPERTY(BlueprintAssignable, Category = "Match")
	FOnMatchSummaryUpdated OnMatchSummaryUpdated;

protected:
	UFUNCTION()
	void OnRep_MatchMeta();
};
