#include "UI/SSocietyCivHUD.h"
#include "Net/SocietyGameState.h"
#include "Player/SocietyClientController.h"
#include "Rendering/SocietyHexMapActor.h"
#include "Ruleset/SocietyRuleset.h"
#include "Simulation/SocietySimulation.h"
#include "Engine/Engine.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace CivUI
{
	// Authentic Sid Meier's Civilization V (BNW) Deep Obsidian & Brushed Gold Palette (exact sRGB -> Linear!)
	const FLinearColor GlassDark     = FLinearColor::FromSRGBColor(FColor( 12,  18,  26, 236));
	const FLinearColor GlassMid      = FLinearColor::FromSRGBColor(FColor( 20,  29,  42, 240));
	const FLinearColor GlassSubtle   = FLinearColor::FromSRGBColor(FColor( 14,  21,  30, 218));
	const FLinearColor GoldTrim      = FLinearColor::FromSRGBColor(FColor(196, 164,  92, 245));
	const FLinearColor GoldMuted     = FLinearColor::FromSRGBColor(FColor(142, 118,  66, 185));
	const FLinearColor GoldBright    = FLinearColor::FromSRGBColor(FColor(242, 212, 122, 255));
	const FLinearColor IvoryText     = FLinearColor::FromSRGBColor(FColor(242, 235, 218, 255));
	const FLinearColor MutedText     = FLinearColor::FromSRGBColor(FColor(172, 166, 152, 255));
	const FLinearColor ScienceCyan   = FLinearColor::FromSRGBColor(FColor( 92, 208, 248, 255));
	const FLinearColor GoldYieldCol  = FLinearColor::FromSRGBColor(FColor(246, 208,  78, 255));
	const FLinearColor FoodGreen     = FLinearColor::FromSRGBColor(FColor(118, 214,  94, 255));
	const FLinearColor ProdAmber     = FLinearColor::FromSRGBColor(FColor(238, 152,  62, 255));
	const FLinearColor CultureViolet = FLinearColor::FromSRGBColor(FColor(210, 132, 244, 255));
	const FLinearColor FaithWhite    = FLinearColor::FromSRGBColor(FColor(236, 242, 252, 255));
	const FLinearColor DangerRed     = FLinearColor::FromSRGBColor(FColor(232,  84,  74, 255));
	const FLinearColor BtnDarkFill   = FLinearColor::FromSRGBColor(FColor( 20,  30,  44, 242));
	const FLinearColor BtnGoldFill   = FLinearColor::FromSRGBColor(FColor(146, 112,  42, 246));
	const FLinearColor BtnBlueFill   = FLinearColor::FromSRGBColor(FColor( 24,  78, 118, 246));
	const FLinearColor ParchmentDark = FLinearColor::FromSRGBColor(FColor( 48,  43,  34, 255));
	const FLinearColor ShadowCol     = FLinearColor::FromSRGBColor(FColor(  0,   0,   0, 220));
}

void SSocietyCivHUD::InitBrushesAndFonts()
{
	BrushTopBar         = FSlateRoundedBoxBrush(CivUI::GlassDark, 0.0f, CivUI::GoldTrim, 1.0f);
	BrushGlassPanel     = FSlateRoundedBoxBrush(CivUI::GlassDark, 4.0f, CivUI::GoldTrim, 1.25f);
	BrushGlassSubtle    = FSlateRoundedBoxBrush(CivUI::GlassSubtle, 3.0f, CivUI::GoldMuted, 1.0f);
	BrushMedallionRing  = FSlateRoundedBoxBrush(FLinearColor::FromSRGBColor(FColor(14, 22, 32, 248)), 48.0f, CivUI::GoldTrim, 2.2f);
	BrushMedallionInner = FSlateRoundedBoxBrush(FLinearColor::FromSRGBColor(FColor(24, 36, 52, 255)), 40.0f, CivUI::GoldMuted, 1.0f);
	BrushActionCircle   = FSlateRoundedBoxBrush(CivUI::BtnDarkFill, 22.0f, CivUI::GoldTrim, 1.35f);
	BrushBtnDark        = FSlateRoundedBoxBrush(CivUI::BtnDarkFill, 3.0f, CivUI::GoldMuted, 1.0f);
	BrushBtnGold        = FSlateRoundedBoxBrush(CivUI::BtnGoldFill, 14.0f, CivUI::GoldBright, 1.5f);
	BrushBtnBlue        = FSlateRoundedBoxBrush(CivUI::BtnBlueFill, 14.0f, CivUI::ScienceCyan, 1.5f);
	BrushCityBanner     = FSlateRoundedBoxBrush(FLinearColor::White, 15.0f, CivUI::GoldTrim, 1.25f);
	BrushPopCircle      = FSlateRoundedBoxBrush(FLinearColor::White, 16.0f, CivUI::GoldBright, 1.35f);
	BrushUnitFlagCircle = FSlateRoundedBoxBrush(FLinearColor::White, 14.0f, CivUI::GoldBright, 1.4f);
	BrushUnitFlagSquare = FSlateRoundedBoxBrush(FLinearColor::White, 4.0f, CivUI::GoldBright, 1.4f);
	BrushDefenseBadge   = FSlateRoundedBoxBrush(FLinearColor::White, 6.0f, CivUI::GoldTrim, 1.0f);
	BrushParchmentBg    = FSlateRoundedBoxBrush(CivUI::ParchmentDark, 2.0f, CivUI::GoldMuted, 1.0f);
	BrushTooltip        = FSlateRoundedBoxBrush(FLinearColor::FromSRGBColor(FColor(10, 15, 22, 242)), 4.0f, CivUI::GoldTrim, 1.0f);

	const FString FontDir = FPaths::ProjectContentDir() / TEXT("Fonts");
	const FString PalaBold    = FontDir / TEXT("palab.ttf");
	const FString ConstanBold = FontDir / TEXT("constanb.ttf");
	const FString CorbelReg   = FontDir / TEXT("corbel.ttf");

	const bool bHasFonts = FPaths::FileExists(PalaBold);
	if (bHasFonts)
	{
		FontSerifTitle = FSlateFontInfo(PalaBold, 16);
		FontSerifMed   = FSlateFontInfo(PalaBold, 12);
		FontSerifSmall = FSlateFontInfo(PalaBold, 10);
		FontYieldNum   = FSlateFontInfo(ConstanBold, 11);
		FontBody       = FSlateFontInfo(CorbelReg, 10);
		FontMicro      = FSlateFontInfo(CorbelReg, 9);
	}
	else
	{
		FontSerifTitle = FCoreStyle::GetDefaultFontStyle("Bold", 15);
		FontSerifMed   = FCoreStyle::GetDefaultFontStyle("Bold", 12);
		FontSerifSmall = FCoreStyle::GetDefaultFontStyle("Bold", 10);
		FontYieldNum   = FCoreStyle::GetDefaultFontStyle("Bold", 11);
		FontBody       = FCoreStyle::GetDefaultFontStyle("Regular", 10);
		FontMicro      = FCoreStyle::GetDefaultFontStyle("Regular", 9);
	}
}

void SSocietyCivHUD::Construct(const FArguments& InArgs)
{
	ControllerPtr = InArgs._Controller;
	InitBrushesAndFonts();

	ChildSlot
	[
		SAssignNew(RootOverlay, SOverlay)
	];

	RefreshFromController();
}

TSharedRef<SWidget> SSocietyCivHUD::MakeDecoButton(
	const FText& Label, const FSlateBrush* BgBrush, FLinearColor TextCol,
	TFunction<void()> OnClicked, float MinW, float Height, int32 FontSize)
{
	FSlateFontInfo BtnFont = (FontSize >= 12) ? FontSerifMed : FontSerifSmall;
	BtnFont.Size = FontSize;

	return SNew(SBox)
		.MinDesiredWidth(MinW)
		.HeightOverride(Height)
		[
			SNew(SButton)
			.ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
			.ContentPadding(FMargin(0))
			.OnClicked_Lambda([OnClicked]() { if (OnClicked) OnClicked(); return FReply::Handled(); })
			[
				SNew(SBorder)
				.BorderImage(BgBrush)
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				.Padding(FMargin(10, 2))
				[
					SNew(STextBlock)
					.Text(Label)
					.Font(BtnFont)
					.ColorAndOpacity(TextCol)
					.ShadowOffset(FVector2D(1, 1))
					.ShadowColorAndOpacity(CivUI::ShadowCol)
				]
			]
		];
}

TSharedRef<SWidget> SSocietyCivHUD::MakeCircularActionBtn(
	const FString& Glyph, const FString& TooltipStr, FLinearColor AccentCol, TFunction<void()> OnClicked)
{
	return SNew(SBox)
		.WidthOverride(38.0f)
		.HeightOverride(38.0f)
		[
			SNew(SButton)
			.ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
			.ContentPadding(FMargin(0))
			.ToolTipText(FText::FromString(TooltipStr))
			.OnClicked_Lambda([OnClicked]() { if (OnClicked) OnClicked(); return FReply::Handled(); })
			[
				SNew(SBorder)
				.BorderImage(&BrushActionCircle)
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(FText::FromString(Glyph))
					.Font(FontSerifSmall)
					.ColorAndOpacity(AccentCol)
					.ShadowOffset(FVector2D(1, 1))
					.ShadowColorAndOpacity(CivUI::ShadowCol)
				]
			]
		];
}

