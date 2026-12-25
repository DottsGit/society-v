#include "UI/SocietyHUD.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Net/SocietyGameState.h"
#include "Player/SocietyClientController.h"
#include "Rendering/SocietyHexMapActor.h"
#include "Ruleset/SocietyRuleset.h"
#include "Simulation/SocietySimulation.h"

namespace
{
	const FLinearColor CivGold(0.96f, 0.84f, 0.44f, 1.0f);
	const FLinearColor CivIvory(0.96f, 0.93f, 0.86f, 1.0f);
	const FLinearColor CivMuted(0.72f, 0.70f, 0.64f, 1.0f);
	const FLinearColor CivCyan(0.38f, 0.86f, 0.98f, 1.0f);
	const FLinearColor CivGreen(0.45f, 0.90f, 0.42f, 1.0f);
	const FLinearColor CivRed(0.92f, 0.32f, 0.28f, 1.0f);
}

void ASocietyHUD::BeginPlay()
{
	Super::BeginPlay();
	LoadArtDecoTextures();
}

void ASocietyHUD::LoadArtDecoTextures()
{
	const TCHAR* Keys[] = {
		TEXT("UI_TopBar"), TEXT("UI_ArtDecoPanel"), TEXT("UI_Btn_NextTurn_Gold"), TEXT("UI_Btn_NextTurn_Blue"),
		TEXT("UI_Btn_DarkDeco"), TEXT("UI_Medallion_Tech"), TEXT("UI_Medallion_Unit"), TEXT("UI_ActionCircle"),
		TEXT("UI_CityBanner"), TEXT("Icon_Science"), TEXT("Icon_Gold"), TEXT("Icon_Food"), TEXT("Icon_Production"),
		TEXT("Icon_Culture"), TEXT("Icon_Faith"), TEXT("Icon_Happiness"), TEXT("Icon_FoundCity"), TEXT("Icon_Fortify"),
		TEXT("Icon_Farm"), TEXT("Icon_Skip"), TEXT("Icon_Attack"), TEXT("Portrait_Warrior"), TEXT("Portrait_Settler")
	};
	for (const TCHAR* K : Keys)
	{
		const FString Path = FString::Printf(TEXT("/Game/UI/%s.%s"), K, K);
		if (UTexture2D* Tex = LoadObject<UTexture2D>(nullptr, *Path))
		{
			UITextures.Add(FName(K), Tex);
		}
	}
}

UTexture2D* ASocietyHUD::GetTex(FName Key) const
{
	const TObjectPtr<UTexture2D>* Found = UITextures.Find(Key);
	return Found ? Found->Get() : nullptr;
}

void ASocietyHUD::DrawTex(FName Key, float X, float Y, float W, float H, FLinearColor Tint)
{
	if (UTexture2D* Tex = GetTex(Key))
	{
		DrawTexture(Tex, X, Y, W, H, 0.0f, 0.0f, 1.0f, 1.0f, Tint, BLEND_Translucent);
	}
	else
	{
		DrawRect(FLinearColor(0.08f, 0.10f, 0.14f, 0.90f), X, Y, W, H);
	}
}

void ASocietyHUD::DrawTexturedButton(
	const FString& ActionId, const FString& Label, FName BgTex,
	float X, float Y, float W, float H,
	FName PayloadName, int32 PayloadInt, EProductionKind Kind)
{
	FHUDClickTarget T;
	T.ActionId = ActionId; T.PayloadName = PayloadName; T.PayloadInt = PayloadInt; T.ProdKind = Kind;
	T.X = X; T.Y = Y; T.W = W; T.H = H;
	ClickTargets.Add(T);

	DrawTex(BgTex, X, Y, W, H);
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
	float TW = 0.0f, TH = 0.0f;
	GetTextSize(Label, TW, TH, Font, 0.92f);
	DrawText(Label, CivIvory, X + (W - TW) * 0.5f, Y + (H - TH) * 0.5f, Font, 0.92f);
}

void ASocietyHUD::DrawCircularAction(const FString& ActionId, FName IconKey, const FString& ShortLabel, float CX, float CY, float Diameter)
{
	const float X = CX - Diameter * 0.5f;
	const float Y = CY - Diameter * 0.5f;
	FHUDClickTarget T;
	T.ActionId = ActionId; T.X = X; T.Y = Y; T.W = Diameter; T.H = Diameter;
	ClickTargets.Add(T);

	DrawTex(TEXT("UI_ActionCircle"), X, Y, Diameter, Diameter);
	const float IconPad = Diameter * 0.22f;
	DrawTex(IconKey, X + IconPad, Y + IconPad, Diameter - IconPad * 2.0f, Diameter - IconPad * 2.0f);

	UFont* Font = GEngine ? GEngine->GetSmallFont() : nullptr;
	float TW = 0.0f, TH = 0.0f;
	GetTextSize(ShortLabel, TW, TH, Font, 0.86f);
	// Dark Art Deco pill behind action label so it stays 100% readable over clouds or bright terrain
	const float PillW = FMath::Max(52.0f, TW + 14.0f);
	DrawRect(FLinearColor(0.05f, 0.07f, 0.10f, 0.88f), CX - PillW * 0.5f, Y + Diameter + 1.0f, PillW, TH + 4.0f);
	DrawText(ShortLabel, CivGold, CX - TW * 0.5f, Y + Diameter + 2.0f, Font, 0.86f);
}

void ASocietyHUD::DrawTopYieldBar()
{
	const ASocietyClientController* PC = Cast<ASocietyClientController>(GetOwningPlayerController());
	const ASocietyGameState* GS = GetWorld() ? GetWorld()->GetGameState<ASocietyGameState>() : nullptr;
	if (!PC) return;

	const FSocietyPlayerView& View = PC->GetLocalView();
	const FPlayerStateSim& Self = View.SelfPlayer;
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;

	const float BarH = 38.0f;
	DrawTex(TEXT("UI_TopBar"), 0.0f, 0.0f, Canvas->SizeX, BarH);

	float X = 14.0f;
	auto DrawYieldItem = [&](FName IconKey, const FString& ValStr, const FLinearColor& Col, float StepW)
	{
		DrawTex(IconKey, X, 6.0f, 24.0f, 24.0f);
		DrawText(ValStr, Col, X + 28.0f, 9.0f, Font, 0.95f);
		X += StepW;
	};

	DrawYieldItem(TEXT("Icon_Science"), FString::Printf(TEXT("+%d"), Self.LastTurnYields.Science), CivCyan, 88.0f);
	DrawYieldItem(TEXT("Icon_Gold"), FString::Printf(TEXT("%d (%+d)"), Self.Gold, Self.LastTurnYields.Gold), CivGold, 118.0f);
	DrawYieldItem(TEXT("Icon_Happiness"), FString::Printf(TEXT("%d"), Self.Happiness), Self.Happiness >= 0 ? CivGreen : CivRed, 76.0f);
	DrawYieldItem(TEXT("Icon_Culture"), FString::Printf(TEXT("%d/%d (+%d)"), Self.Culture, Self.NextPolicyCultureCost, Self.LastTurnYields.Culture), FLinearColor(0.84f, 0.56f, 0.98f), 144.0f);
	DrawYieldItem(TEXT("Icon_Faith"), FString::Printf(TEXT("%d (+%d)"), Self.Faith, Self.LastTurnYields.Faith), CivIvory, 108.0f);

	// Right-side Year, Turn, Timer & Art Deco Screen Tabs
	const FString YearStr = USocietySimulation::FormatCalendarYear(View.CurrentTurn);
	const FString MatchMeta = FString::Printf(TEXT("%s  |  Turn %d  |  %.0fs"),
		*YearStr, View.CurrentTurn, GS ? GS->TurnTimerRemaining : 0.0f);
	DrawText(MatchMeta, CivGold, Canvas->SizeX - 590.0f, 9.0f, Font, 0.94f);

	float BX = Canvas->SizeX - 368.0f;
	DrawTexturedButton(TEXT("OPEN_TECH"), TEXT("Tech"), TEXT("UI_Btn_DarkDeco"), BX, 4.0f, 66.0f, 28.0f); BX += 70.0f;
	DrawTexturedButton(TEXT("OPEN_POLICY"), TEXT("Policies"), TEXT("UI_Btn_DarkDeco"), BX, 4.0f, 80.0f, 28.0f); BX += 84.0f;
	DrawTexturedButton(TEXT("OPEN_DIPLO"), TEXT("Diplo"), TEXT("UI_Btn_DarkDeco"), BX, 4.0f, 68.0f, 28.0f); BX += 72.0f;
	DrawTexturedButton(TEXT("GRID"), TEXT("Grid"), TEXT("UI_Btn_DarkDeco"), BX, 4.0f, 60.0f, 28.0f); BX += 64.0f;
	DrawTexturedButton(TEXT("OPEN_MENU"), TEXT("Menu"), TEXT("UI_Btn_DarkDeco"), BX, 4.0f, 68.0f, 28.0f);
}

