#include "UI/SSocietyCivHUD.h"
#include "Net/SocietyGameState.h"
#include "Player/SocietyClientController.h"
#include "Rendering/SocietyHexMapActor.h"
#include "Ruleset/SocietyRuleset.h"
#include "Simulation/SocietySimulation.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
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
	// Authentic Sid Meier's Civilization V (Brave New World) Deep Forest-Teal & Champagne-Gold Chrome
	const FLinearColor TealDark      = FLinearColor::FromSRGBColor(FColor( 12,  26,  30, 238));
	const FLinearColor TealHeader    = FLinearColor::FromSRGBColor(FColor( 17,  46,  52, 246));
	const FLinearColor GlassDark     = FLinearColor::FromSRGBColor(FColor( 11,  20,  24, 236));
	const FLinearColor GlassSubtle   = FLinearColor::FromSRGBColor(FColor( 13,  24,  28, 218));
	const FLinearColor GoldTrim      = FLinearColor::FromSRGBColor(FColor(212, 188, 118, 248));
	const FLinearColor GoldMuted     = FLinearColor::FromSRGBColor(FColor(148, 128,  76, 195));
	const FLinearColor GoldBright    = FLinearColor::FromSRGBColor(FColor(244, 220, 134, 255));
	const FLinearColor IvoryText     = FLinearColor::FromSRGBColor(FColor(244, 238, 222, 255));
	const FLinearColor MutedText     = FLinearColor::FromSRGBColor(FColor(174, 168, 154, 255));
	const FLinearColor ScienceCyan   = FLinearColor::FromSRGBColor(FColor( 96, 212, 248, 255));
	const FLinearColor GoldYieldCol  = FLinearColor::FromSRGBColor(FColor(248, 212,  82, 255));
	const FLinearColor FoodGreen     = FLinearColor::FromSRGBColor(FColor(116, 216,  84, 255));
	const FLinearColor ProdAmber     = FLinearColor::FromSRGBColor(FColor(238, 152,  62, 255));
	const FLinearColor CultureViolet = FLinearColor::FromSRGBColor(FColor(214, 136, 246, 255));
	const FLinearColor FaithWhite    = FLinearColor::FromSRGBColor(FColor(238, 244, 254, 255));
	const FLinearColor DangerRed     = FLinearColor::FromSRGBColor(FColor(234,  84,  74, 255));
	const FLinearColor BtnDarkFill   = FLinearColor::FromSRGBColor(FColor( 16,  32,  38, 244));
	const FLinearColor BtnGoldFill   = FLinearColor::FromSRGBColor(FColor( 34,  76,  72, 248));
	const FLinearColor BtnBlueFill   = FLinearColor::FromSRGBColor(FColor( 24,  82, 122, 248));
	const FLinearColor ParchmentMap  = FLinearColor::FromSRGBColor(FColor(216, 206, 174, 255));
	const FLinearColor NotifBlue     = FLinearColor::FromSRGBColor(FColor( 32,  76, 118, 242));
	const FLinearColor ShadowCol     = FLinearColor::FromSRGBColor(FColor(  0,   0,   0, 220));
}

void SSocietyCivHUD::LoadCivIcons()
{
	const TCHAR* Names[] = {
		TEXT("Yield_Food"), TEXT("Yield_Prod"), TEXT("Yield_Gold"), TEXT("Yield_Science"),
		TEXT("Yield_Culture"), TEXT("Yield_Faith"), TEXT("Yield_Happiness"),
		TEXT("Res_Horses"), TEXT("Res_Deer"), TEXT("Res_Iron"), TEXT("Res_Salt"), TEXT("Res_Wheat"),
		TEXT("Res_Cattle"), TEXT("Res_Stone"), TEXT("Res_Luxury"), TEXT("Res_Fish"),
		TEXT("Pin_Horses"), TEXT("Pin_Deer"), TEXT("Pin_Iron"), TEXT("Pin_Salt"), TEXT("Pin_Wheat"),
		TEXT("Pin_Cattle"), TEXT("Pin_Stone"), TEXT("Pin_Luxury"), TEXT("Pin_Fish"),
		TEXT("Act_FoundCity"), TEXT("Act_Farm"), TEXT("Act_Fortify"), TEXT("Act_Sleep"), TEXT("Act_Skip"),
		TEXT("Nav_Policies"), TEXT("Nav_Diplo"), TEXT("Nav_Menu"), TEXT("Map_Options"), TEXT("Map_Hex"),
		TEXT("Flag_Military"), TEXT("Flag_Settler"), TEXT("Flag_Worker"),
		TEXT("Badge_Military_Fill"), TEXT("Badge_Military_Ring"),
		TEXT("Badge_Civilian_Fill"), TEXT("Badge_Civilian_Ring"),
		TEXT("Portrait_Civ5_Warrior"), TEXT("Portrait_Civ5_Settler"), TEXT("Portrait_Civ5_Archer"),
		TEXT("Portrait_Civ5_Worker"), TEXT("Portrait_Civ5_Pottery")
	};

	for (const TCHAR* Name : Names)
	{
		const FString AssetPath = FString::Printf(TEXT("/Game/UI/Icons/%s.%s"), Name, Name);
		if (UTexture2D* Tex = LoadObject<UTexture2D>(nullptr, *AssetPath))
		{
			KeepAliveTextures.Add(TStrongObjectPtr<UTexture2D>(Tex));
			const FVector2D Sz(static_cast<float>(Tex->GetSizeX()), static_cast<float>(Tex->GetSizeY()));
			IconBrushes.Add(FName(Name), MakeShared<FSlateImageBrush>(Tex, Sz));
		}
	}
}

const FSlateBrush* SSocietyCivHUD::GetIcon(FName Key) const
{
	const TSharedPtr<FSlateImageBrush>* Found = IconBrushes.Find(Key);
	return (Found && Found->IsValid()) ? Found->Get() : FCoreStyle::Get().GetBrush("NoBrush");
}

FName SSocietyCivHUD::ResolveResourceIconKey(FName ResourceId) const
{
	const FString S = ResourceId.ToString().ToUpper();
	if (S.Contains(TEXT("HORSE"))) return TEXT("Pin_Horses");
	if (S.Contains(TEXT("DEER")))  return TEXT("Pin_Deer");
	if (S.Contains(TEXT("IRON")) || S.Contains(TEXT("COAL"))) return TEXT("Pin_Iron");
	if (S.Contains(TEXT("SALT"))) return TEXT("Pin_Salt");
	if (S.Contains(TEXT("WHEAT"))) return TEXT("Pin_Wheat");
	if (S.Contains(TEXT("CATTLE")) || S.Contains(TEXT("BISON")) || S.Contains(TEXT("SHEEP"))) return TEXT("Pin_Cattle");
	if (S.Contains(TEXT("STONE")) || S.Contains(TEXT("MARBLE"))) return TEXT("Pin_Stone");
	if (S.Contains(TEXT("FISH")) || S.Contains(TEXT("PEARL")) || S.Contains(TEXT("WHALE")) || S.Contains(TEXT("CRAB"))) return TEXT("Pin_Fish");
	return TEXT("Pin_Luxury");
}

FName SSocietyCivHUD::ResolveTechIconKey(FName TechId) const
{
	const FString S = TechId.ToString().ToUpper();
	if (S.Contains(TEXT("POTTERY")) || S.Contains(TEXT("CALENDAR"))) return TEXT("Portrait_Civ5_Pottery");
	if (S.Contains(TEXT("ARCHERY"))) return TEXT("Portrait_Civ5_Archer");
	if (S.Contains(TEXT("HUSBANDRY")) || S.Contains(TEXT("HORSEBACK")) || S.Contains(TEXT("WHEEL"))) return TEXT("Res_Horses");
	if (S.Contains(TEXT("MINING")) || S.Contains(TEXT("MASONRY")) || S.Contains(TEXT("CONSTRUCTION"))) return TEXT("Res_Stone");
	if (S.Contains(TEXT("BRONZE")) || S.Contains(TEXT("IRON"))) return TEXT("Res_Iron");
	if (S.Contains(TEXT("AGRICULTURE"))) return TEXT("Res_Wheat");
	if (S.Contains(TEXT("SAILING")) || S.Contains(TEXT("OPTICS"))) return TEXT("Res_Fish");
	if (S.Contains(TEXT("TRAPPING"))) return TEXT("Res_Deer");
	if (S.Contains(TEXT("CURRENCY"))) return TEXT("Yield_Gold");
	if (S.Contains(TEXT("WRITING")) || S.Contains(TEXT("PHILOSOPHY")) || S.Contains(TEXT("MATHEMATICS"))) return TEXT("Yield_Science");
	if (S.Contains(TEXT("DRAMA"))) return TEXT("Yield_Culture");
	return TEXT("Portrait_Civ5_Pottery");
}

void SSocietyCivHUD::InitBrushesAndFonts()
{
	BrushTopBar         = FSlateRoundedBoxBrush(CivUI::TealDark, 0.0f, CivUI::GoldTrim, 1.1f);
	BrushGlassPanel     = FSlateRoundedBoxBrush(CivUI::GlassDark, 5.0f, CivUI::GoldTrim, 1.35f);
	BrushGlassSubtle    = FSlateRoundedBoxBrush(CivUI::GlassSubtle, 4.0f, CivUI::GoldMuted, 1.0f);
	BrushTealHeader     = FSlateRoundedBoxBrush(CivUI::TealHeader, 4.0f, CivUI::GoldTrim, 1.35f);
	BrushActionStrip    = FSlateRoundedBoxBrush(CivUI::TealDark, 24.0f, CivUI::GoldTrim, 1.5f);
	BrushMedallionRing  = FSlateRoundedBoxBrush(CivUI::TealHeader, 52.0f, CivUI::GoldBright, 2.8f);
	BrushTechRing       = FSlateRoundedBoxBrush(CivUI::TealHeader, 28.0f, CivUI::GoldBright, 2.2f);
	BrushCheckDot       = FSlateRoundedBoxBrush(CivUI::FoodGreen, 5.0f, CivUI::FoodGreen, 0.0f);
	BrushActionCircle   = FSlateRoundedBoxBrush(CivUI::BtnDarkFill, 24.0f, CivUI::GoldTrim, 1.5f);
	BrushBtnDark        = FSlateRoundedBoxBrush(CivUI::BtnDarkFill, 4.0f, CivUI::GoldMuted, 1.0f);
	BrushBtnGold        = FSlateRoundedBoxBrush(CivUI::BtnGoldFill, 6.0f, CivUI::GoldBright, 1.5f);
	BrushBtnBlue        = FSlateRoundedBoxBrush(CivUI::BtnBlueFill, 6.0f, CivUI::ScienceCyan, 1.5f);
	// Authentic Civ V BNW Tech Tree Card States: Golden-Beige Completed, Teal Available, Dark Slate Locked
	BrushTechDone       = FSlateRoundedBoxBrush(FLinearColor::FromSRGBColor(FColor(142, 118, 54, 246)), 6.0f, CivUI::GoldBright, 1.8f);
	BrushTechAvail      = FSlateRoundedBoxBrush(FLinearColor::FromSRGBColor(FColor( 22,  58, 66, 246)), 6.0f, CivUI::GoldTrim, 1.5f);
	BrushTechLocked     = FSlateRoundedBoxBrush(FLinearColor::FromSRGBColor(FColor( 20,  28, 32, 232)), 6.0f, FLinearColor::FromSRGBColor(FColor(84, 80, 68, 175)), 1.1f);
	BrushBombardBtn     = FSlateRoundedBoxBrush(FLinearColor::FromSRGBColor(FColor(178,  28, 28, 248)), 16.0f, CivUI::GoldBright, 2.0f);
	BrushGlowHalo       = FSlateRoundedBoxBrush(FLinearColor::White, 28.0f, FLinearColor::Transparent, 0.0f);
	BrushCityBanner     = FSlateRoundedBoxBrush(FLinearColor::White, 15.0f, CivUI::GoldTrim, 1.25f);
	BrushPopCircle      = FSlateRoundedBoxBrush(FLinearColor::White, 16.0f, CivUI::GoldBright, 1.35f);
	BrushUnitFlagCircle = FSlateRoundedBoxBrush(FLinearColor::White, 14.0f, CivUI::IvoryText, 1.5f);
	BrushUnitFlagCiv    = FSlateRoundedBoxBrush(FLinearColor::White, 3.0f, CivUI::IvoryText, 1.4f);
	BrushDefenseBadge   = FSlateRoundedBoxBrush(FLinearColor::White, 6.0f, CivUI::GoldTrim, 1.0f);
	BrushParchmentBg    = FSlateRoundedBoxBrush(CivUI::ParchmentMap, 2.0f, CivUI::GoldTrim, 1.2f);
	BrushTooltip        = FSlateRoundedBoxBrush(CivUI::GlassDark, 4.0f, CivUI::GoldTrim, 1.1f);
	BrushNotifCircle    = FSlateRoundedBoxBrush(CivUI::NotifBlue, 24.0f, CivUI::GoldTrim, 1.6f);
	BrushMinimapDot     = FSlateRoundedBoxBrush(FLinearColor::White, 8.0f, FLinearColor::Transparent, 0.0f);

	const FString FontDir = FPaths::ProjectContentDir() / TEXT("Fonts");
	const FString PalaBold   = FontDir / TEXT("palab.ttf");
	const FString CorbelBold = FontDir / TEXT("corbelb.ttf");
	const FString CorbelReg  = FontDir / TEXT("corbel.ttf");

	if (FPaths::FileExists(PalaBold))
	{
		FontSerifTitle = FSlateFontInfo(PalaBold, 16);
		FontSerifMed   = FSlateFontInfo(PalaBold, 12);
		FontSerifSmall = FSlateFontInfo(PalaBold, 10);
		// Corbel Bold has clean uniform lining numerals (zero descending-baseline misalignment in Top Bar!)
		FontYieldNum   = FSlateFontInfo(CorbelBold, 12);
		FontBody       = FSlateFontInfo(CorbelReg, 11);
		FontMicro      = FSlateFontInfo(CorbelReg, 9);
	}
	else
	{
		FontSerifTitle = FCoreStyle::GetDefaultFontStyle("Bold", 15);
		FontSerifMed   = FCoreStyle::GetDefaultFontStyle("Bold", 11);
		FontSerifSmall = FCoreStyle::GetDefaultFontStyle("Bold", 10);
		FontYieldNum   = FCoreStyle::GetDefaultFontStyle("Bold", 11);
		FontBody       = FCoreStyle::GetDefaultFontStyle("Regular", 10);
		FontMicro      = FCoreStyle::GetDefaultFontStyle("Regular", 9);
	}

	LoadCivIcons();
}

