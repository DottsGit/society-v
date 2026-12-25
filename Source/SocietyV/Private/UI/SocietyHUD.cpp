#include "UI/SocietyHUD.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Net/SocietyGameState.h"
#include "Player/SocietyClientController.h"
#include "Rendering/SocietyHexMapActor.h"
#include "Ruleset/SocietyRuleset.h"

namespace
{
	const FLinearColor ArtDecoBg(0.055f, 0.068f, 0.088f, 0.90f);
	const FLinearColor ArtDecoHeader(0.09f, 0.11f, 0.14f, 0.94f);
	const FLinearColor ArtDecoGold(0.82f, 0.67f, 0.28f, 0.96f);
	const FLinearColor ArtDecoGoldDim(0.50f, 0.41f, 0.19f, 0.90f);
	const FLinearColor ArtDecoIvory(0.95f, 0.92f, 0.84f, 1.0f);
	const FLinearColor ArtDecoCyan(0.32f, 0.82f, 0.95f, 1.0f);
}

void ASocietyHUD::DrawArtDecoPanel(float X, float Y, float W, float H, const FLinearColor& Fill, const FLinearColor& Border)
{
	DrawRect(Fill, X, Y, W, H);
	DrawLine(X, Y, X + W, Y, Border, 2.0f);
	DrawLine(X, Y + H, X + W, Y + H, Border, 2.0f);
	DrawLine(X, Y, X, Y + H, Border, 2.0f);
	DrawLine(X + W, Y, X + W, Y + H, Border, 2.0f);
	// Subtle inner Art Deco hairline
	DrawLine(X + 3.0f, Y + 3.0f, X + W - 3.0f, Y + 3.0f, ArtDecoGoldDim, 1.0f);
}

void ASocietyHUD::DrawButton(const FString& ActionId, const FString& Label, float X, float Y, float W, float H, bool bGoldAccent)
{
	FHUDButtonRect Btn;
	Btn.ActionId = ActionId;
	Btn.Label = Label;
	Btn.X = X;
	Btn.Y = Y;
	Btn.W = W;
	Btn.H = H;
	Btn.bHighlight = bGoldAccent;
	ActiveButtons.Add(Btn);

	const FLinearColor Fill = bGoldAccent ? FLinearColor(0.58f, 0.44f, 0.14f, 0.95f) : FLinearColor(0.11f, 0.14f, 0.18f, 0.92f);
	const FLinearColor Border = bGoldAccent ? FLinearColor(1.0f, 0.86f, 0.40f, 1.0f) : ArtDecoGold;
	DrawArtDecoPanel(X, Y, W, H, Fill, Border);

	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
	float TW = 0.0f, TH = 0.0f;
	GetTextSize(Label, TW, TH, Font, 0.92f);
	DrawText(Label, bGoldAccent ? FLinearColor(1.0f, 0.98f, 0.88f) : ArtDecoIvory, X + (W - TW) * 0.5f, Y + (H - TH) * 0.5f, Font, 0.92f);
}