TSharedRef<SWidget> SSocietyCivHUD::MakeYieldBadge(const FString& Glyph, FLinearColor BadgeCol, const FString& ValueText, FLinearColor ValueCol)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 5, 0)
		[
			SNew(STextBlock)
			.Text(FText::FromString(Glyph))
			.Font(FontSerifSmall)
			.ColorAndOpacity(BadgeCol)
			.ShadowOffset(FVector2D(1, 1))
			.ShadowColorAndOpacity(CivUI::ShadowCol)
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 16, 0)
		[
			SNew(STextBlock)
			.Text(FText::FromString(ValueText))
			.Font(FontYieldNum)
			.ColorAndOpacity(ValueCol)
			.ShadowOffset(FVector2D(1, 1))
			.ShadowColorAndOpacity(CivUI::ShadowCol)
		];
}

TSharedRef<SWidget> SSocietyCivHUD::BuildTopBar()
{
	ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC) return SNullWidget::NullWidget;
	const FSocietyPlayerView& View = PC->GetLocalView();
	const FPlayerStateSim& Self = View.SelfPlayer;
	const ASocietyGameState* GS = PC->GetWorld() ? PC->GetWorld()->GetGameState<ASocietyGameState>() : nullptr;

	const FString YearStr = USocietySimulation::FormatCalendarYear(View.CurrentTurn);
	const FString TurnMeta = FString::Printf(TEXT("TURN %d   |   %s%s"),
		View.CurrentTurn, *YearStr,
		(GS && GS->TurnTimerRemaining > 0.0f) ? *FString::Printf(TEXT("   |   %.0fs"), GS->TurnTimerRemaining) : TEXT(""));

	return SNew(SBox)
		.HeightOverride(30.0f)
		[
			SNew(SBorder)
			.BorderImage(&BrushTopBar)
			.Padding(FMargin(14, 2, 10, 2))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					MakeYieldBadge(TEXT("SCI"), CivUI::ScienceCyan, FString::Printf(TEXT("+%d"), Self.LastTurnYields.Science), CivUI::ScienceCyan)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					MakeYieldBadge(TEXT("GOLD"), CivUI::GoldYieldCol, FString::Printf(TEXT("%d (%+d)"), Self.Gold, Self.LastTurnYields.Gold), CivUI::GoldYieldCol)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					MakeYieldBadge(TEXT("HAP"), Self.Happiness >= 0 ? CivUI::FoodGreen : CivUI::DangerRed,
						FString::Printf(TEXT("%d"), Self.Happiness), Self.Happiness >= 0 ? CivUI::FoodGreen : CivUI::DangerRed)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					MakeYieldBadge(TEXT("CUL"), CivUI::CultureViolet,
						FString::Printf(TEXT("%d/%d (+%d)"), Self.Culture, Self.NextPolicyCultureCost, Self.LastTurnYields.Culture), CivUI::CultureViolet)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					MakeYieldBadge(TEXT("FTH"), CivUI::FaithWhite,
						FString::Printf(TEXT("%d (+%d)"), Self.Faith, Self.LastTurnYields.Faith), CivUI::FaithWhite)
				]
				+ SHorizontalBox::Slot().FillWidth(1.0f)[ SNew(SSpacer) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 18, 0)
				[
					SNew(STextBlock)
					.Text(FText::FromString(TurnMeta))
					.Font(FontYieldNum)
					.ColorAndOpacity(CivUI::GoldBright)
					.ShadowOffset(FVector2D(1, 1))
					.ShadowColorAndOpacity(CivUI::ShadowCol)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(2, 0)
				[ MakeDecoButton(FText::FromString(TEXT("TECH")), &BrushBtnDark, CivUI::IvoryText, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::TechTree); }, 56, 22, 9) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(2, 0)
				[ MakeDecoButton(FText::FromString(TEXT("POLICIES")), &BrushBtnDark, CivUI::IvoryText, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::SocialPolicies); }, 72, 22, 9) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(2, 0)
				[ MakeDecoButton(FText::FromString(TEXT("DIPLO")), &BrushBtnDark, CivUI::IvoryText, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::Diplomacy); }, 58, 22, 9) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(2, 0)
				[ MakeDecoButton(FText::FromString(TEXT("MENU")), &BrushBtnDark, CivUI::GoldBright, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::MainMenu); }, 58, 22, 9) ]
			]
		];
}

TSharedRef<SWidget> SSocietyCivHUD::BuildTopLeftTechDock()
{
	ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC || PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap) return SNullWidget::NullWidget;
	const FPlayerStateSim& Self = PC->GetLocalView().SelfPlayer;
	const USocietyRuleset* Ruleset = PC->GetClientRuleset();

	FString TechTitle = TEXT("CHOOSE RESEARCH");
	FString TechSub = TEXT("Open Technology Tree");
	FString TechTag = TEXT("?");
	if (const FTechDef* Tech = (Ruleset && !Self.CurrentResearchTech.IsNone()) ? Ruleset->FindTech(Self.CurrentResearchTech) : nullptr)
	{
		const int32 SciPerTurn = FMath::Max(1, Self.LastTurnYields.Science);
		const int32 Rem = FMath::Max(1, Tech->CostQuick - Self.CurrentResearchProgress);
		const int32 Turns = FMath::CeilToInt(static_cast<float>(Rem) / SciPerTurn);
		TechTitle = Tech->DisplayName.ToUpper();
		TechSub = FString::Printf(TEXT("%d Turns  •  %d / %d Science"), Turns, Self.CurrentResearchProgress, Tech->CostQuick);
		TechTag = Tech->DisplayName.Left(2).ToUpper();
	}

	return SNew(SButton)
		.ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
		.ContentPadding(FMargin(0))
		.OnClicked_Lambda([PC]() { PC->SetActiveScreen(ESocietyActiveScreen::TechTree); return FReply::Handled(); })
		[
			SNew(SBox)
			.WidthOverride(288.0f)
			.HeightOverride(68.0f)
			[
				SNew(SBorder)
				.BorderImage(&BrushGlassPanel)
				.Padding(FMargin(8, 6))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 12, 0)
					[
						SNew(SBox).WidthOverride(52.0f).HeightOverride(52.0f)
						[
							SNew(SBorder)
							.BorderImage(&BrushMedallionRing)
							.HAlign(HAlign_Center).VAlign(VAlign_Center)
							[
								SNew(STextBlock)
								.Text(FText::FromString(TechTag))
								.Font(FontSerifTitle)
								.ColorAndOpacity(CivUI::ScienceCyan)
								.ShadowOffset(FVector2D(1, 1))
								.ShadowColorAndOpacity(CivUI::ShadowCol)
							]
						]
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock)
							.Text(FText::FromString(TechTitle))
							.Font(FontSerifMed)
							.ColorAndOpacity(CivUI::ScienceCyan)
							.ShadowOffset(FVector2D(1, 1))
							.ShadowColorAndOpacity(CivUI::ShadowCol)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 0)
						[
							SNew(STextBlock)
							.Text(FText::FromString(TechSub))
							.Font(FontBody)
							.ColorAndOpacity(CivUI::IvoryText)
						]
					]
				]
			]
		];
}

