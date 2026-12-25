#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Ruleset/SocietyRuleset.h"
#include "Simulation/SocietyWorldState.h"
#include "SocietySimulation.generated.h"

USTRUCT(BlueprintType)
struct SOCIETYVCORE_API FMatchInitConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int64 Seed = 20260535LL;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MapWidth = 44;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MapHeight = 28;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bWrapX = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 NumPlayers = 6;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FName> PlayerCivs;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FString> PlayerNames;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameOptions Options;
};

/**
 * Authoritative deterministic Civ V BNW + Lekmod v35.4 simulation engine.
 * Zero rendering dependencies: runs identically on Dedicated Server, Listen Server, and unit tests.
 */
UCLASS(BlueprintType)
class SOCIETYVCORE_API USocietySimulation : public UObject
{
	GENERATED_BODY()

public:
	void InitializeMatch(USocietyRuleset* InRuleset, const FMatchInitConfig& Config);

	/** Execute and record an authoritative player command. */
	ESocietyCommandResult ApplyCommand(const FSocietyCommand& Command);

	/** Compute Fog-of-War filtered projection for a single player. */
	FSocietyPlayerView BuildPlayerView(int32 PlayerId) const;

	/** Evaluate exact Civ V + Lekmod yields for a single tile. */
	FYieldBundle EvaluateTileYield(const FTileState& Tile, int32 ViewingPlayerId = INDEX_NONE) const;

	/** Compute Civ V + Lekmod combat preview (supports Lekmod v35.4 reversed preview). */
	FCombatPreview PreviewCombat(int32 AttackerUnitId, const FHexCoord& TargetHex) const;

	/** Authoritative A* pathfinding for a unit (fixed-point 60ths MP). */
	bool FindUnitPath(int32 UnitId, const FHexCoord& Goal, TArray<FHexCoord>& OutPath, int32& OutTotalCost60) const;

	/** Fog-safe client pathfinding using ONLY FSocietyPlayerView (anti-radar by construction). */
	static bool FindPathForPlayerView(
		const FSocietyPlayerView& View,
		const USocietyRuleset* InRuleset,
		const FUnitState& Unit,
		const FHexCoord& Goal,
		TArray<FHexCoord>& OutPath,
		int32& OutTotalCost60);

	/** Return all hexes reachable by UnitId within its remaining moves this turn. */
	TArray<FHexCoord> GetReachableHexes(int32 UnitId) const;

	/** Civ V line-of-sight check between ObserverHex and TargetHex. */
	bool HasLineOfSight(const FHexCoord& From, const FHexCoord& To, int32 SightRange) const;

	/** Force turn advancement (e.g. when server turn timer expires). */
	void ForceAdvanceTurn();

	/** Serialize command log to JSON string for crash recovery / replays. */
	FString ExportCommandLogJson() const;

	const FSocietyWorldState& GetWorldState() const { return World; }
	FSocietyWorldState& GetMutableWorldState() { return World; }
	const USocietyRuleset* GetRuleset() const { return Ruleset; }

	/** Spawn helper (useful for map setup and automated tests). */
	int32 SpawnUnit(int32 PlayerId, FName UnitDefId, const FHexCoord& Coord);

	/** Refresh visibility grid for one player (or all players if PlayerId == INDEX_NONE). */
	void RecomputeVisibility(int32 PlayerId = INDEX_NONE);

	/** Check whether two players are at war. */
	bool AreAtWar(int32 PlayerA, int32 PlayerB) const;

	/** Compute city combat strength (base + population + buildings + garrison). */
	int32 ComputeCityCombatStrength(const FCityState& City) const;

	/** Compute exact Gold cost to purchase a tile for City (with America 50% discount). */
	int32 ComputeTileBuyCost(const FCityState& City, const FHexCoord& Hex) const;

	/** Compute next Policy culture cost (authentic BNW formula with city scaling & Representation). */
	int32 ComputeNextPolicyCost(const FPlayerStateSim& Player) const;

	/** Compute maximum active Trade Routes for a player based on unlocked techs, wonders, and Civ traits. */
	int32 ComputeMaxTradeRoutes(const FPlayerStateSim& Player) const;

	/** Format historical calendar year for TurnNumber & GameSpeed (e.g. "4000 BC"). */
	static FString FormatCalendarYear(int32 TurnNumber, EGameSpeed Speed = EGameSpeed::Quick);

private:
	UPROPERTY()
	TObjectPtr<USocietyRuleset> Ruleset = nullptr;

	FSocietyWorldState World;