void SSocietyCivHUD::Construct(const FArguments& InArgs)
{
	ControllerPtr = InArgs._Controller;
	InitBrushesAndFonts();
	ChildSlot[ SAssignNew(RootOverlay, SOverlay) ];
	RefreshFromController();
}

TSharedRef<SWidget> SSocietyCivHUD::MakeDecoButton(
	const FText& Label, const FSlateBrush* BgBrush, FLinearColor TextCol,
	TFunction<void()> OnClicked, float MinW, float Height, int32 FontSize)
{
	FSlateFontInfo BtnFont = (FontSize >= 12) ? FontSerifMed : FontSerifSmall;
	BtnFont.Size = FontSize;
	return SNew(SBox).MinDesiredWidth(MinW).HeightOverride(Height)
		[
			SNew(SButton)
			.ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
			.ContentPadding(FMargin(0))
			.OnClicked_Lambda([OnClicked]() { if (OnClicked) OnClicked(); return FReply::Handled(); })
			[
				SNew(SBorder).BorderImage(BgBrush).HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(FMargin(10, 2))
				[
					SNew(STextBlock).Text(Label).Font(BtnFont).ColorAndOpacity(TextCol)
					.ShadowOffset(FVector2D(1, 1)).ShadowColorAndOpacity(CivUI::ShadowCol)
				]
			]
		];
}

TSharedRef<SWidget> SSocietyCivHUD::MakeCircularIconButton(
	FName IconKey, const FString& TooltipStr, float Diameter, float IconSize,
	TFunction<void()> OnClicked, const FSlateBrush* RingBrush)
{
	return SNew(SBox).WidthOverride(Diameter).HeightOverride(Diameter)
		[
			SNew(SButton)
			.ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
			.ContentPadding(FMargin(0))
			.ToolTipText(FText::FromString(TooltipStr))
			.OnClicked_Lambda([OnClicked]() { if (OnClicked) OnClicked(); return FReply::Handled(); })
			[
				SNew(SBorder)
				.BorderImage(RingBrush ? RingBrush : &BrushActionCircle)
				.HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(IconSize).HeightOverride(IconSize)
					[ SNew(SImage).Image(GetIcon(IconKey)) ]
				]
			]
		];
}

TSharedRef<SWidget> SSocietyCivHUD::MakeTopYieldItem(FName IconKey, const FString& ValueText, FLinearColor ValueCol)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 5, 0)
		[ SNew(SBox).WidthOverride(20.0f).HeightOverride(20.0f)[ SNew(SImage).Image(GetIcon(IconKey)) ] ]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 16, 0)
		[
			SNew(STextBlock).Text(FText::FromString(ValueText)).Font(FontYieldNum)
			.ColorAndOpacity(ValueCol).ShadowOffset(FVector2D(1, 1)).ShadowColorAndOpacity(CivUI::ShadowCol)
		];
}

TSharedRef<SWidget> SSocietyCivHUD::MakeMapOptionRow(const FString& Label, bool bChecked, TFunction<void()> OnToggle)
{
	return SNew(SButton)
		.ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
		.ContentPadding(FMargin(4, 3))
		.OnClicked_Lambda([OnToggle]() { if (OnToggle) OnToggle(); return FReply::Handled(); })
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)
			[
				SNew(SBox).WidthOverride(14.0f).HeightOverride(14.0f)
				[
					SNew(SBorder)
					.BorderImage(&BrushActionCircle)
					.HAlign(HAlign_Center).VAlign(VAlign_Center)
					[
						bChecked
						? StaticCastSharedRef<SWidget>(SNew(SBox).WidthOverride(8.0f).HeightOverride(8.0f)[ SNew(SBorder).BorderImage(&BrushCheckDot) ])
						: StaticCastSharedRef<SWidget>(SNullWidget::NullWidget)
					]
				]
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString(Label))
				.Font(FontBody)
				.ColorAndOpacity(bChecked ? CivUI::IvoryText : CivUI::MutedText)
			]
		];
}

TSharedRef<SWidget> SSocietyCivHUD::BuildTopBar()
{
	ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC) return SNullWidget::NullWidget;
	const FSocietyPlayerView& View = PC->GetLocalView();
	const FPlayerStateSim& Self = View.SelfPlayer;
	const ASocietyGameState* GS = PC->GetWorld() ? PC->GetWorld()->GetGameState<ASocietyGameState>() : nullptr;

	const int32 HorsesCount = PC->GetStrategicResourceCount(TEXT("RES_HORSES"));
	const int32 IronCount   = PC->GetStrategicResourceCount(TEXT("RES_IRON"));

	const FString YearStr = USocietySimulation::FormatCalendarYear(View.CurrentTurn);
	const FString TurnMeta = FString::Printf(TEXT("TURN %d   |   %s%s"),
		View.CurrentTurn, *YearStr,
		(GS && GS->TurnTimerRemaining > 0.0f) ? *FString::Printf(TEXT("   |   %.0fs"), GS->TurnTimerRemaining) : TEXT(""));

	return SNew(SBox).HeightOverride(34.0f)
		[
			SNew(SBorder).BorderImage(&BrushTopBar).VAlign(VAlign_Center).Padding(FMargin(12, 0, 10, 0))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[ MakeTopYieldItem(TEXT("Yield_Science"), FString::Printf(TEXT("+%d"), Self.LastTurnYields.Science), CivUI::ScienceCyan) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[ MakeTopYieldItem(TEXT("Yield_Gold"), FString::Printf(TEXT("%d (%+d)"), Self.Gold, Self.LastTurnYields.Gold), CivUI::GoldYieldCol) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[ MakeTopYieldItem(TEXT("Yield_Happiness"), FString::Printf(TEXT("%d"), Self.Happiness), Self.Happiness >= 0 ? CivUI::FoodGreen : CivUI::DangerRed) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[ MakeTopYieldItem(TEXT("Yield_Culture"), FString::Printf(TEXT("%d/%d (+%d)"), Self.Culture, Self.NextPolicyCultureCost, Self.LastTurnYields.Culture), CivUI::CultureViolet) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[ MakeTopYieldItem(TEXT("Yield_Faith"), FString::Printf(TEXT("%d (+%d)"), Self.Faith, Self.LastTurnYields.Faith), CivUI::FaithWhite) ]
				// Strategic resources with real resource icons centered cleanly on midline!
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10, 0, 0, 0)
				[ MakeTopYieldItem(TEXT("Res_Horses"), FString::Printf(TEXT("%d"), HorsesCount), CivUI::IvoryText) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[ MakeTopYieldItem(TEXT("Res_Iron"), FString::Printf(TEXT("%d"), IronCount), CivUI::IvoryText) ]
				+ SHorizontalBox::Slot().FillWidth(1.0f)[ SNew(SSpacer) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 14, 0)
				[
					SNew(STextBlock).Text(FText::FromString(TurnMeta)).Font(FontYieldNum)
					.ColorAndOpacity(CivUI::GoldBright).ShadowOffset(FVector2D(1, 1)).ShadowColorAndOpacity(CivUI::ShadowCol)
				]
				// Top-Right Circular Civ V Gilded Icon Buttons (bold full-fill icons!)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(2, 0)
				[ MakeCircularIconButton(TEXT("Yield_Science"), TEXT("Technology Tree"), 28, 21, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::TechTree); }) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(2, 0)
				[ MakeCircularIconButton(TEXT("Nav_Policies"), TEXT("Social Policies"), 28, 21, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::SocialPolicies); }) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(2, 0)
				[ MakeCircularIconButton(TEXT("Nav_Diplo"), TEXT("Diplomacy & Scoreboard"), 28, 21, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::Diplomacy); }) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(2, 0)
				[ MakeCircularIconButton(TEXT("Nav_Menu"), TEXT("Game Menu & Multiplayer Lobby (Esc)"), 28, 20, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::MainMenu); }) ]
			]
		];
}