TSharedRef<SWidget> SSocietyCivHUD::BuildBottomLeftUnitDock()
{
	ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC || PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap || PC->GetSelectedUnitId() == INDEX_NONE)
		return SNullWidget::NullWidget;

	const FSocietyPlayerView& View = PC->GetLocalView();
	const USocietyRuleset* Ruleset = PC->GetClientRuleset();
	const FUnitState* U = View.VisibleUnits.FindByPredicate([&](const FUnitState& Item) { return Item.UnitId == PC->GetSelectedUnitId(); });
	if (!U) return SNullWidget::NullWidget;
	const FUnitDef* Def = Ruleset ? Ruleset->FindUnit(U->UnitDefId) : nullptr;

	const float MovesF = static_cast<float>(U->MovesRemaining60) / 60.0f;
	const float MaxF   = static_cast<float>(U->MaxMoves60) / 60.0f;
	const FString UnitTitle = (Def ? Def->DisplayName : U->UnitDefId.ToString()).ToUpper();
	const FString UnitStats = FString::Printf(TEXT("Moves  %.1f / %.1f     HP  %d / 100"), MovesF, MaxF, U->Health);
	const FString CombatStr = (Def && Def->CombatStrength > 0)
		? FString::Printf(TEXT("Combat Strength  %d%s"), Def->CombatStrength,
			Def->RangedStrength > 0 ? *FString::Printf(TEXT("   (Ranged %d)"), Def->RangedStrength) : TEXT(""))
		: TEXT("Civilian Unit");

	// Vertical Civ V circular action stack docked cleanly above the left medallion (zero floating text boxes!)
	TSharedRef<SVerticalBox> ActionStack = SNew(SVerticalBox);
	if (Def && Def->bCanFoundCity)
	{
		ActionStack->AddSlot().AutoHeight().Padding(0, 0, 0, 5)
		[ MakeCircularActionBtn(TEXT("CITY"), TEXT("Found City (B)"), CivUI::GoldBright, [PC]() { PC->TriggerFoundCity(); }) ];
	}
	else if (Def && Def->bCanBuildImprovements)
	{
		ActionStack->AddSlot().AutoHeight().Padding(0, 0, 0, 5)
		[ MakeCircularActionBtn(TEXT("FARM"), TEXT("Construct Farm (I)"), CivUI::FoodGreen, [PC]() { PC->TriggerBuildImprovement(); }) ];
	}
	ActionStack->AddSlot().AutoHeight().Padding(0, 0, 0, 5)
	[ MakeCircularActionBtn(TEXT("DEF"), TEXT("Fortify Until Healed (F)"), CivUI::ScienceCyan, [PC]() { PC->TriggerFortify(); }) ];
	ActionStack->AddSlot().AutoHeight().Padding(0, 0, 0, 8)
	[ MakeCircularActionBtn(TEXT("SKIP"), TEXT("Skip Turn (Space)"), CivUI::IvoryText, [PC]() { PC->TriggerSkipUnit(); }) ];

	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(14, 0, 0, 0)
		[ ActionStack ]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBox)
			.WidthOverride(318.0f)
			.HeightOverride(82.0f)
			[
				SNew(SBorder)
				.BorderImage(&BrushGlassPanel)
				.Padding(FMargin(10, 8))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 12, 0)
					[
						SNew(SBox).WidthOverride(62.0f).HeightOverride(62.0f)
						[
							SNew(SBorder)
							.BorderImage(&BrushMedallionRing)
							.HAlign(HAlign_Center).VAlign(VAlign_Center)
							[
								SNew(STextBlock)
								.Text(FText::FromString(UnitTitle.Left(2)))
								.Font(FontSerifTitle)
								.ColorAndOpacity(CivUI::GoldBright)
								.ShadowOffset(FVector2D(1, 1))
								.ShadowColorAndOpacity(CivUI::ShadowCol)
							]
						]
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock)
							.Text(FText::FromString(UnitTitle))
							.Font(FontSerifMed)
							.ColorAndOpacity(CivUI::GoldBright)
							.ShadowOffset(FVector2D(1, 1))
							.ShadowColorAndOpacity(CivUI::ShadowCol)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 0)
						[
							SNew(STextBlock)
							.Text(FText::FromString(UnitStats))
							.Font(FontBody)
							.ColorAndOpacity(CivUI::IvoryText)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 0)
						[
							SNew(STextBlock)
							.Text(FText::FromString(CombatStr))
							.Font(FontMicro)
							.ColorAndOpacity(CivUI::ScienceCyan)
						]
					]
				]
			]
		];
}

TSharedRef<SWidget> SSocietyCivHUD::BuildBottomRightMinimapDock()
{
	ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC || PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap) return SNullWidget::NullWidget;

	const FSocietyPlayerView& View = PC->GetLocalView();
	FString TurnLabel = TEXT("NEXT TURN");
	const FSlateBrush* TurnBrush = &BrushBtnGold;
	FLinearColor TurnCol = CivUI::IvoryText;

	if (View.SelfPlayer.bTurnReady)
	{
		TurnLabel = TEXT("WAITING FOR PLAYERS...");
		TurnBrush = &BrushBtnDark;
		TurnCol = CivUI::MutedText;
	}
	else if (View.SelfPlayer.CurrentResearchTech.IsNone() && View.KnownCities.ContainsByPredicate([&](const FCityState& C) { return C.OwnerPlayerId == View.ViewerPlayerId; }))
	{
		TurnLabel = TEXT("CHOOSE RESEARCH");
		TurnBrush = &BrushBtnBlue;
	}
	else if (View.KnownCities.ContainsByPredicate([&](const FCityState& C) { return C.OwnerPlayerId == View.ViewerPlayerId && C.CurrentProductionId.IsNone(); }))
	{
		TurnLabel = TEXT("CHOOSE PRODUCTION");
		TurnBrush = &BrushBtnGold;
	}

	return SNew(SVerticalBox)
		// Dynamic Civ V curved Turn Prompt button docked flush above minimap
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0, 0, 0, 6)
		[
			MakeDecoButton(FText::FromString(TurnLabel), TurnBrush, TurnCol, [PC]() { PC->TriggerEndTurnOrNextPrompt(); }, 268.0f, 36.0f, 12)
		]
		// Minimap tray + Civ V vertical map option toggles on left rim
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(0, 0, 6, 4)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 5)
				[ MakeCircularActionBtn(TEXT("HEX"), TEXT("Toggle Hex Grid (G)"), CivUI::GoldBright, [PC]() { PC->TriggerToggleHexGrid(); }) ]
				+ SVerticalBox::Slot().AutoHeight()
				[ MakeCircularActionBtn(TEXT("CAM"), TEXT("Center Camera on Capital"), CivUI::IvoryText, [PC]() {
					for (const FCityState& C : PC->GetLocalView().KnownCities)
					{
						if (C.OwnerPlayerId == PC->GetLocalView().ViewerPlayerId) { PC->FocusCameraOnHex(C.Coord); break; }
					}
				}) ]
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox)
				.WidthOverride(268.0f)
				.HeightOverride(172.0f)
				[
					SNew(SBorder)
					.BorderImage(&BrushGlassPanel)
					.Padding(FMargin(6))
					[
						SNew(SBorder)
						.BorderImage(&BrushParchmentBg)
					]
				]
			]
		];
}

TSharedRef<SWidget> SSocietyCivHUD::BuildRightNotifications()
{
	ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC || PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap) return SNullWidget::NullWidget;
	const TArray<FString>& Notes = PC->GetLocalView().SelfPlayer.RecentNotifications;
	if (Notes.Num() == 0) return SNullWidget::NullWidget;

	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	for (int32 i = Notes.Num() - 1; i >= FMath::Max(0, Notes.Num() - 3); --i)
	{
		Box->AddSlot().AutoHeight().Padding(0, 0, 0, 4)
		[
			SNew(SBorder)
			.BorderImage(&BrushGlassSubtle)
			.Padding(FMargin(12, 4))
			[
				SNew(STextBlock)
				.Text(FText::FromString(Notes[i]))
				.Font(FontBody)
				.ColorAndOpacity(CivUI::IvoryText)
			]
		];
	}
	return Box;
}

TSharedRef<SWidget> SSocietyCivHUD::BuildHoveredTileTooltip()
{
	ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC || PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap || !PC->HasHoveredHex())
		return SNullWidget::NullWidget;

	const FPlayerViewTile* Tile = PC->GetLocalView().GetTile(PC->GetHoveredHex());
	if (!Tile || Tile->Visibility == ETileVisibility::Unexplored) return SNullWidget::NullWidget;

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

	FString Desc = TerrainName(Tile->Terrain);
	if (Tile->Elevation == EPlotElevation::Hill) Desc += TEXT(" Hills");
	else if (Tile->Elevation == EPlotElevation::Mountain) Desc = TEXT("Mountain");
	if (Tile->Feature == EFeatureType::Forest) Desc += TEXT(", Forest");
	else if (Tile->Feature == EFeatureType::Jungle) Desc += TEXT(", Jungle");
	else if (Tile->Feature == EFeatureType::Marsh) Desc += TEXT(", Marsh");
	else if (Tile->Feature == EFeatureType::Oasis) Desc += TEXT(", Oasis");
	if (Tile->RiverEdgeMask != 0) Desc += TEXT(" (River)");

	const FYieldBundle Y = PC->EvaluateLocalTileYield(*Tile);
	FString YieldStr;
	if (Y.Food > 0)       YieldStr += FString::Printf(TEXT("Food %d   "), Y.Food);
	if (Y.Production > 0) YieldStr += FString::Printf(TEXT("Prod %d   "), Y.Production);
	if (Y.Gold > 0)       YieldStr += FString::Printf(TEXT("Gold %d"), Y.Gold);

	FString Sub;
	if (!Tile->ResourceId.IsNone()) Sub += FString::Printf(TEXT("Resource: %s   "), *Tile->ResourceId.ToString().Replace(TEXT("RES_"), TEXT("")));
	if (Tile->bHasAncientRuin) Sub += TEXT("Ancient Ruins   ");
	if (Tile->bHasBarbarianCamp) Sub += TEXT("Barbarian Encampment   ");
	if (Sub.IsEmpty()) Sub = FString::Printf(TEXT("Coordinates (%d, %d)"), Tile->Coord.X, Tile->Coord.Y);

	return SNew(SBox)
		.MinDesiredWidth(220.0f)
		[
			SNew(SBorder)
			.BorderImage(&BrushTooltip)
			.Padding(FMargin(10, 6))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[ SNew(STextBlock).Text(FText::FromString(Desc)).Font(FontSerifSmall).ColorAndOpacity(CivUI::GoldBright) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 0)
				[ SNew(STextBlock).Text(FText::FromString(YieldStr)).Font(FontBody).ColorAndOpacity(CivUI::FoodGreen) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 0)
				[ SNew(STextBlock).Text(FText::FromString(Sub)).Font(FontMicro).ColorAndOpacity(CivUI::MutedText) ]
			]
		];
}

