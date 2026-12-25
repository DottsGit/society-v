#include "Misc/AutomationTest.h"
#include "Hex/SocietyHexCoord.h"
#include "Ruleset/SocietyRuleset.h"
#include "Simulation/SocietySimulation.h"

#if WITH_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSocietyHexMathTest,
	"SocietyV.Core.HexMath",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)

bool FSocietyHexMathTest::RunTest(const FString& Parameters)
{
	const FHexCoord A(0, 5);
	const FHexCoord B(43, 5);
	TestEqual(TEXT("Wrapped East-West distance on width 44 is 1"), FHexCoord::WrappedDistance(A, B, 44, true), 1);
	TestEqual(TEXT("Unwrapped distance is 43"), FHexCoord::WrappedDistance(A, B, 44, false), 43);

	const FVector WorldPos = FHexCoord(12, 7).ToWorldPosition(100.0f);
	const FHexCoord RoundTrip = FHexCoord::FromWorldPosition(WorldPos, 100.0f);
	TestEqual(TEXT("World->Hex round-trip matches"), RoundTrip, FHexCoord(12, 7));

	const TArray<FHexCoord> Ring1 = FHexCoord(10, 10).GetRing(1, 44, 28, true);
	TestEqual(TEXT("Ring 1 has 6 hexes"), Ring1.Num(), 6);

	const TArray<FHexCoord> Spiral2 = FHexCoord(10, 10).GetSpiral(2, 44, 28, true);
	TestEqual(TEXT("Spiral 2 has 1+6+12=19 hexes"), Spiral2.Num(), 19);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSocietyLekmodRulesAndFoWTest,
	"SocietyV.Core.LekmodRulesAndFoW",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)