void ASocietyHUD::DrawTopLeftTechMedallion()
{
	const ASocietyClientController* PC = Cast<ASocietyClientController>(GetOwningPlayerController());
	if (!PC || PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap) return;

	const FSocietyPlayerView& View = PC->GetLocalView();
	const USocietyRuleset* Ruleset = PC->GetClientRuleset();
	const FPlayerStateSim& Self = View.SelfPlayer;
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;

	// Civ V Signature Top-Left Research Banner + Overlapping Circular Medallion
	const float PlateX = 52.0f, PlateY = 54.0f, PlateW = 248.0f, PlateH = 58.0f;
	DrawTex(TEXT("UI_ArtDecoPanel"), PlateX, PlateY, PlateW, PlateH);
	DrawTex(TEXT("UI_Medallion_Tech"), 10.0f, 44.0f, 82.0f, 82.0f);
	DrawTex(TEXT("Icon_Science"), 27.0f, 61.0f, 48.0f, 48.0f);

	FHUDClickTarget TechHit;
	TechHit.ActionId = TEXT("OPEN_TECH");
	TechHit.X = 10.0f; TechHit.Y = 44.0f; TechHit.W = 290.0f; TechHit.H = 82.0f;
	ClickTargets.Add(TechHit);

	if (const FTechDef* Tech = (Ruleset && !Self.CurrentResearchTech.IsNone()) ? Ruleset->FindTech(Self.CurrentResearchTech) : nullptr)
	{
		const int32 SciPerTurn = FMath::Max(1, Self.LastTurnYields.Science);
		const int32 Remaining = FMath::Max(1, Tech->CostQuick - Self.CurrentResearchProgress);
		const int32 Turns = FMath::CeilToInt(static_cast<float>(Remaining) / SciPerTurn);
		DrawText(Tech->DisplayName, CivCyan, PlateX + 46.0f, PlateY + 10.0f, Font, 0.96f);
		DrawText(FString::Printf(TEXT("%d Turns  (%d/%d)"), Turns, Self.CurrentResearchProgress, Tech->CostQuick), CivIvory, PlateX + 46.0f, PlateY + 32.0f, Font, 0.82f);
	}
	else
	{
		DrawText(TEXT("CHOOSE RESEARCH"), CivGold, PlateX + 46.0f, PlateY + 12.0f, Font, 0.95f);
		DrawText(TEXT("Click to open Tech Tree"), CivMuted, PlateX + 46.0f, PlateY + 33.0f, Font, 0.80f);
	}
}

void ASocietyHUD::DrawBottomLeftUnitPanel()
{
	const ASocietyClientController* PC = Cast<ASocietyClientController>(GetOwningPlayerController());
	if (!PC || PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap) return;

	const FSocietyPlayerView& View = PC->GetLocalView();
	const USocietyRuleset* Ruleset = PC->GetClientRuleset();
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;

	if (PC->GetSelectedUnitId() == INDEX_NONE) return;
	const FUnitState* U = View.VisibleUnits.FindByPredicate([&](const FUnitState& Item) { return Item.UnitId == PC->GetSelectedUnitId(); });
	if (!U) return;
	const FUnitDef* Def = Ruleset ? Ruleset->FindUnit(U->UnitDefId) : nullptr;

	// Civ V Signature Circular Unit Medallion + Brushed Metal Stats Plate + Circular Action Buttons
	const float PanelW = 310.0f, PanelH = 98.0f;
	const float PanelX = 64.0f, PanelY = Canvas->SizeY - PanelH - 18.0f;
	DrawTex(TEXT("UI_ArtDecoPanel"), PanelX, PanelY, PanelW, PanelH);

	const float MedSize = 114.0f;
	DrawTex(TEXT("UI_Medallion_Unit"), 12.0f, Canvas->SizeY - MedSize - 10.0f, MedSize, MedSize);
	const FName Portrait = (Def && Def->bCanFoundCity) ? TEXT("Portrait_Settler") : TEXT("Portrait_Warrior");
	DrawTex(Portrait, 30.0f, Canvas->SizeY - MedSize + 8.0f, 78.0f, 78.0f);

	const float MovesF = static_cast<float>(U->MovesRemaining60) / 60.0f;
	const float MaxF = static_cast<float>(U->MaxMoves60) / 60.0f;
	DrawText(Def ? Def->DisplayName : U->UnitDefId.ToString(), CivGold, PanelX + 70.0f, PanelY + 12.0f, Font, 1.02f);
	DrawText(FString::Printf(TEXT("Moves: %.1f / %.1f   |   HP: %d/100"), MovesF, MaxF, U->Health), CivIvory, PanelX + 70.0f, PanelY + 40.0f, Font, 0.86f);
	if (Def && Def->CombatStrength > 0)
	{
		DrawText(FString::Printf(TEXT("Combat Strength: %d%s"), Def->CombatStrength,
			Def->RangedStrength > 0 ? *FString::Printf(TEXT("  (Ranged %d)"), Def->RangedStrength) : TEXT("")),
			CivCyan, PanelX + 70.0f, PanelY + 64.0f, Font, 0.86f);
	}

	// Circular Gilded Civ V Action Buttons arcing neatly above the stats plate
	float AX = PanelX + 86.0f;
	const float AY = PanelY - 34.0f;
	if (Def && Def->bCanFoundCity)
	{
		DrawCircularAction(TEXT("FOUND_CITY"), TEXT("Icon_FoundCity"), TEXT("Settle"), AX, AY, 52.0f);
		AX += 64.0f;
	}
	else if (Def && Def->bCanBuildImprovements)
	{
		DrawCircularAction(TEXT("BUILD_FARM"), TEXT("Icon_Farm"), TEXT("Farm"), AX, AY, 52.0f);
		AX += 64.0f;
	}
	DrawCircularAction(TEXT("FORTIFY"), TEXT("Icon_Fortify"), TEXT("Fortify"), AX, AY, 52.0f); AX += 64.0f;
	DrawCircularAction(TEXT("SKIP"), TEXT("Icon_Skip"), TEXT("Skip"), AX, AY, 52.0f);
}