void ASocietyHUD::DrawWorldCityBanners()
{
	const ASocietyClientController* PC = Cast<ASocietyClientController>(GetOwningPlayerController());
	if (!PC || !PC->GetHexMapActor()) return;

	const FSocietyPlayerView& View = PC->GetLocalView();
	const USocietyRuleset* Ruleset = PC->GetClientRuleset();
	const ASocietyHexMapActor* MapActor = PC->GetHexMapActor();
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;

	for (const FCityState& City : View.KnownCities)
	{
		const FVector WorldPos = City.Coord.ToWorldPosition(MapActor->HexRadius, MapActor->GetHexCenterSurfaceZ(City.Coord) + 92.0f);
		const FVector Screen = Project(WorldPos);
		if (Screen.Z <= 0.0f || Screen.X < -100.0f || Screen.X > Canvas->SizeX + 100.0f || Screen.Y < 45.0f || Screen.Y > Canvas->SizeY - 40.0f)
		{
			continue;
		}

		FLinearColor CivPrim = ArtDecoGold;
		FLinearColor CivSec = ArtDecoIvory;
		if (Ruleset && City.OwnerPlayerId >= 0)
		{
			const TArray<FName> CivIds = Ruleset->GetOrderedCivilizationIds();
			if (CivIds.Num() > 0)
			{
				if (const FCivilizationDef* Civ = Ruleset->FindCivilization(CivIds[City.OwnerPlayerId % CivIds.Num()]))
				{
					CivPrim = Civ->PrimaryColor;
					CivSec = Civ->SecondaryColor;
				}
			}
		}

		const float BannerW = 190.0f;
		const float BannerH = 34.0f;
		const float BX = Screen.X - BannerW * 0.5f;
		const float BY = Screen.Y - BannerH;

		// Civ V city banner bar
		DrawArtDecoPanel(BX, BY, BannerW, BannerH, FLinearColor(0.05f, 0.06f, 0.09f, 0.90f), CivPrim);
		// Population badge on left
		DrawRect(CivPrim, BX + 2.0f, BY + 2.0f, 28.0f, BannerH - 4.0f);
		DrawText(FString::Printf(TEXT("%d"), City.Population), CivSec, BX + 10.0f, BY + 7.0f, Font, 1.0f);

		// City Name + Capital Star
		const FString Title = City.bIsCapital ? FString::Printf(TEXT("* %s"), *City.Name) : City.Name;
		DrawText(Title, ArtDecoIvory, BX + 36.0f, BY + 4.0f, Font, 0.90f);

		// Subline: current production if own city
		if (City.OwnerPlayerId == View.ViewerPlayerId && !City.CurrentProductionId.IsNone())
		{
			FString ProdShort = City.CurrentProductionId.ToString();
			ProdShort.RemoveFromStart(TEXT("BLDG_"));
			ProdShort.RemoveFromStart(TEXT("UNIT_"));
			ProdShort.RemoveFromStart(TEXT("WONDER_"));
			DrawText(ProdShort, ArtDecoGold, BX + 36.0f, BY + 18.0f, Font, 0.72f);
		}

		// Health bar if damaged
		if (City.Health < City.MaxHealth && City.MaxHealth > 0)
		{
			const float Ratio = FMath::Clamp(static_cast<float>(City.Health) / City.MaxHealth, 0.0f, 1.0f);
			DrawRect(FLinearColor(0.25f, 0.05f, 0.05f, 0.9f), BX, BY - 6.0f, BannerW, 4.0f);
			DrawRect(FLinearColor(0.25f, 0.85f, 0.25f, 0.95f), BX, BY - 6.0f, BannerW * Ratio, 4.0f);
		}
	}
}

void ASocietyHUD::DrawWorldUnitFlags()
{
	const ASocietyClientController* PC = Cast<ASocietyClientController>(GetOwningPlayerController());
	if (!PC || !PC->GetHexMapActor()) return;

	const FSocietyPlayerView& View = PC->GetLocalView();
	const USocietyRuleset* Ruleset = PC->GetClientRuleset();
	const ASocietyHexMapActor* MapActor = PC->GetHexMapActor();
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;

	for (const FUnitState& Unit : View.VisibleUnits)
	{
		const FUnitDef* Def = Ruleset ? Ruleset->FindUnit(Unit.UnitDefId) : nullptr;
		const bool bCivilian = Def && (Def->CombatClass == EUnitCombatClass::Civilian);
		const FVector Offset = bCivilian ? FVector(-14.0f, -12.0f, 0.0f) : FVector(14.0f, 12.0f, 0.0f);
		const FVector WorldPos = Unit.Coord.ToWorldPosition(MapActor->HexRadius, MapActor->GetHexCenterSurfaceZ(Unit.Coord) + 64.0f) + Offset;
		const FVector Screen = Project(WorldPos);
		if (Screen.Z <= 0.0f || Screen.X < 0.0f || Screen.X > Canvas->SizeX || Screen.Y < 48.0f || Screen.Y > Canvas->SizeY - 40.0f)
		{
			continue;
		}

		FLinearColor CivPrim = ArtDecoGold;
		FLinearColor CivSec = ArtDecoIvory;
		if (Ruleset && Unit.OwnerPlayerId >= 0)
		{
			const TArray<FName> CivIds = Ruleset->GetOrderedCivilizationIds();
			if (CivIds.Num() > 0)
			{
				if (const FCivilizationDef* Civ = Ruleset->FindCivilization(CivIds[Unit.OwnerPlayerId % CivIds.Num()]))
				{
					CivPrim = Civ->PrimaryColor;
					CivSec = Civ->SecondaryColor;
				}
			}
		}

		const bool bSelected = (Unit.UnitId == PC->GetSelectedUnitId());
		const bool bOutOfMoves = (Unit.MovesRemaining60 <= 0);
		if (bOutOfMoves)
		{
			CivPrim *= 0.55f;
			CivPrim.A = 0.85f;
		}

		const float Size = bSelected ? 30.0f : 24.0f;
		const float FX = Screen.X - Size * 0.5f;
		const float FY = Screen.Y - Size * 0.5f;
		DrawArtDecoPanel(FX, FY, Size, Size, CivPrim, bSelected ? FLinearColor(1.0f, 0.90f, 0.25f) : CivSec);

		FString Glyph = Def ? Def->DisplayName.Left(1).ToUpper() : TEXT("U");
		DrawText(Glyph, CivSec, FX + Size * 0.32f, FY + Size * 0.16f, Font, 0.92f);

		if (Unit.Health < 100)
		{
			const float Ratio = FMath::Clamp(Unit.Health / 100.0f, 0.0f, 1.0f);
			const FLinearColor HPCol = (Ratio > 0.6f) ? FLinearColor(0.25f, 0.88f, 0.25f) : ((Ratio > 0.3f) ? FLinearColor(0.95f, 0.78f, 0.18f) : FLinearColor(0.92f, 0.22f, 0.18f));
			DrawRect(FLinearColor(0.1f, 0.1f, 0.1f, 0.9f), FX - 2.0f, FY - 6.0f, Size + 4.0f, 4.0f);
			DrawRect(HPCol, FX - 2.0f, FY - 6.0f, (Size + 4.0f) * Ratio, 4.0f);
		}
	}
}

