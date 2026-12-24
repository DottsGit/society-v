#pragma once

#include "CoreMinimal.h"
#include "Simulation/SocietyWorldState.h"
#include "SocietyNetTypes.generated.h"

USTRUCT(BlueprintType)
struct SOCIETYVNET_API FNetPlayerSummary
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	int32 PlayerId = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly)
	FString DisplayName;

	UPROPERTY(BlueprintReadOnly)
	FName CivilizationId;

	UPROPERTY(BlueprintReadOnly)
	bool bConnected = false;

	UPROPERTY(BlueprintReadOnly)
	bool bTurnReady = false;

	UPROPERTY(BlueprintReadOnly)
	bool bIsAlive = true;

	UPROPERTY(BlueprintReadOnly)
	int32 Score = 0;
};

USTRUCT(BlueprintType)
struct SOCIETYVNET_API FNetCommandAck
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	int32 CommandId = 0;

	UPROPERTY(BlueprintReadOnly)
	ESocietyCommandResult Result = ESocietyCommandResult::Success;

	UPROPERTY(BlueprintReadOnly)
	int64 NewRevision = 0;

	UPROPERTY(BlueprintReadOnly)
	FString Message;
};

/**
 * Fog-filtered incremental state delta sent from Authoritative Server to a single client.
 * If BaseRevision != ClientLocalRevision, client automatically requests a full compressed snapshot.
 */
USTRUCT(BlueprintType)
struct SOCIETYVNET_API FNetStateDelta
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	int64 BaseRevision = 0;

	UPROPERTY(BlueprintReadOnly)
	int64 NewRevision = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 CurrentTurn = 1;

	UPROPERTY(BlueprintReadOnly)
	FPlayerStateSim SelfPlayer;

	UPROPERTY(BlueprintReadOnly)
	TArray<FPlayerViewTile> ChangedTiles;

	UPROPERTY(BlueprintReadOnly)
	TArray<FUnitState> VisibleUnits;

	UPROPERTY(BlueprintReadOnly)
	TArray<FCityState> KnownCities;
};