void ASocietyHUD::DrawBottomRightMinimapAndTurnButton()
{
	const ASocietyClientController* PC = Cast<ASocietyClientController>(GetOwningPlayerController());
	if (!PC || PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap) return;

	const FSocietyPlayerView& View = PC->GetLocalView();
	const USocietyRuleset* Ruleset = PC->GetClientRuleset();

	const float FrameW = 296.0f, FrameH = 194.0f;
	const float FrameX = Canvas->SizeX - FrameW - 14.0f;
	const float FrameY = Canvas->SizeY - FrameH - 14.0f;

	// Dynamic Civ V Curved Gilded Turn Prompt Button above the Minimap!
	FString TurnLabel = TEXT("NEXT TURN");
	FName BtnTex = TEXT("UI_Btn_NextTurn_Gold");
	if (View.SelfPlayer.bTurnReady)
	{
		TurnLabel = TEXT("WAITING FOR PLAYERS...");
		BtnTex = TEXT("UI_Btn_DarkDeco");
	}
	else if (View.SelfPlayer.CurrentResearchTech.IsNone() && View.KnownCities.ContainsByPredicate([&](const FCityState& C) { return C.OwnerPlayerId == View.ViewerPlayerId; }))
	{
		TurnLabel = TEXT("CHOOSE RESEARCH");
		BtnTex = TEXT("UI_Btn_NextTurn_Blue");
	}
	else if (View.KnownCities.ContainsByPredicate([&](const FCityState& C) { return C.OwnerPlayerId == View.ViewerPlayerId && C.CurrentProductionId.IsNone(); }))
	{
		TurnLabel = TEXT("CHOOSE PRODUCTION");
		BtnTex = TEXT("UI_Btn_NextTurn_Gold");
	}

	DrawTexturedButton(TEXT("NEXT_PROMPT"), TurnLabel, BtnTex, FrameX + 12.0f, FrameY - 56.0f, FrameW - 24.0f, 48.0f);

	// Ornate Art Deco Minimap Frame
	DrawTex(TEXT("UI_ArtDecoPanel"), FrameX, FrameY, FrameW, FrameH);

	if (View.MapWidth <= 0 || View.MapHeight <= 0) return;
	const float InnerX = FrameX + 12.0f, InnerY = FrameY + 12.0f;
	const float InnerW = FrameW - 24.0f, InnerH = FrameH - 24.0f;
	MinimapRect = FBox2D(FVector2D(InnerX, InnerY), FVector2D(InnerX + InnerW, InnerY + InnerH));

	// Warm antique sepia-parchment Civ V minimap backdrop + subtle compass graticule
	DrawRect(FLinearColor(0.20f, 0.18f, 0.14f, 1.0f), InnerX, InnerY, InnerW, InnerH);

	const float CellW = InnerW / static_cast<float>(View.MapWidth);
	const float CellH = InnerH / static_cast<float>(View.MapHeight);

	for (const FPlayerViewTile& Tile : View.Tiles)
	{
		if (Tile.Visibility == ETileVisibility::Unexplored) continue;
		FLinearColor Col(0.20f, 0.18f, 0.14f, 1.0f);
		{
			if (Tile.OwnerPlayerId != INDEX_NONE && Ruleset)
			{
				const TArray<FName> CivIds = Ruleset->GetOrderedCivilizationIds();
				if (CivIds.Num() > 0)
				{
					if (const FCivilizationDef* Civ = Ruleset->FindCivilization(CivIds[Tile.OwnerPlayerId % CivIds.Num()])) Col = Civ->PrimaryColor;
				}
			}
			else if (Tile.Elevation == EPlotElevation::Water)
			{
				Col = (Tile.Terrain == ETerrainType::Coast || Tile.bIsLake) ? FLinearColor(0.10f, 0.36f, 0.50f) : FLinearColor(0.03f, 0.11f, 0.27f);
			}
			else if (Tile.Elevation == EPlotElevation::Mountain) Col = FLinearColor(0.42f, 0.40f, 0.38f);
			else
			{
				switch (Tile.Terrain)
				{
				case ETerrainType::Grassland: Col = FLinearColor(0.20f, 0.42f, 0.14f); break;
				case ETerrainType::Plains:    Col = FLinearColor(0.50f, 0.44f, 0.22f); break;
				case ETerrainType::Desert:    Col = FLinearColor(0.72f, 0.60f, 0.35f); break;
				case ETerrainType::Tundra:    Col = FLinearColor(0.40f, 0.44f, 0.42f); break;
				case ETerrainType::Snow:      Col = FLinearColor(0.84f, 0.88f, 0.92f); break;
				default: break;
				}
			}
			if (Tile.Visibility == ETileVisibility::Explored) { Col *= 0.55f; Col.A = 1.0f; }
		}
		DrawRect(Col, InnerX + Tile.Coord.X * CellW, InnerY + (View.MapHeight - 1 - Tile.Coord.Y) * CellH, FMath::CeilToFloat(CellW), FMath::CeilToFloat(CellH));
	}

	for (const FCityState& C : View.KnownCities)
	{
		DrawRect(CivGold, InnerX + C.Coord.X * CellW - 2.0f, InnerY + (View.MapHeight - 1 - C.Coord.Y) * CellH - 2.0f, CellW + 4.0f, CellH + 4.0f);
	}

	// Draw white camera viewport rectangle on minimap (classic Civ V!)
	if (const APawn* CamPawn = PC->GetPawn())
	{
		const float Radius = PC->GetHexMapActor() ? PC->GetHexMapActor()->HexRadius : 100.0f;
		const FHexCoord CamHex = FHexCoord::FromWorldPosition(CamPawn->GetActorLocation(), Radius);
		const float VX = InnerX + FMath::Clamp(static_cast<float>(CamHex.X), 0.0f, static_cast<float>(View.MapWidth - 1)) * CellW;
		const float VY = InnerY + FMath::Clamp(static_cast<float>(View.MapHeight - 1 - CamHex.Y), 0.0f, static_cast<float>(View.MapHeight - 1)) * CellH;
		const float VW = FMath::Max(26.0f, InnerW * 0.18f), VH = FMath::Max(18.0f, InnerH * 0.20f);
		const float RX = FMath::Clamp(VX - VW * 0.5f, InnerX, InnerX + InnerW - VW);
		const float RY = FMath::Clamp(VY - VH * 0.5f, InnerY, InnerY + InnerH - VH);
		DrawLine(RX, RY, RX + VW, RY, FLinearColor(1.0f, 0.98f, 0.90f, 0.85f), 1.5f);
		DrawLine(RX + VW, RY, RX + VW, RY + VH, FLinearColor(1.0f, 0.98f, 0.90f, 0.85f), 1.5f);
		DrawLine(RX + VW, RY + VH, RX, RY + VH, FLinearColor(1.0f, 0.98f, 0.90f, 0.85f), 1.5f);
		DrawLine(RX, RY + VH, RX, RY, FLinearColor(1.0f, 0.98f, 0.90f, 0.85f), 1.5f);
	}
}