TSharedRef<SWidget> SSocietyCivHUD::BuildTopLeftTechDock()
{
	ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC || PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap) return SNullWidget::NullWidget;

	// Collapsible (v) chevron toggle button (matches the top-left collapsed tech tab in reference!)
	if (PC->GetTechPanelCollapsed())
	{
		return MakeDecoButton(FText::FromString(TEXT("v")), &BrushTealHeader, CivUI::GoldBright, [PC]() { PC->TriggerToggleTechCollapsed(); }, 28, 22, 10);
	}

	const FPlayerStateSim& Self = PC->GetLocalView().SelfPlayer;
	const USocietyRuleset* Ruleset = PC->GetClientRuleset();

	FString TechTitle = TEXT("CHOOSE RESEARCH");
	FString TechSub = TEXT("Click to open Tech Tree");
	if (const FTechDef* Tech = (Ruleset && !Self.CurrentResearchTech.IsNone()) ? Ruleset->FindTech(Self.CurrentResearchTech) : nullptr)
	{
		const int32 SciPerTurn = FMath::Max(1, Self.LastTurnYields.Science);
		const int32 Rem = FMath::Max(1, Tech->CostQuick - Self.CurrentResearchProgress);
		const int32 Turns = FMath::CeilToInt(static_cast<float>(Rem) / SciPerTurn);
		TechTitle = Tech->DisplayName.ToUpper();
		TechSub = FString::Printf(TEXT("%d Turns  •  %d / %d"), Turns, Self.CurrentResearchProgress, Tech->CostQuick);
	}

	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SButton)
			.ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
			.ContentPadding(FMargin(0))
			.OnClicked_Lambda([PC]() { PC->SetActiveScreen(ESocietyActiveScreen::TechTree); return FReply::Handled(); })
			[
				SNew(SBox).WidthOverride(276.0f).HeightOverride(70.0f)
				[
					SNew(SBorder).BorderImage(&BrushGlassPanel).Padding(FMargin(7, 6))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 10, 0)
						[
							SNew(SBox).WidthOverride(56.0f).HeightOverride(56.0f)
							[
								SNew(SBorder).BorderImage(&BrushTechRing).HAlign(HAlign_Fill).VAlign(VAlign_Fill).Padding(3)
								[ SNew(SBox).WidthOverride(50.0f).HeightOverride(50.0f)[ SNew(SImage).Image(GetIcon(TEXT("Portrait_Civ5_Pottery"))) ] ]
							]
						]
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()
							[ SNew(STextBlock).Text(FText::FromString(TechTitle)).Font(FontSerifMed).ColorAndOpacity(CivUI::ScienceCyan).ShadowOffset(FVector2D(1, 1)).ShadowColorAndOpacity(CivUI::ShadowCol) ]
							+ SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 0)
							[ SNew(STextBlock).Text(FText::FromString(TechSub)).Font(FontBody).ColorAndOpacity(CivUI::IvoryText) ]
						]
					]
				]
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(2, 0, 0, 0)
		[
			MakeDecoButton(FText::FromString(TEXT("^")), &BrushTealHeader, CivUI::GoldBright, [PC]() { PC->TriggerToggleTechCollapsed(); }, 22, 22, 9)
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

	FName PortraitKey = TEXT("Portrait_Civ5_Warrior");
	if (Def)
	{
		if (Def->bCanFoundCity) PortraitKey = TEXT("Portrait_Civ5_Settler");
		else if (Def->bCanBuildImprovements) PortraitKey = TEXT("Portrait_Civ5_Worker");
		else if (Def->CombatClass == EUnitCombatClass::Archery) PortraitKey = TEXT("Portrait_Civ5_Archer");
	}

	// Authentic Civ V Bottom-Left Unit Selector & Docked Art Deco Action Panel
	auto MakeActionBtn = [&](FName IconKey, const FString& Tip, const FString& Hotkey, TFunction<void()> OnClick) -> TSharedRef<SWidget>
	{
		return SNew(SOverlay)
			+ SOverlay::Slot()
			[ MakeCircularIconButton(IconKey, Tip, 44, 34, OnClick) ]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 2, 1)
			[
				SNew(STextBlock).Text(FText::FromString(Hotkey)).Font(FontMicro)
				.ColorAndOpacity(CivUI::GoldBright).ShadowOffset(FVector2D(1, 1)).ShadowColorAndOpacity(CivUI::ShadowCol)
			];
	};

	TSharedRef<SVerticalBox> ActionIcons = SNew(SVerticalBox);
	if (Def && Def->bCanFoundCity)
	{
		ActionIcons->AddSlot().AutoHeight().Padding(0, 3)
		[ MakeActionBtn(TEXT("Act_FoundCity"), TEXT("Found City (B)"), TEXT("B"), [PC]() { PC->TriggerFoundCity(); }) ];
	}
	else if (Def && Def->bCanBuildImprovements)
	{
		ActionIcons->AddSlot().AutoHeight().Padding(0, 3)
		[ MakeActionBtn(TEXT("Act_Farm"), TEXT("Construct Farm (I)"), TEXT("I"), [PC]() { PC->TriggerBuildImprovement(); }) ];
	}
	ActionIcons->AddSlot().AutoHeight().Padding(0, 3)
	[ MakeActionBtn(TEXT("Act_Fortify"), TEXT("Fortify / Alert (F)"), TEXT("F"), [PC]() { PC->TriggerFortify(); }) ];
	ActionIcons->AddSlot().AutoHeight().Padding(0, 3)
	[ MakeActionBtn(TEXT("Act_Sleep"), TEXT("Sleep"), TEXT("Z"), [PC]() { PC->TriggerFortify(); }) ];
	ActionIcons->AddSlot().AutoHeight().Padding(0, 3)
	[ MakeActionBtn(TEXT("Act_Skip"), TEXT("Skip Turn (Space)"), TEXT("Spc"), [PC]() { PC->TriggerSkipUnit(); }) ];

	const FString PromoText = (U->FortifyTurns > 0) ? FString::Printf(TEXT("Fortified (+%d%%)"), U->FortifyTurns >= 2 ? 40 : 20)
		: ((Def && Def->bCanFoundCity) ? TEXT("Founds New City") : TEXT("Hold Right-Click to Preview Move"));

	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(10, 0, 0, 5)
		[
			SNew(SBorder).BorderImage(&BrushActionStrip).Padding(FMargin(5, 6))
			[ ActionIcons ]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			// Large 104px circular gilded Civ V Unit Portrait Medallion with museum oil painting!
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom)
			[
				SNew(SBox).WidthOverride(104.0f).HeightOverride(104.0f)
				[
					SNew(SBorder).BorderImage(&BrushMedallionRing).HAlign(HAlign_Fill).VAlign(VAlign_Fill).Padding(4)
					[ SNew(SBox).WidthOverride(96.0f).HeightOverride(96.0f)[ SNew(SImage).Image(GetIcon(PortraitKey)) ] ]
				]
			]
			// Attached Civ V deep-teal < UNIT > cycle header + sleek Art Deco stats & status tray
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(-10, 0, 0, 4)
			[
				SNew(SBox).WidthOverride(244.0f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SBorder).BorderImage(&BrushTealHeader).Padding(FMargin(10, 4))
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
							[ MakeDecoButton(FText::FromString(TEXT("<")), &BrushBtnDark, CivUI::GoldBright, [PC]() { PC->TriggerCycleUnit(-1); }, 22, 20, 10) ]
							+ SHorizontalBox::Slot().FillWidth(1.0f).HAlign(HAlign_Center).VAlign(VAlign_Center)
							[ SNew(STextBlock).Text(FText::FromString(UnitTitle)).Font(FontSerifMed).ColorAndOpacity(CivUI::GoldBright).ShadowOffset(FVector2D(1, 1)).ShadowColorAndOpacity(CivUI::ShadowCol) ]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
							[ MakeDecoButton(FText::FromString(TEXT(">")), &BrushBtnDark, CivUI::GoldBright, [PC]() { PC->TriggerCycleUnit(1); }, 22, 20, 10) ]
						]
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SBorder).BorderImage(&BrushGlassPanel).Padding(FMargin(14, 7))
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(SHorizontalBox)
								+ SHorizontalBox::Slot().FillWidth(1.0f)[ SNew(STextBlock).Text(FText::FromString(TEXT("Movement"))).Font(FontBody).ColorAndOpacity(CivUI::MutedText) ]
								+ SHorizontalBox::Slot().AutoWidth()[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%.1f / %.1f"), MovesF, MaxF))).Font(FontYieldNum).ColorAndOpacity(MovesF > 0.01f ? CivUI::FoodGreen : CivUI::MutedText) ]
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 0)
							[
								SNew(SHorizontalBox)
								+ SHorizontalBox::Slot().FillWidth(1.0f)[ SNew(STextBlock).Text(FText::FromString(Def && Def->CombatStrength > 0 ? TEXT("Combat Strength") : TEXT("Unit Health"))).Font(FontBody).ColorAndOpacity(CivUI::MutedText) ]
								+ SHorizontalBox::Slot().AutoWidth()[ SNew(STextBlock).Text(FText::FromString(Def && Def->CombatStrength > 0 ? FString::Printf(TEXT("%d   (HP %d)"), Def->CombatStrength, U->Health) : FString::Printf(TEXT("%d / 100"), U->Health))).Font(FontYieldNum).ColorAndOpacity(CivUI::GoldBright) ]
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)
							[
								SNew(STextBlock).Text(FText::FromString(PromoText)).Font(FontMicro).ColorAndOpacity(CivUI::ScienceCyan)
							]
						]
					]
				]
			]
		];
}

TSharedRef<SWidget> SSocietyCivHUD::BuildMapOptionsPopout()
{
	ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC || !PC->GetMapOptionsOpen() || PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap)
		return SNullWidget::NullWidget;

	return SNew(SBox).WidthOverride(206.0f)
		[
			SNew(SBorder).BorderImage(&BrushGlassPanel).Padding(FMargin(10, 8))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[ MakeMapOptionRow(TEXT("Hide Recommendations"), PC->GetHideRecommendations(), [PC]() { PC->TriggerToggleHideRecommendations(); }) ]
				+ SVerticalBox::Slot().AutoHeight()
				[ MakeMapOptionRow(TEXT("Resource Icons"), PC->GetShowResourceIcons(), [PC]() { PC->TriggerToggleResourceIcons(); }) ]
				+ SVerticalBox::Slot().AutoHeight()
				[ MakeMapOptionRow(TEXT("Yield Icons"), PC->GetShowYieldIcons(), [PC]() { PC->TriggerToggleYieldIcons(); }) ]
				+ SVerticalBox::Slot().AutoHeight()
				[ MakeMapOptionRow(TEXT("Hex Grid"), PC->GetShowHexGrid(), [PC]() { PC->TriggerToggleHexGrid(); }) ]
				+ SVerticalBox::Slot().AutoHeight()
				[ MakeMapOptionRow(TEXT("Trade Routes"), PC->GetShowTradeRoutes(), [PC]() { PC->TriggerToggleTradeRoutes(); }) ]
			]
		];
}

TSharedRef<SWidget> SSocietyCivHUD::BuildBottomRightMinimapDock()
{
	ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC || PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap) return SNullWidget::NullWidget;

	const FSocietyPlayerView& View = PC->GetLocalView();
	FString TurnLabel = TEXT("NEXT TURN");
	const FSlateBrush* TurnBrush = &BrushTealHeader;
	FLinearColor TurnCol = CivUI::GoldBright;

	const bool bHasReadyUnit = View.VisibleUnits.ContainsByPredicate([&](const FUnitState& U) { return U.OwnerPlayerId == View.ViewerPlayerId && U.MovesRemaining60 > 0; });
	if (View.SelfPlayer.bTurnReady)
	{
		TurnLabel = TEXT("WAITING FOR PLAYERS...");
		TurnBrush = &BrushBtnDark;
		TurnCol = CivUI::MutedText;
	}
	else if (bHasReadyUnit)
	{
		TurnLabel = TEXT("A UNIT NEEDS ORDERS");
		TurnBrush = &BrushTealHeader;
		TurnCol = CivUI::IvoryText;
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

	return SNew(SHorizontalBox)
		// Civ V Map Options Popout Menu anchored right beside the scroll icon!
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(0, 0, 6, 4)
		[ BuildMapOptionsPopout() ]
		// Vertical pair of compact circular Map Control buttons (42px with bold 32px full-fill icons!)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(0, 0, 6, 4)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
			[ MakeCircularIconButton(TEXT("Map_Options"), TEXT("Map Options (Yield Icons, Resource Icons, Hex Grid, Trade Routes)"), 42, 32, [PC]() { PC->TriggerToggleMapOptionsPopout(); }) ]
			+ SVerticalBox::Slot().AutoHeight()
			[ MakeCircularIconButton(TEXT("Map_Hex"), TEXT("Center Camera on Capital / Unit"), 42, 32, [PC]() {
				for (const FCityState& C : PC->GetLocalView().KnownCities) { if (C.OwnerPlayerId == PC->GetLocalView().ViewerPlayerId) { PC->FocusCameraOnHex(C.Coord); return; } }
				PC->TriggerCycleUnit(0);
			}) ]
		]
		// Slightly larger Minimap (284x176) + flush Action Banner (284x34)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 3)
			[
				MakeDecoButton(FText::FromString(TurnLabel), TurnBrush, TurnCol, [PC, bHasReadyUnit]() {
					if (bHasReadyUnit) PC->TriggerCycleUnit(1);
					else PC->TriggerEndTurnOrNextPrompt();
				}, 284.0f, 34.0f, 11)
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBox).WidthOverride(284.0f).HeightOverride(176.0f)
				[
					SNew(SBorder).BorderImage(&BrushGlassPanel).Padding(FMargin(5))
					[ SNew(SBorder).BorderImage(&BrushParchmentBg) ]
				]
			]
		];
}