void ASocietyHUD::DrawMinimap(float PanelX, float PanelY, float PanelW, float PanelH)
{
	const ASocietyClientController* PC = Cast<ASocietyClientController>(GetOwningPlayerController());
	if (!PC) return;
	const FSocietyPlayerView& View = PC->GetLocalView();
	if (View.MapWidth <= 0 || View.MapHeight <= 0) return;

	DrawArtDecoPanel(PanelX, PanelY, PanelW, PanelH, FLinearColor(0.04f, 0.05f, 0.07f, 0.94f), ArtDecoGold);

	const float InnerX = PanelX + 6.0f;
	const float InnerY = PanelY + 6.0f;
	const float InnerW = PanelW - 12.0f;
	const float InnerH = PanelH - 12.0f;
	MinimapRect = FBox2D(FVector2D(InnerX, InnerY), FVector2D(InnerX + InnerW, InnerY + InnerH));

	const float CellW = InnerW / static_cast<float>(View.MapWidth);
	const float CellH = InnerH / static_cast<float>(View.MapHeight);
	const USocietyRuleset* Ruleset = PC->GetClientRuleset();

	for (const FPlayerViewTile& Tile : View.Tiles)
	{
		FLinearColor Col(0.16f, 0.15f, 0.13f, 1.0f); // Unexplored parchment dark
		if (Tile.Visibility != ETileVisibility::Unexplored)
		{
			if (Tile.OwnerPlayerId != INDEX_NONE && Ruleset)
			{
				const TArray<FName> CivIds = Ruleset->GetOrderedCivilizationIds();
				if (CivIds.Num() > 0)
				{
					if (const FCivilizationDef* Civ = Ruleset->FindCivilization(CivIds[Tile.OwnerPlayerId % CivIds.Num()]))
					{
						Col = Civ->PrimaryColor;
					}
				}
			}
			else if (Tile.Elevation == EPlotElevation::Water)
			{
				Col = (Tile.Terrain == ETerrainType::Coast || Tile.bIsLake) ? FLinearColor(0.10f, 0.32f, 0.48f) : FLinearColor(0.04f, 0.12f, 0.28f);
			}
			else if (Tile.Elevation == EPlotElevation::Mountain)
			{
				Col = FLinearColor(0.45f, 0.44f, 0.42f);
			}
			else
			{
				switch (Tile.Terrain)
				{
				case ETerrainType::Grassland: Col = FLinearColor(0.22f, 0.44f, 0.16f); break;
				case ETerrainType::Plains:    Col = FLinearColor(0.52f, 0.46f, 0.24f); break;
				case ETerrainType::Desert:    Col = FLinearColor(0.74f, 0.62f, 0.36f); break;
				case ETerrainType::Tundra:    Col = FLinearColor(0.42f, 0.46f, 0.44f); break;
				case ETerrainType::Snow:      Col = FLinearColor(0.84f, 0.88f, 0.92f); break;
				default: break;
				}
			}
			if (Tile.Visibility == ETileVisibility::Explored)
			{
				Col *= 0.55f;
				Col.A = 1.0f;
			}
		}

		// Flip Y so North (high Y) is top of minimap
		const float DrawX = InnerX + Tile.Coord.X * CellW;
		const float DrawY = InnerY + (View.MapHeight - 1 - Tile.Coord.Y) * CellH;
		DrawRect(Col, DrawX, DrawY, FMath::CeilToFloat(CellW), FMath::CeilToFloat(CellH));
	}

	// Highlight cities on minimap as bright gold markers
	for (const FCityState& C : View.KnownCities)
	{
		const float CX = InnerX + C.Coord.X * CellW;
		const float CY = InnerY + (View.MapHeight - 1 - C.Coord.Y) * CellH;
		DrawRect(FLinearColor(1.0f, 0.88f, 0.25f), CX - 2.0f, CY - 2.0f, CellW + 4.0f, CellH + 4.0f);
	}
}

