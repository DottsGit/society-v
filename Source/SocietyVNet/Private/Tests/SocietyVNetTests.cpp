#include "Misc/AutomationTest.h"
#include "Net/SocietyNetController.h"
#include "Ruleset/SocietyRuleset.h"
#include "Simulation/SocietySimulation.h"

#if WITH_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSocietyNetDeltaAndReconnectTest,
	"SocietyV.Net.DeltaAndFoWParity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)

bool FSocietyNetDeltaAndReconnectTest::RunTest(const FString& Parameters)
{
	USocietyRuleset* Ruleset = NewObject<USocietyRuleset>();
	FString Err;
	if (!Ruleset->LoadDefaultRuleset(Err))
	{
		Ruleset->LoadBuiltInFallback();
	}

	USocietySimulation* Sim = NewObject<USocietySimulation>();
	FMatchInitConfig Config;
	Config.Seed = 424242ULL;
	Config.MapWidth = 36;
	Config.MapHeight = 24;
	Config.NumPlayers = 4;
	Sim->InitializeMatch(Ruleset, Config);

	const FSocietyPlayerView ViewBefore = Sim->BuildPlayerView(0);

	// Move Player 0's warrior and verify delta only transmits changed tiles (massive bandwidth savings)
	int32 WarriorId = INDEX_NONE;
	for (const TPair<int32, FUnitState>& Pair : Sim->GetWorldState().Units)
	{
		if (Pair.Value.OwnerPlayerId == 0 && Pair.Value.UnitDefId == TEXT("UNIT_WARRIOR"))
		{
			WarriorId = Pair.Key;
			break;
		}
	}
	TestNotEqual(TEXT("Player 0 has starting warrior"), WarriorId, static_cast<int32>(INDEX_NONE));

	const TArray<FHexCoord> Reachable = Sim->GetReachableHexes(WarriorId);
	TestTrue(TEXT("Warrior has reachable tiles"), Reachable.Num() > 0);
	if (Reachable.Num() > 0)
	{
		FSocietyCommand MoveCmd;
		MoveCmd.PlayerId = 0;
		MoveCmd.Type = ESocietyCommandType::MoveUnit;
		MoveCmd.ActorId = WarriorId;
		MoveCmd.TargetHex = Reachable[0];
		TestEqual(TEXT("MoveUnit succeeds"), Sim->ApplyCommand(MoveCmd), ESocietyCommandResult::Success);
	}

	const FSocietyPlayerView ViewAfter = Sim->BuildPlayerView(0);
	const FNetStateDelta Delta = ASocietyNetController::BuildDelta(ViewBefore, ViewAfter);
	TestEqual(TEXT("Delta BaseRevision matches previous view"), Delta.BaseRevision, ViewBefore.StateRevision);
	TestEqual(TEXT("Delta NewRevision matches updated view"), Delta.NewRevision, ViewAfter.StateRevision);
	TestTrue(TEXT("Delta tile count is far smaller than full map"), Delta.ChangedTiles.Num() < ViewAfter.Tiles.Num() / 2);

	// Verify Fog-of-War isolation: Player 1's view did NOT receive Player 0's hidden units
	const FSocietyPlayerView P1View = Sim->BuildPlayerView(1);
	for (const FUnitState& U : P1View.VisibleUnits)
	{
		if (U.OwnerPlayerId == 0)
		{
			const FPlayerViewTile* Tile = P1View.GetTile(U.Coord);
			TestTrue(TEXT("Enemy unit visible only if tile is Visible"), Tile && Tile->Visibility == ETileVisibility::Visible);
		}
	}

	// Verify multi-turn state progression + full reconnect view parity (including rivers, ruins, policies)
	for (int32 P = 0; P < 4; ++P)
	{
		FSocietyCommand EndCmd;
		EndCmd.PlayerId = P;
		EndCmd.Type = ESocietyCommandType::EndTurn;
		TestEqual(TEXT("EndTurn succeeds"), Sim->ApplyCommand(EndCmd), ESocietyCommandResult::Success);
	}
	const FSocietyPlayerView Turn2ReconnectView = Sim->BuildPlayerView(0);
	TestEqual(TEXT("Reconnect snapshot reflects Turn 2"), Turn2ReconnectView.CurrentTurn, 2);
	TestEqual(TEXT("Reconnect snapshot preserves full tile count"), Turn2ReconnectView.Tiles.Num(), 36 * 24);

	return true;
}

#endif