	void GenerateLekmap(const FMatchInitConfig& Config);
	void ClassifyLakesAndFreshWater();
	void GenerateRivers();
	void PlaceResources();
	void PlaceRuinsAndBarbarianCamps();
	void SpawnStartingPlayers(const FMatchInitConfig& Config);
	void SpawnCityStates(const FMatchInitConfig& Config);
	void CheckCityStateMeetings(int32 PlayerId);
	void UpdateCityStateAlly(FCityStateInfo& CS);
	void CheckCityStateQuestCompletion(int32 PlayerId, ECityStateQuestType EventType, FName TargetDefId, const FHexCoord& EventHex, int32 TargetCityId = INDEX_NONE);
	int32 ComputeCityStateIntimidationScore(int32 PlayerId, const FCityStateInfo& CS) const;

	ESocietyCommandResult HandleMoveUnit(const FSocietyCommand& Cmd);
	ESocietyCommandResult HandleAttackHex(const FSocietyCommand& Cmd);
	ESocietyCommandResult HandleFoundCity(const FSocietyCommand& Cmd);
	ESocietyCommandResult HandleSetCityProduction(const FSocietyCommand& Cmd);
	ESocietyCommandResult HandleSetResearch(const FSocietyCommand& Cmd);
	ESocietyCommandResult HandleBuildImprovement(const FSocietyCommand& Cmd);
	ESocietyCommandResult HandleFortifyUnit(const FSocietyCommand& Cmd);
	ESocietyCommandResult HandleSkipUnit(const FSocietyCommand& Cmd);
	ESocietyCommandResult HandleDeclareWar(const FSocietyCommand& Cmd);
	ESocietyCommandResult HandleOfferPeace(const FSocietyCommand& Cmd);
	ESocietyCommandResult HandleEndTurn(const FSocietyCommand& Cmd);
	ESocietyCommandResult HandleUnreadyTurn(const FSocietyCommand& Cmd);
	ESocietyCommandResult HandlePurchaseWithGold(const FSocietyCommand& Cmd);
	ESocietyCommandResult HandleCityBombard(const FSocietyCommand& Cmd);
	ESocietyCommandResult HandleAdoptPolicy(const FSocietyCommand& Cmd);
	ESocietyCommandResult HandleBuyTile(const FSocietyCommand& Cmd);
	ESocietyCommandResult HandleToggleWorkTile(const FSocietyCommand& Cmd);
	ESocietyCommandResult HandleSetCityFocus(const FSocietyCommand& Cmd);
	ESocietyCommandResult HandleAssignSpecialist(const FSocietyCommand& Cmd);
	ESocietyCommandResult HandleAdoptIdeology(const FSocietyCommand& Cmd);
	ESocietyCommandResult HandleChooseBelief(const FSocietyCommand& Cmd);
	ESocietyCommandResult HandlePurchaseWithFaith(const FSocietyCommand& Cmd);
	ESocietyCommandResult HandleEstablishTradeRoute(const FSocietyCommand& Cmd);
	ESocietyCommandResult HandleActivateGreatPerson(const FSocietyCommand& Cmd);
	ESocietyCommandResult HandleGiftCityStateGold(const FSocietyCommand& Cmd);
	ESocietyCommandResult HandleDemandCityStateTribute(const FSocietyCommand& Cmd);
	ESocietyCommandResult HandlePledgeProtectCityState(const FSocietyCommand& Cmd);

	void RecomputeEmpireHappinessAndYields(int32 PlayerId);
	bool ComputeNextBorderGrowthTile(const FCityState& City, FHexCoord& OutHex) const;
	bool DoesCityMeetBuildingTerrainReq(const FCityState& City, const FBuildingDef& BDef) const;
	bool PickWonderPlacementHex(const FCityState& City, const FBuildingDef& BDef, FHexCoord& OutHex) const;

	void AdvanceTurn();
	void ProcessAITurn(int32 PlayerId);
	void ClaimAncientRuin(int32 PlayerId, FUnitState& Unit, FTileState& Tile);
	void PushNotification(int32 PlayerId, const FString& Text);
	void ProcessPlayerTurnEnd(int32 PlayerId);
	void ProcessCityTurn(FCityState& City, FPlayerStateSim& Player);
	void ReassignCityCitizens(FCityState& City);
	void CaptureCity(FCityState& City, int32 NewOwnerPlayerId);
	void GrantSpoilsOfWar(int32 ConquerorId, int32 DefeatedId, FCityState& City);
	void DestroyUnit(int32 UnitId);

	int32 GetStepMoveCost60(const FUnitState& Unit, const FUnitDef& Def, const FTileState& From, const FTileState& To) const;
	bool CanUnitEnterTile(const FUnitState& Unit, const FUnitDef& Def, const FTileState& Tile, bool bIsFinalDestination) const;
	bool IsInEnemyZoC(int32 OwnerPlayerId, const FHexCoord& Coord) const;
	bool HasTech(int32 PlayerId, FName TechId) const;
	bool IsResourceRevealedForPlayer(FName ResourceId, int32 PlayerId) const;
	bool CanPlayerActNow(int32 PlayerId) const;
	void CheckAllPlayersReadyAndAdvance();
};