void ASocietyHUD::DrawInGameMenu()
{
	const float W = 380.0f;
	const float H = 310.0f;
	const float X = (Canvas->SizeX - W) * 0.5f;
	const float Y = (Canvas->SizeY - H) * 0.5f;

	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.60f), 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);
	DrawArtDecoPanel(X, Y, W, H, FLinearColor(0.05f, 0.06f, 0.09f, 0.96f), ArtDecoGold);

	UFont* Font = GEngine ? GEngine->GetLargeFont() : nullptr;
	DrawText(TEXT("SOCIETY V — LEKMOD v35.4"), ArtDecoGold, X + 52.0f, Y + 22.0f, Font, 1.0f);

	DrawButton(TEXT("RESUME"), TEXT("Resume Match"), X + 40.0f, Y + 72.0f, W - 80.0f, 40.0f, true);
	DrawButton(TEXT("NEW_SP"), TEXT("New Singleplayer Game (6 Civs)"), X + 40.0f, Y + 124.0f, W - 80.0f, 40.0f, false);
	DrawButton(TEXT("HOST_MP"), TEXT("Host Multiplayer Server (Listen)"), X + 40.0f, Y + 176.0f, W - 80.0f, 40.0f, false);
	DrawButton(TEXT("JOIN_MP"), TEXT("Join Multiplayer (127.0.0.1)"), X + 40.0f, Y + 228.0f, W - 80.0f, 40.0f, false);
}

void ASocietyHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas) return;

	ActiveButtons.Reset();
	MinimapRect = FBox2D(ForceInit);

	const ASocietyClientController* PC = Cast<ASocietyClientController>(GetOwningPlayerController());
	const ASocietyGameState* GS = GetWorld() ? GetWorld()->GetGameState<ASocietyGameState>() : nullptr;
	if (!PC) return;

	// 1. World-projected Civ V City Nameplates & Unit Flag Emblems
	DrawWorldCityBanners();
	DrawWorldUnitFlags();

	const FSocietyPlayerView& View = PC->GetLocalView();
	const USocietyRuleset* Ruleset = PC->GetClientRuleset();
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;

	// 2. Art Deco Top Yield & Match Bar
	const float BarH = 42.0f;
	DrawRect(ArtDecoHeader, 0.0f, 0.0f, Canvas->SizeX, BarH);
	DrawLine(0.0f, BarH, Canvas->SizeX, BarH, ArtDecoGold, 2.5f);

	const FPlayerStateSim& Self = View.SelfPlayer;
	const FCivilizationDef* Civ = Ruleset ? Ruleset->FindCivilization(Self.CivilizationId) : nullptr;
	const FString TopLeft = FString::Printf(
		TEXT("  %s (%s)   |   Sci +%d   Gold %d (+%d)   Cult %d (+%d)   Faith %d (+%d)   Happy %d"),
		Civ ? *Civ->DisplayName : TEXT("Connecting..."),
		Civ ? *Civ->LeaderName : TEXT("-"),
		Self.LastTurnYields.Science,
		Self.Gold, Self.LastTurnYields.Gold,
		Self.Culture, Self.LastTurnYields.Culture,
		Self.Faith, Self.LastTurnYields.Faith,
		Self.Happiness);
	DrawText(TopLeft, ArtDecoIvory, 12.0f, 11.0f, Font, 0.96f);

	const FString TurnText = FString::Printf(
		TEXT("Turn %d  |  %.0fs  |  %s"),
		View.CurrentTurn,
		GS ? GS->TurnTimerRemaining : 0.0f,
		GS ? *GS->RulesetVersion : TEXT("Lekmod-35.4"));
	DrawText(TurnText, ArtDecoGold, Canvas->SizeX - 455.0f, 11.0f, Font, 0.95f);

	DrawButton(TEXT("GRID"), TEXT("Grid [G]"), Canvas->SizeX - 186.0f, 6.0f, 82.0f, 30.0f, false);
	DrawButton(TEXT("MENU"), TEXT("Menu [Esc]"), Canvas->SizeX - 96.0f, 6.0f, 88.0f, 30.0f, false);

	// 3. Bottom-Right Interactive Minimap & Iconic Golden NEXT TURN Button
	const float MiniW = 280.0f;
	const float MiniH = 180.0f;
	const float MiniX = Canvas->SizeX - MiniW - 14.0f;
	const float MiniY = Canvas->SizeY - MiniH - 14.0f;
	DrawMinimap(MiniX, MiniY, MiniW, MiniH);

	const FString NextTurnLabel = Self.bTurnReady ? TEXT("WAITING FOR PLAYERS...") : TEXT("NEXT TURN");
	DrawButton(TEXT("END_TURN"), NextTurnLabel, MiniX, MiniY - 48.0f, MiniW, 42.0f, !Self.bTurnReady);

	// 4. Bottom-Left Unit / City Panel with Clickable Action Buttons
	const float BottomW = 470.0f;
	const float BottomH = 138.0f;
	const float BottomY = Canvas->SizeY - BottomH - 14.0f;
	DrawArtDecoPanel(14.0f, BottomY, BottomW, BottomH, ArtDecoBg, ArtDecoGold);

	if (PC->GetSelectedUnitId() != INDEX_NONE)
	{
		if (const FUnitState* U = View.VisibleUnits.FindByPredicate([&](const FUnitState& Item) { return Item.UnitId == PC->GetSelectedUnitId(); }))
		{
			const FUnitDef* Def = Ruleset ? Ruleset->FindUnit(U->UnitDefId) : nullptr;
			const float MovesF = static_cast<float>(U->MovesRemaining60) / 60.0f;
			const float MaxF = static_cast<float>(U->MaxMoves60) / 60.0f;

			DrawText(FString::Printf(TEXT("%s   |   HP %d/100   |   Moves %.1f / %.1f   |   STR %d"),
				Def ? *Def->DisplayName : *U->UnitDefId.ToString(),
				U->Health, MovesF, MaxF, Def ? Def->CombatStrength : 0),
				ArtDecoGold, 28.0f, BottomY + 14.0f, Font, 0.96f);

			DrawText(TEXT("Right-click any highlighted tile to Move or Attack"), ArtDecoIvory, 28.0f, BottomY + 42.0f, Font, 0.85f);

			float BX = 28.0f;
			const float BY = BottomY + 76.0f;
			if (Def && Def->bCanFoundCity)
			{
				DrawButton(TEXT("FOUND_CITY"), TEXT("Found City [B]"), BX, BY, 136.0f, 38.0f, true);
				BX += 146.0f;
			}
			else if (Def && Def->bCanBuildImprovements)
			{
				DrawButton(TEXT("BUILD_FARM"), TEXT("Build Farm [I]"), BX, BY, 136.0f, 38.0f, true);
				BX += 146.0f;
			}
			DrawButton(TEXT("FORTIFY"), TEXT("Fortify [F]"), BX, BY, 112.0f, 38.0f, false);
			BX += 122.0f;
			DrawButton(TEXT("SKIP"), TEXT("Skip [Space]"), BX, BY, 118.0f, 38.0f, false);
		}
	}
	else if (PC->GetSelectedCityId() != INDEX_NONE)
	{
		if (const FCityState* C = View.KnownCities.FindByPredicate([&](const FCityState& Item) { return Item.CityId == PC->GetSelectedCityId(); }))
		{
			DrawText(FString::Printf(TEXT("CITY: %s  (Pop %d  |  HP %d/%d)"), *C->Name, C->Population, C->Health, C->MaxHealth),
				ArtDecoGold, 28.0f, BottomY + 14.0f, Font, 0.98f);
			DrawText(FString::Printf(TEXT("Yields:  %d Food   %d Prod   %d Gold   %d Sci   %d Cult"),
				C->CachedYields.Food, C->CachedYields.Production, C->CachedYields.Gold,
				C->CachedYields.Science, C->CachedYields.Culture),
				ArtDecoIvory, 28.0f, BottomY + 48.0f, Font, 0.90f);
			DrawText(FString::Printf(TEXT("Producing: %s  (%d Buildings)"),
				*C->CurrentProductionId.ToString(), C->Buildings.Num()),
				ArtDecoCyan, 28.0f, BottomY + 80.0f, Font, 0.88f);
		}
	}
	else
	{
		DrawText(TEXT("Select a Unit or City (Left-Click)"), ArtDecoGold, 28.0f, BottomY + 18.0f, Font, 0.96f);
		DrawText(TEXT("WASD / Arrows: Pan   |   Scroll: Zoom   |   Q/E: Rotate Camera"), ArtDecoIvory, 28.0f, BottomY + 50.0f, Font, 0.86f);
		DrawText(TEXT("Click the Minimap to jump anywhere   |   Esc: Multiplayer & Match Menu"), ArtDecoCyan, 28.0f, BottomY + 82.0f, Font, 0.84f);
	}

	if (PC->IsMenuOpen())
	{
		DrawInGameMenu();
	}
}