TSharedRef<SWidget> SSocietyCivHUD::BuildCombatPreviewCard()
{
	ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC || PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap) return SNullWidget::NullWidget;

	FCombatPreview Preview;
	FString AttName, DefName;
	bool bReversed = false;
	if (!PC->ComputeHoveredCombatPreview(Preview, AttName, DefName, bReversed) || !Preview.bValid)
		return SNullWidget::NullWidget;

	const FString Header = bReversed
		? TEXT("REVERSE COMBAT PREVIEW  [LEKMOD CTRL]")
		: (Preview.bIsRanged ? TEXT("RANGED BOMBARDMENT PREVIEW  (Hold CTRL: Reverse)") : TEXT("COMBAT PREVIEW  (Hold CTRL: Reverse)"));

	FString ModLine;
	for (int32 i = 0; i < FMath::Min(3, Preview.Modifiers.Num()); ++i)
	{
		if (i > 0) ModLine += TEXT("  •  ");
		ModLine += Preview.Modifiers[i];
	}

	return SNew(SBox)
		.WidthOverride(420.0f)
		[
			SNew(SBorder)
			.BorderImage(&BrushGlassPanel)
			.Padding(FMargin(14, 10))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[ SNew(STextBlock).Text(FText::FromString(Header)).Font(FontSerifSmall).ColorAndOpacity(bReversed ? CivUI::ScienceCyan : CivUI::GoldBright) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 4)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%s (%.1f)"), *AttName, Preview.AttackerEffectiveStrength100 / 100.0f))).Font(FontSerifSmall).ColorAndOpacity(CivUI::IvoryText) ]
						+ SVerticalBox::Slot().AutoHeight()[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("Taken: -%d HP"), Preview.EstimatedDamageToAttacker))).Font(FontBody).ColorAndOpacity(Preview.EstimatedDamageToAttacker > 35 ? CivUI::DangerRed : CivUI::GoldYieldCol) ]
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f).HAlign(HAlign_Right)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%s (%.1f)"), *DefName, Preview.DefenderEffectiveStrength100 / 100.0f))).Font(FontSerifSmall).ColorAndOpacity(CivUI::IvoryText) ]
						+ SVerticalBox::Slot().AutoHeight()[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("Dealt: -%d HP"), Preview.EstimatedDamageToDefender))).Font(FontBody).ColorAndOpacity(CivUI::FoodGreen) ]
					]
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[ SNew(STextBlock).Text(FText::FromString(ModLine)).Font(FontMicro).ColorAndOpacity(CivUI::MutedText) ]
			]
		];
}

TSharedRef<SWidget> SSocietyCivHUD::BuildCityScreenModal()
{
	ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC) return SNullWidget::NullWidget;
	const FSocietyPlayerView& View = PC->GetLocalView();
	const USocietyRuleset* Ruleset = PC->GetClientRuleset();
	const FCityState* City = View.KnownCities.FindByPredicate([&](const FCityState& C) { return C.CityId == PC->GetSelectedCityId(); });
	if (!City || !Ruleset) return SNullWidget::NullWidget;

	const int32 CityId = City->CityId;
	const int32 ProdRate = FMath::Max(1, City->CachedYields.Production);

	TSharedRef<SVerticalBox> ProdList = SNew(SVerticalBox);
	ProdList->AddSlot().AutoHeight().Padding(0, 0, 0, 6)
	[ SNew(STextBlock).Text(FText::FromString(TEXT("UNITS"))).Font(FontSerifSmall).ColorAndOpacity(CivUI::GoldBright) ];

	for (const TPair<FName, FUnitDef>& Pair : Ruleset->GetAllUnits())
	{
		const FUnitDef& U = Pair.Value;
		if (!U.CivilizationRestriction.IsNone() && U.CivilizationRestriction != View.SelfPlayer.CivilizationId) continue;
		if (!U.PrereqTech.IsNone() && !View.SelfPlayer.UnlockedTechs.Contains(U.PrereqTech)) continue;
		const int32 Turns = FMath::Max(1, FMath::CeilToInt(static_cast<float>(U.ProductionCostQuick) / ProdRate));
		const int32 GoldCost = U.ProductionCostQuick * 4;
		const FName UId = U.Id;

		ProdList->AddSlot().AutoHeight().Padding(0, 0, 0, 4)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(0, 0, 4, 0)
			[ MakeDecoButton(FText::FromString(FString::Printf(TEXT("%s  (%dT)"), *U.DisplayName, Turns)), &BrushBtnDark, CivUI::IvoryText,
				[PC, CityId, UId]() { PC->TriggerSetCityProduction(CityId, EProductionKind::Unit, UId); }, 0, 28, 10) ]
			+ SHorizontalBox::Slot().AutoWidth()
			[ MakeDecoButton(FText::FromString(FString::Printf(TEXT("$%d"), GoldCost)), View.SelfPlayer.Gold >= GoldCost ? &BrushBtnGold : &BrushBtnDark,
				CivUI::GoldYieldCol, [PC, CityId, UId]() { PC->TriggerPurchaseWithGold(CityId, EProductionKind::Unit, UId); }, 64, 28, 10) ]
		];
	}

	ProdList->AddSlot().AutoHeight().Padding(0, 10, 0, 6)
	[ SNew(STextBlock).Text(FText::FromString(TEXT("BUILDINGS & WONDERS"))).Font(FontSerifSmall).ColorAndOpacity(CivUI::GoldBright) ];

	for (const TPair<FName, FBuildingDef>& Pair : Ruleset->GetAllBuildings())
	{
		const FBuildingDef& B = Pair.Value;
		if (B.Id == TEXT("BLDG_PALACE") || City->Buildings.Contains(B.Id)) continue;
		if (!B.CivilizationRestriction.IsNone() && B.CivilizationRestriction != View.SelfPlayer.CivilizationId) continue;
		if (!B.PrereqTech.IsNone() && !View.SelfPlayer.UnlockedTechs.Contains(B.PrereqTech)) continue;
		const int32 Turns = FMath::Max(1, FMath::CeilToInt(static_cast<float>(B.ProductionCostQuick) / ProdRate));
		const int32 GoldCost = B.ProductionCostQuick * 4;
		const FName BId = B.Id;
		const EProductionKind Kind = B.bIsWorldWonder ? EProductionKind::Wonder : EProductionKind::Building;

		ProdList->AddSlot().AutoHeight().Padding(0, 0, 0, 4)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(0, 0, 4, 0)
			[ MakeDecoButton(FText::FromString(FString::Printf(TEXT("%s  (%dT)"), *B.DisplayName, Turns)), &BrushBtnDark, CivUI::IvoryText,
				[PC, CityId, Kind, BId]() { PC->TriggerSetCityProduction(CityId, Kind, BId); }, 0, 28, 10) ]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				B.bIsWorldWonder ? SNullWidget::NullWidget
				: MakeDecoButton(FText::FromString(FString::Printf(TEXT("$%d"), GoldCost)), View.SelfPlayer.Gold >= GoldCost ? &BrushBtnGold : &BrushBtnDark,
					CivUI::GoldYieldCol, [PC, CityId, BId]() { PC->TriggerPurchaseWithGold(CityId, EProductionKind::Building, BId); }, 64, 28, 10)
			]
		];
	}

	return SNew(SOverlay)
		// Top centered City Title Bar
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 42, 0, 0)
		[
			SNew(SBorder)
			.BorderImage(&BrushGlassPanel)
			.Padding(FMargin(28, 8))
			[
				SNew(STextBlock)
				.Text(FText::FromString(FString::Printf(TEXT("%s   •   POPULATION %d   •   HP %d/%d"), *City->Name.ToUpper(), City->Population, City->Health, City->MaxHealth)))
				.Font(FontSerifTitle)
				.ColorAndOpacity(CivUI::GoldBright)
				.ShadowOffset(FVector2D(1, 1)).ShadowColorAndOpacity(CivUI::ShadowCol)
			]
		]
		// Left translucent Civ V Production & Gold Purchase Sidebar
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Fill).Padding(12, 44, 0, 56)
		[
			SNew(SBox).WidthOverride(310.0f)
			[
				SNew(SBorder)
				.BorderImage(&BrushGlassPanel)
				.Padding(FMargin(12, 10))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
					[ SNew(STextBlock).Text(FText::FromString(TEXT("CHOOSE PRODUCTION"))).Font(FontSerifMed).ColorAndOpacity(CivUI::GoldBright) ]
					+ SVerticalBox::Slot().FillHeight(1.0f)
					[ SNew(SScrollBox) + SScrollBox::Slot()[ ProdList ] ]
				]
			]
		]
		// Right translucent Civ V City Yields & Buildings Sidebar
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0, 44, 12, 0)
		[
			SNew(SBox).WidthOverride(240.0f)
			[
				SNew(SBorder)
				.BorderImage(&BrushGlassPanel)
				.Padding(FMargin(12, 10))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
					[ SNew(STextBlock).Text(FText::FromString(TEXT("CITY OUTPUT"))).Font(FontSerifMed).ColorAndOpacity(CivUI::GoldBright) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("Food:         %+d / turn"), City->CachedYields.Food))).Font(FontBody).ColorAndOpacity(CivUI::FoodGreen) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("Production:   %+d / turn"), City->CachedYields.Production))).Font(FontBody).ColorAndOpacity(CivUI::ProdAmber) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("Gold:         %+d / turn"), City->CachedYields.Gold))).Font(FontBody).ColorAndOpacity(CivUI::GoldYieldCol) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("Science:      %+d / turn"), City->CachedYields.Science))).Font(FontBody).ColorAndOpacity(CivUI::ScienceCyan) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("Culture:      %+d / turn"), City->CachedYields.Culture))).Font(FontBody).ColorAndOpacity(CivUI::CultureViolet) ]
				]
			]
		]
		// Bottom Center Return to Map
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 14)
		[
			MakeDecoButton(FText::FromString(TEXT("RETURN TO MAP")), &BrushBtnGold, CivUI::IvoryText, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::WorldMap); }, 220.0f, 36.0f, 12)
		];
}