TSharedRef<SWidget> SSocietyCivHUD::BuildRightNotifications()
{
	ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC || PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap) return SNullWidget::NullWidget;

	// Exact Civ V right-edge circular notification medallions stacked above the minimap!
	// First: glowing crimson City Bombard alert medallion whenever any city can shoot an enemy / barb camp within 2 hexes!
	TSharedRef<SVerticalBox> Col = SNew(SVerticalBox);
	for (const FCityState& C : PC->GetLocalView().KnownCities)
	{
		if (C.OwnerPlayerId == PC->GetLocalView().ViewerPlayerId && PC->HasAnyCityBombardTarget(C.CityId))
		{
			const int32 Cid = C.CityId;
			Col->AddSlot().AutoHeight().HAlign(HAlign_Right).Padding(0, 0, 0, 6)
			[
				MakeCircularIconButton(TEXT("Flag_Military"),
					FString::Printf(TEXT("%s CAN BOMBARD! Click to target enemy within 2 hexes"), *C.Name),
					50, 30, [PC, Cid]() { PC->StartCityBombard(Cid); }, &BrushBombardBtn)
			];
		}
	}
	const TArray<FString>& Notes = PC->GetLocalView().SelfPlayer.RecentNotifications;
	for (int32 i = Notes.Num() - 1; i >= FMath::Max(0, Notes.Num() - 3); --i)
	{
		Col->AddSlot().AutoHeight().HAlign(HAlign_Right).Padding(0, 0, 0, 6)
		[
			MakeCircularIconButton(TEXT("Act_FoundCity"), Notes[i], 48, 30, [PC]() { PC->TriggerCycleUnit(0); }, &BrushNotifCircle)
		];
	}
	return Col;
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
	TSharedRef<SHorizontalBox> YRow = SNew(SHorizontalBox);
	if (Y.Food > 0)       YRow->AddSlot().AutoWidth()[ MakeTopYieldItem(TEXT("Yield_Food"), FString::Printf(TEXT("%d"), Y.Food), CivUI::FoodGreen) ];
	if (Y.Production > 0) YRow->AddSlot().AutoWidth()[ MakeTopYieldItem(TEXT("Yield_Prod"), FString::Printf(TEXT("%d"), Y.Production), CivUI::ProdAmber) ];
	if (Y.Gold > 0)       YRow->AddSlot().AutoWidth()[ MakeTopYieldItem(TEXT("Yield_Gold"), FString::Printf(TEXT("%d"), Y.Gold), CivUI::GoldYieldCol) ];

	FString Sub;
	if (!Tile->ResourceId.IsNone()) Sub += FString::Printf(TEXT("Resource: %s   "), *Tile->ResourceId.ToString().Replace(TEXT("RES_"), TEXT("")));
	if (Tile->bHasAncientRuin) Sub += TEXT("Ancient Ruins   ");
	if (Tile->bHasBarbarianCamp) Sub += TEXT("Barbarian Encampment   ");
	if (Sub.IsEmpty()) Sub = FString::Printf(TEXT("Hex (%d, %d)"), Tile->Coord.X, Tile->Coord.Y);

	return SNew(SBox).MinDesiredWidth(210.0f)
		[
			SNew(SBorder).BorderImage(&BrushTooltip).Padding(FMargin(10, 6))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ SNew(STextBlock).Text(FText::FromString(Desc)).Font(FontSerifSmall).ColorAndOpacity(CivUI::GoldBright) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 2)[ YRow ]
				+ SVerticalBox::Slot().AutoHeight()[ SNew(STextBlock).Text(FText::FromString(Sub)).Font(FontMicro).ColorAndOpacity(CivUI::MutedText) ]
			]
		];
}

TSharedRef<SWidget> SSocietyCivHUD::BuildCombatPreviewCard()
{
	ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC || PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap) return SNullWidget::NullWidget;
	FCombatPreview Preview; FString AttName, DefName; bool bReversed = false;
	if (!PC->ComputeHoveredCombatPreview(Preview, AttName, DefName, bReversed) || !Preview.bValid)
		return SNullWidget::NullWidget;

	const FString Header = bReversed ? TEXT("REVERSE COMBAT PREVIEW  [LEKMOD CTRL]") : TEXT("COMBAT PREVIEW  (Hold CTRL: Reverse)");
	FString ModLine;
	for (int32 i = 0; i < FMath::Min(3, Preview.Modifiers.Num()); ++i) { if (i > 0) ModLine += TEXT("  •  "); ModLine += Preview.Modifiers[i]; }

	return SNew(SBox).WidthOverride(410.0f)
		[
			SNew(SBorder).BorderImage(&BrushGlassPanel).Padding(FMargin(14, 10))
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
	ProdList->AddSlot().AutoHeight().Padding(0, 0, 0, 6)[ SNew(STextBlock).Text(FText::FromString(TEXT("UNITS"))).Font(FontSerifSmall).ColorAndOpacity(CivUI::GoldBright) ];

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
			[ MakeDecoButton(FText::FromString(FString::Printf(TEXT("%s  (%dT)"), *U.DisplayName, Turns)), &BrushBtnDark, CivUI::IvoryText, [PC, CityId, UId]() { PC->TriggerSetCityProduction(CityId, EProductionKind::Unit, UId); }, 0, 28, 10) ]
			+ SHorizontalBox::Slot().AutoWidth()
			[ MakeDecoButton(FText::FromString(FString::Printf(TEXT("$%d"), GoldCost)), View.SelfPlayer.Gold >= GoldCost ? &BrushBtnGold : &BrushBtnDark, CivUI::GoldYieldCol, [PC, CityId, UId]() { PC->TriggerPurchaseWithGold(CityId, EProductionKind::Unit, UId); }, 64, 28, 10) ]
		];
	}

	ProdList->AddSlot().AutoHeight().Padding(0, 10, 0, 6)[ SNew(STextBlock).Text(FText::FromString(TEXT("BUILDINGS & WONDERS"))).Font(FontSerifSmall).ColorAndOpacity(CivUI::GoldBright) ];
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
			[ MakeDecoButton(FText::FromString(FString::Printf(TEXT("%s  (%dT)"), *B.DisplayName, Turns)), &BrushBtnDark, CivUI::IvoryText, [PC, CityId, Kind, BId]() { PC->TriggerSetCityProduction(CityId, Kind, BId); }, 0, 28, 10) ]
			+ SHorizontalBox::Slot().AutoWidth()
			[ B.bIsWorldWonder ? SNullWidget::NullWidget : MakeDecoButton(FText::FromString(FString::Printf(TEXT("$%d"), GoldCost)), View.SelfPlayer.Gold >= GoldCost ? &BrushBtnGold : &BrushBtnDark, CivUI::GoldYieldCol, [PC, CityId, BId]() { PC->TriggerPurchaseWithGold(CityId, EProductionKind::Building, BId); }, 64, 28, 10) ]
		];
	}

	return SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 40, 0, 0)
		[
			SNew(SBorder).BorderImage(&BrushTealHeader).Padding(FMargin(28, 8))
			[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%s   •   POPULATION %d   •   HP %d/%d"), *City->Name.ToUpper(), City->Population, City->Health, City->MaxHealth))).Font(FontSerifTitle).ColorAndOpacity(CivUI::GoldBright).ShadowOffset(FVector2D(1, 1)).ShadowColorAndOpacity(CivUI::ShadowCol) ]
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Fill).Padding(10, 42, 0, 56)
		[
			SNew(SBox).WidthOverride(306.0f)
			[
				SNew(SBorder).BorderImage(&BrushGlassPanel).Padding(FMargin(12, 10))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)[ SNew(STextBlock).Text(FText::FromString(TEXT("CHOOSE PRODUCTION"))).Font(FontSerifMed).ColorAndOpacity(CivUI::GoldBright) ]
					+ SVerticalBox::Slot().FillHeight(1.0f)[ SNew(SScrollBox) + SScrollBox::Slot()[ ProdList ] ]
				]
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0, 42, 10, 0)
		[
			SNew(SBox).WidthOverride(236.0f)
			[
				SNew(SBorder).BorderImage(&BrushGlassPanel).Padding(FMargin(12, 10))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)[ SNew(STextBlock).Text(FText::FromString(TEXT("CITY OUTPUT"))).Font(FontSerifMed).ColorAndOpacity(CivUI::GoldBright) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)[ MakeTopYieldItem(TEXT("Yield_Food"),    FString::Printf(TEXT("Food: %+d / turn"), City->CachedYields.Food), CivUI::FoodGreen) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)[ MakeTopYieldItem(TEXT("Yield_Prod"),    FString::Printf(TEXT("Prod: %+d / turn"), City->CachedYields.Production), CivUI::ProdAmber) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)[ MakeTopYieldItem(TEXT("Yield_Gold"),    FString::Printf(TEXT("Gold: %+d / turn"), City->CachedYields.Gold), CivUI::GoldYieldCol) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)[ MakeTopYieldItem(TEXT("Yield_Science"), FString::Printf(TEXT("Science: %+d / turn"), City->CachedYields.Science), CivUI::ScienceCyan) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)[ MakeTopYieldItem(TEXT("Yield_Culture"), FString::Printf(TEXT("Culture: %+d / turn"), City->CachedYields.Culture), CivUI::CultureViolet) ]
				]
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 14)
		[ MakeDecoButton(FText::FromString(TEXT("RETURN TO MAP")), &BrushTealHeader, CivUI::GoldBright, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::WorldMap); }, 220.0f, 36.0f, 12) ];
}