bool FSocietyLekmodRulesAndFoWTest::RunTest(const FString& Parameters)
{
	USocietyRuleset* Ruleset = NewObject<USocietyRuleset>();
	FString Err;
	const bool bLoaded = Ruleset->LoadDefaultRuleset(Err);
	TestTrue(TEXT("Default Lekmod v35.4 ruleset JSON loads cleanly"), bLoaded);
	TestEqual(TEXT("6 Vertical-slice civilizations loaded"), Ruleset->GetAllCivilizations().Num(), 6);
	TestEqual(TEXT("Lekmod flatland city min food is 3"), Ruleset->GetFlatlandCityMinFood(), 3);
	TestEqual(TEXT("Lekmod hill city min prod is 2"), Ruleset->GetHillCityMinProd(), 2);

	USocietySimulation* Sim = NewObject<USocietySimulation>();
	FMatchInitConfig Config;
	Config.Seed = 998877ULL;
	Config.MapWidth = 44;
	Config.MapHeight = 28;
	Config.NumPlayers = 6;
	Sim->InitializeMatch(Ruleset, Config);

	// Verify Lekmap v6.3 no coastal mountains
	int32 CoastalMountains = 0;
	for (const FTileState& Tile : Sim->GetWorldState().Tiles)
	{
		if (Tile.IsMountain())
		{
			for (const FHexCoord& N : Tile.Coord.GetNeighbors(44, 28, true))
			{
				if (const FTileState* NT = Sim->GetWorldState().GetTile(N))
				{
					if (NT->IsWater()) ++CoastalMountains;
				}
			}
		}
	}
	TestEqual(TEXT("Lekmap v6.3 produces zero coastal mountains"), CoastalMountains, 0);

	// Verify Fog-of-War security: Player 0 must NOT receive enemy units located in unexplored tiles
	const FSocietyPlayerView P0View = Sim->BuildPlayerView(0);
	for (const FUnitState& VisibleU : P0View.VisibleUnits)
	{
		if (VisibleU.OwnerPlayerId != 0)
		{
			const FPlayerViewTile* VT = P0View.GetTile(VisibleU.Coord);
			TestTrue(TEXT("Any replicated enemy unit is strictly on a Visible tile"),
				VT && VT->Visibility == ETileVisibility::Visible);
		}
	}

	// Found capital for Player 0 and verify Lekmod settle minimum yields (flat >= 3F/1P, hill >= 2F/2P)
	int32 SettlerId = INDEX_NONE;
	for (const TPair<int32, FUnitState>& Pair : Sim->GetWorldState().Units)
	{
		if (Pair.Value.OwnerPlayerId == 0 && Pair.Value.UnitDefId == TEXT("UNIT_SETTLER"))
		{
			SettlerId = Pair.Key;
			break;
		}
	}
	TestNotEqual(TEXT("Player 0 starts with Settler"), SettlerId, static_cast<int32>(INDEX_NONE));

	FSocietyCommand FoundCmd;
	FoundCmd.PlayerId = 0;
	FoundCmd.Type = ESocietyCommandType::FoundCity;
	FoundCmd.ActorId = SettlerId;
	const ESocietyCommandResult FoundRes = Sim->ApplyCommand(FoundCmd);
	TestEqual(TEXT("FoundCity succeeds"), FoundRes, ESocietyCommandResult::Success);

	const FCityState* Cap = Sim->GetWorldState().Cities.Find(1);
	TestNotNull(TEXT("Capital city created"), Cap);
	if (Cap)
	{
		const FTileState* CapTile = Sim->GetWorldState().GetTile(Cap->Coord);
		const FYieldBundle CapYield = Sim->EvaluateTileYield(*CapTile, 0);
		if (CapTile->IsHill())
		{
			TestTrue(TEXT("Hill capital yields >= 2F and >= 2P"), CapYield.Food >= 2 && CapYield.Production >= 2);
		}
		else
		{
			TestTrue(TEXT("Lekmod flatland capital yields >= 3F and >= 1P"), CapYield.Food >= 3 && CapYield.Production >= 1);
		}
	}

	// Verify simultaneous turn progression advances Turn 1 -> Turn 2 once all players end turn
	for (int32 P = 0; P < 6; ++P)
	{
		FSocietyCommand EndCmd;
		EndCmd.PlayerId = P;
		EndCmd.Type = ESocietyCommandType::EndTurn;
		TestEqual(TEXT("EndTurn accepted"), Sim->ApplyCommand(EndCmd), ESocietyCommandResult::Success);
	}
	TestEqual(TEXT("Turn advanced to Turn 2"), Sim->GetWorldState().CurrentTurn, 2);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSocietyFullSystemsAndLekmodTest,
	"SocietyV.Core.FullSystemsAndLekmod",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)

