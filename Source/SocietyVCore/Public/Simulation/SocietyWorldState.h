#pragma once

#include "CoreMinimal.h"
#include "Hex/SocietyHexCoord.h"
#include "Ruleset/SocietyRulesetTypes.h"
#include "SocietyWorldState.generated.h"

/**
 * Deterministic 64-bit SplitMix/Xorshift PRNG for cross-platform bit-identical replays.
 */
USTRUCT(BlueprintType)
struct SOCIETYVCORE_API FDeterministicRng
{
	GENERATED_BODY()

	UPROPERTY()
	uint64 State = 0x9E3779B97F4A7C15ULL;

	void Seed(uint64 InSeed)
	{
		State = (InSeed == 0) ? 0x9E3779B97F4A7C15ULL : InSeed;
	}

	uint64 NextU64()
	{
		uint64 X = State;
		X ^= X >> 12;
		X ^= X << 25;
		X ^= X >> 27;
		State = X;
		return X * 0x2545F4914F6CDD1DULL;
	}

	int32 NextRange(int32 MinInclusive, int32 MaxInclusive)
	{
		if (MaxInclusive <= MinInclusive)
		{
			return MinInclusive;
		}
		const uint64 Span = static_cast<uint64>(MaxInclusive - MinInclusive) + 1ULL;
		return MinInclusive + static_cast<int32>(NextU64() % Span);
	}

	float NextFloat01()
	{
		return static_cast<float>((NextU64() >> 40) & 0xFFFFFFULL) / static_cast<float>(0x1000000ULL);
	}
};

USTRUCT(BlueprintType)
struct SOCIETYVCORE_API FTileState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	FHexCoord Coord;

	UPROPERTY(BlueprintReadOnly)
	ETerrainType Terrain = ETerrainType::Ocean;

	UPROPERTY(BlueprintReadOnly)
	EPlotElevation Elevation = EPlotElevation::Water;

	UPROPERTY(BlueprintReadOnly)
	EFeatureType Feature = EFeatureType::None;

	UPROPERTY(BlueprintReadOnly)
	FName ResourceId;

	UPROPERTY(BlueprintReadOnly)
	FName ImprovementId;

	UPROPERTY(BlueprintReadOnly)
	FName PendingImprovementId;

	UPROPERTY(BlueprintReadOnly)
	int32 ImprovementTurnsRemaining = 0;

	UPROPERTY(BlueprintReadOnly)
	bool bHasRoad = false;

	UPROPERTY(BlueprintReadOnly)
	bool bIsLake = false;

	UPROPERTY(BlueprintReadOnly)
	bool bHasFreshWater = false;

	UPROPERTY(BlueprintReadOnly)
	bool bHasAncientRuin = false;

	UPROPERTY(BlueprintReadOnly)
	bool bHasBarbarianCamp = false;

	/** Bitmask of river edges (0=E, 1=NE, 2=NW, 3=W, 4=SW, 5=SE). */
	UPROPERTY(BlueprintReadOnly)
	uint8 RiverEdgeMask = 0;

	/** -1 = unowned, >=0 = owning PlayerId. */
	UPROPERTY(BlueprintReadOnly)
	int32 OwnerPlayerId = INDEX_NONE;

	/** -1 = not worked by city, >=0 = owning CityId. */
	UPROPERTY(BlueprintReadOnly)
	int32 OwnerCityId = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly)
	int32 MilitaryUnitId = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly)
	int32 CivilianUnitId = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly)
	int32 CityId = INDEX_NONE;

	bool IsWater() const { return Elevation == EPlotElevation::Water; }
	bool IsMountain() const { return Elevation == EPlotElevation::Mountain; }
	bool IsHill() const { return Elevation == EPlotElevation::Hill; }
	bool IsRough() const { return IsHill() || Feature == EFeatureType::Forest || Feature == EFeatureType::Jungle; }
};

USTRUCT(BlueprintType)
struct SOCIETYVCORE_API FUnitState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	int32 UnitId = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly)
	int32 OwnerPlayerId = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly)
	FName UnitDefId;

	UPROPERTY(BlueprintReadOnly)
	FHexCoord Coord;

	UPROPERTY(BlueprintReadOnly)
	int32 Health = 100;

	/** Fixed-point movement remaining in 60ths (1 MP = 60). */
	UPROPERTY(BlueprintReadOnly)
	int32 MovesRemaining60 = 120;

	UPROPERTY(BlueprintReadOnly)
	int32 MaxMoves60 = 120;

	UPROPERTY(BlueprintReadOnly)
	int32 Experience = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 FortifyTurns = 0;

	UPROPERTY(BlueprintReadOnly)
	bool bHasAttackedThisTurn = false;

	UPROPERTY(BlueprintReadOnly)
	bool bIsEmbarked = false;

	UPROPERTY(BlueprintReadOnly)
	bool bHasSkippedTurn = false;
};