TSharedRef<SWidget> SSocietyCivHUD::BuildTechTreeModal()
{
	ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC || !PC->GetClientRuleset()) return SNullWidget::NullWidget;
	const FSocietyPlayerView& View = PC->GetLocalView();
	const USocietyRuleset* Ruleset = PC->GetClientRuleset();

	TSharedRef<SHorizontalBox> Columns = SNew(SHorizontalBox);
	for (int32 GX = 0; GX <= 4; ++GX)
	{
		TSharedRef<SVerticalBox> Col = SNew(SVerticalBox);
		Col->AddSlot().AutoHeight().Padding(0, 0, 0, 8)
		[ SNew(STextBlock).Text(FText::FromString(GX <= 2 ? FString::Printf(TEXT("ANCIENT  •  TIER %d"), GX + 1) : FString::Printf(TEXT("CLASSICAL  •  TIER %d"), GX - 2))).Font(FontSerifSmall).ColorAndOpacity(CivUI::GoldMuted) ];

		for (const TPair<FName, FTechDef>& Pair : Ruleset->GetAllTechs())
		{
			const FTechDef& T = Pair.Value;
			if (T.GridX != GX) continue;
			const bool bDone = View.SelfPlayer.UnlockedTechs.Contains(T.Id);
			const bool bCur  = (View.SelfPlayer.CurrentResearchTech == T.Id);
			const FName TId = T.Id;
			const FSlateBrush* Bg = bDone ? &BrushBtnGold : (bCur ? &BrushBtnBlue : &BrushBtnDark);
			const FString Label = bDone ? FString::Printf(TEXT("[DONE] %s"), *T.DisplayName) : FString::Printf(TEXT("%s  (%d)"), *T.DisplayName, T.CostQuick);
			Col->AddSlot().AutoHeight().Padding(0, 0, 0, 8)
			[ MakeDecoButton(FText::FromString(Label), Bg, CivUI::IvoryText, [PC, TId]() { PC->TriggerSelectResearch(TId); }, 0, 38, 10) ];
		}
		Columns->AddSlot().FillWidth(1.0f).Padding(6, 0)[ Col ];
	}

	return SNew(SBorder)
		.BorderImage(&BrushTopBar)
		.Padding(FMargin(36, 48, 36, 24))
		[
			SNew(SBorder)
			.BorderImage(&BrushGlassPanel)
			.Padding(FMargin(22, 16))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 14)
				[ SNew(STextBlock).Text(FText::FromString(TEXT("TECHNOLOGY TREE  —  LEKMOD v35.4"))).Font(FontSerifTitle).ColorAndOpacity(CivUI::GoldBright) ]
				+ SVerticalBox::Slot().FillHeight(1.0f)[ Columns ]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 14, 0, 0)
				[ MakeDecoButton(FText::FromString(TEXT("CLOSE TECH TREE")), &BrushBtnGold, CivUI::IvoryText, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::WorldMap); }, 210, 36, 11) ]
			]
		];
}

TSharedRef<SWidget> SSocietyCivHUD::BuildPoliciesModal()
{
	ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC) return SNullWidget::NullWidget;
	const FPlayerStateSim& Self = PC->GetLocalView().SelfPlayer;

	struct FPolDef { FName Id; const TCHAR* Name; const TCHAR* Desc; };
	const FPolDef Pols[] = {
		{ TEXT("POLICY_TRADITION"), TEXT("TRADITION"), TEXT("+3 Culture in Capital & accelerated border expansion.") },
		{ TEXT("POLICY_LIBERTY"),   TEXT("LIBERTY"),   TEXT("+1 Production in every City for rapid empire expansion.") },
		{ TEXT("POLICY_HONOR"),     TEXT("HONOR"),     TEXT("+33% Combat vs Barbarians & Culture from defeated foes.") },
		{ TEXT("POLICY_PIETY"),     TEXT("PIETY"),     TEXT("+1 Faith per City & doubled Shrine/Temple construction speed.") }
	};

	TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	for (const FPolDef& P : Pols)
	{
		const bool bHas = Self.AdoptedPolicies.Contains(P.Id);
		const FName PId = P.Id;
		Row->AddSlot().FillWidth(1.0f).Padding(8, 0)
		[
			SNew(SBorder)
			.BorderImage(&BrushGlassSubtle)
			.Padding(FMargin(14, 16))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 12)
				[ SNew(STextBlock).Text(FText::FromString(P.Name)).Font(FontSerifMed).ColorAndOpacity(CivUI::GoldBright) ]
				+ SVerticalBox::Slot().FillHeight(1.0f)
				[ SNew(STextBlock).Text(FText::FromString(P.Desc)).Font(FontBody).ColorAndOpacity(CivUI::IvoryText).AutoWrapText(true) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 14, 0, 0)
				[ MakeDecoButton(FText::FromString(bHas ? TEXT("ADOPTED") : TEXT("ADOPT POLICY")),
					bHas ? &BrushBtnBlue : (Self.Culture >= Self.NextPolicyCultureCost ? &BrushBtnGold : &BrushBtnDark),
					CivUI::IvoryText, [PC, PId]() { PC->TriggerAdoptPolicy(PId); }, 0, 34, 10) ]
			]
		];
	}

	return SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(860.0f).HeightOverride(400.0f)
			[
				SNew(SBorder).BorderImage(&BrushGlassPanel).Padding(FMargin(22, 18))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 16)
					[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("SOCIAL POLICIES   •   Culture %d / %d"), Self.Culture, Self.NextPolicyCultureCost))).Font(FontSerifTitle).ColorAndOpacity(CivUI::GoldBright) ]
					+ SVerticalBox::Slot().FillHeight(1.0f)[ Row ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 16, 0, 0)
					[ MakeDecoButton(FText::FromString(TEXT("CLOSE")), &BrushBtnGold, CivUI::IvoryText, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::WorldMap); }, 180, 34, 11) ]
				]
			]
		];
}

TSharedRef<SWidget> SSocietyCivHUD::BuildDiplomacyModal()
{
	ASocietyClientController* PC = ControllerPtr.Get();
	const ASocietyGameState* GS = (PC && PC->GetWorld()) ? PC->GetWorld()->GetGameState<ASocietyGameState>() : nullptr;
	if (!PC || !GS) return SNullWidget::NullWidget;
	const FPlayerStateSim& Self = PC->GetLocalView().SelfPlayer;

	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	for (const FNetPlayerSummary& Sum : GS->PlayerSummaries)
	{
		const bool bSelf = (Sum.PlayerId == Self.PlayerId);
		const bool bWar  = Self.AtWarWithPlayers.Contains(Sum.PlayerId);
		const int32 TargetId = Sum.PlayerId;
		List->AddSlot().AutoHeight().Padding(0, 0, 0, 6)
		[
			SNew(SBorder).BorderImage(&BrushGlassSubtle).Padding(FMargin(12, 6))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(FText::FromString(FString::Printf(TEXT("P%d  %s   •   Score %d   •   %s"),
						Sum.PlayerId + 1, *Sum.CivilizationId.ToString().Replace(TEXT("CIV_"), TEXT("")),
						Sum.Score, Sum.bConnected ? TEXT("HUMAN") : TEXT("AI"))))
					.Font(FontSerifSmall).ColorAndOpacity(bSelf ? CivUI::GoldBright : CivUI::IvoryText)
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					bSelf ? SNullWidget::NullWidget
					: MakeDecoButton(FText::FromString(bWar ? TEXT("MAKE PEACE") : TEXT("DECLARE WAR")),
						bWar ? &BrushBtnBlue : &BrushBtnDark, bWar ? CivUI::ScienceCyan : CivUI::DangerRed,
						[PC, TargetId, bWar]() { if (bWar) PC->TriggerOfferPeace(TargetId); else PC->TriggerDeclareWar(TargetId); }, 128, 28, 9)
				]
			]
		];
	}

	return SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(580.0f)
			[
				SNew(SBorder).BorderImage(&BrushGlassPanel).Padding(FMargin(22, 18))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 14)
					[ SNew(STextBlock).Text(FText::FromString(TEXT("DIPLOMACY & WORLD SCOREBOARD"))).Font(FontSerifTitle).ColorAndOpacity(CivUI::GoldBright) ]
					+ SVerticalBox::Slot().AutoHeight()[ List ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 14, 0, 0)
					[ MakeDecoButton(FText::FromString(TEXT("CLOSE")), &BrushBtnGold, CivUI::IvoryText, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::WorldMap); }, 180, 34, 11) ]
				]
			]
		];
}