TSharedRef<SWidget> SSocietyCivHUD::BuildTechTreeModal()
{
	ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC || !PC->GetClientRuleset()) return SNullWidget::NullWidget;
	const FSocietyPlayerView& View = PC->GetLocalView();
	const USocietyRuleset* Ruleset = PC->GetClientRuleset();
	const int32 SciPerTurn = FMath::Max(1, View.SelfPlayer.LastTurnYields.Science);

	// Authentic Civ V BNW Tech Tree Canvas:
	// - Horizontal Era Banners (ANCIENT ERA | CLASSICAL ERA)
	// - Fixed (GridX, GridY) Civ V Tech Cards with circular tech medallions, turn badges, and live unit/building unlock pills!
	// - Solid Civ V prerequisite connector pipes drawn directly in PaintTechTreeConnections()!
	CachedTechNodes.Reset();
	constexpr float CardW = 246.0f;
	constexpr float CardH = 74.0f;
	constexpr float ColPitch = 294.0f;
	constexpr float RowPitch = 92.0f;
	constexpr float CanvasPadX = 36.0f;
	constexpr float CanvasPadY = 54.0f;

	TSharedRef<SOverlay> TreeCanvas = SNew(SOverlay);

	// Era Band Header Backgrounds (Ancient cols 0..2, Classical cols 3..4)
	TreeCanvas->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(CanvasPadX, 10, 0, 0)
	[
		SNew(SBox).WidthOverride(ColPitch * 3.0f - 28.0f).HeightOverride(30.0f)
		[
			SNew(SBorder).BorderImage(&BrushTealHeader).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[ SNew(STextBlock).Text(FText::FromString(TEXT("ANCIENT ERA"))).Font(FontSerifMed).ColorAndOpacity(CivUI::GoldBright) ]
		]
	];
	TreeCanvas->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(CanvasPadX + ColPitch * 3.0f, 10, 0, 0)
	[
		SNew(SBox).WidthOverride(ColPitch * 2.0f - 28.0f).HeightOverride(30.0f)
		[
			SNew(SBorder).BorderImage(&BrushTealHeader).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[ SNew(STextBlock).Text(FText::FromString(TEXT("CLASSICAL ERA"))).Font(FontSerifMed).ColorAndOpacity(CivUI::GoldBright) ]
		]
	];

	// Group techs by column and sort by GridY so cards never collide vertically!
	TMap<int32, TArray<const FTechDef*>> ByCol;
	for (const TPair<FName, FTechDef>& Pair : Ruleset->GetAllTechs())
	{
		ByCol.FindOrAdd(Pair.Value.GridX).Add(&Pair.Value);
	}

	float MaxCanvasW = CanvasPadX * 2.0f + ColPitch * 5.0f;
	float MaxCanvasH = CanvasPadY + RowPitch * 6.0f;

	for (TPair<int32, TArray<const FTechDef*>>& ColPair : ByCol)
	{
		ColPair.Value.Sort([](const FTechDef& A, const FTechDef& B) { return A.GridY < B.GridY; });
		const int32 GX = ColPair.Key;
		for (int32 SlotRow = 0; SlotRow < ColPair.Value.Num(); ++SlotRow)
		{
			const FTechDef* T = ColPair.Value[SlotRow];
			const int32 RowY = FMath::Max(SlotRow, T->GridY);
			const float X = CanvasPadX + GX * ColPitch;
			const float Y = CanvasPadY + RowY * RowPitch;
			MaxCanvasH = FMath::Max(MaxCanvasH, Y + CardH + 36.0f);

			const bool bDone = View.SelfPlayer.UnlockedTechs.Contains(T->Id);
			const bool bCur  = (View.SelfPlayer.CurrentResearchTech == T->Id);
			bool bAvail = !bDone;
			for (FName Pre : T->Prerequisites)
			{
				if (!View.SelfPlayer.UnlockedTechs.Contains(Pre)) { bAvail = false; break; }
			}

			const FSlateBrush* CardBrush = bDone ? &BrushTechDone : (bCur ? &BrushBtnBlue : (bAvail ? &BrushTechAvail : &BrushTechLocked));
			const FLinearColor TitleCol  = bDone ? CivUI::IvoryText : (bCur ? CivUI::IvoryText : (bAvail ? CivUI::GoldBright : CivUI::MutedText));
			const int32 RemCost = bCur ? FMath::Max(1, T->CostQuick - View.SelfPlayer.CurrentResearchProgress) : T->CostQuick;
			const int32 Turns = FMath::Max(1, FMath::CeilToInt(static_cast<float>(RemCost) / SciPerTurn));
			const FString RightTag = bDone ? TEXT("DONE") : FString::Printf(TEXT("%dT"), Turns);

			// Collect live Unit & Building unlocks for this tech!
			FString UnlockSummary;
			int32 UnlockCount = 0;
			for (const TPair<FName, FUnitDef>& UP : Ruleset->GetAllUnits())
			{
				if (UP.Value.PrereqTech == T->Id && UnlockCount < 3)
				{
					if (UnlockCount > 0) UnlockSummary += TEXT(" • ");
					UnlockSummary += UP.Value.DisplayName;
					++UnlockCount;
				}
			}
			for (const TPair<FName, FBuildingDef>& BP : Ruleset->GetAllBuildings())
			{
				if (BP.Value.PrereqTech == T->Id && UnlockCount < 3)
				{
					if (UnlockCount > 0) UnlockSummary += TEXT(" • ");
					UnlockSummary += BP.Value.DisplayName;
					++UnlockCount;
				}
			}
			if (UnlockSummary.IsEmpty()) UnlockSummary = FString::Printf(TEXT("Cost: %d Science"), T->CostQuick);

			const FName TId = T->Id;
			CachedTechNodes.Add({ TId, FVector2D(X + CardW * 0.5f, Y + CardH * 0.5f), FVector2D(X, Y + CardH * 0.5f), FVector2D(X + CardW, Y + CardH * 0.5f) });

			TreeCanvas->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(X, Y, 0, 0)
			[
				SNew(SBox).WidthOverride(CardW).HeightOverride(CardH)
				[
					SNew(SButton)
					.ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
					.ContentPadding(FMargin(0))
					.OnClicked_Lambda([PC, TId]() { PC->TriggerSelectResearch(TId); return FReply::Handled(); })
					[
						SNew(SBorder).BorderImage(CardBrush).Padding(FMargin(8, 6))
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 9, 0)
							[
								SNew(SBox).WidthOverride(48.0f).HeightOverride(48.0f)
								[
									SNew(SBorder).BorderImage(&BrushTechRing).HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(2)
									[ SNew(SBox).WidthOverride(42.0f).HeightOverride(42.0f)[ SNew(SImage).Image(GetIcon(ResolveTechIconKey(TId))) ] ]
								]
							]
							+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
							[
								SNew(SVerticalBox)
								+ SVerticalBox::Slot().AutoHeight()
								[
									SNew(SHorizontalBox)
									+ SHorizontalBox::Slot().FillWidth(1.0f)
									[ SNew(STextBlock).Text(FText::FromString(T->DisplayName)).Font(FontSerifSmall).ColorAndOpacity(TitleCol).ShadowOffset(FVector2D(1, 1)).ShadowColorAndOpacity(CivUI::ShadowCol) ]
									+ SHorizontalBox::Slot().AutoWidth().Padding(4, 0, 0, 0)
									[ SNew(STextBlock).Text(FText::FromString(RightTag)).Font(FontYieldNum).ColorAndOpacity(bDone ? CivUI::FoodGreen : CivUI::IvoryText) ]
								]
								+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)
								[
									SNew(STextBlock).Text(FText::FromString(UnlockSummary)).Font(FontMicro).ColorAndOpacity(bDone || bAvail || bCur ? CivUI::IvoryText : CivUI::MutedText).AutoWrapText(true)
								]
							]
						]
					]
				]
			];
		}
	}

	return SNew(SBorder).BorderImage(&BrushTopBar).Padding(FMargin(18, 40, 18, 16))
		[
			SNew(SBorder).BorderImage(&BrushGlassPanel).Padding(FMargin(16, 12))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
					[ SNew(STextBlock).Text(FText::FromString(TEXT("TECHNOLOGY TREE  —  CIVILIZATION V / LEKMOD v35.4"))).Font(FontSerifTitle).ColorAndOpacity(CivUI::GoldBright) ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[ MakeDecoButton(FText::FromString(TEXT("CLOSE (ESC)")), &BrushTealHeader, CivUI::GoldBright, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::WorldMap); }, 140, 30, 10) ]
				]
				+ SVerticalBox::Slot().FillHeight(1.0f)
				[
					SNew(SScrollBox).Orientation(Orient_Horizontal)
					+ SScrollBox::Slot()
					[
						SNew(SScrollBox).Orientation(Orient_Vertical)
						+ SScrollBox::Slot()
						[
							SNew(SBox).MinDesiredWidth(MaxCanvasW).MinDesiredHeight(MaxCanvasH)
							[ TreeCanvas ]
						]
					]
				]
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
		{ TEXT("POLICY_LIBERTY"),   TEXT("LIBERTY"),   TEXT("+1 Production in every City for rapid expansion.") },
		{ TEXT("POLICY_HONOR"),     TEXT("HONOR"),     TEXT("+33% Combat vs Barbarians & Culture from kills.") },
		{ TEXT("POLICY_PIETY"),     TEXT("PIETY"),     TEXT("+1 Faith per City & doubled Shrine/Temple speed.") }
	};
	TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	for (const FPolDef& P : Pols)
	{
		const bool bHas = Self.AdoptedPolicies.Contains(P.Id);
		const FName PId = P.Id;
		Row->AddSlot().FillWidth(1.0f).Padding(8, 0)
		[
			SNew(SBorder).BorderImage(&BrushGlassSubtle).Padding(FMargin(14, 16))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 12)[ SNew(STextBlock).Text(FText::FromString(P.Name)).Font(FontSerifMed).ColorAndOpacity(CivUI::GoldBright) ]
				+ SVerticalBox::Slot().FillHeight(1.0f)[ SNew(STextBlock).Text(FText::FromString(P.Desc)).Font(FontBody).ColorAndOpacity(CivUI::IvoryText).AutoWrapText(true) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 14, 0, 0)[ MakeDecoButton(FText::FromString(bHas ? TEXT("ADOPTED") : TEXT("ADOPT POLICY")), bHas ? &BrushBtnBlue : (Self.Culture >= Self.NextPolicyCultureCost ? &BrushBtnGold : &BrushBtnDark), CivUI::IvoryText, [PC, PId]() { PC->TriggerAdoptPolicy(PId); }, 0, 34, 10) ]
			]
		];
	}

	return SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(860.0f).HeightOverride(390.0f)
			[
				SNew(SBorder).BorderImage(&BrushGlassPanel).Padding(FMargin(22, 18))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 16)[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("SOCIAL POLICIES   •   Culture %d / %d"), Self.Culture, Self.NextPolicyCultureCost))).Font(FontSerifTitle).ColorAndOpacity(CivUI::GoldBright) ]
					+ SVerticalBox::Slot().FillHeight(1.0f)[ Row ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 16, 0, 0)[ MakeDecoButton(FText::FromString(TEXT("CLOSE")), &BrushTealHeader, CivUI::GoldBright, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::WorldMap); }, 180, 34, 11) ]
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
				[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("P%d  %s   •   Score %d   •   %s"), Sum.PlayerId + 1, *Sum.CivilizationId.ToString().Replace(TEXT("CIV_"), TEXT("")), Sum.Score, Sum.bConnected ? TEXT("HUMAN") : TEXT("AI")))).Font(FontSerifSmall).ColorAndOpacity(bSelf ? CivUI::GoldBright : CivUI::IvoryText) ]
				+ SHorizontalBox::Slot().AutoWidth()
				[ bSelf ? SNullWidget::NullWidget : MakeDecoButton(FText::FromString(bWar ? TEXT("MAKE PEACE") : TEXT("DECLARE WAR")), bWar ? &BrushBtnBlue : &BrushBtnDark, bWar ? CivUI::ScienceCyan : CivUI::DangerRed, [PC, TargetId, bWar]() { if (bWar) PC->TriggerOfferPeace(TargetId); else PC->TriggerDeclareWar(TargetId); }, 126, 28, 9) ]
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
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 14)[ SNew(STextBlock).Text(FText::FromString(TEXT("DIPLOMACY & WORLD SCOREBOARD"))).Font(FontSerifTitle).ColorAndOpacity(CivUI::GoldBright) ]
					+ SVerticalBox::Slot().AutoHeight()[ List ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 14, 0, 0)[ MakeDecoButton(FText::FromString(TEXT("CLOSE")), &BrushTealHeader, CivUI::GoldBright, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::WorldMap); }, 180, 34, 11) ]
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
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ SNew(STextBlock).Text(FText::FromString(TEXT("SOCIETY V"))).Font(FontSerifTitle).ColorAndOpacity(CivUI::GoldBright) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 2, 0, 16)[ SNew(STextBlock).Text(FText::FromString(TEXT("Civilization V  •  Lekmod v35.4  •  Authoritative Netcode"))).Font(FontMicro).ColorAndOpacity(CivUI::MutedText) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)[ MakeDecoButton(FText::FromString(TEXT("RESUME GAME")), &BrushTealHeader, CivUI::GoldBright, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::WorldMap); }, 0, 36, 12) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[ MakeDecoButton(FText::FromString(FString::Printf(TEXT("Civilization:  %s"), *PC->GetLobbyCivId().ToString().Replace(TEXT("CIV_"), TEXT("")))), &BrushBtnDark, CivUI::IvoryText, [PC, this]() { PC->CycleLobbyCiv(); RefreshFromController(); }, 0, 30, 10) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[ MakeDecoButton(FText::FromString(FString::Printf(TEXT("Map Size:  %s"), *PC->GetLobbyMapSizeLabel())), &BrushBtnDark, CivUI::IvoryText, [PC, this]() { PC->CycleLobbyMapSize(); RefreshFromController(); }, 0, 30, 10) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[ MakeDecoButton(FText::FromString(FString::Printf(TEXT("Turn Mode:  %s"), *PC->GetLobbyTurnModeLabel())), &BrushBtnDark, CivUI::IvoryText, [PC, this]() { PC->CycleLobbyTurnMode(); RefreshFromController(); }, 0, 30, 10) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[ MakeDecoButton(FText::FromString(FString::Printf(TEXT("Lekmod No Destructive Recapture:  %s"), PC->GetLobbyNoDestructiveRecapture() ? TEXT("ON") : TEXT("OFF"))), &BrushBtnDark, CivUI::IvoryText, [PC, this]() { PC->ToggleLobbyNoDestructiveRecapture(); RefreshFromController(); }, 0, 30, 10) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)[ MakeDecoButton(FText::FromString(FString::Printf(TEXT("Lekmod Randomized Activation Order:  %s"), PC->GetLobbyRandomActivation() ? TEXT("ON") : TEXT("OFF"))), &BrushBtnDark, CivUI::IvoryText, [PC, this]() { PC->ToggleLobbyRandomActivation(); RefreshFromController(); }, 0, 30, 10) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(0, 0, 6, 0)[ MakeDecoButton(FText::FromString(TEXT("NEW SINGLEPLAYER")), &BrushTealHeader, CivUI::GoldBright, [PC]() { PC->StartNewSingleplayerGame(); }, 0, 34, 10) ]
						+ SHorizontalBox::Slot().FillWidth(1.0f)[ MakeDecoButton(FText::FromString(TEXT("HOST MULTIPLAYER")), &BrushBtnBlue, CivUI::IvoryText, [PC]() { PC->HostMultiplayerListenGame(); }, 0, 34, 10) ]
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(0, 0, 6, 0)[ MakeDecoButton(FText::FromString(FString::Printf(TEXT("Server: %s"), *PC->GetJoinHostIP())), &BrushBtnDark, CivUI::IvoryText, [PC, this]() { PC->CycleJoinHostPreset(); RefreshFromController(); }, 0, 32, 10) ]
						+ SHorizontalBox::Slot().AutoWidth()[ MakeDecoButton(FText::FromString(TEXT("JOIN MP")), &BrushBtnBlue, CivUI::IvoryText, [PC]() { PC->JoinMultiplayerServer(); }, 130, 32, 10) ]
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

	RootOverlay->AddSlot().HAlign(HAlign_Fill).VAlign(VAlign_Top)[ BuildTopBar() ];
	RootOverlay->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(6, 38, 0, 0)[ BuildTopLeftTechDock() ];
	RootOverlay->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 10, 232)[ BuildRightNotifications() ];
	RootOverlay->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(6, 0, 0, 6)[ BuildBottomLeftUnitDock() ];
	RootOverlay->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 6, 6)[ BuildBottomRightMinimapDock() ];
	RootOverlay->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 68, 232)[ SAssignNew(HoverTooltipBox, SBox)[ BuildHoveredTileTooltip() ] ];
	RootOverlay->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 12)[ SAssignNew(CombatPreviewBox, SBox)[ BuildCombatPreviewCard() ] ];
	RootOverlay->AddSlot().HAlign(HAlign_Fill).VAlign(VAlign_Fill)[ BuildActiveModalScreen() ];
}