USTRUCT(BlueprintType)
struct SOCIETYVCORE_API FCityState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	int32 CityId = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly)
	int32 OwnerPlayerId = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly)
	int32 OriginalFounderPlayerId = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly)
	FString Name;

	UPROPERTY(BlueprintReadOnly)
	FHexCoord Coord;

	UPROPERTY(BlueprintReadOnly)
	int32 Population = 1;

	UPROPERTY(BlueprintReadOnly)
	int32 Health = 200;

	UPROPERTY(BlueprintReadOnly)
	int32 MaxHealth = 200;

	UPROPERTY(BlueprintReadOnly)
	int32 FoodStored = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 CultureStored = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 ProductionStored = 0;

	UPROPERTY(BlueprintReadOnly)
	EProductionKind CurrentProductionKind = EProductionKind::None;

	UPROPERTY(BlueprintReadOnly)
	FName CurrentProductionId;

	UPROPERTY(BlueprintReadOnly)
	bool bIsCapital = false;

	UPROPERTY(BlueprintReadOnly)
	bool bHasAttackedThisTurn = false;

	/** Lekmod v35.4 No Destructive Recapture tracker: last turn pop/building loss occurred. */
	UPROPERTY(BlueprintReadOnly)
	int32 LastCaptureDestructionTurn = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly)
	bool bSpoilsOfWarClaimed = false;

	UPROPERTY(BlueprintReadOnly)
	int32 ResistanceTurns = 0;

	UPROPERTY(BlueprintReadOnly)
	TArray<FName> Buildings;

	UPROPERTY(BlueprintReadOnly)
	TArray<FHexCoord> WorkedTiles;

	UPROPERTY(BlueprintReadOnly)
	TArray<FHexCoord> LockedTiles;

	UPROPERTY(BlueprintReadOnly)
	TMap<FName, int32> AssignedSpecialists;

	UPROPERTY(BlueprintReadOnly)
	bool bManualSpecialists = false;

	UPROPERTY(BlueprintReadOnly)
	ECityFocus Focus = ECityFocus::Default;

	UPROPERTY(BlueprintReadOnly)
	int32 FoodNeededForNextPop = 10;

	UPROPERTY(BlueprintReadOnly)
	int32 CultureNeededForNextBorder = 10;

	UPROPERTY(BlueprintReadOnly)
	int32 TilesBoughtCount = 0;

	UPROPERTY(BlueprintReadOnly)
	bool bHasNextBorderGrowth = false;

	UPROPERTY(BlueprintReadOnly)
	FHexCoord NextBorderGrowthHex;

	UPROPERTY(BlueprintReadOnly)
	TMap<FName, int32> GreatPersonPoints;

	UPROPERTY(BlueprintReadOnly)
	FYieldBundle CachedYields;

	/** Architectural era of the owning civilization (drives modular city building models). */
	UPROPERTY(BlueprintReadOnly)
	FName OwnerEra = TEXT("ERA_ANCIENT");
};

/**
 * On-map World Wonder placement (both in-progress construction blueprints and completed wonders).
 * In-progress blueprints are ONLY replicated to clients with direct Active Vision of the city!
 */
USTRUCT(BlueprintType)
struct SOCIETYVCORE_API FWonderPlacement
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	FName WonderId;

	UPROPERTY(BlueprintReadOnly)
	FName VisualStyle = TEXT("Library");

	UPROPERTY(BlueprintReadOnly)
	FHexCoord Coord;

	UPROPERTY(BlueprintReadOnly)
	int32 OwnerCityId = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly)
	int32 OwnerPlayerId = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly)
	bool bUnderConstruction = true;

	UPROPERTY(BlueprintReadOnly)
	float YawDeg = 0.0f;
};

/**
 * Minor Civilization (City-State): Cultured, Maritime, Mercantile, Militaristic, or Religious.
 * Full Civ V + Lekmod mechanics: First-meet bonuses (incl. Impoverished), Influence decay,
 * Friend/Ally yields, Quests, Trade Routes, Pledge to Protect, and Military Intimidation / Tribute!
 */