void ASocietyHUD::DrawHoveredTileTooltip()
{
	const ASocietyClientController* PC = Cast<ASocietyClientController>(GetOwningPlayerController());
	if (!PC || PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap || !PC->HasHoveredHex()) return;

	const FSocietyPlayerView& View = PC->GetLocalView();
	const FPlayerViewTile* Tile = View.GetTile(PC->GetHoveredHex());
	if (!Tile || Tile->Visibility == ETileVisibility::Unexplored) return;

	auto TerrainName = [&](ETerrainType T) -> const TCHAR* {
		switch (T) {
		case ETerrainType::Grassland: return TEXT("Grassland");
		case ETerrainType::Plains:    return TEXT("Plains");
		case ETerrainType::Desert:    return TEXT("Desert");
		case ETerrainType::Tundra:    return TEXT("Tundra");
		case ETerrainType::Snow:      return TEXT("Snow");
		case ETerrainType::Coast:     return Tile->bIsLake ? TEXT("Lake") : TEXT("Coast");
		default:                      return TEXT("Ocean");
		}
	};
	auto FeatureName = [&](EFeatureType F) -> const TCHAR* {
		switch (F) {
		case EFeatureType::Forest: return TEXT(", Forest");
		case EFeatureType::Jungle: return TEXT(", Jungle");
		case EFeatureType::Marsh:  return TEXT(", Marsh");
		case EFeatureType::Oasis:  return TEXT(", Oasis");
		default:                   return TEXT("");
		}
	};

	FString Desc = TerrainName(Tile->Terrain);
	if (Tile->Elevation == EPlotElevation::Hill) Desc += TEXT(" Hills");
	else if (Tile->Elevation == EPlotElevation::Mountain) Desc = TEXT("Mountain");
	Desc += FeatureName(Tile->Feature);
	if (Tile->RiverEdgeMask != 0) Desc += TEXT(" (River)");

	const FYieldBundle Y = PC->EvaluateLocalTileYield(*Tile);
	int32 DefPct = 0;
	if (Tile->Elevation == EPlotElevation::Hill) DefPct += 25;
	if (Tile->Feature == EFeatureType::Forest || Tile->Feature == EFeatureType::Jungle) DefPct += 25;
	else if (Tile->Feature == EFeatureType::Marsh) DefPct -= 15;

	const float W = 286.0f, H = 96.0f;
	const float X = Canvas->SizeX - W - 18.0f;
	const float YPos = Canvas->SizeY - 370.0f;
	DrawTex(TEXT("UI_ArtDecoPanel"), X, YPos, W, H);

	UFont* Font = GEngine ? GEngine->GetSmallFont() : nullptr;
	DrawText(Desc, CivGold, X + 14.0f, YPos + 10.0f, GEngine ? GEngine->GetMediumFont() : Font, 0.88f);

	// Painted yield icons row
	float YX = X + 14.0f;
	const float YY = YPos + 36.0f;
	if (Y.Food > 0)       { DrawTex(TEXT("Icon_Food"), YX, YY, 18.0f, 18.0f); DrawText(FString::Printf(TEXT("%d"), Y.Food), CivGreen, YX + 21.0f, YY + 2.0f, Font, 0.92f); YX += 46.0f; }
	if (Y.Production > 0) { DrawTex(TEXT("Icon_Production"), YX, YY, 18.0f, 18.0f); DrawText(FString::Printf(TEXT("%d"), Y.Production), FLinearColor(0.95f, 0.65f, 0.25f), YX + 21.0f, YY + 2.0f, Font, 0.92f); YX += 46.0f; }
	if (Y.Gold > 0)       { DrawTex(TEXT("Icon_Gold"), YX, YY, 18.0f, 18.0f); DrawText(FString::Printf(TEXT("%d"), Y.Gold), CivGold, YX + 21.0f, YY + 2.0f, Font, 0.92f); YX += 46.0f; }

	FString Extra;
	if (!Tile->ResourceId.IsNone()) Extra += FString::Printf(TEXT("Resource: %s   "), *Tile->ResourceId.ToString().Replace(TEXT("RES_"), TEXT("")));
	if (Tile->bHasAncientRuin) Extra += TEXT("Ancient Ruins   ");
	if (Tile->bHasBarbarianCamp) Extra += TEXT("Barbarian Camp   ");
	if (DefPct != 0) Extra += FString::Printf(TEXT("Def %+d%%"), DefPct);
	if (Extra.IsEmpty()) Extra = FString::Printf(TEXT("Hex (%d, %d)"), Tile->Coord.X, Tile->Coord.Y);
	DrawText(Extra, CivIvory, X + 14.0f, YPos + 64.0f, Font, 0.86f);
}

void ASocietyHUD::DrawCombatPreviewCard()
{
	const ASocietyClientController* PC = Cast<ASocietyClientController>(GetOwningPlayerController());
	if (!PC || PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap) return;

	FCombatPreview Preview;
	FString AttName, DefName;
	bool bReversed = false;
	if (!PC->ComputeHoveredCombatPreview(Preview, AttName, DefName, bReversed) || !Preview.bValid) return;

	const float W = 410.0f, H = 136.0f;
	const float X = (Canvas->SizeX - W) * 0.5f;
	const float Y = Canvas->SizeY - H - 16.0f;
	DrawTex(TEXT("UI_ArtDecoPanel"), X, Y, W, H);

	UFont* Med = GEngine ? GEngine->GetMediumFont() : nullptr;
	UFont* Sm = GEngine ? GEngine->GetSmallFont() : nullptr;

	const FString Header = bReversed
		? TEXT("REVERSE COMBAT PREVIEW  [LEKMOD CTRL]")
		: (Preview.bIsRanged ? TEXT("RANGED BOMBARDMENT PREVIEW  (Hold CTRL: Reverse)") : TEXT("COMBAT PREVIEW  (Hold CTRL: Reverse)"));
	DrawText(Header, bReversed ? CivCyan : CivGold, X + 18.0f, Y + 10.0f, Sm, 0.92f);

	DrawText(FString::Printf(TEXT("%s  (Str %.1f)"), *AttName, Preview.AttackerEffectiveStrength100 / 100.0f), CivIvory, X + 18.0f, Y + 34.0f, Med, 0.86f);
	DrawText(FString::Printf(TEXT("vs  %s  (Str %.1f)"), *DefName, Preview.DefenderEffectiveStrength100 / 100.0f), CivIvory, X + 210.0f, Y + 34.0f, Med, 0.86f);

	DrawText(FString::Printf(TEXT("Est. Damage Taken: -%d HP"), Preview.EstimatedDamageToAttacker), Preview.EstimatedDamageToAttacker > 35 ? CivRed : CivGold, X + 18.0f, Y + 64.0f, Sm, 0.94f);
	DrawText(FString::Printf(TEXT("Est. Damage Dealt: -%d HP"), Preview.EstimatedDamageToDefender), CivGreen, X + 210.0f, Y + 64.0f, Sm, 0.94f);

	FString ModLine;
	for (int32 i = 0; i < FMath::Min(3, Preview.Modifiers.Num()); ++i)
	{
		if (i > 0) ModLine += TEXT("  |  ");
		ModLine += Preview.Modifiers[i];
	}
	if (!ModLine.IsEmpty())
	{
		DrawText(ModLine, CivMuted, X + 18.0f, Y + 96.0f, Sm, 0.86f);
	}
}

void ASocietyHUD::DrawNotifications()
{
	const ASocietyClientController* PC = Cast<ASocietyClientController>(GetOwningPlayerController());
	if (!PC || PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap) return;
	const TArray<FString>& Notes = PC->GetLocalView().SelfPlayer.RecentNotifications;
	if (Notes.Num() == 0) return;

	UFont* Font = GEngine ? GEngine->GetSmallFont() : nullptr;
	float Y = 56.0f;
	for (int32 i = Notes.Num() - 1; i >= FMath::Max(0, Notes.Num() - 4); --i)
	{
		const float W = 360.0f, H = 30.0f;
		const float X = Canvas->SizeX - W - 16.0f;
		DrawTex(TEXT("UI_CityBanner"), X, Y, W, H);
		DrawText(Notes[i], CivIvory, X + 16.0f, Y + 7.0f, Font, 0.88f);
		Y += 34.0f;
	}
}