void SSocietyCivHUD::RefreshHoverWidgets()
{
	if (HoverTooltipBox.IsValid())
	{
		HoverTooltipBox->SetContent(BuildHoveredTileTooltip());
	}
	if (CombatPreviewBox.IsValid())
	{
		CombatPreviewBox->SetContent(BuildCombatPreviewCard());
	}
}

void SSocietyCivHUD::PaintMovePreviewAndBombardTargets(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const
{
	const ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC || !PC->GetHexMapActor() || PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap) return;

	const ASocietyHexMapActor* MapActor = PC->GetHexMapActor();
	const float InvScale = (AllottedGeometry.Scale > 0.01f) ? (1.0f / AllottedGeometry.Scale) : 1.0f;
	const FVector2D LocalSize = AllottedGeometry.GetLocalSize();
	const TSharedRef<FSlateFontMeasure> FontMeasure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();

	auto DrawHexRing = [&](const FHexCoord& Hex, const FLinearColor& FillCol, const FLinearColor& LineCol, float Thickness)
	{
		const FVector CenterW = Hex.ToWorldPosition(MapActor->HexRadius, 0.0f);
		TArray<FVector2D> Pts;
		Pts.Reserve(7);
		for (int32 i = 0; i <= 6; ++i)
		{
			const float Ang = FMath::DegreesToRadians(60.0f * (i % 6) - 30.0f);
			const float WX = CenterW.X + MapActor->HexRadius * 0.90f * FMath::Cos(Ang);
			const float WY = CenterW.Y + MapActor->HexRadius * 0.90f * FMath::Sin(Ang);
			const float WZ = FMath::Max(1.0f, MapActor->SampleTerrainHeight(WX, WY)) + 6.0f;
			FVector2D SPx;
			if (!PC->ProjectWorldLocationToScreen(FVector(WX, WY, WZ), SPx, true)) return;
			Pts.Add(SPx * InvScale);
		}
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(), Pts, ESlateDrawEffect::None, FLinearColor(0, 0, 0, 0.45f), true, Thickness + 2.5f);
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 1, AllottedGeometry.ToPaintGeometry(), Pts, ESlateDrawEffect::None, LineCol, true, Thickness);

		// Subtle transparent hex-center disc highlight
		FVector2D CenterPx;
		if (FillCol.A > 0.01f && PC->ProjectWorldLocationToScreen(FVector(CenterW.X, CenterW.Y, FMath::Max(1.0f, MapActor->SampleTerrainHeight(CenterW.X, CenterW.Y)) + 6.0f), CenterPx, true))
		{
			const FVector2D CP = CenterPx * InvScale;
			const float DiscSz = 62.0f;
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId,
				AllottedGeometry.ToPaintGeometry(FVector2D(DiscSz, DiscSz), FSlateLayoutTransform(CP - FVector2D(DiscSz * 0.5f, DiscSz * 0.5f))),
				&BrushGlowHalo, ESlateDrawEffect::None, FillCol);
		}
	};

	// 1. Live Hold Right-Click Move Path Preview + Transparent Hover Hex Selection + Turn Count Badge!
	if (PC->IsMovePreviewActive())
	{
		const FHexCoord DestHex = PC->GetHoveredHex();
		const bool bAttack = PC->GetMovePreviewIsAttack();
		const FLinearColor PathCol = bAttack ? CivUI::DangerRed : CivUI::ScienceCyan;
		const FLinearColor HoverFill = bAttack ? FLinearColor(0.92f, 0.22f, 0.22f, 0.22f) : FLinearColor(0.98f, 0.86f, 0.42f, 0.22f);

		// Transparent selection ring on hovered destination tile
		DrawHexRing(DestHex, HoverFill, bAttack ? CivUI::DangerRed : CivUI::GoldBright, 3.0f);

		const TArray<FHexCoord>& Path = PC->GetMovePreviewPath();
		if (Path.Num() >= 2)
		{
			TArray<FVector2D> ScreenPts;
			ScreenPts.Reserve(Path.Num());
			for (const FHexCoord& H : Path)
			{
				const FVector W = H.ToWorldPosition(MapActor->HexRadius, MapActor->GetHexCenterSurfaceZ(H) + 12.0f);
				FVector2D SPx;
				if (PC->ProjectWorldLocationToScreen(W, SPx, true)) ScreenPts.Add(SPx * InvScale);
			}
			if (ScreenPts.Num() >= 2)
			{
				FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 1, AllottedGeometry.ToPaintGeometry(), ScreenPts, ESlateDrawEffect::None, FLinearColor(0.0f, 0.0f, 0.0f, 0.65f), true, 6.5f);
				FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 2, AllottedGeometry.ToPaintGeometry(), ScreenPts, ESlateDrawEffect::None, PathCol, true, 3.6f);

				// Civ V Turn-Count Circle Badge at destination hex!
				const int32 Turns = FMath::Max(1, PC->GetMovePreviewTurns());
				const FVector2D EndP = ScreenPts.Last();
				const float BadgeD = 34.0f;
				const FVector2D BTL = EndP - FVector2D(BadgeD * 0.5f, BadgeD * 0.5f);
				FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 3,
					AllottedGeometry.ToPaintGeometry(FVector2D(BadgeD, BadgeD), FSlateLayoutTransform(BTL)),
					bAttack ? &BrushBombardBtn : &BrushPopCircle, ESlateDrawEffect::None, bAttack ? CivUI::DangerRed : CivUI::TealHeader);
				const FString TurnStr = FString::Printf(TEXT("%d"), Turns);
				const FVector2D TSz = FontMeasure->Measure(TurnStr, FontSerifMed);
				FSlateDrawElement::MakeText(OutDrawElements, LayerId + 4,
					AllottedGeometry.ToPaintGeometry(TSz, FSlateLayoutTransform(BTL + FVector2D((BadgeD - TSz.X) * 0.5f, (BadgeD - TSz.Y) * 0.5f))),
					TurnStr, FontSerifMed, ESlateDrawEffect::None, CivUI::GoldBright);
			}
		}
	}

	// 2. City Bombard Mode: highlight all valid enemies / Barbarian Encampments within range 2 in glowing crimson!
	if (PC->GetBombardingCityId() != INDEX_NONE)
	{
		TArray<FHexCoord> Targets;
		PC->GetCityBombardTargets(PC->GetBombardingCityId(), Targets);
		for (const FHexCoord& T : Targets)
		{
			DrawHexRing(T, FLinearColor(0.95f, 0.16f, 0.16f, 0.28f), CivUI::DangerRed, 3.8f);
		}
	}
}

void SSocietyCivHUD::PaintOnMapYieldsAndResources(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const
{
	const ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC || !PC->GetHexMapActor() || PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap) return;

	const bool bYields = PC->GetShowYieldIcons();
	const bool bResources = PC->GetShowResourceIcons();
	if (!bYields && !bResources) return;

	const FSocietyPlayerView& View = PC->GetLocalView();
	const ASocietyHexMapActor* MapActor = PC->GetHexMapActor();
	const float InvScale = (AllottedGeometry.Scale > 0.01f) ? (1.0f / AllottedGeometry.Scale) : 1.0f;
	const FVector2D LocalSize = AllottedGeometry.GetLocalSize();

	const FSlateBrush* FoodBrush = GetIcon(TEXT("Yield_Food"));
	const FSlateBrush* ProdBrush = GetIcon(TEXT("Yield_Prod"));
	const FSlateBrush* GoldBrush = GetIcon(TEXT("Yield_Gold"));

	for (const FPlayerViewTile& Tile : View.Tiles)
	{
		if (Tile.Visibility == ETileVisibility::Unexplored) continue;

		const FVector WorldCenter = Tile.Coord.ToWorldPosition(MapActor->HexRadius, MapActor->GetHexCenterSurfaceZ(Tile.Coord) + 6.0f);
		FVector2D ScreenPx;
		if (!PC->ProjectWorldLocationToScreen(WorldCenter, ScreenPx, true)) continue;
		const FVector2D Pos = ScreenPx * InvScale;
		if (Pos.X < 20 || Pos.X > LocalSize.X - 20 || Pos.Y < 40 || Pos.Y > LocalSize.Y - 40) continue;

		// 1. Crisp Civ V Stacked On-Map Yield Orbs (matching user's reference screenshot!)
		if (bYields && Tile.Elevation != EPlotElevation::Mountain)
		{
			const FYieldBundle Y = PC->EvaluateLocalTileYield(Tile);
			struct FPip { const FSlateBrush* Brush; };
			TArray<FPip, TInlineAllocator<8>> Pips;
			for (int32 i = 0; i < FMath::Min(Y.Food, 4); ++i)       Pips.Add({ FoodBrush });
			for (int32 i = 0; i < FMath::Min(Y.Production, 4); ++i) Pips.Add({ ProdBrush });
			for (int32 i = 0; i < FMath::Min(Y.Gold, 3); ++i)       Pips.Add({ GoldBrush });

			if (Pips.Num() > 0)
			{
				// Bold, clearly readable 27px Civ V on-map Yield Orbs (matching user's Civ V reference screenshot!)
				const float IconSz = 27.0f;
				const float StepSz = 24.0f;
				const int32 Rows = FMath::Min(2, Pips.Num());
				const int32 Cols = FMath::CeilToInt(Pips.Num() / static_cast<float>(Rows));
				const float StartX = Pos.X - ((Cols - 1) * StepSz + IconSz) * 0.5f;
				const float StartY = Pos.Y - ((Rows - 1) * StepSz + IconSz) * 0.5f + 4.0f;
				for (int32 idx = 0; idx < Pips.Num(); ++idx)
				{
					const int32 r = idx % Rows;
					const int32 c = idx / Rows;
					FSlateDrawElement::MakeBox(OutDrawElements, LayerId,
						AllottedGeometry.ToPaintGeometry(FVector2D(IconSz, IconSz), FSlateLayoutTransform(FVector2D(StartX + c * StepSz, StartY + r * StepSz))),
						Pips[idx].Brush, ESlateDrawEffect::None, FLinearColor::White);
				}
			}
		}

		// 2. Large 62px Civ V Speech-Bubble Resource Pin placed cleanly on the upper-left EDGE of the tile
		//    with its gold-rimmed pointer tail aimed inward toward the tile's resource!
		if (bResources && !Tile.ResourceId.IsNone())
		{
			const FName ResKey = ResolveResourceIconKey(Tile.ResourceId);
			const FVector EdgeWorld = Tile.Coord.ToWorldPosition(MapActor->HexRadius, MapActor->GetHexCenterSurfaceZ(Tile.Coord) + 12.0f)
				+ FVector(-MapActor->HexRadius * 0.42f, -MapActor->HexRadius * 0.46f, 0.0f);
			FVector2D EdgeScreenPx;
			const FVector2D AnchorPos = PC->ProjectWorldLocationToScreen(EdgeWorld, EdgeScreenPx, true) ? (EdgeScreenPx * InvScale) : (Pos + FVector2D(-34.0f, -34.0f));
			const float PinSz = 62.0f;
			// Anchor the pointer tip (at 0.94, 0.94 of sprite) right at the upper-left edge of the tile!
			const FVector2D ResPos(AnchorPos.X - PinSz * 0.88f, AnchorPos.Y - PinSz * 0.86f);
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 1,
				AllottedGeometry.ToPaintGeometry(FVector2D(PinSz, PinSz), FSlateLayoutTransform(ResPos)),
				GetIcon(ResKey), ESlateDrawEffect::None, FLinearColor::White);
		}
	}
}