TSharedRef<SWidget> SSocietyCivHUD::BuildMainMenuModal()
{
	ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC) return SNullWidget::NullWidget;

	return SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(500.0f)
			[
				SNew(SBorder).BorderImage(&BrushGlassPanel).Padding(FMargin(24, 20))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[ SNew(STextBlock).Text(FText::FromString(TEXT("SOCIETY V"))).Font(FontSerifTitle).ColorAndOpacity(CivUI::GoldBright) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 2, 0, 16)
					[ SNew(STextBlock).Text(FText::FromString(TEXT("Civilization V  •  Lekmod v35.4  •  Authoritative Netcode"))).Font(FontMicro).ColorAndOpacity(CivUI::MutedText) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)
					[ MakeDecoButton(FText::FromString(TEXT("RESUME GAME")), &BrushBtnGold, CivUI::IvoryText, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::WorldMap); }, 0, 36, 12) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
					[ MakeDecoButton(FText::FromString(FString::Printf(TEXT("Civilization:  %s"), *PC->GetLobbyCivId().ToString().Replace(TEXT("CIV_"), TEXT("")))), &BrushBtnDark, CivUI::IvoryText, [PC, this]() { PC->CycleLobbyCiv(); RefreshFromController(); }, 0, 30, 10) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
					[ MakeDecoButton(FText::FromString(FString::Printf(TEXT("Map Size:  %s"), *PC->GetLobbyMapSizeLabel())), &BrushBtnDark, CivUI::IvoryText, [PC, this]() { PC->CycleLobbyMapSize(); RefreshFromController(); }, 0, 30, 10) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
					[ MakeDecoButton(FText::FromString(FString::Printf(TEXT("Turn Mode:  %s"), *PC->GetLobbyTurnModeLabel())), &BrushBtnDark, CivUI::IvoryText, [PC, this]() { PC->CycleLobbyTurnMode(); RefreshFromController(); }, 0, 30, 10) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
					[ MakeDecoButton(FText::FromString(FString::Printf(TEXT("Lekmod No Destructive Recapture:  %s"), PC->GetLobbyNoDestructiveRecapture() ? TEXT("ON") : TEXT("OFF"))), &BrushBtnDark, CivUI::IvoryText, [PC, this]() { PC->ToggleLobbyNoDestructiveRecapture(); RefreshFromController(); }, 0, 30, 10) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)
					[ MakeDecoButton(FText::FromString(FString::Printf(TEXT("Lekmod Randomized Activation Order:  %s"), PC->GetLobbyRandomActivation() ? TEXT("ON") : TEXT("OFF"))), &BrushBtnDark, CivUI::IvoryText, [PC, this]() { PC->ToggleLobbyRandomActivation(); RefreshFromController(); }, 0, 30, 10) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(0, 0, 6, 0)
						[ MakeDecoButton(FText::FromString(TEXT("NEW SINGLEPLAYER")), &BrushBtnGold, CivUI::IvoryText, [PC]() { PC->StartNewSingleplayerGame(); }, 0, 34, 10) ]
						+ SHorizontalBox::Slot().FillWidth(1.0f)
						[ MakeDecoButton(FText::FromString(TEXT("HOST MULTIPLAYER")), &BrushBtnBlue, CivUI::IvoryText, [PC]() { PC->HostMultiplayerListenGame(); }, 0, 34, 10) ]
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(0, 0, 6, 0)
						[ MakeDecoButton(FText::FromString(FString::Printf(TEXT("Server: %s"), *PC->GetJoinHostIP())), &BrushBtnDark, CivUI::IvoryText, [PC, this]() { PC->CycleJoinHostPreset(); RefreshFromController(); }, 0, 32, 10) ]
						+ SHorizontalBox::Slot().AutoWidth()
						[ MakeDecoButton(FText::FromString(TEXT("JOIN MP")), &BrushBtnBlue, CivUI::IvoryText, [PC]() { PC->JoinMultiplayerServer(); }, 130, 32, 10) ]
					]
				]
			]
		];
}

TSharedRef<SWidget> SSocietyCivHUD::BuildActiveModalScreen()
{
	ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC) return SNullWidget::NullWidget;
	switch (PC->GetActiveScreen())
	{
	case ESocietyActiveScreen::CityScreen:     return BuildCityScreenModal();
	case ESocietyActiveScreen::TechTree:       return BuildTechTreeModal();
	case ESocietyActiveScreen::SocialPolicies: return BuildPoliciesModal();
	case ESocietyActiveScreen::Diplomacy:      return BuildDiplomacyModal();
	case ESocietyActiveScreen::MainMenu:       return BuildMainMenuModal();
	default:                                   return SNullWidget::NullWidget;
	}
}

void SSocietyCivHUD::RefreshFromController()
{
	if (!RootOverlay.IsValid()) return;
	RootOverlay->ClearChildren();

	// 1. Top Yield Bar (always visible across entire top edge)
	RootOverlay->AddSlot().HAlign(HAlign_Fill).VAlign(VAlign_Top)
	[ BuildTopBar() ];

	// 2. Top-Left Research Dock
	RootOverlay->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(8, 36, 0, 0)
	[ BuildTopLeftTechDock() ];

	// 3. Top-Right Notifications
	RootOverlay->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0, 38, 10, 0)
	[ BuildRightNotifications() ];

	// 4. Bottom-Left Unit Medallion & Vertical Circular Action Stack
	RootOverlay->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(8, 0, 0, 8)
	[ BuildBottomLeftUnitDock() ];

	// 5. Bottom-Right Minimap, Map Toggles, & Dynamic Turn Prompt Button
	RootOverlay->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 8, 8)
	[ BuildBottomRightMinimapDock() ];

	// 6. Hovered Tile Tooltip (tucked cleanly above Next Turn button)
	RootOverlay->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 8, 224)
	[ BuildHoveredTileTooltip() ];

	// 7. Live Civ V Combat Preview Card (with Lekmod CTRL Reverse Preview)
	RootOverlay->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 14)
	[ BuildCombatPreviewCard() ];

	// 8. Active Full Screen Modal (City Screen, Tech Tree, Social Policies, Diplomacy, Main Menu)
	RootOverlay->AddSlot().HAlign(HAlign_Fill).VAlign(VAlign_Fill)
	[ BuildActiveModalScreen() ];
}