void ASocietyHUD::DrawWorldCityBanners()
{
	const ASocietyClientController* PC = Cast<ASocietyClientController>(GetOwningPlayerController());
	if (!PC || !PC->GetHexMapActor() || PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap) return;

	const FSocietyPlayerView& View = PC->GetLocalView();
	const USocietyRuleset* Ruleset = PC->GetClientRuleset();
	const ASocietyHexMapActor* MapActor = PC->GetHexMapActor();
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;

	for (const FCityState& City : View.KnownCities)
	{
		const FVector WorldPos = City.Coord.ToWorldPosition(MapActor->HexRadius, MapActor->GetHexCenterSurfaceZ(City.Coord) + 96.0f);
		const FVector Screen = Project(WorldPos);
		if (Screen.Z <= 0.0f || Screen.X < -100.0f || Screen.X > Canvas->SizeX + 100.0f || Screen.Y < 45.0f || Screen.Y > Canvas->SizeY - 40.0f) continue;

		FLinearColor CivPrim = CivGold;
		FLinearColor CivSec = CivIvory;
		if (Ruleset && City.OwnerPlayerId >= 0)
		{
			const TArray<FName> CivIds = Ruleset->GetOrderedCivilizationIds();
			if (CivIds.Num() > 0)
			{
				if (const FCivilizationDef* Civ = Ruleset->FindCivilization(CivIds[City.OwnerPlayerId % CivIds.Num()]))
				{
					CivPrim = Civ->PrimaryColor; CivSec = Civ->SecondaryColor;
				}
			}
		}

		const float W = 228.0f, H = 44.0f;
		const float BX = Screen.X - W * 0.5f, BY = Screen.Y - H;
		DrawTex(TEXT("UI_CityBanner"), BX, BY, W, H);
		// Population medallion on left + defense strength pill on top-right
		DrawTex(TEXT("UI_ActionCircle"), BX - 6.0f, BY - 1.0f, 46.0f, 46.0f, CivPrim);
		DrawText(FString::Printf(TEXT("%d"), City.Population), CivSec, BX + 12.0f, BY + 12.0f, Font, 0.98f);

		const int32 EstDef = 8 + FMath::RoundToInt(City.Population * 0.6f);
		DrawRect(FLinearColor(0.06f, 0.08f, 0.11f, 0.90f), BX + W - 40.0f, BY - 14.0f, 34.0f, 16.0f);
		DrawText(FString::Printf(TEXT("%d"), EstDef), CivGold, BX + W - 32.0f, BY - 13.0f, GEngine ? GEngine->GetSmallFont() : Font, 0.86f);

		const FString Title = City.bIsCapital ? FString::Printf(TEXT("* %s"), *City.Name) : City.Name;
		DrawText(Title, CivIvory, BX + 46.0f, BY + 5.0f, Font, 0.94f);

		if (City.OwnerPlayerId == View.ViewerPlayerId)
		{
			// Clickable banner opens City Screen!
			FHUDClickTarget Hit;
			Hit.ActionId = TEXT("OPEN_CITY"); Hit.PayloadInt = City.CityId;
			Hit.X = BX; Hit.Y = BY; Hit.W = W; Hit.H = H;
			ClickTargets.Add(Hit);

			if (!City.CurrentProductionId.IsNone())
			{
				FString Prod = City.CurrentProductionId.ToString();
				Prod.RemoveFromStart(TEXT("BLDG_")); Prod.RemoveFromStart(TEXT("UNIT_")); Prod.RemoveFromStart(TEXT("WONDER_"));
				DrawText(Prod, CivGold, BX + 46.0f, BY + 21.0f, Font, 0.72f);
			}
			// Classic Civ V Green Growth & Cyan Production progress bars along bottom of banner
			const float BarW = W - 64.0f;
			const float FoodFrac = FMath::Clamp(static_cast<float>(City.FoodStored) / static_cast<float>(FMath::Max(15, 15 + City.Population * 6)), 0.08f, 1.0f);
			const float ProdFrac = FMath::Clamp(static_cast<float>(City.ProductionStored) / 40.0f, 0.08f, 1.0f);
			DrawRect(FLinearColor(0.05f, 0.08f, 0.05f, 0.85f), BX + 46.0f, BY + H - 8.0f, BarW * 0.48f, 4.0f);
			DrawRect(CivGreen, BX + 46.0f, BY + H - 8.0f, BarW * 0.48f * FoodFrac, 4.0f);
			DrawRect(FLinearColor(0.05f, 0.08f, 0.12f, 0.85f), BX + 46.0f + BarW * 0.52f, BY + H - 8.0f, BarW * 0.48f, 4.0f);
			DrawRect(CivCyan, BX + 46.0f + BarW * 0.52f, BY + H - 8.0f, BarW * 0.48f * ProdFrac, 4.0f);
		}
	}
}

void ASocietyHUD::DrawWorldUnitFlags()
{
	const ASocietyClientController* PC = Cast<ASocietyClientController>(GetOwningPlayerController());
	if (!PC || !PC->GetHexMapActor() || PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap) return;

	const FSocietyPlayerView& View = PC->GetLocalView();
	const USocietyRuleset* Ruleset = PC->GetClientRuleset();
	const ASocietyHexMapActor* MapActor = PC->GetHexMapActor();
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;

	for (const FUnitState& Unit : View.VisibleUnits)
	{
		const FUnitDef* Def = Ruleset ? Ruleset->FindUnit(Unit.UnitDefId) : nullptr;
		const bool bCivilian = Def && (Def->CombatClass == EUnitCombatClass::Civilian);
		const FVector Offset = bCivilian ? FVector(-14.0f, -12.0f, 0.0f) : FVector(14.0f, 12.0f, 0.0f);
		const FVector Screen = Project(Unit.Coord.ToWorldPosition(MapActor->HexRadius, MapActor->GetHexCenterSurfaceZ(Unit.Coord) + 64.0f) + Offset);
		if (Screen.Z <= 0.0f || Screen.X < 0.0f || Screen.X > Canvas->SizeX || Screen.Y < 48.0f || Screen.Y > Canvas->SizeY - 40.0f) continue;

		FLinearColor CivPrim = CivGold, CivSec = CivIvory;
		if (Ruleset && Unit.OwnerPlayerId >= 0)
		{
			const TArray<FName> CivIds = Ruleset->GetOrderedCivilizationIds();
			if (CivIds.Num() > 0)
			{
				if (const FCivilizationDef* Civ = Ruleset->FindCivilization(CivIds[Unit.OwnerPlayerId % CivIds.Num()]))
				{
					CivPrim = Civ->PrimaryColor; CivSec = Civ->SecondaryColor;
				}
			}
		}

		const bool bSel = (Unit.UnitId == PC->GetSelectedUnitId());
		const float Size = bSel ? 36.0f : 30.0f;
		DrawTex(TEXT("UI_ActionCircle"), Screen.X - Size * 0.5f, Screen.Y - Size * 0.5f, Size, Size, CivPrim);
		if (Def && Def->bCanFoundCity)
		{
			DrawTex(TEXT("Icon_FoundCity"), Screen.X - Size * 0.28f, Screen.Y - Size * 0.28f, Size * 0.56f, Size * 0.56f);
		}
		else if (Def && Def->bCanBuildImprovements)
		{
			DrawTex(TEXT("Icon_Farm"), Screen.X - Size * 0.28f, Screen.Y - Size * 0.28f, Size * 0.56f, Size * 0.56f);
		}
		else
		{
			DrawTex(TEXT("Icon_Attack"), Screen.X - Size * 0.28f, Screen.Y - Size * 0.28f, Size * 0.56f, Size * 0.56f);
		}
		if (Unit.Health < 100)
		{
			const float HPFrac = FMath::Clamp(Unit.Health / 100.0f, 0.0f, 1.0f);
			DrawRect(FLinearColor(0.05f, 0.05f, 0.05f, 0.90f), Screen.X - 18.0f, Screen.Y + Size * 0.5f + 2.0f, 36.0f, 5.0f);
			DrawRect(HPFrac > 0.45f ? CivGreen : CivRed, Screen.X - 17.0f, Screen.Y + Size * 0.5f + 3.0f, 34.0f * HPFrac, 3.0f);
		}
	}
}

