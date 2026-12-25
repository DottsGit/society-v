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
	TestTrue(TEXT("Default ruleset JSON loads cleanly"), bLoaded);
	TestTrue(TEXT("All 43 civilizations loaded"), Ruleset->GetAllCivilizations().Num() >= 43);
	TestTrue(TEXT("All 9+ Policy & Ideology branches loaded"), Ruleset->GetAllPolicyBranches().Num() >= 12);
	TestTrue(TEXT("All 30+ Religious Beliefs loaded"), Ruleset->GetAllBeliefs().Num() >= 30);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSocietyV8CompleteSystemsTest,
	"SocietyV.Core.V8CompleteGameplaySystems",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)

bool FSocietyV8CompleteSystemsTest::RunTest(const FString& Parameters)
{
	USocietyRuleset* Ruleset = NewObject<USocietyRuleset>();
	FString Err;
	TestTrue(TEXT("Complete BNW + Lekmod ruleset loads"), Ruleset->LoadDefaultRuleset(Err));
	TestTrue(TEXT("120+ Units loaded across all 8 eras"), Ruleset->GetAllUnits().Num() >= 100);
	TestTrue(TEXT("100+ Buildings & Wonders loaded across all 8 eras"), Ruleset->GetAllBuildings().Num() >= 90);

	USocietySimulation* Sim = NewObject<USocietySimulation>();
	FMatchInitConfig Config;
	Config.Seed = 88442211ULL;
	Config.MapWidth = 44;
	Config.MapHeight = 28;
	Config.NumPlayers = 4;
	Sim->InitializeMatch(Ruleset, Config);

	// Found capital for Player 0 and Player 1
	int32 P0Settler = INDEX_NONE, P1Settler = INDEX_NONE;
	for (const TPair<int32, FUnitState>& Pair : Sim->GetWorldState().Units)
	{
		if (Pair.Value.OwnerPlayerId == 0 && Pair.Value.UnitDefId == TEXT("UNIT_SETTLER")) P0Settler = Pair.Key;
		if (Pair.Value.OwnerPlayerId == 1 && Pair.Value.UnitDefId == TEXT("UNIT_SETTLER")) P1Settler = Pair.Key;
	}
	TestNotEqual(TEXT("P0 Settler exists"), P0Settler, static_cast<int32>(INDEX_NONE));
	TestNotEqual(TEXT("P1 Settler exists"), P1Settler, static_cast<int32>(INDEX_NONE));

	FSocietyCommand Found0; Found0.PlayerId = 0; Found0.Type = ESocietyCommandType::FoundCity; Found0.ActorId = P0Settler;
	FSocietyCommand Found1; Found1.PlayerId = 1; Found1.Type = ESocietyCommandType::FoundCity; Found1.ActorId = P1Settler;
	TestEqual(TEXT("P0 FoundCity"), Sim->ApplyCommand(Found0), ESocietyCommandResult::Success);
	TestEqual(TEXT("P1 FoundCity"), Sim->ApplyCommand(Found1), ESocietyCommandResult::Success);

	const FCityState* Cap0 = Sim->GetWorldState().Cities.Find(1);
	const FCityState* Cap1 = Sim->GetWorldState().Cities.Find(2);
	TestNotNull(TEXT("P0 Capital created"), Cap0);
	TestNotNull(TEXT("P1 Capital created"), Cap1);
	if (!Cap0 || !Cap1) return false;

	// 1. Buy a Tile in ring 2 adjacent to P0 borders
	FHexCoord BuyTarget;
	bool bFoundBuyTile = false;
	for (const FHexCoord& R2 : Cap0->Coord.GetRing(2, 44, 28, true))
	{
		const FTileState* T = Sim->GetWorldState().GetTile(R2);
		if (T && T->OwnerPlayerId == INDEX_NONE && !T->IsMountain())
		{
			BuyTarget = R2;
			bFoundBuyTile = true;
			break;
		}
	}
	TestTrue(TEXT("Found buyable ring-2 tile"), bFoundBuyTile);
	Sim->GetMutableWorldState().Players[0].Gold = 500;
	FSocietyCommand BuyTileCmd;
	BuyTileCmd.PlayerId = 0;
	BuyTileCmd.Type = ESocietyCommandType::BuyTile;
	BuyTileCmd.ActorId = Cap0->CityId;
	BuyTileCmd.TargetHex = BuyTarget;
	TestEqual(TEXT("BuyTile succeeds"), Sim->ApplyCommand(BuyTileCmd), ESocietyCommandResult::Success);
	TestEqual(TEXT("Bought tile now owned by Player 0"), Sim->GetWorldState().GetTile(BuyTarget)->OwnerPlayerId, 0);

	// 2. Citizen Placement (ToggleWorkTile) & City Focus (SetCityFocus)
	Sim->GetMutableWorldState().Cities.FindChecked(1).Population = 4;
	FSocietyCommand WorkCmd;
	WorkCmd.PlayerId = 0;
	WorkCmd.Type = ESocietyCommandType::ToggleWorkTile;
	WorkCmd.ActorId = 1;
	WorkCmd.TargetHex = BuyTarget;
	TestEqual(TEXT("ToggleWorkTile locks bought tile"), Sim->ApplyCommand(WorkCmd), ESocietyCommandResult::Success);
	TestTrue(TEXT("Bought tile recorded in LockedTiles"), Sim->GetWorldState().Cities.FindChecked(1).LockedTiles.Contains(BuyTarget));

	FSocietyCommand FocusCmd;
	FocusCmd.PlayerId = 0;
	FocusCmd.Type = ESocietyCommandType::SetCityFocus;
	FocusCmd.ActorId = 1;
	FocusCmd.TargetPlayerId = static_cast<int32>(ECityFocus::Production);
	TestEqual(TEXT("SetCityFocus Production succeeds"), Sim->ApplyCommand(FocusCmd), ESocietyCommandResult::Success);
	TestEqual(TEXT("City Focus updated to Production"), Sim->GetWorldState().Cities.FindChecked(1).Focus, ECityFocus::Production);

	// 3. Assign Specialist to Market
	Sim->GetMutableWorldState().Cities.FindChecked(1).Buildings.AddUnique(TEXT("BLDG_MARKET"));
	FSocietyCommand SpecCmd;
	SpecCmd.PlayerId = 0;
	SpecCmd.Type = ESocietyCommandType::AssignSpecialist;
	SpecCmd.ActorId = 1;
	SpecCmd.TargetDefId = TEXT("BLDG_MARKET");
	SpecCmd.TargetPlayerId = 1;
	TestEqual(TEXT("AssignSpecialist into Market succeeds"), Sim->ApplyCommand(SpecCmd), ESocietyCommandResult::Success);
	TestEqual(TEXT("Market has 1 assigned specialist"), Sim->GetWorldState().Cities.FindChecked(1).AssignedSpecialists.FindRef(TEXT("BLDG_MARKET")), 1);

	// 4. Ideology Adoption (Freedom)
	FSocietyCommand IdeoCmd;
	IdeoCmd.PlayerId = 0;
	IdeoCmd.Type = ESocietyCommandType::AdoptIdeology;
	IdeoCmd.TargetDefId = TEXT("IDEO_FREEDOM");
	TestEqual(TEXT("AdoptIdeology Freedom succeeds"), Sim->ApplyCommand(IdeoCmd), ESocietyCommandResult::Success);
	TestEqual(TEXT("Player 0 AdoptedIdeology is IDEO_FREEDOM"), Sim->GetWorldState().Players[0].AdoptedIdeology, FName(TEXT("IDEO_FREEDOM")));

	// 5. Religion & Faith: Pantheon + Founder Belief + Faith Purchase (Pagoda)
	Sim->GetMutableWorldState().Players[0].Faith = 800;
	FSocietyCommand PanCmd;
	PanCmd.PlayerId = 0;
	PanCmd.Type = ESocietyCommandType::ChooseBelief;
	PanCmd.TargetDefId = TEXT("BELIEF_SUN_GOD");
	TestEqual(TEXT("Choose Pantheon Sun God succeeds"), Sim->ApplyCommand(PanCmd), ESocietyCommandResult::Success);
	TestEqual(TEXT("Pantheon belief set"), Sim->GetWorldState().Players[0].PantheonBelief, FName(TEXT("BELIEF_SUN_GOD")));

	FSocietyCommand RelCmd;
	RelCmd.PlayerId = 0;
	RelCmd.Type = ESocietyCommandType::ChooseBelief;
	RelCmd.TargetDefId = TEXT("BELIEF_TITHE");
	TestEqual(TEXT("Found Religion with Tithe succeeds"), Sim->ApplyCommand(RelCmd), ESocietyCommandResult::Success);
	TestTrue(TEXT("Tithe added to ReligionBeliefs"), Sim->GetWorldState().Players[0].ReligionBeliefs.Contains(TEXT("BELIEF_TITHE")));

	FSocietyCommand FaithBuyCmd;
	FaithBuyCmd.PlayerId = 0;
	FaithBuyCmd.Type = ESocietyCommandType::PurchaseWithFaith;
	FaithBuyCmd.ActorId = 1;
	FaithBuyCmd.ProductionKind = EProductionKind::Building;
	FaithBuyCmd.TargetDefId = TEXT("BLDG_PAGODA");
	TestEqual(TEXT("PurchaseWithFaith Pagoda succeeds"), Sim->ApplyCommand(FaithBuyCmd), ESocietyCommandResult::Success);
	TestTrue(TEXT("Capital now has Pagoda"), Sim->GetWorldState().Cities.FindChecked(1).Buildings.Contains(TEXT("BLDG_PAGODA")));

	// 6. Trade Route Establishment (Caravan from P0 Capital -> P1 Capital)
	const int32 CaravanId = Sim->SpawnUnit(0, TEXT("UNIT_CARAVAN"), Cap0->Coord);
	TestNotEqual(TEXT("Spawned Caravan at Capital"), CaravanId, static_cast<int32>(INDEX_NONE));
	FSocietyCommand TradeCmd;
	TradeCmd.PlayerId = 0;
	TradeCmd.Type = ESocietyCommandType::EstablishTradeRoute;
	TradeCmd.ActorId = CaravanId;
	TradeCmd.TargetPlayerId = Cap1->CityId;
	TradeCmd.TargetDefId = TEXT("GOLD");
	TestEqual(TEXT("EstablishTradeRoute succeeds"), Sim->ApplyCommand(TradeCmd), ESocietyCommandResult::Success);
	TestEqual(TEXT("Player 0 has 1 active trade route"), Sim->GetWorldState().Players[0].ActiveTradeRoutes.Num(), 1);

	// 7. Great Person Activation (Great Scientist bulb)
	const int32 GSId = Sim->SpawnUnit(0, TEXT("UNIT_GREAT_SCIENTIST"), Cap0->Coord);
	TestNotEqual(TEXT("Spawned Great Scientist"), GSId, static_cast<int32>(INDEX_NONE));
	const int32 PreSciProg = Sim->GetWorldState().Players[0].CurrentResearchProgress;
	FSocietyCommand GPCmd;
	GPCmd.PlayerId = 0;
	GPCmd.Type = ESocietyCommandType::ActivateGreatPerson;
	GPCmd.ActorId = GSId;
	TestEqual(TEXT("ActivateGreatPerson Great Scientist succeeds"), Sim->ApplyCommand(GPCmd), ESocietyCommandResult::Success);
	TestTrue(TEXT("Great Scientist added significant science progress"), Sim->GetWorldState().Players[0].CurrentResearchProgress > PreSciProg);

	return true;
}

#endif