void SSocietyCivHUD::PaintMinimap(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const
{
	const ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC || PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap) { CachedMinimapBox = FBox2D(ForceInit); return; }

	const FSocietyPlayerView& View = PC->GetLocalView();
	const USocietyRuleset* Ruleset = PC->GetClientRuleset();
	if (View.MapWidth <= 0 || View.MapHeight <= 0) return;

	const FVector2D LocalSize = AllottedGeometry.GetLocalSize();
	const float InnerW = 254.0f, InnerH = 158.0f;
	const float InnerX = LocalSize.X - 8.0f - 268.0f + 7.0f;
	const float InnerY = LocalSize.Y - 8.0f - 172.0f + 7.0f;
	CachedMinimapBox = FBox2D(FVector2D(InnerX, InnerY), FVector2D(InnerX + InnerW, InnerY + InnerH));

	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("WhiteBrush");

	// Subtle antique cartography latitude/longitude graticule lines
	for (int32 g = 1; g <= 3; ++g)
	{
		const float gy = InnerY + InnerH * (g / 4.0f);
		TArray<FVector2D> LineH = { FVector2D(InnerX, gy), FVector2D(InnerX + InnerW, gy) };
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(), LineH, ESlateDrawEffect::None, FLinearColor(0.32f, 0.28f, 0.21f, 0.35f), true, 1.0f);
	}

	const float CellW = InnerW / static_cast<float>(View.MapWidth);
	const float CellH = InnerH / static_cast<float>(View.MapHeight);

	for (const FPlayerViewTile& Tile : View.Tiles)
	{
		if (Tile.Visibility == ETileVisibility::Unexplored) continue;
		FLinearColor Col(0.24f, 0.36f, 0.18f, 1.0f);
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
			Col = (Tile.Terrain == ETerrainType::Coast || Tile.bIsLake) ? FLinearColor(0.11f, 0.34f, 0.46f) : FLinearColor(0.04f, 0.12f, 0.26f);
		}
		else if (Tile.Elevation == EPlotElevation::Mountain) Col = FLinearColor(0.45f, 0.46f, 0.48f);
		else
		{
			switch (Tile.Terrain)
			{
			case ETerrainType::Grassland: Col = FLinearColor(0.24f, 0.38f, 0.17f); break;
			case ETerrainType::Plains:    Col = FLinearColor(0.46f, 0.40f, 0.24f); break;
			case ETerrainType::Desert:    Col = FLinearColor(0.68f, 0.59f, 0.42f); break;
			case ETerrainType::Tundra:    Col = FLinearColor(0.36f, 0.39f, 0.37f); break;
			case ETerrainType::Snow:      Col = FLinearColor(0.84f, 0.88f, 0.92f); break;
			default: break;
			}
		}
		if (Tile.Visibility == ETileVisibility::Explored) { Col *= 0.58f; Col.A = 1.0f; }

		const FVector2D Pos(InnerX + Tile.Coord.X * CellW, InnerY + (View.MapHeight - 1 - Tile.Coord.Y) * CellH);
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 1,
			AllottedGeometry.ToPaintGeometry(FVector2D(FMath::CeilToFloat(CellW), FMath::CeilToFloat(CellH)), FSlateLayoutTransform(Pos)),
			WhiteBrush, ESlateDrawEffect::None, Col);
	}

	// Cities on minimap
	for (const FCityState& C : View.KnownCities)
	{
		const FVector2D Pos(InnerX + C.Coord.X * CellW - 2.0f, InnerY + (View.MapHeight - 1 - C.Coord.Y) * CellH - 2.0f);
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 2,
			AllottedGeometry.ToPaintGeometry(FVector2D(CellW + 4.0f, CellH + 4.0f), FSlateLayoutTransform(Pos)),
			WhiteBrush, ESlateDrawEffect::None, CivUI::GoldBright);
	}

	// Camera viewport box
	if (const APawn* CamPawn = PC->GetPawn())
	{
		const float Radius = PC->GetHexMapActor() ? PC->GetHexMapActor()->HexRadius : 100.0f;
		const FHexCoord CamHex = FHexCoord::FromWorldPosition(CamPawn->GetActorLocation(), Radius);
		const float VX = InnerX + FMath::Clamp(static_cast<float>(CamHex.X), 0.0f, static_cast<float>(View.MapWidth - 1)) * CellW;
		const float VY = InnerY + FMath::Clamp(static_cast<float>(View.MapHeight - 1 - CamHex.Y), 0.0f, static_cast<float>(View.MapHeight - 1)) * CellH;
		const float VW = FMath::Max(28.0f, InnerW * 0.22f), VH = FMath::Max(18.0f, InnerH * 0.22f);
		const float RX = FMath::Clamp(VX - VW * 0.5f, InnerX, InnerX + InnerW - VW);
		const float RY = FMath::Clamp(VY - VH * 0.5f, InnerY, InnerY + InnerH - VH);
		TArray<FVector2D> RectPts = { {RX, RY}, {RX + VW, RY}, {RX + VW, RY + VH}, {RX, RY + VH}, {RX, RY} };
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 3, AllottedGeometry.ToPaintGeometry(), RectPts, ESlateDrawEffect::None, FLinearColor(1.0f, 0.97f, 0.88f, 0.85f), true, 1.4f);
	}
}

void SSocietyCivHUD::PaintTechProgressArc(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const
{
	const ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC || PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap) return;
	const FPlayerStateSim& Self = PC->GetLocalView().SelfPlayer;
	const USocietyRuleset* Ruleset = PC->GetClientRuleset();
	const FTechDef* Tech = (Ruleset && !Self.CurrentResearchTech.IsNone()) ? Ruleset->FindTech(Self.CurrentResearchTech) : nullptr;
	if (!Tech) return;

	const float Frac = FMath::Clamp(static_cast<float>(Self.CurrentResearchProgress) / static_cast<float>(FMath::Max(1, Tech->CostQuick)), 0.08f, 1.0f);
	const FVector2D Center(8.0f + 8.0f + 26.0f, 36.0f + 8.0f + 26.0f);
	const float Radius = 27.5f;
	const int32 Segs = FMath::Max(6, FMath::RoundToInt(36 * Frac));
	TArray<FVector2D> Arc;
	Arc.Reserve(Segs + 1);
	for (int32 i = 0; i <= Segs; ++i)
	{
		const float Ang = -HALF_PI + (TWO_PI * Frac) * (static_cast<float>(i) / Segs);
		Arc.Add(Center + FVector2D(FMath::Cos(Ang) * Radius, FMath::Sin(Ang) * Radius));
	}
	FSlateDrawElement::MakeLines(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(), Arc, ESlateDrawEffect::None, CivUI::ScienceCyan, true, 2.6f);
}