void ASocietyHUD::DrawCityScreen()
{
	const ASocietyClientController* PC = Cast<ASocietyClientController>(GetOwningPlayerController());
	if (!PC) return;
	const FSocietyPlayerView& View = PC->GetLocalView();
	const USocietyRuleset* Ruleset = PC->GetClientRuleset();
	const FCityState* City = View.KnownCities.FindByPredicate([&](const FCityState& C) { return C.CityId == PC->GetSelectedCityId(); });
	if (!City || !Ruleset) return;

	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;

	// Top City Header Banner
	DrawTex(TEXT("UI_CityBanner"), (Canvas->SizeX - 460.0f) * 0.5f, 52.0f, 460.0f, 54.0f);
	DrawText(FString::Printf(TEXT("%s   (Population %d  |  HP %d/%d)"), *City->Name, City->Population, City->Health, City->MaxHealth),
		CivGold, (Canvas->SizeX - 360.0f) * 0.5f, 68.0f, Font, 1.05f);

	// Left Production & Gold Purchase Panel
	const float PX = 16.0f, PY = 56.0f, PW = 366.0f, PH = Canvas->SizeY - 120.0f;
	DrawTex(TEXT("UI_ArtDecoPanel"), PX, PY, PW, PH);
	// Dark obsidian header backing for crisp yield & section contrast
	DrawRect(FLinearColor(0.05f, 0.07f, 0.10f, 0.92f), PX + 10.0f, PY + 10.0f, PW - 20.0f, 62.0f);

	// City Yields Strip
	DrawText(FString::Printf(TEXT("Food %+d   Prod %+d   Gold %+d   Sci %+d   Cult %+d"),
		City->CachedYields.Food, City->CachedYields.Production, City->CachedYields.Gold,
		City->CachedYields.Science, City->CachedYields.Culture),
		CivIvory, PX + 18.0f, PY + 18.0f, Font, 0.85f);

	DrawText(TEXT("CHOOSE PRODUCTION (Click to Build | $ Buy)"), CivGold, PX + 18.0f, PY + 46.0f, Font, 0.86f);

	float Y = PY + 76.0f;
	const int32 ProdRate = FMath::Max(1, City->CachedYields.Production);

	// Units unlocked
	for (const TPair<FName, FUnitDef>& Pair : Ruleset->GetAllUnits())
	{
		const FUnitDef& U = Pair.Value;
		if (!U.CivilizationRestriction.IsNone() && U.CivilizationRestriction != View.SelfPlayer.CivilizationId) continue;
		if (!U.PrereqTech.IsNone() && !View.SelfPlayer.UnlockedTechs.Contains(U.PrereqTech)) continue;
		if (Y > PY + PH - 90.0f) break;

		const int32 Turns = FMath::Max(1, FMath::CeilToInt(static_cast<float>(U.ProductionCostQuick) / ProdRate));
		const int32 GoldCost = U.ProductionCostQuick * 4;
		DrawTexturedButton(TEXT("CITY_PROD"), FString::Printf(TEXT("[Unit] %s (%dT)"), *U.DisplayName, Turns),
			TEXT("UI_Btn_DarkDeco"), PX + 16.0f, Y, 240.0f, 32.0f, U.Id, City->CityId, EProductionKind::Unit);
		DrawTexturedButton(TEXT("CITY_BUY"), FString::Printf(TEXT("$%d"), GoldCost),
			View.SelfPlayer.Gold >= GoldCost ? TEXT("UI_Btn_NextTurn_Gold") : TEXT("UI_Btn_DarkDeco"),
			PX + 262.0f, Y, 82.0f, 32.0f, U.Id, City->CityId, EProductionKind::Unit);
		Y += 36.0f;
	}

	// Buildings unlocked
	for (const TPair<FName, FBuildingDef>& Pair : Ruleset->GetAllBuildings())
	{
		const FBuildingDef& B = Pair.Value;
		if (B.Id == TEXT("BLDG_PALACE") || City->Buildings.Contains(B.Id)) continue;
		if (!B.CivilizationRestriction.IsNone() && B.CivilizationRestriction != View.SelfPlayer.CivilizationId) continue;
		if (!B.PrereqTech.IsNone() && !View.SelfPlayer.UnlockedTechs.Contains(B.PrereqTech)) continue;
		if (Y > PY + PH - 52.0f) break;

		const int32 Turns = FMath::Max(1, FMath::CeilToInt(static_cast<float>(B.ProductionCostQuick) / ProdRate));
		const int32 GoldCost = B.ProductionCostQuick * 4;
		DrawTexturedButton(TEXT("CITY_PROD"), FString::Printf(TEXT("%s (%dT)"), *B.DisplayName, Turns),
			TEXT("UI_Btn_DarkDeco"), PX + 16.0f, Y, 240.0f, 32.0f, B.Id, City->CityId, B.bIsWorldWonder ? EProductionKind::Wonder : EProductionKind::Building);
		if (!B.bIsWorldWonder)
		{
			DrawTexturedButton(TEXT("CITY_BUY"), FString::Printf(TEXT("$%d"), GoldCost),
				View.SelfPlayer.Gold >= GoldCost ? TEXT("UI_Btn_NextTurn_Gold") : TEXT("UI_Btn_DarkDeco"),
				PX + 262.0f, Y, 82.0f, 32.0f, B.Id, City->CityId, EProductionKind::Building);
		}
		Y += 36.0f;
	}

	// Return to Map button (bottom center)
	DrawTexturedButton(TEXT("CLOSE_SCREEN"), TEXT("RETURN TO MAP"), TEXT("UI_Btn_NextTurn_Gold"), (Canvas->SizeX - 240.0f) * 0.5f, Canvas->SizeY - 64.0f, 240.0f, 44.0f);
}

void ASocietyHUD::DrawTechTreeScreen()
{
	const ASocietyClientController* PC = Cast<ASocietyClientController>(GetOwningPlayerController());
	if (!PC || !PC->GetClientRuleset()) return;
	const FSocietyPlayerView& View = PC->GetLocalView();
	const USocietyRuleset* Ruleset = PC->GetClientRuleset();
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;

	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.72f), 0.0f, 38.0f, Canvas->SizeX, Canvas->SizeY - 38.0f);
	const float M = 36.0f;
	const float W = Canvas->SizeX - M * 2.0f, H = Canvas->SizeY - 108.0f;
	DrawTex(TEXT("UI_ArtDecoPanel"), M, 54.0f, W, H);
	DrawText(TEXT("TECHNOLOGY TREE  —  ANCIENT & CLASSICAL ERAS (LEKMOD v35.4)"), CivGold, M + 26.0f, 70.0f, Font, 1.05f);

	const float ColW = (W - 60.0f) / 5.0f;
	const float RowH = (H - 120.0f) / 9.0f;

	for (const TPair<FName, FTechDef>& Pair : Ruleset->GetAllTechs())
	{
		const FTechDef& T = Pair.Value;
		const float TX = M + 28.0f + T.GridX * ColW;
		const float TY = 114.0f + T.GridY * RowH;
		const bool bUnlocked = View.SelfPlayer.UnlockedTechs.Contains(T.Id);
		const bool bResearching = (View.SelfPlayer.CurrentResearchTech == T.Id);
		const FName Bg = bUnlocked ? TEXT("UI_Btn_NextTurn_Gold") : (bResearching ? TEXT("UI_Btn_NextTurn_Blue") : TEXT("UI_Btn_DarkDeco"));
		const FString Label = bUnlocked ? FString::Printf(TEXT("[Done] %s"), *T.DisplayName) : FString::Printf(TEXT("%s (%d)"), *T.DisplayName, T.CostQuick);
		DrawTexturedButton(TEXT("PICK_TECH"), Label, Bg, TX, TY, ColW - 18.0f, FMath::Max(34.0f, RowH - 10.0f), T.Id);
	}

	DrawTexturedButton(TEXT("CLOSE_SCREEN"), TEXT("CLOSE TECH TREE"), TEXT("UI_Btn_NextTurn_Gold"), (Canvas->SizeX - 240.0f) * 0.5f, Canvas->SizeY - 58.0f, 240.0f, 40.0f);
}