USTRUCT(BlueprintType)
struct SOCIETYVCORE_API FCityStateInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	int32 CityStateId = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly)
	int32 CityId = INDEX_NONE;

	/** Synthetic negative OwnerPlayerId (-100 - CityStateId) so CS territory renders distinct black/accent borders. */
	UPROPERTY(BlueprintReadOnly)
	int32 OwnerSlotId = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly)
	FString Name;

	UPROPERTY(BlueprintReadOnly)
	ECityStateType Type = ECityStateType::Cultured;

	UPROPERTY(BlueprintReadOnly)
	ECityStatePersonality Personality = ECityStatePersonality::Neutral;

	UPROPERTY(BlueprintReadOnly)
	FHexCoord Coord;

	UPROPERTY(BlueprintReadOnly)
	FLinearColor AccentColor = FLinearColor(0.85f, 0.45f, 0.90f, 1.0f);

	UPROPERTY(BlueprintReadOnly)
	int32 AllyPlayerId = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly)
	TMap<int32, int32> PlayerInfluence;

	UPROPERTY(BlueprintReadOnly)
	TArray<int32> MetByPlayers;

	UPROPERTY(BlueprintReadOnly)
	TArray<int32> PledgeToProtectPlayers;

	UPROPERTY(BlueprintReadOnly)
	TMap<int32, int32> TributeCooldownUntilTurn;

	UPROPERTY(BlueprintReadOnly)
	ECityStateQuestType ActiveQuest = ECityStateQuestType::None;

	UPROPERTY(BlueprintReadOnly)
	FName QuestTargetDefId;

	UPROPERTY(BlueprintReadOnly)
	FHexCoord QuestTargetHex;

	UPROPERTY(BlueprintReadOnly)
	FString QuestSummary;

	UPROPERTY(BlueprintReadOnly)
	int32 QuestRewardInfluence = 40;

	UPROPERTY(BlueprintReadOnly)
	int32 MilitaryGiftCountdown = 12;

	UPROPERTY(BlueprintReadOnly)
	FName LuxuryResourceId;
};

USTRUCT(BlueprintType)
struct SOCIETYVCORE_API FTradeRouteState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	int32 RouteId = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly)
	int32 OwnerPlayerId = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly)
	int32 OriginCityId = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly)
	int32 DestCityId = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly)
	FName RouteKind = TEXT("GOLD"); // GOLD, FOOD, PROD

	UPROPERTY(BlueprintReadOnly)
	bool bIsSea = false;

	UPROPERTY(BlueprintReadOnly)
	int32 GoldPerTurn = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 FoodPerTurn = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 ProdPerTurn = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 SciencePerTurn = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 TurnsRemaining = 20;
};

USTRUCT(BlueprintType)
struct SOCIETYVCORE_API FPlayerStateSim
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	int32 PlayerId = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly)
	FString DisplayName;

	UPROPERTY(BlueprintReadOnly)
	FName CivilizationId;

	UPROPERTY(BlueprintReadOnly)
	bool bIsHuman = true;

	UPROPERTY(BlueprintReadOnly)
	bool bIsAlive = true;

	UPROPERTY(BlueprintReadOnly)
	bool bTurnReady = false;

	UPROPERTY(BlueprintReadOnly)
	int32 Gold = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 Culture = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 Faith = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 Happiness = 9; // Base Civ V Prince/MP starting happiness

	UPROPERTY(BlueprintReadOnly)
	int32 GoldenAgePoints = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 GoldenAgeTurnsRemaining = 0;

	UPROPERTY(BlueprintReadOnly)
	FName CurrentResearchTech;

	UPROPERTY(BlueprintReadOnly)
	int32 CurrentResearchProgress = 0;

	UPROPERTY(BlueprintReadOnly)
	TArray<FName> UnlockedTechs;

	UPROPERTY(BlueprintReadOnly)
	TArray<FName> AdoptedPolicies;

	UPROPERTY(BlueprintReadOnly)
	FName AdoptedIdeology;

	UPROPERTY(BlueprintReadOnly)
	int32 NextPolicyCultureCost = 15;

	UPROPERTY(BlueprintReadOnly)
	FName PantheonBelief;

	UPROPERTY(BlueprintReadOnly)
	FString ReligionName;

	UPROPERTY(BlueprintReadOnly)
	TArray<FName> ReligionBeliefs;

	UPROPERTY(BlueprintReadOnly)
	int32 NextPantheonFaithCost = 10;

	UPROPERTY(BlueprintReadOnly)
	int32 NextProphetFaithCost = 134;

	UPROPERTY(BlueprintReadOnly)
	int32 GreatPeopleSpawnedCount = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 NextGreatPersonThreshold = 67;

	UPROPERTY(BlueprintReadOnly)
	int32 MaxTradeRoutes = 1;

	UPROPERTY(BlueprintReadOnly)
	TArray<FTradeRouteState> ActiveTradeRoutes;

	UPROPERTY(BlueprintReadOnly)
	int32 TourismPerTurn = 0;

	UPROPERTY(BlueprintReadOnly)
	FName CurrentEra = TEXT("ERA_ANCIENT");

	UPROPERTY(BlueprintReadOnly)
	TArray<FString> RecentNotifications;

	UPROPERTY(BlueprintReadOnly)
	TArray<int32> AtWarWithPlayers;

	UPROPERTY(BlueprintReadOnly)
	int32 CitiesFoundedCount = 0;

	UPROPERTY(BlueprintReadOnly)
	FYieldBundle LastTurnYields;
};