bool ASocietyHUD::HandleLeftClick(float MouseX, float MouseY)
{
	ASocietyClientController* PC = Cast<ASocietyClientController>(GetOwningPlayerController());
	if (!PC) return false;

	// Check buttons in reverse draw order (topmost overlays like ESC menu take priority)
	for (int32 i = ActiveButtons.Num() - 1; i >= 0; --i)
	{
		if (ActiveButtons[i].Contains(MouseX, MouseY))
		{
			const FString& Id = ActiveButtons[i].ActionId;
			if (Id == TEXT("END_TURN"))        PC->TriggerEndTurn();
			else if (Id == TEXT("FOUND_CITY")) PC->TriggerFoundCity();
			else if (Id == TEXT("BUILD_FARM")) PC->TriggerBuildImprovement();
			else if (Id == TEXT("FORTIFY"))    PC->TriggerFortify();
			else if (Id == TEXT("SKIP"))       PC->TriggerSkipUnit();
			else if (Id == TEXT("GRID"))       PC->TriggerToggleHexGrid();
			else if (Id == TEXT("MENU") || Id == TEXT("RESUME")) PC->TriggerToggleMenu();
			else if (Id == TEXT("NEW_SP"))     PC->StartNewSingleplayerGame();
			else if (Id == TEXT("HOST_MP"))    PC->HostMultiplayerListenGame();
			else if (Id == TEXT("JOIN_MP"))    PC->JoinMultiplayerLocalhost();
			return true;
		}
	}

	// Interactive Minimap click-to-pan
	if (!PC->IsMenuOpen() && MinimapRect.bIsValid && MinimapRect.IsInside(FVector2D(MouseX, MouseY)))
	{
		const FSocietyPlayerView& View = PC->GetLocalView();
		if (View.MapWidth > 0 && View.MapHeight > 0)
		{
			const FVector2D Size = MinimapRect.GetSize();
			const float NX = FMath::Clamp((MouseX - MinimapRect.Min.X) / FMath::Max(1.0f, Size.X), 0.0f, 0.999f);
			const float NY = FMath::Clamp((MouseY - MinimapRect.Min.Y) / FMath::Max(1.0f, Size.Y), 0.0f, 0.999f);
			const int32 HX = FMath::FloorToInt(NX * View.MapWidth);
			const int32 HY = (View.MapHeight - 1) - FMath::FloorToInt(NY * View.MapHeight);
			PC->FocusCameraOnHex(FHexCoord(HX, HY));
			return true;
		}
	}

	return PC->IsMenuOpen();
}
