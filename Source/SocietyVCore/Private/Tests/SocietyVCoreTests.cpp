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

#endif