bool FSocietyFullSystemsAndLekmodTest::RunTest(const FString& Parameters)
{
	USocietyRuleset* Ruleset = NewObject<USocietyRuleset>();
	FString Err;
	TestTrue(TEXT("Ruleset loads"), Ruleset->LoadDefaultRuleset(Err));

	USocietySimulation* Sim = NewObject<USocietySimulation>();
	FMatchInitConfig Config;
	Config.Seed = 20260535ULL;
	Config.MapWidth = 44;
	Config.MapHeight = 28;
	Config.NumPlayers = 6;
	Sim->InitializeMatch(Ruleset, Config);

	// 1. Verify rivers, ancient ruins, and barbarian camps generated cleanly
	int32 RiverTiles = 0, RuinsCount = 0, BarbCamps = 0;
	for (const FTileState& T : Sim->GetWorldState().Tiles)
	{
		if (T.RiverEdgeMask != 0)
		{
			TestFalse(TEXT("River tile is strictly land (never ocean)"), T.IsWater());
			++RiverTiles;
		}
		if (T.bHasAncientRuin) ++RuinsCount;
		if (T.bHasBarbarianCamp) ++BarbCamps;
	}
	TestTrue(TEXT("Map generated rivers"), RiverTiles > 0);
	TestTrue(TEXT("Map generated ancient ruins"), RuinsCount > 0);
	TestTrue(TEXT("Map generated barbarian camps"), BarbCamps > 0);

	// 2. Verify fertile Civ V start bias (Player 0 settler starts on continental land with >= 4 land neighbors)
	int32 P0Settler = INDEX_NONE;
	for (const TPair<int32, FUnitState>& Pair : Sim->GetWorldState().Units)
	{
		if (Pair.Value.OwnerPlayerId == 0 && Pair.Value.UnitDefId == TEXT("UNIT_SETTLER"))
		{
			P0Settler = Pair.Key;
			int32 LandNb = 0;
			for (const FHexCoord& N : Pair.Value.Coord.GetNeighbors(44, 28, true))
			{
				if (const FTileState* NT = Sim->GetWorldState().GetTile(N))
				{
					if (!NT->IsWater() && !NT->IsMountain()) ++LandNb;
				}
			}
			TestTrue(TEXT("Player 0 starts on fertile land (>= 4 land neighbors)"), LandNb >= 4);
			break;
		}
	}
	TestNotEqual(TEXT("Player 0 Settler found"), P0Settler, static_cast<int32>(INDEX_NONE));

	// 3. Found Capital & verify immediate Turn 1 live empire yields (non-zero Science/Gold/Culture)
	FSocietyCommand FoundCmd;
	FoundCmd.PlayerId = 0;
	FoundCmd.Type = ESocietyCommandType::FoundCity;
	FoundCmd.ActorId = P0Settler;
	TestEqual(TEXT("FoundCity succeeds"), Sim->ApplyCommand(FoundCmd), ESocietyCommandResult::Success);
	TestTrue(TEXT("Turn 1 live Science yield > 0 immediately on settle"), Sim->GetWorldState().Players[0].LastTurnYields.Science > 0);
	TestTrue(TEXT("Turn 1 live Gold yield > 0 immediately on settle"), Sim->GetWorldState().Players[0].LastTurnYields.Gold > 0);

	// 4. Verify Social Policy adoption (Tradition)
	Sim->GetMutableWorldState().Players[0].Culture = 50;
	FSocietyCommand PolCmd;
	PolCmd.PlayerId = 0;
	PolCmd.Type = ESocietyCommandType::AdoptPolicy;
	PolCmd.TargetDefId = TEXT("POLICY_TRADITION");
	TestEqual(TEXT("AdoptPolicy Tradition succeeds"), Sim->ApplyCommand(PolCmd), ESocietyCommandResult::Success);
	TestTrue(TEXT("Tradition recorded in AdoptedPolicies"), Sim->GetWorldState().Players[0].AdoptedPolicies.Contains(TEXT("POLICY_TRADITION")));

	// 5. Verify Gold Purchase of a Monument inside Rome
	Sim->GetMutableWorldState().Players[0].Gold = 500;
	FSocietyCommand BuyCmd;
	BuyCmd.PlayerId = 0;
	BuyCmd.Type = ESocietyCommandType::PurchaseWithGold;
	BuyCmd.ActorId = 1;
	BuyCmd.ProductionKind = EProductionKind::Building;
	BuyCmd.TargetDefId = TEXT("BLDG_MONUMENT");
	TestEqual(TEXT("Gold Purchase Monument succeeds"), Sim->ApplyCommand(BuyCmd), ESocietyCommandResult::Success);
	TestTrue(TEXT("Rome now contains Monument"), Sim->GetWorldState().Cities.FindChecked(1).Buildings.Contains(TEXT("BLDG_MONUMENT")));

	// 6. Mark Players 1..5 as AI and verify AI settles capitals and advances turns automatically
	Sim->GetMutableWorldState().Players[0].bIsHuman = true;
	for (int32 P = 1; P < 6; ++P) Sim->GetMutableWorldState().Players[P].bIsHuman = false;

	FSocietyCommand EndP0;
	EndP0.PlayerId = 0;
	EndP0.Type = ESocietyCommandType::EndTurn;
	TestEqual(TEXT("Human Player 0 EndTurn advances turn with AI"), Sim->ApplyCommand(EndP0), ESocietyCommandResult::Success);
	TestEqual(TEXT("Turn advanced to Turn 2 with AI execution"), Sim->GetWorldState().CurrentTurn, 2);
	TestTrue(TEXT("AI players founded cities automatically"), Sim->GetWorldState().Cities.Num() >= 4);

	return true;
}

#endif