void ASocietyHUD::DrawSocialPoliciesScreen()
{
	const ASocietyClientController* PC = Cast<ASocietyClientController>(GetOwningPlayerController());
	if (!PC) return;
	const FPlayerStateSim& Self = PC->GetLocalView().SelfPlayer;
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;

	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.72f), 0.0f, 38.0f, Canvas->SizeX, Canvas->SizeY - 38.0f);
	const float W = 940.0f, H = 480.0f;
	const float X = (Canvas->SizeX - W) * 0.5f, Y = (Canvas->SizeY - H) * 0.5f;
	DrawTex(TEXT("UI_ArtDecoPanel"), X, Y, W, H);
	DrawText(FString::Printf(TEXT("SOCIAL POLICIES  —  Culture: %d / %d Needed"), Self.Culture, Self.NextPolicyCultureCost), CivGold, X + 28.0f, Y + 22.0f, Font, 1.05f);

	struct FPolCard { FName Id; const TCHAR* Name; const TCHAR* Desc; };
	const FPolCard Cards[] = {
		{ TEXT("POLICY_TRADITION"), TEXT("Tradition"), TEXT("+3 Culture in Capital & faster border growth.") },
		{ TEXT("POLICY_LIBERTY"),   TEXT("Liberty"),   TEXT("+1 Production in every City for rapid expansion.") },
		{ TEXT("POLICY_HONOR"),     TEXT("Honor"),     TEXT("+33% Combat vs Barbarians & Culture from kills.") },
		{ TEXT("POLICY_PIETY"),     TEXT("Piety"),     TEXT("+1 Faith per City & faster Shrines/Temples.") }
	};

	float CX = X + 28.0f;
	for (const FPolCard& C : Cards)
	{
		const bool bAdopted = Self.AdoptedPolicies.Contains(C.Id);
		DrawTex(TEXT("UI_ArtDecoPanel"), CX, Y + 72.0f, 210.0f, 310.0f);
		DrawText(C.Name, CivGold, CX + 18.0f, Y + 92.0f, Font, 1.05f);
		DrawText(C.Desc, CivIvory, CX + 18.0f, Y + 132.0f, Font, 0.82f);
		DrawTexturedButton(TEXT("ADOPT_POLICY"), bAdopted ? TEXT("ADOPTED") : TEXT("ADOPT"),
			bAdopted ? TEXT("UI_Btn_NextTurn_Blue") : (Self.Culture >= Self.NextPolicyCultureCost ? TEXT("UI_Btn_NextTurn_Gold") : TEXT("UI_Btn_DarkDeco")),
			CX + 20.0f, Y + 324.0f, 170.0f, 38.0f, C.Id);
		CX += 224.0f;
	}

	DrawTexturedButton(TEXT("CLOSE_SCREEN"), TEXT("CLOSE"), TEXT("UI_Btn_NextTurn_Gold"), (Canvas->SizeX - 200.0f) * 0.5f, Y + H - 56.0f, 200.0f, 40.0f);
}

void ASocietyHUD::DrawDiplomacyScreen()
{
	const ASocietyClientController* PC = Cast<ASocietyClientController>(GetOwningPlayerController());
	const ASocietyGameState* GS = GetWorld() ? GetWorld()->GetGameState<ASocietyGameState>() : nullptr;
	if (!PC || !GS) return;
	const FPlayerStateSim& Self = PC->GetLocalView().SelfPlayer;
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;

	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.72f), 0.0f, 38.0f, Canvas->SizeX, Canvas->SizeY - 38.0f);
	const float W = 640.0f, H = 440.0f;
	const float X = (Canvas->SizeX - W) * 0.5f, Y = (Canvas->SizeY - H) * 0.5f;
	DrawTex(TEXT("UI_ArtDecoPanel"), X, Y, W, H);
	DrawText(TEXT("DIPLOMACY & WORLD SCOREBOARD"), CivGold, X + 28.0f, Y + 22.0f, Font, 1.05f);

	float RY = Y + 68.0f;
	for (const FNetPlayerSummary& Sum : GS->PlayerSummaries)
	{
		const bool bSelf = (Sum.PlayerId == Self.PlayerId);
		const bool bAtWar = Self.AtWarWithPlayers.Contains(Sum.PlayerId);
		DrawText(FString::Printf(TEXT("P%d  %s   |   Score: %d   |   %s"),
			Sum.PlayerId + 1, *Sum.CivilizationId.ToString().Replace(TEXT("CIV_"), TEXT("")),
			Sum.Score, Sum.bConnected ? TEXT("HUMAN") : TEXT("AI")),
			bSelf ? CivGold : CivIvory, X + 28.0f, RY + 8.0f, Font, 0.94f);
		if (!bSelf)
		{
			DrawTexturedButton(bAtWar ? TEXT("MAKE_PEACE") : TEXT("DECLARE_WAR"),
				bAtWar ? TEXT("Make Peace") : TEXT("Declare War"),
				bAtWar ? TEXT("UI_Btn_NextTurn_Blue") : TEXT("UI_Btn_DarkDeco"),
				X + W - 178.0f, RY, 150.0f, 34.0f, NAME_None, Sum.PlayerId);
		}
		RY += 46.0f;
	}
	DrawTexturedButton(TEXT("CLOSE_SCREEN"), TEXT("CLOSE"), TEXT("UI_Btn_NextTurn_Gold"), (Canvas->SizeX - 200.0f) * 0.5f, Y + H - 56.0f, 200.0f, 40.0f);
}

void ASocietyHUD::DrawMainMenuScreen()
{
	const ASocietyClientController* PC = Cast<ASocietyClientController>(GetOwningPlayerController());
	if (!PC) return;

	const float W = 540.0f, H = 560.0f;
	const float X = (Canvas->SizeX - W) * 0.5f, Y = (Canvas->SizeY - H) * 0.5f;
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.72f), 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);
	DrawTex(TEXT("UI_ArtDecoPanel"), X, Y, W, H);

	UFont* Lg = GEngine ? GEngine->GetLargeFont() : nullptr;
	UFont* Sm = GEngine ? GEngine->GetSmallFont() : nullptr;
	DrawText(TEXT("SOCIETY V  —  GAME & LOBBY SETUP"), CivGold, X + 84.0f, Y + 20.0f, Lg, 1.05f);
	DrawText(TEXT("Civilization V + Lekmod v35.4  |  Authoritative Server Netcode"), CivMuted, X + 92.0f, Y + 52.0f, Sm, 0.92f);

	float RY = Y + 82.0f;
	DrawTexturedButton(TEXT("CLOSE_SCREEN"), TEXT("Resume Current Match"), TEXT("UI_Btn_NextTurn_Gold"), X + 40.0f, RY, W - 80.0f, 40.0f); RY += 50.0f;

	// Lekmod v35.4 Match Setup Selectors
	DrawTexturedButton(TEXT("CYCLE_CIV"), FString::Printf(TEXT("Civilization:  %s"), *PC->GetLobbyCivId().ToString().Replace(TEXT("CIV_"), TEXT(""))),
		TEXT("UI_Btn_DarkDeco"), X + 40.0f, RY, W - 80.0f, 34.0f); RY += 40.0f;
	DrawTexturedButton(TEXT("CYCLE_MAP"), FString::Printf(TEXT("Map Size:  %s"), *PC->GetLobbyMapSizeLabel()),
		TEXT("UI_Btn_DarkDeco"), X + 40.0f, RY, W - 80.0f, 34.0f); RY += 40.0f;
	DrawTexturedButton(TEXT("CYCLE_TURNMODE"), FString::Printf(TEXT("Turn Mode:  %s"), *PC->GetLobbyTurnModeLabel()),
		TEXT("UI_Btn_DarkDeco"), X + 40.0f, RY, W - 80.0f, 34.0f); RY += 40.0f;
	DrawTexturedButton(TEXT("TOGGLE_NODESTRUCT"), FString::Printf(TEXT("Lekmod No Destructive Recapture:  %s"), PC->GetLobbyNoDestructiveRecapture() ? TEXT("ON") : TEXT("OFF")),
		TEXT("UI_Btn_DarkDeco"), X + 40.0f, RY, W - 80.0f, 34.0f); RY += 40.0f;
	DrawTexturedButton(TEXT("TOGGLE_RANDACT"), FString::Printf(TEXT("Lekmod Randomized Activation Order:  %s"), PC->GetLobbyRandomActivation() ? TEXT("ON") : TEXT("OFF")),
		TEXT("UI_Btn_DarkDeco"), X + 40.0f, RY, W - 80.0f, 34.0f); RY += 48.0f;

	// Launch / Host / Join Multiplayer Controls
	DrawTexturedButton(TEXT("NEW_SP"), TEXT("Start Singleplayer Match"), TEXT("UI_Btn_NextTurn_Gold"), X + 40.0f, RY, (W - 92.0f) * 0.5f, 42.0f);
	DrawTexturedButton(TEXT("HOST_MP"), TEXT("Host MP Listen Server"), TEXT("UI_Btn_NextTurn_Blue"), X + 52.0f + (W - 92.0f) * 0.5f, RY, (W - 92.0f) * 0.5f, 42.0f);
	RY += 52.0f;

	DrawTexturedButton(TEXT("CYCLE_IP"), FString::Printf(TEXT("Server IP: %s"), *PC->GetJoinHostIP()), TEXT("UI_Btn_DarkDeco"), X + 40.0f, RY, 240.0f, 40.0f);
	DrawTexturedButton(TEXT("JOIN_MP"), TEXT("Join Multiplayer"), TEXT("UI_Btn_NextTurn_Blue"), X + 292.0f, RY, W - 332.0f, 40.0f);
}

void ASocietyHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas) return;

	ClickTargets.Reset();
	MinimapRect = FBox2D(ForceInit);

	const ASocietyClientController* PC = Cast<ASocietyClientController>(GetOwningPlayerController());
	if (!PC) return;

	DrawWorldCityBanners();
	DrawWorldUnitFlags();
	DrawTopYieldBar();
	DrawTopLeftTechMedallion();
	DrawBottomLeftUnitPanel();
	DrawBottomRightMinimapAndTurnButton();
	DrawHoveredTileTooltip();
	DrawCombatPreviewCard();
	DrawNotifications();

	switch (PC->GetActiveScreen())
	{
	case ESocietyActiveScreen::CityScreen:     DrawCityScreen(); break;
	case ESocietyActiveScreen::TechTree:       DrawTechTreeScreen(); break;
	case ESocietyActiveScreen::SocialPolicies: DrawSocialPoliciesScreen(); break;
	case ESocietyActiveScreen::Diplomacy:      DrawDiplomacyScreen(); break;
	case ESocietyActiveScreen::MainMenu:       DrawMainMenuScreen(); break;
	default: break;
	}
}

bool ASocietyHUD::HandleLeftClick(float MouseX, float MouseY)
{
	ASocietyClientController* PC = Cast<ASocietyClientController>(GetOwningPlayerController());
	if (!PC) return false;

	for (int32 i = ClickTargets.Num() - 1; i >= 0; --i)
	{
		const FHUDClickTarget& T = ClickTargets[i];
		if (!T.Contains(MouseX, MouseY)) continue;

		if (T.ActionId == TEXT("NEXT_PROMPT"))       PC->TriggerEndTurnOrNextPrompt();
		else if (T.ActionId == TEXT("FOUND_CITY"))   PC->TriggerFoundCity();
		else if (T.ActionId == TEXT("BUILD_FARM"))   PC->TriggerBuildImprovement();
		else if (T.ActionId == TEXT("FORTIFY"))      PC->TriggerFortify();
		else if (T.ActionId == TEXT("SKIP"))         PC->TriggerSkipUnit();
		else if (T.ActionId == TEXT("GRID"))         PC->TriggerToggleHexGrid();
		else if (T.ActionId == TEXT("OPEN_TECH"))    PC->SetActiveScreen(ESocietyActiveScreen::TechTree);
		else if (T.ActionId == TEXT("OPEN_POLICY"))  PC->SetActiveScreen(ESocietyActiveScreen::SocialPolicies);
		else if (T.ActionId == TEXT("OPEN_DIPLO"))   PC->SetActiveScreen(ESocietyActiveScreen::Diplomacy);
		else if (T.ActionId == TEXT("OPEN_MENU"))    PC->SetActiveScreen(ESocietyActiveScreen::MainMenu);
		else if (T.ActionId == TEXT("CLOSE_SCREEN")) PC->SetActiveScreen(ESocietyActiveScreen::WorldMap);
		else if (T.ActionId == TEXT("OPEN_CITY"))    PC->OpenCityScreen(T.PayloadInt);
		else if (T.ActionId == TEXT("PICK_TECH"))    PC->TriggerSelectResearch(T.PayloadName);
		else if (T.ActionId == TEXT("CITY_PROD"))    PC->TriggerSetCityProduction(T.PayloadInt, T.ProdKind, T.PayloadName);
		else if (T.ActionId == TEXT("CITY_BUY"))     PC->TriggerPurchaseWithGold(T.PayloadInt, T.ProdKind, T.PayloadName);
		else if (T.ActionId == TEXT("ADOPT_POLICY")) PC->TriggerAdoptPolicy(T.PayloadName);
		else if (T.ActionId == TEXT("DECLARE_WAR"))  PC->TriggerDeclareWar(T.PayloadInt);
		else if (T.ActionId == TEXT("MAKE_PEACE"))   PC->TriggerOfferPeace(T.PayloadInt);
		else if (T.ActionId == TEXT("CYCLE_CIV"))         PC->CycleLobbyCiv();
		else if (T.ActionId == TEXT("CYCLE_MAP"))         PC->CycleLobbyMapSize();
		else if (T.ActionId == TEXT("CYCLE_TURNMODE"))    PC->CycleLobbyTurnMode();
		else if (T.ActionId == TEXT("TOGGLE_NODESTRUCT")) PC->ToggleLobbyNoDestructiveRecapture();
		else if (T.ActionId == TEXT("TOGGLE_RANDACT"))    PC->ToggleLobbyRandomActivation();
		else if (T.ActionId == TEXT("CYCLE_IP"))          PC->CycleJoinHostPreset();
		else if (T.ActionId == TEXT("NEW_SP"))            PC->StartNewSingleplayerGame();
		else if (T.ActionId == TEXT("HOST_MP"))           PC->HostMultiplayerListenGame();
		else if (T.ActionId == TEXT("JOIN_MP"))           PC->JoinMultiplayerServer();
		return true;
	}

	if (PC->GetActiveScreen() == ESocietyActiveScreen::WorldMap && MinimapRect.bIsValid && MinimapRect.IsInside(FVector2D(MouseX, MouseY)))
	{
		const FSocietyPlayerView& View = PC->GetLocalView();
		if (View.MapWidth > 0 && View.MapHeight > 0)
		{
			const FVector2D Sz = MinimapRect.GetSize();
			const float NX = FMath::Clamp((MouseX - MinimapRect.Min.X) / FMath::Max(1.0f, Sz.X), 0.0f, 0.999f);
			const float NY = FMath::Clamp((MouseY - MinimapRect.Min.Y) / FMath::Max(1.0f, Sz.Y), 0.0f, 0.999f);
			PC->FocusCameraOnHex(FHexCoord(FMath::FloorToInt(NX * View.MapWidth), (View.MapHeight - 1) - FMath::FloorToInt(NY * View.MapHeight)));
			return true;
		}
	}

	return PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap;
}