USTRUCT(BlueprintType)
struct SOCIETYVCORE_API FSocietyCommand
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CommandId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 PlayerId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 TurnNumber = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ESocietyCommandType Type = ESocietyCommandType::EndTurn;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ActorId = INDEX_NONE; // UnitId or CityId

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FHexCoord TargetHex;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 TargetPlayerId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EProductionKind ProductionKind = EProductionKind::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName TargetDefId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString CustomText;
};

USTRUCT(BlueprintType)
struct SOCIETYVCORE_API FCommandLogEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	int64 Revision = 0;

	UPROPERTY(BlueprintReadOnly)
	FSocietyCommand Command;

	UPROPERTY(BlueprintReadOnly)
	ESocietyCommandResult Result = ESocietyCommandResult::Success;
};

USTRUCT(BlueprintType)
struct SOCIETYVCORE_API FCombatPreview
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	bool bValid = false;

	UPROPERTY(BlueprintReadOnly)
	bool bIsRanged = false;

	UPROPERTY(BlueprintReadOnly)
	int32 AttackerEffectiveStrength100 = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 DefenderEffectiveStrength100 = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 EstimatedDamageToDefender = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 EstimatedDamageToAttacker = 0;

	UPROPERTY(BlueprintReadOnly)
	TArray<FString> Modifiers;
};

/**
 * Fog-of-War filtered tile visible to a single client.
 * Unexplored tiles hide terrain/resources/units; Explored tiles NEVER include enemy units.
 */
USTRUCT(BlueprintType)
struct SOCIETYVCORE_API FPlayerViewTile
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	FHexCoord Coord;

	UPROPERTY(BlueprintReadOnly)
	ETileVisibility Visibility = ETileVisibility::Unexplored;

	UPROPERTY(BlueprintReadOnly)
	ETerrainType Terrain = ETerrainType::Ocean;

	UPROPERTY(BlueprintReadOnly)
	EPlotElevation Elevation = EPlotElevation::Water;

	UPROPERTY(BlueprintReadOnly)
	EFeatureType Feature = EFeatureType::None;

	UPROPERTY(BlueprintReadOnly)
	FName ResourceId;

	UPROPERTY(BlueprintReadOnly)
	FName ImprovementId;

	UPROPERTY(BlueprintReadOnly)
	FName PendingImprovementId;

	UPROPERTY(BlueprintReadOnly)
	int32 ImprovementTurnsRemaining = 0;

	UPROPERTY(BlueprintReadOnly)
	bool bHasRoad = false;

	UPROPERTY(BlueprintReadOnly)
	bool bIsLake = false;

	UPROPERTY(BlueprintReadOnly)
	bool bHasAncientRuin = false;

	UPROPERTY(BlueprintReadOnly)
	bool bHasBarbarianCamp = false;

	UPROPERTY(BlueprintReadOnly)
	uint8 RiverEdgeMask = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 OwnerPlayerId = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly)
	int32 CityId = INDEX_NONE;
};

/**
 * Per-player Fog-of-War projected view of the world.
 * This is the ONLY state ever replicated to a client.
 */