void SSocietyCivHUD::PaintWorldBannersAndFlags(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const
{
	const ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC || !PC->GetHexMapActor() || PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap) return;

	const FSocietyPlayerView& View = PC->GetLocalView();
	const USocietyRuleset* Ruleset = PC->GetClientRuleset();
	const ASocietyHexMapActor* MapActor = PC->GetHexMapActor();
	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("WhiteBrush");
	const float InvScale = (AllottedGeometry.Scale > 0.01f) ? (1.0f / AllottedGeometry.Scale) : 1.0f;
	const FVector2D LocalSize = AllottedGeometry.GetLocalSize();

	auto ResolveCivColors = [&](int32 PlayerId, FLinearColor& OutPrim, FLinearColor& OutSec)
	{
		OutPrim = FLinearColor::FromSRGBColor(FColor(76, 36, 118, 246));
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

	// 1. Sleek Civ V City Banners + Clickable Crimson Bombard Strike Badge when enemy/barb camp is within 2 hexes!
	CachedBombardButtons.Reset();
	for (const FCityState& City : View.KnownCities)
	{
		FVector2D ScreenPx;
		const FVector WorldPos = City.Coord.ToWorldPosition(MapActor->HexRadius, MapActor->GetHexCenterSurfaceZ(City.Coord) + 80.0f);
		if (!PC->ProjectWorldLocationToScreen(WorldPos, ScreenPx, true)) continue;
		const FVector2D Pos = ScreenPx * InvScale;
		if (Pos.X < -120 || Pos.X > LocalSize.X + 120 || Pos.Y < 40 || Pos.Y > LocalSize.Y - 40) continue;

		FLinearColor CivPrim, CivSec;
		ResolveCivColors(City.OwnerPlayerId, CivPrim, CivSec);

		const float W = 196.0f, H = 32.0f;
		const FVector2D TopLeft(Pos.X - W * 0.5f, Pos.Y - H);

		if (City.OwnerPlayerId == View.ViewerPlayerId && PC->HasAnyCityBombardTarget(City.CityId))
		{
			const float BSz = 30.0f;
			const FVector2D BTL(TopLeft.X - BSz - 6.0f, TopLeft.Y + 1.0f);
			CachedBombardButtons.Add({ City.CityId, FBox2D(BTL, BTL + FVector2D(BSz, BSz)) });
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 2, AllottedGeometry.ToPaintGeometry(FVector2D(BSz, BSz), FSlateLayoutTransform(BTL)), &BrushBombardBtn, ESlateDrawEffect::None, CivUI::DangerRed);
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 3, AllottedGeometry.ToPaintGeometry(FVector2D(18.0f, 18.0f), FSlateLayoutTransform(BTL + FVector2D(6.0f, 6.0f))), GetIcon(TEXT("Flag_Military")), ESlateDrawEffect::None, CivUI::GoldBright);
		}

		const TSharedRef<FSlateFontMeasure> FontMeasure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();

		const int32 DefStr = 8 + FMath::RoundToInt(City.Population * 0.6f);
		const FString DefText = FString::Printf(TEXT("%d"), DefStr);
		const FVector2D DefSz = FontMeasure->Measure(DefText, FontMicro);
		const FVector2D DefPos(Pos.X - 18.0f, TopLeft.Y - 15.0f);
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(FVector2D(36.0f, 16.0f), FSlateLayoutTransform(DefPos)), &BrushDefenseBadge, ESlateDrawEffect::None, CivUI::TealHeader);
		FSlateDrawElement::MakeText(OutDrawElements, LayerId + 1,
			AllottedGeometry.ToPaintGeometry(DefSz, FSlateLayoutTransform(DefPos + FVector2D((36.0f - DefSz.X) * 0.5f, (16.0f - DefSz.Y) * 0.5f))),
			DefText, FontMicro, ESlateDrawEffect::None, CivUI::GoldBright);

		FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 1, AllottedGeometry.ToPaintGeometry(FVector2D(W, H), FSlateLayoutTransform(TopLeft)), &BrushCityBanner, ESlateDrawEffect::None, CivUI::TealDark);
		const float PopDiam = 30.0f;
		const FVector2D PopBoxTL = TopLeft + FVector2D(1.0f, 1.0f);
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 2, AllottedGeometry.ToPaintGeometry(FVector2D(PopDiam, PopDiam), FSlateLayoutTransform(PopBoxTL)), &BrushPopCircle, ESlateDrawEffect::None, CivPrim);
		const FString PopText = FString::Printf(TEXT("%d"), City.Population);
		const FVector2D PopSz = FontMeasure->Measure(PopText, FontYieldNum);
		FSlateDrawElement::MakeText(OutDrawElements, LayerId + 3,
			AllottedGeometry.ToPaintGeometry(PopSz, FSlateLayoutTransform(PopBoxTL + FVector2D((PopDiam - PopSz.X) * 0.5f, (PopDiam - PopSz.Y) * 0.5f))),
			PopText, FontYieldNum, ESlateDrawEffect::None, CivSec);

		const FString Title = City.bIsCapital ? FString::Printf(TEXT("*  %s"), *City.Name.ToUpper()) : City.Name.ToUpper();
		FSlateDrawElement::MakeText(OutDrawElements, LayerId + 3, AllottedGeometry.ToPaintGeometry(FVector2D(144.0f, 16.0f), FSlateLayoutTransform(TopLeft + FVector2D(38.0f, 2.0f))), Title, FontSerifSmall, ESlateDrawEffect::None, CivUI::IvoryText);

		if (City.OwnerPlayerId == View.ViewerPlayerId && !City.CurrentProductionId.IsNone())
		{
			FString Prod = City.CurrentProductionId.ToString();
			Prod.RemoveFromStart(TEXT("BLDG_")); Prod.RemoveFromStart(TEXT("UNIT_")); Prod.RemoveFromStart(TEXT("WONDER_"));
			FSlateDrawElement::MakeText(OutDrawElements, LayerId + 3, AllottedGeometry.ToPaintGeometry(FVector2D(136.0f, 14.0f), FSlateLayoutTransform(TopLeft + FVector2D(38.0f, 17.0f))), Prod, FontMicro, ESlateDrawEffect::None, CivUI::GoldBright);
			const float FoodFrac = FMath::Clamp(static_cast<float>(City.FoodStored) / 21.0f, 0.14f, 1.0f);
			const float ProdFrac = FMath::Clamp(static_cast<float>(City.ProductionStored) / 40.0f, 0.12f, 1.0f);
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 3, AllottedGeometry.ToPaintGeometry(FVector2D(3.0f, 20.0f * FoodFrac), FSlateLayoutTransform(TopLeft + FVector2D(32.0f, 6.0f + 20.0f * (1.0f - FoodFrac)))), WhiteBrush, ESlateDrawEffect::None, CivUI::FoodGreen);
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 3, AllottedGeometry.ToPaintGeometry(FVector2D(3.0f, 20.0f * ProdFrac), FSlateLayoutTransform(TopLeft + FVector2D(W - 7.0f, 6.0f + 20.0f * (1.0f - ProdFrac)))), WhiteBrush, ESlateDrawEffect::None, CivUI::ProdAmber);
		}
	}

	// 2. Authentic Civ V Unit Flags:
	//    - Military Units: Large bold Circles (38px / 44px selected)
	//    - Civilian Units (Settlers & Workers): Large bold Inverted Triangles (flat top, point on bottom!)
	for (const FUnitState& Unit : View.VisibleUnits)
	{
		const FUnitDef* Def = Ruleset ? Ruleset->FindUnit(Unit.UnitDefId) : nullptr;
		const bool bCiv = Def && (Def->CombatClass == EUnitCombatClass::Civilian);
		const FVector Offset = bCiv ? FVector(-10.0f, -8.0f, 0.0f) : FVector(6.0f, 4.0f, 0.0f);
		FVector2D ScreenPx;
		const FVector WorldPos = Unit.Coord.ToWorldPosition(MapActor->HexRadius, MapActor->GetHexCenterSurfaceZ(Unit.Coord) + 46.0f) + Offset;
		if (!PC->ProjectWorldLocationToScreen(WorldPos, ScreenPx, true)) continue;
		const FVector2D Pos = ScreenPx * InvScale;
		if (Pos.X < 0 || Pos.X > LocalSize.X || Pos.Y < 32 || Pos.Y > LocalSize.Y - 32) continue;

		FLinearColor CivPrim, CivSec;
		ResolveCivColors(Unit.OwnerPlayerId, CivPrim, CivSec);
		const bool bSel = (Unit.UnitId == PC->GetSelectedUnitId());
		const float Sz = bCiv ? (bSel ? 46.0f : 40.0f) : (bSel ? 44.0f : 38.0f);
		const FVector2D TL(Pos.X - Sz * 0.5f, Pos.Y - Sz * 0.5f);

		// Unmistakable Civ V glowing golden highlight halo behind the selected unit's flag icon!
		if (bSel)
		{
			const float HaloSz = Sz + 16.0f;
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 1,
				AllottedGeometry.ToPaintGeometry(FVector2D(HaloSz, HaloSz), FSlateLayoutTransform(Pos - FVector2D(HaloSz * 0.5f, HaloSz * 0.5f))),
				&BrushGlowHalo, ESlateDrawEffect::None, FLinearColor(1.0f, 0.88f, 0.34f, 0.52f));
			const float InnerHalo = Sz + 8.0f;
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 1,
				AllottedGeometry.ToPaintGeometry(FVector2D(InnerHalo, InnerHalo), FSlateLayoutTransform(Pos - FVector2D(InnerHalo * 0.5f, InnerHalo * 0.5f))),
				&BrushGlowHalo, ESlateDrawEffect::None, FLinearColor(1.0f, 0.96f, 0.65f, 0.68f));
		}

		const FName FillKey = bCiv ? TEXT("Badge_Civilian_Fill") : TEXT("Badge_Military_Fill");
		const FName RingKey = bCiv ? TEXT("Badge_Civilian_Ring") : TEXT("Badge_Military_Ring");
		const FLinearColor HighlightFill = bSel ? FMath::Lerp(CivPrim, FLinearColor(1.0f, 0.94f, 0.62f, 1.0f), 0.28f) : CivPrim;
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 2, AllottedGeometry.ToPaintGeometry(FVector2D(Sz, Sz), FSlateLayoutTransform(TL)),
			GetIcon(FillKey), ESlateDrawEffect::None, HighlightFill);
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 3, AllottedGeometry.ToPaintGeometry(FVector2D(Sz, Sz), FSlateLayoutTransform(TL)),
			GetIcon(RingKey), ESlateDrawEffect::None, bSel ? CivUI::GoldBright : CivUI::IvoryText);

		const FName GlyphKey = (Def && Def->bCanFoundCity) ? TEXT("Flag_Settler") : ((Def && Def->bCanBuildImprovements) ? TEXT("Flag_Worker") : TEXT("Flag_Military"));
		const float GlyphSz = bCiv ? (Sz * 0.48f) : (Sz * 0.58f);
		const float GlyphX = Pos.X - GlyphSz * 0.5f;
		// Inverted triangle has visual centroid slightly above geometric center!
		const float GlyphY = bCiv ? (TL.Y + Sz * 0.16f) : (Pos.Y - GlyphSz * 0.5f);
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 4,
			AllottedGeometry.ToPaintGeometry(FVector2D(GlyphSz, GlyphSz), FSlateLayoutTransform(FVector2D(GlyphX, GlyphY))),
			GetIcon(GlyphKey), ESlateDrawEffect::None, CivSec);

		if (Unit.Health < 100)
		{
			const float HF = FMath::Clamp(Unit.Health / 100.0f, 0.0f, 1.0f);
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 4, AllottedGeometry.ToPaintGeometry(FVector2D(34.0f, 5.0f), FSlateLayoutTransform(FVector2D(Pos.X - 17.0f, Pos.Y + Sz * 0.5f + 2.0f))), WhiteBrush, ESlateDrawEffect::None, FLinearColor(0.05f, 0.05f, 0.05f, 0.9f));
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 5, AllottedGeometry.ToPaintGeometry(FVector2D(32.0f * HF, 3.0f), FSlateLayoutTransform(FVector2D(Pos.X - 16.0f, Pos.Y + Sz * 0.5f + 3.0f))), WhiteBrush, ESlateDrawEffect::None, HF > 0.45f ? CivUI::FoodGreen : CivUI::DangerRed);
		}
	}
}

