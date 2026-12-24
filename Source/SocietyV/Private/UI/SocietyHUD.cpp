#include "UI/SocietyHUD.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Net/SocietyGameState.h"
#include "Player/SocietyClientController.h"
#include "Ruleset/SocietyRuleset.h"

void ASocietyHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas)
	{
		return;
	}

	const ASocietyClientController* PC = Cast<ASocietyClientController>(GetOwningPlayerController());
	const ASocietyGameState* GS = GetWorld() ? GetWorld()->GetGameState<ASocietyGameState>() : nullptr;
	if (!PC)
	{
		return;
	}

	const FSocietyPlayerView& View = PC->GetLocalView();
	const USocietyRuleset* Ruleset = PC->GetClientRuleset();
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;

	// Art Deco palette: deep obsidian charcoal + burnished Civ V gold border
	const FLinearColor BarBg(0.05f, 0.06f, 0.08f, 0.88f);
	const FLinearColor GoldBorder(0.76f, 0.62f, 0.24f, 0.95f);
	const FLinearColor TextWhite(0.95f, 0.93f, 0.86f, 1.0f);
	const FLinearColor TextGold(0.96f, 0.82f, 0.34f, 1.0f);

	// 1. Top Yield & Multiplayer Status Bar
	const float BarH = 44.0f;
	DrawRect(BarBg, 0.0f, 0.0f, Canvas->SizeX, BarH);
	DrawLine(0.0f, BarH, Canvas->SizeX, BarH, GoldBorder, 2.0f);

	const FPlayerStateSim& Self = View.SelfPlayer;
	const FCivilizationDef* Civ = Ruleset ? Ruleset->FindCivilization(Self.CivilizationId) : nullptr;
	const FString TopLeft = FString::Printf(
		TEXT("SOCIETY V  |  %s (%s)  |  Sci: +%d  Gold: %d (+%d)  Cult: %d (+%d)  Faith: %d (+%d)  Happy: %d"),
		Civ ? *Civ->DisplayName : TEXT("Unassigned"),
		Civ ? *Civ->LeaderName : TEXT("-"),
		Self.LastTurnYields.Science,
		Self.Gold, Self.LastTurnYields.Gold,
		Self.Culture, Self.LastTurnYields.Culture,
		Self.Faith, Self.LastTurnYields.Faith,
		Self.Happiness);
	DrawText(TopLeft, TextWhite, 16.0f, 12.0f, Font, 1.0f);

	const FString TopRight = FString::Printf(
		TEXT("Turn %d  |  Timer: %.0fs  |  Rev #%lld  |  %s"),
		View.CurrentTurn,
		GS ? GS->TurnTimerRemaining : 0.0f,
		View.StateRevision,
		GS ? *GS->RulesetVersion : TEXT("Lekmod-35.4"));
	DrawText(TopRight, TextGold, Canvas->SizeX - 470.0f, 12.0f, Font, 1.0f);

	// 2. Multiplayer Roster & Readiness Panel (top-right below bar)
	if (GS && GS->PlayerSummaries.Num() > 0)
	{
		const float PanelW = 280.0f;
		const float PanelX = Canvas->SizeX - PanelW - 16.0f;
		const float PanelY = BarH + 14.0f;
		const float PanelH = 28.0f + GS->PlayerSummaries.Num() * 22.0f;
		DrawRect(BarBg, PanelX, PanelY, PanelW, PanelH);
		DrawLine(PanelX, PanelY, PanelX + PanelW, PanelY, GoldBorder, 1.5f);
		DrawText(TEXT("PLAYERS (AUTHORITATIVE SYNC)"), TextGold, PanelX + 10.0f, PanelY + 6.0f, Font, 0.85f);

		float Y = PanelY + 26.0f;
		for (const FNetPlayerSummary& Sum : GS->PlayerSummaries)
		{
			const FString Row = FString::Printf(TEXT("P%d %s [%s] %s"),
				Sum.PlayerId,
				*Sum.CivilizationId.ToString().Replace(TEXT("CIV_"), TEXT("")),
				Sum.bConnected ? TEXT("LIVE") : TEXT("AI"),
				Sum.bTurnReady ? TEXT("READY") : TEXT("..."));
			const FLinearColor RowColor = Sum.bTurnReady ? FLinearColor(0.4f, 0.92f, 0.45f) : TextWhite;
			DrawText(Row, RowColor, PanelX + 12.0f, Y, Font, 0.85f);
			Y += 22.0f;
		}
	}

	// 3. Bottom-Left Selected Unit / City Panel + Hotkeys
	const float BottomW = 460.0f;
	const float BottomH = 148.0f;
	const float BottomY = Canvas->SizeY - BottomH - 16.0f;
	DrawRect(BarBg, 16.0f, BottomY, BottomW, BottomH);
	DrawLine(16.0f, BottomY, 16.0f + BottomW, BottomY, GoldBorder, 2.0f);

	FString SelectionHeader = TEXT("No Selection — Left-Click Unit/City, Right-Click Move/Attack");
	FString SelectionDetails = TEXT("Keys: [WASD] Pan  [Wheel] Zoom  [Q/E] Rotate  [Enter] End Turn");
	if (PC->GetSelectedUnitId() != INDEX_NONE)
	{
		if (const FUnitState* U = View.VisibleUnits.FindByPredicate([&](const FUnitState& Item) { return Item.UnitId == PC->GetSelectedUnitId(); }))
		{
			const FUnitDef* Def = Ruleset ? Ruleset->FindUnit(U->UnitDefId) : nullptr;
			const float MovesF = static_cast<float>(U->MovesRemaining60) / 60.0f;
			const float MaxF = static_cast<float>(U->MaxMoves60) / 60.0f;
			SelectionHeader = FString::Printf(TEXT("UNIT: %s  (HP %d/100  MP %.1f/%.1f  STR %d)"),
				Def ? *Def->DisplayName : *U->UnitDefId.ToString(),
				U->Health, MovesF, MaxF, Def ? Def->CombatStrength : 0);
			SelectionDetails = (Def && Def->bCanFoundCity)
				? TEXT("[B] Found City (Lekmod: 3F/1P Flat, 2F/2P Hill)  |  [Right-Click] Move")
				: TEXT("[Right-Click] Move/Attack  |  [F] Fortify  |  [Space] Skip  |  [I] Farm");
		}
	}
	else if (PC->GetSelectedCityId() != INDEX_NONE)
	{
		if (const FCityState* C = View.KnownCities.FindByPredicate([&](const FCityState& Item) { return Item.CityId == PC->GetSelectedCityId(); }))
		{
			SelectionHeader = FString::Printf(TEXT("CITY: %s  (Pop %d  HP %d/%d  Prod: %s)"),
				*C->Name, C->Population, C->Health, C->MaxHealth, *C->CurrentProductionId.ToString());
			SelectionDetails = FString::Printf(TEXT("Yields: %dF %dP %dG %dS %dC  |  Buildings: %d"),
				C->CachedYields.Food, C->CachedYields.Production, C->CachedYields.Gold,
				C->CachedYields.Science, C->CachedYields.Culture, C->Buildings.Num());
		}
	}

	DrawText(SelectionHeader, TextGold, 28.0f, BottomY + 14.0f, Font, 0.95f);
	DrawText(SelectionDetails, TextWhite, 28.0f, BottomY + 44.0f, Font, 0.85f);
	DrawText(TEXT("[Enter] End/Unready Turn  |  [T] Research Mining  |  [R] Reset Turn Timer"), TextWhite, 28.0f, BottomY + 76.0f, Font, 0.82f);
	if (!PC->GetLastStatusBanner().IsEmpty())
	{
		DrawText(PC->GetLastStatusBanner(), FLinearColor(0.55f, 0.86f, 0.96f), 28.0f, BottomY + 108.0f, Font, 0.82f);
	}

	// 4. Bottom-Right Hovered Tile Inspector
	if (PC->HasHoveredHex())
	{
		if (const FPlayerViewTile* Tile = View.GetTile(PC->GetHoveredHex()))
		{
			const float TipW = 300.0f;
			const float TipH = 84.0f;
			const float TipX = Canvas->SizeX - TipW - 16.0f;
			const float TipY = Canvas->SizeY - TipH - 16.0f;
			DrawRect(BarBg, TipX, TipY, TipW, TipH);
			DrawLine(TipX, TipY, TipX + TipW, TipY, GoldBorder, 1.5f);

			const FString VisStr = (Tile->Visibility == ETileVisibility::Visible) ? TEXT("Visible")
				: ((Tile->Visibility == ETileVisibility::Explored) ? TEXT("Explored") : TEXT("Unexplored"));
			DrawText(FString::Printf(TEXT("HEX %s  [%s]"), *Tile->Coord.ToString(), *VisStr), TextGold, TipX + 12.0f, TipY + 10.0f, Font, 0.9f);
			if (Tile->Visibility != ETileVisibility::Unexplored)
			{
				const FString ResText = Tile->ResourceId.IsNone() ? TEXT("None") : Tile->ResourceId.ToString();
				DrawText(FString::Printf(TEXT("Terrain #%d  Elev #%d  Res: %s"),
					static_cast<int32>(Tile->Terrain), static_cast<int32>(Tile->Elevation), *ResText),
					TextWhite, TipX + 12.0f, TipY + 38.0f, Font, 0.82f);
			}
		}
	}
}