USTRUCT(BlueprintType)
struct SOCIETYVCORE_API FSocietyPlayerView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	int32 ViewerPlayerId = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly)
	int64 StateRevision = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 CurrentTurn = 1;

	UPROPERTY(BlueprintReadOnly)
	int32 MapWidth = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 MapHeight = 0;

	UPROPERTY(BlueprintReadOnly)
	bool bWrapX = true;

	UPROPERTY(BlueprintReadOnly)
	FPlayerStateSim SelfPlayer;

	UPROPERTY(BlueprintReadOnly)
	TArray<FPlayerViewTile> Tiles;

	UPROPERTY(BlueprintReadOnly)
	TArray<FUnitState> VisibleUnits;

	UPROPERTY(BlueprintReadOnly)
	TArray<FCityState> KnownCities;

	UPROPERTY(BlueprintReadOnly)
	TArray<FWonderPlacement> Wonders;

	UPROPERTY(BlueprintReadOnly)
	TArray<FCityStateInfo> CityStates;

	const FPlayerViewTile* GetTile(const FHexCoord& Coord) const
	{
		if (Coord.Y < 0 || Coord.Y >= MapHeight || MapWidth <= 0)
		{
			return nullptr;
		}
		const FHexCoord Wrapped = bWrapX ? Coord.WrapX(MapWidth) : Coord;
		if (Wrapped.X < 0 || Wrapped.X >= MapWidth)
		{
			return nullptr;
		}
		const int32 Idx = Wrapped.Y * MapWidth + Wrapped.X;
		return Tiles.IsValidIndex(Idx) ? &Tiles[Idx] : nullptr;
	}
};

/**
 * Server-authoritative canonical world state. Never sent wholesale to clients.
 */
USTRUCT()
struct SOCIETYVCORE_API FSocietyWorldState
{
	GENERATED_BODY()

	UPROPERTY()
	uint64 MatchSeed = 1337ULL;

	UPROPERTY()
	FDeterministicRng Rng;

	UPROPERTY()
	FGameOptions Options;

	UPROPERTY()
	int32 MapWidth = 48;

	UPROPERTY()
	int32 MapHeight = 30;

	UPROPERTY()
	bool bWrapX = true;

	UPROPERTY()
	int32 CurrentTurn = 1;

	UPROPERTY()
	int32 ActiveSequentialPlayerId = 0;

	UPROPERTY()
	int64 StateRevision = 0;

	UPROPERTY()
	int32 NextUnitId = 1;

	UPROPERTY()
	int32 NextCityId = 1;

	UPROPERTY()
	int32 NextTradeRouteId = 1;

	UPROPERTY()
	bool bAnyPlayerModernEra = false;

	UPROPERTY()
	TArray<FTileState> Tiles;

	UPROPERTY()
	TArray<FPlayerStateSim> Players;

	UPROPERTY()
	TArray<FWonderPlacement> Wonders;

	UPROPERTY()
	TArray<FCityStateInfo> CityStates;

	UPROPERTY()
	TMap<int32, FUnitState> Units;

	UPROPERTY()
	TMap<int32, FCityState> Cities;

	/** Flattened [PlayerId * NumTiles + TileIndex] visibility array. */
	UPROPERTY()
	TArray<ETileVisibility> VisibilityMatrix;

	UPROPERTY()
	TArray<FCommandLogEntry> CommandLog;

	int32 GetTileIndex(const FHexCoord& Coord) const
	{
		if (Coord.Y < 0 || Coord.Y >= MapHeight || MapWidth <= 0)
		{
			return INDEX_NONE;
		}
		const FHexCoord W = bWrapX ? Coord.WrapX(MapWidth) : Coord;
		if (W.X < 0 || W.X >= MapWidth)
		{
			return INDEX_NONE;
		}
		return W.Y * MapWidth + W.X;
	}

	FTileState* GetTile(const FHexCoord& Coord)
	{
		const int32 Idx = GetTileIndex(Coord);
		return Tiles.IsValidIndex(Idx) ? &Tiles[Idx] : nullptr;
	}

	const FTileState* GetTile(const FHexCoord& Coord) const
	{
		const int32 Idx = GetTileIndex(Coord);
		return Tiles.IsValidIndex(Idx) ? &Tiles[Idx] : nullptr;
	}

	ETileVisibility GetVisibility(int32 PlayerId, int32 TileIndex) const
	{
		const int32 NumTiles = Tiles.Num();
		if (PlayerId < 0 || PlayerId >= Players.Num() || TileIndex < 0 || TileIndex >= NumTiles)
		{
			return ETileVisibility::Unexplored;
		}
		const int32 FlatIdx = PlayerId * NumTiles + TileIndex;
		return VisibilityMatrix.IsValidIndex(FlatIdx) ? VisibilityMatrix[FlatIdx] : ETileVisibility::Unexplored;
	}

	void SetVisibility(int32 PlayerId, int32 TileIndex, ETileVisibility Vis)
	{
		const int32 NumTiles = Tiles.Num();
		if (PlayerId < 0 || PlayerId >= Players.Num() || TileIndex < 0 || TileIndex >= NumTiles)
		{
			return;
		}
		const int32 FlatIdx = PlayerId * NumTiles + TileIndex;
		if (VisibilityMatrix.IsValidIndex(FlatIdx))
		{
			VisibilityMatrix[FlatIdx] = Vis;
		}
	}
};