void SSocietyCivHUD::PaintWorldBannersAndFlags(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const
{
	const ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC || !PC->GetHexMapActor() || PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap) return;

	const FSocietyPlayerView& View = PC->GetLocalView();
	const USocietyRuleset* Ruleset = PC->GetClientRuleset();
	const ASocietyHexMapActor* MapActor = PC->GetHexMapActor();
	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("WhiteBrush");

	// Convert viewport pixels -> Slate local space cleanly via DPI scale
	const float InvScale = (AllottedGeometry.Scale > 0.01f) ? (1.0f / AllottedGeometry.Scale) : 1.0f;
	const FVector2D LocalSize = AllottedGeometry.GetLocalSize();

	auto ResolveCivColors = [&](int32 PlayerId, FLinearColor& OutPrim, FLinearColor& OutSec)
	{
		OutPrim = FLinearColor(0.45f, 0.14f, 0.34f, 0.96f);
		OutSec  = CivUI::GoldBright;
		if (Ruleset && PlayerId >= 0)
		{
			const TArray<FName> CivIds = Ruleset->GetOrderedCivilizationIds();
			if (CivIds.Num() > 0)
			{
				if (const FCivilizationDef* Civ = Ruleset->FindCivilization(CivIds[PlayerId % CivIds.Num()]))
				{
					OutPrim = Civ->PrimaryColor; OutPrim.A = 0.96f;
					OutSec  = Civ->SecondaryColor; OutSec.A = 1.0f;
				}
			}
		}
	};

	// 1. Sleek Authentic Civ V City Banners (sharp vector pill + Palatino serif text + defense shield)
	for (const FCityState& City : View.KnownCities)
	{
		FVector2D ScreenPx;
		const FVector WorldPos = City.Coord.ToWorldPosition(MapActor->HexRadius, MapActor->GetHexCenterSurfaceZ(City.Coord) + 88.0f);
		if (!PC->ProjectWorldLocationToScreen(WorldPos, ScreenPx, true)) continue;
		const FVector2D Pos = ScreenPx * InvScale;
		if (Pos.X < -120 || Pos.X > LocalSize.X + 120 || Pos.Y < 40 || Pos.Y > LocalSize.Y - 40) continue;

		FLinearColor CivPrim, CivSec;
		ResolveCivColors(City.OwnerPlayerId, CivPrim, CivSec);

		const float W = 204.0f, H = 34.0f;
		const FVector2D TopLeft(Pos.X - W * 0.5f, Pos.Y - H);

		// Small centered Civ V Defense Shield tucked right above banner
		const int32 DefStr = 8 + FMath::RoundToInt(City.Population * 0.6f);
		const FVector2D DefPos(Pos.X - 18.0f, TopLeft.Y - 15.0f);
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId,
			AllottedGeometry.ToPaintGeometry(FVector2D(36.0f, 16.0f), FSlateLayoutTransform(DefPos)),
			&BrushDefenseBadge, ESlateDrawEffect::None, CivUI::GlassMid);
		FSlateDrawElement::MakeText(OutDrawElements, LayerId + 1,
			AllottedGeometry.ToPaintGeometry(FVector2D(36.0f, 16.0f), FSlateLayoutTransform(DefPos + FVector2D(12.0f, 1.0f))),
			FString::Printf(TEXT("%d"), DefStr), FontMicro, ESlateDrawEffect::None, CivUI::GoldBright);

		// Main translucent dark-slate pill with gold rim
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 1,
			AllottedGeometry.ToPaintGeometry(FVector2D(W, H), FSlateLayoutTransform(TopLeft)),
			&BrushCityBanner, ESlateDrawEffect::None, CivUI::GlassDark);

		// Left Civ-colored circular Population badge (persistent brush, zero dangling pointer!)
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 2,
			AllottedGeometry.ToPaintGeometry(FVector2D(32.0f, 32.0f), FSlateLayoutTransform(TopLeft + FVector2D(1.0f, 1.0f))),
			&BrushPopCircle, ESlateDrawEffect::None, CivPrim);
		FSlateDrawElement::MakeText(OutDrawElements, LayerId + 3,
			AllottedGeometry.ToPaintGeometry(FVector2D(32.0f, 32.0f), FSlateLayoutTransform(TopLeft + FVector2D(11.0f, 7.0f))),
			FString::Printf(TEXT("%d"), City.Population), FontSerifMed, ESlateDrawEffect::None, CivSec);

		// City Name in crisp Palatino Bold serif (ASCII capital star for guaranteed glyph coverage)
		const FString Title = City.bIsCapital ? FString::Printf(TEXT("*  %s"), *City.Name.ToUpper()) : City.Name.ToUpper();
		FSlateDrawElement::MakeText(OutDrawElements, LayerId + 3,
			AllottedGeometry.ToPaintGeometry(FVector2D(150.0f, 18.0f), FSlateLayoutTransform(TopLeft + FVector2D(40.0f, 3.0f))),
			Title, FontSerifSmall, ESlateDrawEffect::None, CivUI::IvoryText);

		if (City.OwnerPlayerId == View.ViewerPlayerId && !City.CurrentProductionId.IsNone())
		{
			FString Prod = City.CurrentProductionId.ToString();
			Prod.RemoveFromStart(TEXT("BLDG_")); Prod.RemoveFromStart(TEXT("UNIT_")); Prod.RemoveFromStart(TEXT("WONDER_"));
			FSlateDrawElement::MakeText(OutDrawElements, LayerId + 3,
				AllottedGeometry.ToPaintGeometry(FVector2D(140.0f, 14.0f), FSlateLayoutTransform(TopLeft + FVector2D(40.0f, 18.0f))),
				Prod, FontMicro, ESlateDrawEffect::None, CivUI::GoldBright);

			// Thin Civ V green growth & amber production micro-bars
			const float FoodFrac = FMath::Clamp(static_cast<float>(City.FoodStored) / 21.0f, 0.12f, 1.0f);
			const float ProdFrac = FMath::Clamp(static_cast<float>(City.ProductionStored) / 40.0f, 0.10f, 1.0f);
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 3,
				AllottedGeometry.ToPaintGeometry(FVector2D(3.0f, 22.0f * FoodFrac), FSlateLayoutTransform(TopLeft + FVector2D(34.0f, 6.0f + 22.0f * (1.0f - FoodFrac)))),
				WhiteBrush, ESlateDrawEffect::None, CivUI::FoodGreen);
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 3,
				AllottedGeometry.ToPaintGeometry(FVector2D(3.0f, 22.0f * ProdFrac), FSlateLayoutTransform(TopLeft + FVector2D(W - 8.0f, 6.0f + 22.0f * (1.0f - ProdFrac)))),
				WhiteBrush, ESlateDrawEffect::None, CivUI::ProdAmber);
		}
	}

	// 2. Authentic Civ V Unit Flags (sleek civ-colored circular military shield + gold trim)
	for (const FUnitState& Unit : View.VisibleUnits)
	{
		const FUnitDef* Def = Ruleset ? Ruleset->FindUnit(Unit.UnitDefId) : nullptr;
		const bool bCiv = Def && (Def->CombatClass == EUnitCombatClass::Civilian);
		const FVector Offset = bCiv ? FVector(-12.0f, -10.0f, 0.0f) : FVector(8.0f, 6.0f, 0.0f);
		FVector2D ScreenPx;
		const FVector WorldPos = Unit.Coord.ToWorldPosition(MapActor->HexRadius, MapActor->GetHexCenterSurfaceZ(Unit.Coord) + 52.0f) + Offset;
		if (!PC->ProjectWorldLocationToScreen(WorldPos, ScreenPx, true)) continue;
		const FVector2D Pos = ScreenPx * InvScale;
		if (Pos.X < 0 || Pos.X > LocalSize.X || Pos.Y < 36 || Pos.Y > LocalSize.Y - 36) continue;

		FLinearColor CivPrim, CivSec;
		ResolveCivColors(Unit.OwnerPlayerId, CivPrim, CivSec);
		const bool bSel = (Unit.UnitId == PC->GetSelectedUnitId());
		const float Sz = bSel ? 28.0f : 24.0f;
		const FVector2D TL(Pos.X - Sz * 0.5f, Pos.Y - Sz * 0.5f);

		FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 2,
			AllottedGeometry.ToPaintGeometry(FVector2D(Sz, Sz), FSlateLayoutTransform(TL)),
			bCiv ? &BrushUnitFlagSquare : &BrushUnitFlagCircle, ESlateDrawEffect::None, CivPrim);
		const FString Glyph = Def ? Def->DisplayName.Left(1).ToUpper() : TEXT("U");
		FSlateDrawElement::MakeText(OutDrawElements, LayerId + 3,
			AllottedGeometry.ToPaintGeometry(FVector2D(Sz, Sz), FSlateLayoutTransform(TL + FVector2D(Sz * 0.30f, Sz * 0.16f))),
			Glyph, FontSerifSmall, ESlateDrawEffect::None, CivSec);

		if (Unit.Health < 100)
		{
			const float HF = FMath::Clamp(Unit.Health / 100.0f, 0.0f, 1.0f);
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 3,
				AllottedGeometry.ToPaintGeometry(FVector2D(28.0f, 4.0f), FSlateLayoutTransform(FVector2D(Pos.X - 14.0f, Pos.Y + Sz * 0.5f + 2.0f))),
				WhiteBrush, ESlateDrawEffect::None, FLinearColor(0.05f, 0.05f, 0.05f, 0.9f));
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 4,
				AllottedGeometry.ToPaintGeometry(FVector2D(26.0f * HF, 2.0f), FSlateLayoutTransform(FVector2D(Pos.X - 13.0f, Pos.Y + Sz * 0.5f + 3.0f))),
				WhiteBrush, ESlateDrawEffect::None, HF > 0.45f ? CivUI::FoodGreen : CivUI::DangerRed);
		}
	}
}

int32 SSocietyCivHUD::OnPaint(
	const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	// Paint world-projected City Banners & Unit Flags BEHIND UI panels
	PaintWorldBannersAndFlags(AllottedGeometry, OutDrawElements, LayerId);
	int32 OutLayer = SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId + 6, InWidgetStyle, bParentEnabled);
	// Paint dynamic minimap canvas & circular Tech progress arc ON TOP of their frames
	PaintMinimap(AllottedGeometry, OutDrawElements, OutLayer + 1);
	PaintTechProgressArc(AllottedGeometry, OutDrawElements, OutLayer + 2);
	return OutLayer + 5;
}

FReply SSocietyCivHUD::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC || MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return FReply::Unhandled();
	}

	const FVector2D LocalPos = MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition());

	// 1. Click-to-pan on interactive antique minimap
	if (PC->GetActiveScreen() == ESocietyActiveScreen::WorldMap && CachedMinimapBox.bIsValid && CachedMinimapBox.IsInside(LocalPos))
	{
		const FSocietyPlayerView& View = PC->GetLocalView();
		if (View.MapWidth > 0 && View.MapHeight > 0)
		{
			const FVector2D Sz = CachedMinimapBox.GetSize();
			const float NX = FMath::Clamp((LocalPos.X - CachedMinimapBox.Min.X) / FMath::Max(1.0f, Sz.X), 0.0f, 0.999f);
			const float NY = FMath::Clamp((LocalPos.Y - CachedMinimapBox.Min.Y) / FMath::Max(1.0f, Sz.Y), 0.0f, 0.999f);
			PC->FocusCameraOnHex(FHexCoord(FMath::FloorToInt(NX * View.MapWidth), (View.MapHeight - 1) - FMath::FloorToInt(NY * View.MapHeight)));
			return FReply::Handled();
		}
	}

	// 2. Click on world-projected City Banner -> open City Screen
	if (PC->GetActiveScreen() == ESocietyActiveScreen::WorldMap && PC->GetHexMapActor())
	{
		const FSocietyPlayerView& View = PC->GetLocalView();
		const ASocietyHexMapActor* MapActor = PC->GetHexMapActor();
		const float InvScale = (MyGeometry.Scale > 0.01f) ? (1.0f / MyGeometry.Scale) : 1.0f;
		for (const FCityState& City : View.KnownCities)
		{
			if (City.OwnerPlayerId != View.ViewerPlayerId) continue;
			FVector2D ScreenPx;
			const FVector WorldPos = City.Coord.ToWorldPosition(MapActor->HexRadius, MapActor->GetHexCenterSurfaceZ(City.Coord) + 88.0f);
			if (!PC->ProjectWorldLocationToScreen(WorldPos, ScreenPx, true)) continue;
			const FVector2D Pos = ScreenPx * InvScale;
			if (LocalPos.X >= Pos.X - 102.0f && LocalPos.X <= Pos.X + 102.0f && LocalPos.Y >= Pos.Y - 34.0f && LocalPos.Y <= Pos.Y)
			{
				PC->OpenCityScreen(City.CityId);
				return FReply::Handled();
			}
		}
	}

	return FReply::Unhandled();
}