void SSocietyCivHUD::PaintMinimap(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const
{
	const ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC || PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap) { CachedMinimapBox = FBox2D(ForceInit); return; }
	const FSocietyPlayerView& View = PC->GetLocalView();
	const USocietyRuleset* Ruleset = PC->GetClientRuleset();
	if (View.MapWidth <= 0 || View.MapHeight <= 0) return;

	const FVector2D LocalSize = AllottedGeometry.GetLocalSize();
	const float InnerW = 272.0f, InnerH = 164.0f;
	const float InnerX = LocalSize.X - 6.0f - 284.0f + 6.0f;
	const float InnerY = LocalSize.Y - 6.0f - 176.0f + 6.0f;
	CachedMinimapBox = FBox2D(FVector2D(InnerX, InnerY), FVector2D(InnerX + InnerW, InnerY + InnerH));
	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("WhiteBrush");

	// Subtle antique parchment watermark text ("SOCIETY V") just like Civ V's "CIVILIZATION" minimap backdrop!
	FSlateDrawElement::MakeText(OutDrawElements, LayerId,
		AllottedGeometry.ToPaintGeometry(FVector2D(240.0f, 30.0f), FSlateLayoutTransform(FVector2D(InnerX + 68.0f, InnerY + 68.0f))),
		TEXT("SOCIETY V"), FontSerifTitle, ESlateDrawEffect::None, FLinearColor::FromSRGBColor(FColor(158, 146, 114, 150)));

	const float CellW = InnerW / static_cast<float>(View.MapWidth);
	const float CellH = InnerH / static_cast<float>(View.MapHeight);

	// Smooth rounded minimap fog-of-war edges (overlapping circular stamps + soft feathered edge halo, ZERO blocky corners!)
	const float HaloW = CellW * 2.15f, HaloH = CellH * 2.15f;
	const float DotW  = CellW * 1.55f, DotH  = CellH * 1.55f;

	for (const FPlayerViewTile& Tile : View.Tiles)
	{
		if (Tile.Visibility == ETileVisibility::Unexplored) continue;
		FLinearColor Col = FLinearColor::FromSRGBColor(FColor(74, 128, 56, 255));
		if (Tile.OwnerPlayerId != INDEX_NONE && Ruleset)
		{
			const TArray<FName> CivIds = Ruleset->GetOrderedCivilizationIds();
			if (CivIds.Num() > 0) { if (const FCivilizationDef* Civ = Ruleset->FindCivilization(CivIds[Tile.OwnerPlayerId % CivIds.Num()])) Col = Civ->PrimaryColor; }
		}
		else if (Tile.Elevation == EPlotElevation::Water)
		{
			Col = (Tile.Terrain == ETerrainType::Coast || Tile.bIsLake) ? FLinearColor::FromSRGBColor(FColor(58, 124, 144, 255)) : FLinearColor::FromSRGBColor(FColor(28, 72, 114, 255));
		}
		else if (Tile.Elevation == EPlotElevation::Mountain) Col = FLinearColor::FromSRGBColor(FColor(112, 106, 98, 255));
		else if (Tile.Terrain == ETerrainType::Plains) Col = FLinearColor::FromSRGBColor(FColor(142, 134, 78, 255));
		else if (Tile.Terrain == ETerrainType::Desert) Col = FLinearColor::FromSRGBColor(FColor(196, 178, 126, 255));
		if (Tile.Visibility == ETileVisibility::Explored) { Col *= 0.68f; Col.A = 1.0f; }

		const float CX = InnerX + (Tile.Coord.X + 0.5f) * CellW;
		const float CY = InnerY + (View.MapHeight - 1 - Tile.Coord.Y + 0.5f) * CellH;

		// Soft outer feathered blend into parchment
		FLinearColor SoftCol = Col; SoftCol.A = 0.35f;
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 1,
			AllottedGeometry.ToPaintGeometry(FVector2D(HaloW, HaloH), FSlateLayoutTransform(FVector2D(CX - HaloW * 0.5f, CY - HaloH * 0.5f))),
			&BrushMinimapDot, ESlateDrawEffect::None, SoftCol);
		// Solid smooth rounded core tile
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 2,
			AllottedGeometry.ToPaintGeometry(FVector2D(DotW, DotH), FSlateLayoutTransform(FVector2D(CX - DotW * 0.5f, CY - DotH * 0.5f))),
			&BrushMinimapDot, ESlateDrawEffect::None, Col);
	}

	for (const FCityState& C : View.KnownCities)
	{
		const float CX = InnerX + (C.Coord.X + 0.5f) * CellW;
		const float CY = InnerY + (View.MapHeight - 1 - C.Coord.Y + 0.5f) * CellH;
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 3,
			AllottedGeometry.ToPaintGeometry(FVector2D(CellW + 4.0f, CellH + 4.0f), FSlateLayoutTransform(FVector2D(CX - (CellW + 4.0f) * 0.5f, CY - (CellH + 4.0f) * 0.5f))),
			&BrushMinimapDot, ESlateDrawEffect::None, CivUI::GoldBright);
	}

	if (const APawn* CamPawn = PC->GetPawn())
	{
		const float Radius = PC->GetHexMapActor() ? PC->GetHexMapActor()->HexRadius : 100.0f;
		const FHexCoord CamHex = FHexCoord::FromWorldPosition(CamPawn->GetActorLocation(), Radius);
		const float VX = InnerX + FMath::Clamp(static_cast<float>(CamHex.X), 0.0f, static_cast<float>(View.MapWidth - 1)) * CellW;
		const float VY = InnerY + FMath::Clamp(static_cast<float>(View.MapHeight - 1 - CamHex.Y), 0.0f, static_cast<float>(View.MapHeight - 1)) * CellH;
		const float VW = FMath::Max(32.0f, InnerW * 0.24f), VH = FMath::Max(20.0f, InnerH * 0.24f);
		const float RX = FMath::Clamp(VX - VW * 0.5f, InnerX, InnerX + InnerW - VW);
		const float RY = FMath::Clamp(VY - VH * 0.5f, InnerY, InnerY + InnerH - VH);
		TArray<FVector2D> RectPts = { {RX, RY}, {RX + VW, RY}, {RX + VW, RY + VH}, {RX, RY + VH}, {RX, RY} };
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 3, AllottedGeometry.ToPaintGeometry(), RectPts, ESlateDrawEffect::None, FLinearColor(0.98f, 0.96f, 0.88f, 0.90f), true, 1.5f);
	}
}

void SSocietyCivHUD::PaintTechProgressArc(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const
{
	const ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC || PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap || PC->GetTechPanelCollapsed()) return;
	const FPlayerStateSim& Self = PC->GetLocalView().SelfPlayer;
	const USocietyRuleset* Ruleset = PC->GetClientRuleset();
	const FTechDef* Tech = (Ruleset && !Self.CurrentResearchTech.IsNone()) ? Ruleset->FindTech(Self.CurrentResearchTech) : nullptr;
	if (!Tech) return;

	const float Frac = FMath::Clamp(static_cast<float>(Self.CurrentResearchProgress) / static_cast<float>(FMath::Max(1, Tech->CostQuick)), 0.10f, 1.0f);
	const FVector2D Center(6.0f + 7.0f + 28.0f, 38.0f + 7.0f + 28.0f);
	const float Radius = 29.5f;
	const int32 Segs = FMath::Max(8, FMath::RoundToInt(36 * Frac));
	TArray<FVector2D> Arc;
	for (int32 i = 0; i <= Segs; ++i)
	{
		const float Ang = -HALF_PI + (TWO_PI * Frac) * (static_cast<float>(i) / Segs);
		Arc.Add(Center + FVector2D(FMath::Cos(Ang) * Radius, FMath::Sin(Ang) * Radius));
	}
	FSlateDrawElement::MakeLines(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(), Arc, ESlateDrawEffect::None, CivUI::ScienceCyan, true, 2.4f);
}

void SSocietyCivHUD::PaintTechTreeConnections(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const
{
	const ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC || PC->GetActiveScreen() != ESocietyActiveScreen::TechTree || !PC->GetClientRuleset() || CachedTechNodes.Num() == 0) return;

	const USocietyRuleset* Ruleset = PC->GetClientRuleset();
	const FPlayerStateSim& Self = PC->GetLocalView().SelfPlayer;
	// Screen offset of TechTree scroll area inside the Tech Tree modal
	const FVector2D BaseOffset(34.0f, 94.0f);

	auto FindAnchor = [&](FName Id) -> const FTechNodePos*
	{
		return CachedTechNodes.FindByPredicate([&](const FTechNodePos& N) { return N.TechId == Id; });
	};

	for (const FTechNodePos& Node : CachedTechNodes)
	{
		const FTechDef* T = Ruleset->FindTech(Node.TechId);
		if (!T) continue;
		const bool bUnlocked = Self.UnlockedTechs.Contains(Node.TechId);
		for (FName Pre : T->Prerequisites)
		{
			const FTechNodePos* Parent = FindAnchor(Pre);
			if (!Parent) continue;
			const FVector2D P0 = BaseOffset + Parent->RightAnchor;
			const FVector2D P3 = BaseOffset + Node.LeftAnchor;
			const float MidX = (P0.X + P3.X) * 0.5f;
			TArray<FVector2D> Pipe = { P0, FVector2D(MidX, P0.Y), FVector2D(MidX, P3.Y), P3 };
			const FLinearColor LineCol = bUnlocked ? CivUI::GoldBright : (Self.UnlockedTechs.Contains(Pre) ? CivUI::ScienceCyan : CivUI::GoldMuted);
			FSlateDrawElement::MakeLines(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(), Pipe, ESlateDrawEffect::None, LineCol, true, 2.4f);
		}
	}
}

int32 SSocietyCivHUD::OnPaint(
	const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	PaintOnMapYieldsAndResources(AllottedGeometry, OutDrawElements, LayerId);
	PaintMovePreviewAndBombardTargets(AllottedGeometry, OutDrawElements, LayerId + 2);
	PaintWorldBannersAndFlags(AllottedGeometry, OutDrawElements, LayerId + 5);
	int32 OutLayer = SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId + 10, InWidgetStyle, bParentEnabled);
	PaintMinimap(AllottedGeometry, OutDrawElements, OutLayer + 1);
	PaintTechProgressArc(AllottedGeometry, OutDrawElements, OutLayer + 2);
	PaintTechTreeConnections(AllottedGeometry, OutDrawElements, OutLayer + 3);
	return OutLayer + 5;
}

FReply SSocietyCivHUD::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC || MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton) return FReply::Unhandled();

	const FVector2D LocalPos = MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition());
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

	if (PC->GetActiveScreen() == ESocietyActiveScreen::WorldMap && PC->GetHexMapActor())
	{
		// Check City Bombard crimson strike button clicks first!
		for (const FBombardHitRect& Hit : CachedBombardButtons)
		{
			if (Hit.Box.IsInside(LocalPos))
			{
				PC->StartCityBombard(Hit.CityId);
				return FReply::Handled();
			}
		}

		const FSocietyPlayerView& View = PC->GetLocalView();
		const ASocietyHexMapActor* MapActor = PC->GetHexMapActor();
		const float InvScale = (MyGeometry.Scale > 0.01f) ? (1.0f / MyGeometry.Scale) : 1.0f;
		for (const FCityState& City : View.KnownCities)
		{
			if (City.OwnerPlayerId != View.ViewerPlayerId) continue;
			FVector2D ScreenPx;
			const FVector WorldPos = City.Coord.ToWorldPosition(MapActor->HexRadius, MapActor->GetHexCenterSurfaceZ(City.Coord) + 80.0f);
			if (!PC->ProjectWorldLocationToScreen(WorldPos, ScreenPx, true)) continue;
			const FVector2D Pos = ScreenPx * InvScale;
			if (LocalPos.X >= Pos.X - 98.0f && LocalPos.X <= Pos.X + 98.0f && LocalPos.Y >= Pos.Y - 32.0f && LocalPos.Y <= Pos.Y)
			{
				PC->OpenCityScreen(City.CityId);
				return FReply::Handled();
			}
		}
	}
	return FReply::Unhandled();
}
