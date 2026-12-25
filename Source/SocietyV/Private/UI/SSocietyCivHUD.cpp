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
#include "Widgets/Layout/SScrollBar.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	struct FTechPipeSegment
	{
		FVector2D P0;
		FVector2D P3;
		FLinearColor Color;
	};

	// Renders scroll-synced Tech Tree prerequisite pipes & continuous full-height Era divider lines
	// cleanly BEHIND all tech cards and automatically clipped by the horizontal/vertical ScrollBox!
	class STechTreeBackdropLayer : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(STechTreeBackdropLayer) {}
			SLATE_ARGUMENT(FVector2D, CanvasSize)
			SLATE_ARGUMENT(TArray<FTechPipeSegment>, Pipes)
			SLATE_ARGUMENT(TArray<float>, DividerXs)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			CanvasSize = InArgs._CanvasSize;
			Pipes = InArgs._Pipes;
			DividerXs = InArgs._DividerXs;
		}

		virtual FVector2D ComputeDesiredSize(float) const override { return CanvasSize; }

		virtual int32 OnPaint(
			const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
			FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override
		{
			const FLinearColor DivCol = FLinearColor::FromSRGBColor(FColor(178, 156, 98, 130));
			for (float X : DividerXs)
			{
				TArray<FVector2D> DivLine = { FVector2D(X, 0.0f), FVector2D(X, CanvasSize.Y) };
				FSlateDrawElement::MakeLines(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(), DivLine, ESlateDrawEffect::None, DivCol, true, 1.8f);
			}

			for (const FTechPipeSegment& Seg : Pipes)
			{
				const float MidX = (Seg.P0.X + Seg.P3.X) * 0.5f;
				TArray<FVector2D> Pipe = { Seg.P0, FVector2D(MidX, Seg.P0.Y), FVector2D(MidX, Seg.P3.Y), Seg.P3 };
				FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 1, AllottedGeometry.ToPaintGeometry(), Pipe, ESlateDrawEffect::None, FLinearColor(0.0f, 0.0f, 0.0f, 0.45f), true, 4.4f);
				FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 2, AllottedGeometry.ToPaintGeometry(), Pipe, ESlateDrawEffect::None, Seg.Color, true, 2.2f);
			}
			return LayerId + 3;
		}

	private:
		FVector2D CanvasSize = FVector2D::ZeroVector;
		TArray<FTechPipeSegment> Pipes;
		TArray<float> DividerXs;
	};
}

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
		TEXT("Res_Gold"), TEXT("Res_Silver"), TEXT("Res_Gems"), TEXT("Res_Copper"), TEXT("Res_Marble"),
		TEXT("Res_Wine"), TEXT("Res_Spices"), TEXT("Res_Whales"), TEXT("Res_Bananas"),
		TEXT("Pin_Horses"), TEXT("Pin_Deer"), TEXT("Pin_Iron"), TEXT("Pin_Salt"), TEXT("Pin_Wheat"),
		TEXT("Pin_Cattle"), TEXT("Pin_Stone"), TEXT("Pin_Luxury"), TEXT("Pin_Fish"),
		TEXT("Pin_Gold"), TEXT("Pin_Silver"), TEXT("Pin_Gems"), TEXT("Pin_Copper"), TEXT("Pin_Marble"),
		TEXT("Pin_Wine"), TEXT("Pin_Spices"), TEXT("Pin_Whales"), TEXT("Pin_Bananas"),
		TEXT("Act_FoundCity"), TEXT("Act_Farm"), TEXT("Act_Fortify"), TEXT("Act_Sleep"), TEXT("Act_Skip"),
		TEXT("Nav_Policies"), TEXT("Nav_Diplo"), TEXT("Nav_Menu"), TEXT("Map_Options"), TEXT("Map_Hex"),
		TEXT("Flag_Military"), TEXT("Flag_Settler"), TEXT("Flag_Worker"),
		TEXT("Badge_Military_Fill"), TEXT("Badge_Military_Ring"),
		TEXT("Badge_Civilian_Fill"), TEXT("Badge_Civilian_Ring"),
		TEXT("Portrait_Civ5_Warrior"), TEXT("Portrait_Civ5_Settler"), TEXT("Portrait_Civ5_Archer"),
		TEXT("Portrait_Civ5_Worker"), TEXT("Portrait_Civ5_Pottery"),
		TEXT("Tech_Philosophy"), TEXT("Tech_Drama"), TEXT("Tech_Currency"),
		TEXT("Tech_Renaissance"), TEXT("Tech_Industrial"), TEXT("Tech_Modern")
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
	if (S.Contains(TEXT("GOLD")))   return TEXT("Pin_Gold");
	if (S.Contains(TEXT("SILVER"))) return TEXT("Pin_Silver");
	if (S.Contains(TEXT("GEMS")) || S.Contains(TEXT("JADE")) || S.Contains(TEXT("LAPIS")) || S.Contains(TEXT("AMBER"))) return TEXT("Pin_Gems");
	if (S.Contains(TEXT("COPPER"))) return TEXT("Pin_Copper");
	if (S.Contains(TEXT("MARBLE"))) return TEXT("Pin_Marble");
	if (S.Contains(TEXT("WINE")))   return TEXT("Pin_Wine");
	if (S.Contains(TEXT("SPICE")) || S.Contains(TEXT("INCENSE")) || S.Contains(TEXT("PERFUME")) || S.Contains(TEXT("COFFEE")) || S.Contains(TEXT("TEA")) || S.Contains(TEXT("TOBACCO"))) return TEXT("Pin_Spices");
	if (S.Contains(TEXT("WHALE")))  return TEXT("Pin_Whales");
	if (S.Contains(TEXT("BANANA")) || S.Contains(TEXT("CITRUS")) || S.Contains(TEXT("COCOA"))) return TEXT("Pin_Bananas");
	if (S.Contains(TEXT("HORSE")))  return TEXT("Pin_Horses");
	if (S.Contains(TEXT("DEER")))   return TEXT("Pin_Deer");
	if (S.Contains(TEXT("IRON")) || S.Contains(TEXT("COAL")) || S.Contains(TEXT("ALUMINUM")) || S.Contains(TEXT("URANIUM")) || S.Contains(TEXT("OIL"))) return TEXT("Pin_Iron");
	if (S.Contains(TEXT("SALT")))   return TEXT("Pin_Salt");
	if (S.Contains(TEXT("WHEAT")) || S.Contains(TEXT("MAIZE"))) return TEXT("Pin_Wheat");
	if (S.Contains(TEXT("CATTLE")) || S.Contains(TEXT("BISON")) || S.Contains(TEXT("SHEEP"))) return TEXT("Pin_Cattle");
	if (S.Contains(TEXT("STONE")) || S.Contains(TEXT("OBSIDIAN"))) return TEXT("Pin_Stone");
	if (S.Contains(TEXT("FISH")) || S.Contains(TEXT("PEARL")) || S.Contains(TEXT("CRAB")) || S.Contains(TEXT("CORAL"))) return TEXT("Pin_Fish");
	return TEXT("Pin_Luxury");
}

FName SSocietyCivHUD::ResolveTechIconKey(FName TechId) const
{
	// Strictly painted classical art & museum oil portraits across all 8 Eras (ZERO flat SVG glyphs!)
	const FString S = TechId.ToString().ToUpper();
	if (S.Contains(TEXT("AGRICULTURE")) || S.Contains(TEXT("FERTILIZER"))) return TEXT("Res_Wheat");
	if (S.Contains(TEXT("POTTERY")) || S.Contains(TEXT("CALENDAR"))) return TEXT("Portrait_Civ5_Pottery");
	if (S.Contains(TEXT("ARCHERY")) || S.Contains(TEXT("CHIVALRY")) || S.Contains(TEXT("MILITARY_SCIENCE")) || S.Contains(TEXT("BALLISTICS")) || S.Contains(TEXT("COMBINED"))) return TEXT("Portrait_Civ5_Archer");
	if (S.Contains(TEXT("HUSBANDRY")) || S.Contains(TEXT("HORSEBACK")) || S.Contains(TEXT("WHEEL")) || S.Contains(TEXT("BIOLOGY")) || S.Contains(TEXT("ECOLOGY"))) return TEXT("Res_Horses");
	if (S.Contains(TEXT("MINING")) || S.Contains(TEXT("MASONRY")) || S.Contains(TEXT("CONSTRUCTION")) || S.Contains(TEXT("ARCHITECTURE")) || S.Contains(TEXT("ARCHAEOLOGY"))) return TEXT("Res_Stone");
	if (S.Contains(TEXT("BRONZE")) || S.Contains(TEXT("IRON")) || S.Contains(TEXT("STEEL")) || S.Contains(TEXT("METAL_CASTING")) || S.Contains(TEXT("RIFLING")) || S.Contains(TEXT("REPLACEABLE")) || S.Contains(TEXT("NUCLEAR")) || S.Contains(TEXT("STEALTH")) || S.Contains(TEXT("NANOTECH"))) return TEXT("Res_Iron");
	if (S.Contains(TEXT("SAILING")) || S.Contains(TEXT("OPTICS")) || S.Contains(TEXT("COMPASS")) || S.Contains(TEXT("NAVIGATION")) || S.Contains(TEXT("REFRIGERATION")) || S.Contains(TEXT("PLASTICS"))) return TEXT("Res_Fish");
	if (S.Contains(TEXT("TRAPPING")) || S.Contains(TEXT("PENICILLIN"))) return TEXT("Res_Deer");
	if (S.Contains(TEXT("CURRENCY")) || S.Contains(TEXT("GUILDS")) || S.Contains(TEXT("BANKING")) || S.Contains(TEXT("ECONOMICS")) || S.Contains(TEXT("RAILROAD")) || S.Contains(TEXT("GLOBALIZATION"))) return TEXT("Tech_Currency");
	if (S.Contains(TEXT("WRITING")) || S.Contains(TEXT("PHILOSOPHY")) || S.Contains(TEXT("THEOLOGY")) || S.Contains(TEXT("EDUCATION")) || S.Contains(TEXT("MATHEMATICS")) || S.Contains(TEXT("PHYSICS")) || S.Contains(TEXT("SCIENTIFIC")) || S.Contains(TEXT("ATOMIC")) || S.Contains(TEXT("PARTICLE")) || S.Contains(TEXT("FUTURE"))) return TEXT("Tech_Philosophy");
	if (S.Contains(TEXT("DRAMA")) || S.Contains(TEXT("ACOUSTICS")) || S.Contains(TEXT("CIVIL_SERVICE")) || S.Contains(TEXT("PRINTING")) || S.Contains(TEXT("RADIO")) || S.Contains(TEXT("TELECOM")) || S.Contains(TEXT("INTERNET"))) return TEXT("Tech_Drama");
	if (S.Contains(TEXT("ASTRONOMY")) || S.Contains(TEXT("CHEMISTRY")) || S.Contains(TEXT("METALLURGY")) || S.Contains(TEXT("GUNPOWDER")) || S.Contains(TEXT("ENGINEERING")) || S.Contains(TEXT("MACHINERY"))) return TEXT("Tech_Renaissance");
	if (S.Contains(TEXT("INDUSTRIAL")) || S.Contains(TEXT("STEAM")) || S.Contains(TEXT("DYNAMITE")) || S.Contains(TEXT("ELECTRICITY")) || S.Contains(TEXT("FLIGHT")) || S.Contains(TEXT("RADAR")) || S.Contains(TEXT("ROCKETRY")) || S.Contains(TEXT("SATELLITE")) || S.Contains(TEXT("ROBOTICS")) || S.Contains(TEXT("LASERS")) || S.Contains(TEXT("MOBILE"))) return TEXT("Tech_Industrial");
	if (S.Contains(TEXT("COMPUTER")) || S.Contains(TEXT("ELECTRONICS")) || S.Contains(TEXT("COMBUSTION"))) return TEXT("Tech_Modern");
	return TEXT("Tech_Philosophy");
}

FName SSocietyCivHUD::ResolveUnitIconKey(const FUnitDef& U) const
{
	if (U.bCanFoundCity) return TEXT("Portrait_Civ5_Settler");
	if (U.bCanBuildImprovements) return TEXT("Portrait_Civ5_Worker");
	if (U.Id == TEXT("UNIT_CARAVAN") || U.Id == TEXT("UNIT_GREAT_MERCHANT")) return TEXT("Tech_Currency");
	if (U.Id == TEXT("UNIT_CARGO_SHIP")) return TEXT("Res_Fish");
	if (U.Id == TEXT("UNIT_GREAT_SCIENTIST")) return TEXT("Tech_Philosophy");
	if (U.Id == TEXT("UNIT_GREAT_ENGINEER")) return TEXT("Tech_Industrial");
	if (U.Id == TEXT("UNIT_GREAT_WRITER") || U.Id == TEXT("UNIT_GREAT_ARTIST") || U.Id == TEXT("UNIT_GREAT_MUSICIAN")) return TEXT("Tech_Drama");
	if (U.Id == TEXT("UNIT_GREAT_PROPHET") || U.Id == TEXT("UNIT_MISSIONARY") || U.Id == TEXT("UNIT_INQUISITOR")) return TEXT("Yield_Faith");
	if (U.CombatClass == EUnitCombatClass::Archery || U.CombatClass == EUnitCombatClass::MountedRanged) return TEXT("Portrait_Civ5_Archer");
	if (U.CombatClass == EUnitCombatClass::Mounted) return TEXT("Res_Horses");
	if (U.CombatClass == EUnitCombatClass::NavalMelee || U.CombatClass == EUnitCombatClass::NavalRanged) return TEXT("Res_Fish");
	if (U.CombatClass == EUnitCombatClass::Siege || U.CombatClass == EUnitCombatClass::Armor) return TEXT("Res_Iron");
	if (U.CombatClass == EUnitCombatClass::Air || U.CombatClass == EUnitCombatClass::Helicopter) return TEXT("Tech_Modern");
	return TEXT("Portrait_Civ5_Warrior");
}

FName SSocietyCivHUD::ResolveBuildingIconKey(const FBuildingDef& B) const
{
	if (B.FlatYields.Science > 0 || B.SciencePerTwoPop > 0 || B.SciencePct > 0) return TEXT("Tech_Philosophy");
	if (B.FlatYields.Culture > 0 || B.CulturePct > 0 || B.FlatYields.Faith > 0) return TEXT("Tech_Drama");
	if (B.FlatYields.Gold > 0 || B.GoldPct > 0) return TEXT("Tech_Currency");
	if (B.FlatYields.Food > 0 || B.FoodCarryoverPct > 0) return TEXT("Res_Wheat");
	if (B.FlatYields.Production > 0 || B.ProdPct > 0) return TEXT("Tech_Industrial");
	if (B.CityDefenseBonus > 0) return TEXT("Res_Stone");
	if (B.bRequiresCoast) return TEXT("Res_Fish");
	return TEXT("Res_Stone");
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
	BrushTechDone       = FSlateRoundedBoxBrush(FLinearColor::FromSRGBColor(FColor(152, 124, 48, 248)), 6.0f, CivUI::GoldBright, 1.8f);
	BrushTechAvail      = FSlateRoundedBoxBrush(FLinearColor::FromSRGBColor(FColor( 22,  58, 66, 246)), 6.0f, CivUI::GoldTrim, 1.5f);
	BrushTechLocked     = FSlateRoundedBoxBrush(FLinearColor::FromSRGBColor(FColor( 20,  28, 32, 232)), 6.0f, FLinearColor::FromSRGBColor(FColor(84, 80, 68, 175)), 1.1f);
	BrushEraHeader      = FSlateRoundedBoxBrush(CivUI::TealHeader, 0.0f, CivUI::GoldTrim, 1.2f);
	BrushEraDone        = FSlateRoundedBoxBrush(FLinearColor::FromSRGBColor(FColor(158, 128, 48, 250)), 0.0f, CivUI::GoldBright, 1.5f);
	BrushUnlockBubble   = FSlateRoundedBoxBrush(FLinearColor::FromSRGBColor(FColor( 14,  28, 34, 248)), 13.0f, CivUI::GoldTrim, 1.2f);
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
				[ MakeTopYieldItem(TEXT("Tech_Currency"), FString::Printf(TEXT("%d/%d"), Self.ActiveTradeRoutes.Num(), FMath::Max(1, Self.MaxTradeRoutes)), CivUI::IvoryText) ]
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
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 12, 0)
				[
					SNew(STextBlock).Text(FText::FromString(TurnMeta)).Font(FontYieldNum)
					.ColorAndOpacity(CivUI::GoldBright).ShadowOffset(FVector2D(1, 1)).ShadowColorAndOpacity(CivUI::ShadowCol)
				]
				// Top-Right Circular Gilded Icon Buttons (Tech, Policies/Ideology, Religion, Trade Routes, Diplomacy, Menu)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(2, 0)
				[ MakeCircularIconButton(TEXT("Yield_Science"), TEXT("Technology Tree"), 28, 21, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::TechTree); }) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(2, 0)
				[ MakeCircularIconButton(TEXT("Nav_Policies"), TEXT("Social Policies & Ideologies"), 28, 21, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::SocialPolicies); }) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(2, 0)
				[ MakeCircularIconButton(TEXT("Yield_Faith"), TEXT("Religion & Pantheon Overview"), 28, 20, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::Religion); }) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(2, 0)
				[ MakeCircularIconButton(TEXT("Yield_Gold"), TEXT("Trade Routes Overview"), 28, 20, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::TradeRoutes); }) ]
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
								[ SNew(SBox).WidthOverride(50.0f).HeightOverride(50.0f)[ SNew(SImage).Image(GetIcon(Self.CurrentResearchTech.IsNone() ? TEXT("Portrait_Civ5_Pottery") : ResolveTechIconKey(Self.CurrentResearchTech))) ] ]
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
	const bool bIsGreatPerson = U->UnitDefId.ToString().StartsWith(TEXT("UNIT_GREAT_"));
	const bool bIsTradeUnit   = (U->UnitDefId == TEXT("UNIT_CARAVAN") || U->UnitDefId == TEXT("UNIT_CARGO_SHIP"));
	if (Def && Def->bCanFoundCity)
	{
		ActionIcons->AddSlot().AutoHeight().Padding(0, 3)
		[ MakeActionBtn(TEXT("Act_FoundCity"), TEXT("Found City (B)"), TEXT("B"), [PC]() { PC->TriggerFoundCity(); }) ];
	}
	else if (bIsGreatPerson)
	{
		ActionIcons->AddSlot().AutoHeight().Padding(0, 3)
		[ MakeActionBtn(TEXT("Yield_Science"), TEXT("Activate Great Person Special Ability"), TEXT("GP"), [PC]() { PC->TriggerActivateGreatPerson(); }) ];
	}
	else if (bIsTradeUnit)
	{
		ActionIcons->AddSlot().AutoHeight().Padding(0, 3)
		[ MakeActionBtn(TEXT("Yield_Gold"), TEXT("Establish Trade Route"), TEXT("TR"), [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::TradeRoutes); }) ];
	}
	else if (Def && Def->bCanBuildImprovements)
	{
		ActionIcons->AddSlot().AutoHeight().Padding(0, 3)
		[ MakeActionBtn(TEXT("Act_Farm"), TEXT("Construct Improvement (I)"), TEXT("I"), [PC]() { PC->TriggerBuildImprovement(); }) ];
	}
	ActionIcons->AddSlot().AutoHeight().Padding(0, 3)
	[ MakeActionBtn(TEXT("Act_Fortify"), TEXT("Fortify / Alert (F)"), TEXT("F"), [PC]() { PC->TriggerFortify(); }) ];
	ActionIcons->AddSlot().AutoHeight().Padding(0, 3)
	[ MakeActionBtn(TEXT("Act_Sleep"), TEXT("Sleep"), TEXT("Z"), [PC]() { PC->TriggerFortify(); }) ];
	ActionIcons->AddSlot().AutoHeight().Padding(0, 3)
	[ MakeActionBtn(TEXT("Act_Skip"), TEXT("Skip Turn (Space)"), TEXT("Spc"), [PC]() { PC->TriggerSkipUnit(); }) ];

	const int32 CurMovesInt = FMath::CeilToInt(MovesF);
	const int32 MaxMovesInt = FMath::Max(1, FMath::RoundToInt(MaxF));
	const FString PromoText = (U->FortifyTurns > 0) ? FString::Printf(TEXT("Fortified (+%d%%)"), U->FortifyTurns >= 2 ? 40 : 20) : TEXT("");

	TSharedRef<SVerticalBox> StatsTray = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[ SNew(STextBlock).Text(FText::FromString(TEXT("Movement"))).Font(FontBody).ColorAndOpacity(CivUI::MutedText) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 5, 0)
			[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%d/%d"), CurMovesInt, MaxMovesInt))).Font(FontYieldNum).ColorAndOpacity(CurMovesInt > 0 ? CivUI::FoodGreen : CivUI::MutedText) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[ SNew(SBox).WidthOverride(16.0f).HeightOverride(16.0f)[ SNew(SImage).Image(GetIcon(TEXT("Act_Skip"))) ] ]
		];

	if (Def && Def->CombatStrength > 0)
	{
		StatsTray->AddSlot().AutoHeight().Padding(0, 4, 0, 0)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[ SNew(STextBlock).Text(FText::FromString(TEXT("Strength"))).Font(FontBody).ColorAndOpacity(CivUI::MutedText) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%d"), Def->CombatStrength))).Font(FontYieldNum).ColorAndOpacity(CivUI::GoldBright) ]
		];
	}
	if (Def && Def->RangedStrength > 0)
	{
		StatsTray->AddSlot().AutoHeight().Padding(0, 3, 0, 0)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[ SNew(STextBlock).Text(FText::FromString(TEXT("Ranged Strength"))).Font(FontBody).ColorAndOpacity(CivUI::MutedText) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%d"), Def->RangedStrength))).Font(FontYieldNum).ColorAndOpacity(CivUI::GoldBright) ]
		];
	}
	if (!PromoText.IsEmpty())
	{
		StatsTray->AddSlot().AutoHeight().Padding(0, 4, 0, 0)
		[ SNew(STextBlock).Text(FText::FromString(PromoText)).Font(FontMicro).ColorAndOpacity(CivUI::ScienceCyan) ];
	}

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
			// Attached Civ V deep-teal < UNIT > cycle header + sleek Art Deco stats tray
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(-10, 0, 0, 4)
			[
				SNew(SBox).WidthOverride(236.0f)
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
						SNew(SBorder).BorderImage(&BrushGlassPanel).Padding(FMargin(14, 8))
						[ StatsTray ]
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

	const FString Header = bReversed ? TEXT("REVERSE COMBAT PREVIEW") : TEXT("COMBAT PREVIEW  (Hold CTRL: Reverse)");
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

TSharedRef<SWidget> SSocietyCivHUD::BuildProductionDrawerWidget(const FCityState& City, bool bStandaloneChooseProd)
{
	ASocietyClientController* PC = ControllerPtr.Get();
	const USocietyRuleset* Ruleset = PC ? PC->GetClientRuleset() : nullptr;
	if (!PC || !Ruleset) return SNullWidget::NullWidget;
	const FSocietyPlayerView& View = PC->GetLocalView();
	const int32 CityId = City.CityId;
	const int32 ProdRate = FMath::Max(1, City.CachedYields.Production);
	const bool bPurchaseMode = PC->GetCityPurchaseMode();

	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);

	auto MakeSectionHeader = [&](const FString& Label) -> TSharedRef<SWidget>
	{
		return SNew(SBorder).BorderImage(&BrushTealHeader).Padding(FMargin(8, 3))
			[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("—  %s"), *Label))).Font(FontSerifSmall).ColorAndOpacity(CivUI::GoldBright) ];
	};

	auto MakeProdItemRow = [&](FName IconKey, const FString& Name, const FString& SubLine, const FString& Tooltip, int32 GoldCost, int32 FaithCost, bool bCanBuyGold, bool bCanBuyFaith, TFunction<void()> OnSelect, TFunction<void()> OnBuyGold, TFunction<void()> OnBuyFaith) -> TSharedRef<SWidget>
	{
		return SNew(SButton)
			.ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
			.ContentPadding(FMargin(0))
			.ToolTipText(FText::FromString(Tooltip))
			.OnClicked_Lambda([OnSelect, bPurchaseMode, OnBuyGold, OnBuyFaith, bCanBuyGold, bCanBuyFaith]() {
				if (bPurchaseMode)
				{
					if (bCanBuyFaith && OnBuyFaith) OnBuyFaith();
					else if (bCanBuyGold && OnBuyGold) OnBuyGold();
				}
				else if (OnSelect) OnSelect();
				return FReply::Handled();
			})
			[
				SNew(SBorder).BorderImage(&BrushBtnDark).Padding(FMargin(6, 4))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)
					[
						SNew(SBox).WidthOverride(36.0f).HeightOverride(36.0f)
						[
							SNew(SBorder).BorderImage(&BrushUnlockBubble).HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(2)
							[ SNew(SBox).WidthOverride(30.0f).HeightOverride(30.0f)[ SNew(SImage).Image(GetIcon(IconKey)) ] ]
						]
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[ SNew(STextBlock).Text(FText::FromString(Name)).Font(FontSerifSmall).ColorAndOpacity(CivUI::IvoryText) ]
						+ SVerticalBox::Slot().AutoHeight()
						[ SNew(STextBlock).Text(FText::FromString(SubLine)).Font(FontMicro).ColorAndOpacity(bPurchaseMode ? CivUI::GoldYieldCol : CivUI::MutedText) ]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4, 0, 0, 0)
					[
						(GoldCost > 0 && !bPurchaseMode)
						? MakeDecoButton(FText::FromString(FString::Printf(TEXT("%d"), GoldCost)), bCanBuyGold ? &BrushBtnGold : &BrushBtnDark, bCanBuyGold ? CivUI::GoldYieldCol : CivUI::MutedText, OnBuyGold, 44, 24, 9)
						: (FaithCost > 0 ? MakeDecoButton(FText::FromString(FString::Printf(TEXT("%dF"), FaithCost)), bCanBuyFaith ? &BrushBtnBlue : &BrushBtnDark, CivUI::FaithWhite, OnBuyFaith, 44, 24, 9) : SNullWidget::NullWidget)
					]
				]
			];
	};

	// 1. UNITS
	List->AddSlot().AutoHeight().Padding(0, 0, 0, 4)[ MakeSectionHeader(TEXT("UNITS")) ];
	for (const TPair<FName, FUnitDef>& Pair : Ruleset->GetAllUnits())
	{
		const FUnitDef& U = Pair.Value;
		if (U.ProductionCostQuick >= 5000) continue; // Great People aren't built directly
		if (!U.CivilizationRestriction.IsNone() && U.CivilizationRestriction != View.SelfPlayer.CivilizationId) continue;
		if (!U.PrereqTech.IsNone() && !View.SelfPlayer.UnlockedTechs.Contains(U.PrereqTech)) continue;
		// Prefer Civilization Unique Unit over base class!
		const FUnitDef* Resolved = Ruleset->ResolveUnitForCiv(U.UnitClass, View.SelfPlayer.CivilizationId);
		if (Resolved && Resolved->Id != U.Id) continue;

		const int32 Turns = FMath::Max(1, FMath::CeilToInt(static_cast<float>(U.ProductionCostQuick) / ProdRate));
		const int32 GoldCost = U.ProductionCostQuick * 4;
		const bool bAffordGold = (View.SelfPlayer.Gold >= GoldCost);
		const FName UId = U.Id;
		FString Tip = FString::Printf(TEXT("%s\nCost: %d Production  •  Gold: %d\nMovement: %d"), *U.DisplayName.ToUpper(), U.ProductionCostQuick, GoldCost, U.MaxMoves);
		if (U.CombatStrength > 0) Tip += FString::Printf(TEXT("  •  Strength: %d"), U.CombatStrength);
		if (U.RangedStrength > 0) Tip += FString::Printf(TEXT("  •  Ranged: %d (Range %d)"), U.RangedStrength, U.Range);

		List->AddSlot().AutoHeight().Padding(0, 0, 0, 3)
		[
			MakeProdItemRow(ResolveUnitIconKey(U), U.DisplayName,
				bPurchaseMode ? FString::Printf(TEXT("%d Gold"), GoldCost) : FString::Printf(TEXT("%d Turns"), Turns),
				Tip, GoldCost, 0, bAffordGold, false,
				[PC, CityId, UId, bStandaloneChooseProd]() {
					PC->TriggerSetCityProduction(CityId, EProductionKind::Unit, UId);
					if (bStandaloneChooseProd) PC->SetActiveScreen(ESocietyActiveScreen::WorldMap);
					else PC->ToggleCityProductionMenu();
				},
				[PC, CityId, UId]() { PC->TriggerPurchaseWithGold(CityId, EProductionKind::Unit, UId); },
				nullptr)
		];
	}

	// 2. BUILDINGS
	List->AddSlot().AutoHeight().Padding(0, 8, 0, 4)[ MakeSectionHeader(TEXT("BUILDINGS")) ];
	for (const TPair<FName, FBuildingDef>& Pair : Ruleset->GetAllBuildings())
	{
		const FBuildingDef& B = Pair.Value;
		if (B.bIsWorldWonder || B.Id == TEXT("BLDG_PALACE") || City.Buildings.Contains(B.Id)) continue;
		if (!B.CivilizationRestriction.IsNone() && B.CivilizationRestriction != View.SelfPlayer.CivilizationId) continue;
		if (!B.PrereqTech.IsNone() && !View.SelfPlayer.UnlockedTechs.Contains(B.PrereqTech)) continue;
		const FBuildingDef* Resolved = Ruleset->ResolveBuildingForCiv(B.BuildingClass, View.SelfPlayer.CivilizationId);
		if (Resolved && Resolved->Id != B.Id) continue;
		if (B.bFaithPurchasable)
		{
			// Only show Faith buildings if unlocked by Follower belief
			bool bUnlockedFaith = false;
			for (FName BelId : View.SelfPlayer.ReligionBeliefs)
			{
				if (const FBeliefDef* Bel = Ruleset->FindBelief(BelId)) { if (Bel->UnlocksBuilding == B.Id) { bUnlockedFaith = true; break; } }
			}
			if (!bUnlockedFaith) continue;
		}

		const int32 Turns = FMath::Max(1, FMath::CeilToInt(static_cast<float>(B.ProductionCostQuick) / ProdRate));
		const int32 GoldCost = B.bFaithPurchasable ? 0 : (B.ProductionCostQuick * 4);
		const int32 FaithCost = B.bFaithPurchasable ? B.ProductionCostQuick : 0;
		const FName BId = B.Id;

		FString Tip = FString::Printf(TEXT("%s\nCost: %d  •  Maintenance: %d Gold"), *B.DisplayName.ToUpper(), B.ProductionCostQuick, B.GoldMaintenance);
		if (B.FlatYields.Food > 0)       Tip += FString::Printf(TEXT("\n+%d Food"), B.FlatYields.Food);
		if (B.FlatYields.Production > 0) Tip += FString::Printf(TEXT("\n+%d Production"), B.FlatYields.Production);
		if (B.FlatYields.Gold > 0)       Tip += FString::Printf(TEXT("\n+%d Gold"), B.FlatYields.Gold);
		if (B.FlatYields.Science > 0)    Tip += FString::Printf(TEXT("\n+%d Science"), B.FlatYields.Science);
		if (B.FlatYields.Culture > 0)    Tip += FString::Printf(TEXT("\n+%d Culture"), B.FlatYields.Culture);
		if (B.FlatYields.Faith > 0)      Tip += FString::Printf(TEXT("\n+%d Faith"), B.FlatYields.Faith);
		if (B.FlatYields.Happiness > 0)  Tip += FString::Printf(TEXT("\n+%d Happiness"), B.FlatYields.Happiness);
		if (B.SciencePct > 0)            Tip += FString::Printf(TEXT("\n+%d%% Science"), B.SciencePct);
		if (B.GoldPct > 0)               Tip += FString::Printf(TEXT("\n+%d%% Gold"), B.GoldPct);
		if (B.ProdPct > 0)               Tip += FString::Printf(TEXT("\n+%d%% Production"), B.ProdPct);
		if (B.SpecialistSlots > 0)       Tip += FString::Printf(TEXT("\nSpecialist Slots: %d"), B.SpecialistSlots);
		if (B.CityDefenseBonus > 0)      Tip += FString::Printf(TEXT("\n+%d City Defense"), B.CityDefenseBonus);

		List->AddSlot().AutoHeight().Padding(0, 0, 0, 3)
		[
			MakeProdItemRow(ResolveBuildingIconKey(B), B.DisplayName,
				B.bFaithPurchasable ? FString::Printf(TEXT("%d Faith"), FaithCost) : (bPurchaseMode ? FString::Printf(TEXT("%d Gold"), GoldCost) : FString::Printf(TEXT("%d Turns"), Turns)),
				Tip, GoldCost, FaithCost, View.SelfPlayer.Gold >= GoldCost, View.SelfPlayer.Faith >= FaithCost,
				[PC, CityId, BId, bStandaloneChooseProd]() {
					PC->TriggerSetCityProduction(CityId, EProductionKind::Building, BId);
					if (bStandaloneChooseProd) PC->SetActiveScreen(ESocietyActiveScreen::WorldMap);
					else PC->ToggleCityProductionMenu();
				},
				[PC, CityId, BId]() { PC->TriggerPurchaseWithGold(CityId, EProductionKind::Building, BId); },
				[PC, CityId, BId]() { PC->TriggerPurchaseWithFaith(CityId, EProductionKind::Building, BId); })
		];
	}

	// 3. WONDERS
	List->AddSlot().AutoHeight().Padding(0, 8, 0, 4)[ MakeSectionHeader(TEXT("WONDERS")) ];
	for (const TPair<FName, FBuildingDef>& Pair : Ruleset->GetAllBuildings())
	{
		const FBuildingDef& B = Pair.Value;
		if (!B.bIsWorldWonder || City.Buildings.Contains(B.Id)) continue;
		if (!B.PrereqTech.IsNone() && !View.SelfPlayer.UnlockedTechs.Contains(B.PrereqTech)) continue;
		const bool bBuiltSomewhere = View.Wonders.ContainsByPredicate([&](const FWonderPlacement& W) { return W.WonderId == B.Id && !W.bUnderConstruction; });
		if (bBuiltSomewhere) continue;
		const int32 Turns = FMath::Max(1, FMath::CeilToInt(static_cast<float>(B.ProductionCostQuick) / ProdRate));
		const FName BId = B.Id;
		FString Tip = FString::Printf(TEXT("WORLD WONDER: %s\nCost: %d Production (%d Turns)"), *B.DisplayName.ToUpper(), B.ProductionCostQuick, Turns);
		if (B.bRequiresCoast)    Tip += TEXT("\nRequires: Coastal City");
		if (B.bRequiresMountain) Tip += TEXT("\nRequires: Mountain within 2 tiles");
		if (B.bRequiresDesert)   Tip += TEXT("\nRequires: Desert nearby");
		if (B.bRequiresRiver)    Tip += TEXT("\nRequires: River");
		if (B.FlatYields.Food > 0) Tip += FString::Printf(TEXT("\n+%d Food"), B.FlatYields.Food);
		if (B.FlatYields.Production > 0) Tip += FString::Printf(TEXT("\n+%d Production"), B.FlatYields.Production);
		if (B.FlatYields.Gold > 0) Tip += FString::Printf(TEXT("\n+%d Gold"), B.FlatYields.Gold);
		if (B.FlatYields.Science > 0) Tip += FString::Printf(TEXT("\n+%d Science"), B.FlatYields.Science);
		if (B.FlatYields.Culture > 0) Tip += FString::Printf(TEXT("\n+%d Culture"), B.FlatYields.Culture);
		if (B.FlatYields.Faith > 0) Tip += FString::Printf(TEXT("\n+%d Faith"), B.FlatYields.Faith);
		if (B.FlatYields.Happiness > 0) Tip += FString::Printf(TEXT("\n+%d Happiness"), B.FlatYields.Happiness);
		List->AddSlot().AutoHeight().Padding(0, 0, 0, 3)
		[
			MakeProdItemRow(ResolveBuildingIconKey(B), B.DisplayName, FString::Printf(TEXT("%d Turns"), Turns), Tip, 0, 0, false, false,
				[PC, CityId, BId, bStandaloneChooseProd]() {
					PC->TriggerSetCityProduction(CityId, EProductionKind::Wonder, BId);
					if (bStandaloneChooseProd) PC->SetActiveScreen(ESocietyActiveScreen::WorldMap);
					else PC->ToggleCityProductionMenu();
				}, nullptr, nullptr)
		];
	}

	return SNew(SBox).WidthOverride(296.0f)
		[
			SNew(SBorder).BorderImage(&BrushGlassPanel).Padding(FMargin(8, 8))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().FillHeight(1.0f)[ SNew(SScrollBox) + SScrollBox::Slot()[ List ] ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(0, 0, 4, 0)
					[ MakeDecoButton(FText::FromString(bPurchaseMode ? TEXT("PRODUCE") : TEXT("PURCHASE")), bPurchaseMode ? &BrushBtnGold : &BrushBtnDark, CivUI::GoldBright, [PC]() { PC->ToggleCityPurchaseMode(); }, 0, 28, 10) ]
					+ SHorizontalBox::Slot().FillWidth(1.0f)
					[ MakeDecoButton(FText::FromString(TEXT("BACK")), &BrushTealHeader, CivUI::IvoryText, [PC, bStandaloneChooseProd]() {
						if (bStandaloneChooseProd) PC->SetActiveScreen(ESocietyActiveScreen::WorldMap);
						else PC->ToggleCityProductionMenu();
					}, 0, 28, 10) ]
				]
			]
		];
}

TSharedRef<SWidget> SSocietyCivHUD::BuildChooseProductionModal()
{
	// Exact outside-city Choose Production drawer (matching Moscow reference #2!)
	ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC) return SNullWidget::NullWidget;
	const FSocietyPlayerView& View = PC->GetLocalView();
	const FCityState* City = View.KnownCities.FindByPredicate([&](const FCityState& C) { return C.CityId == PC->GetSelectedCityId(); });
	if (!City) return SNullWidget::NullWidget;

	const int32 NetFood = City->CachedYields.Food - City->Population * 2;
	const int32 GrowthTurns = (NetFood > 0) ? FMath::Max(1, FMath::CeilToInt(static_cast<float>(FMath::Max(1, City->FoodNeededForNextPop - City->FoodStored)) / NetFood)) : 0;

	return SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Fill).Padding(6, 38, 0, 10)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
			[
				SNew(SBox).WidthOverride(296.0f)
				[
					SNew(SBorder).BorderImage(&BrushGlassPanel).Padding(FMargin(10, 6))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
						[ SNew(STextBlock).Text(FText::FromString(City->Name)).Font(FontSerifMed).ColorAndOpacity(CivUI::GoldBright) ]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 4)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)
							[ SNew(SBox).WidthOverride(38.0f).HeightOverride(38.0f)[ SNew(SBorder).BorderImage(&BrushTechRing).HAlign(HAlign_Center).VAlign(VAlign_Center)[ SNew(SBox).WidthOverride(30.0f).HeightOverride(30.0f)[ SNew(SImage).Image(GetIcon(TEXT("Portrait_Civ5_Worker"))) ] ] ] ]
							+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
							[
								SNew(SVerticalBox)
								+ SVerticalBox::Slot().AutoHeight()[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%d %s"), City->Population, City->Population == 1 ? TEXT("Citizen") : TEXT("Citizens")))).Font(FontSerifSmall).ColorAndOpacity(CivUI::IvoryText) ]
								+ SVerticalBox::Slot().AutoHeight()[ SNew(STextBlock).Text(FText::FromString(GrowthTurns > 0 ? FString::Printf(TEXT("%d Turns until a New Citizen"), GrowthTurns) : TEXT("Stagnant"))).Font(FontMicro).ColorAndOpacity(CivUI::FoodGreen) ]
							]
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth()[ MakeTopYieldItem(TEXT("Yield_Food"), FString::Printf(TEXT("%d"), City->CachedYields.Food), CivUI::FoodGreen) ]
							+ SHorizontalBox::Slot().AutoWidth()[ MakeTopYieldItem(TEXT("Yield_Prod"), FString::Printf(TEXT("%d"), City->CachedYields.Production), CivUI::ProdAmber) ]
							+ SHorizontalBox::Slot().AutoWidth()[ MakeTopYieldItem(TEXT("Yield_Science"), FString::Printf(TEXT("%d"), City->CachedYields.Science), CivUI::ScienceCyan) ]
							+ SHorizontalBox::Slot().AutoWidth()[ MakeTopYieldItem(TEXT("Yield_Gold"), FString::Printf(TEXT("%d"), City->CachedYields.Gold), CivUI::GoldYieldCol) ]
						]
					]
				]
			]
			+ SVerticalBox::Slot().FillHeight(1.0f)
			[ BuildProductionDrawerWidget(*City, true) ]
		];
}

TSharedRef<SWidget> SSocietyCivHUD::BuildCityScreenModal()
{
	// Authentic Full City Screen matching Reference #1 (Seoul):
	// - Top-Center: Defense Shield + < ★ CITY NAME >
	// - Top-Left: Citizens, Food, Production, Gold, Science, Faith, Tourism, Culture + Border Growth
	// - Bottom-Left: 86px Production Portrait Medallion + PURCHASE + CHANGE PRODUCTION (or Production Drawer when open!)
	// - Right Side: Citizen Management (Focus + Reset), Great People bars, Specialist Buildings, Wonders, & Buildings (all with circular icons!)
	// - Bottom-Center: "Buy a Tile" directly above "Return to Map"!
	ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC) return SNullWidget::NullWidget;
	const FSocietyPlayerView& View = PC->GetLocalView();
	const USocietyRuleset* Ruleset = PC->GetClientRuleset();
	const FCityState* City = View.KnownCities.FindByPredicate([&](const FCityState& C) { return C.CityId == PC->GetSelectedCityId(); });
	if (!City || !Ruleset) return SNullWidget::NullWidget;

	const int32 CityId = City->CityId;
	const int32 DefStr = 8 + FMath::RoundToInt(City->Population * 0.6f);
	const int32 NetFood = City->CachedYields.Food - City->Population * 2;
	const int32 GrowthTurns = (NetFood > 0) ? FMath::Max(1, FMath::CeilToInt(static_cast<float>(FMath::Max(1, City->FoodNeededForNextPop - City->FoodStored)) / NetFood)) : 0;
	const int32 BorderTurns = (City->CachedYields.Culture > 0) ? FMath::Max(1, FMath::CeilToInt(static_cast<float>(FMath::Max(1, City->CultureNeededForNextBorder - City->CultureStored)) / City->CachedYields.Culture)) : 0;

	// Current production icon, title, turns & summary
	FName CurProdIcon = TEXT("Tech_Drama");
	FString CurProdName = TEXT("CHOOSE PRODUCTION");
	FString CurProdDesc = TEXT("Click Change Production to select an item.");
	int32 CurProdTurns = 0;
	const int32 ProdRate = FMath::Max(1, City->CachedYields.Production);
	if (City->CurrentProductionKind == EProductionKind::Unit)
	{
		if (const FUnitDef* U = Ruleset->FindUnit(City->CurrentProductionId))
		{
			CurProdIcon = ResolveUnitIconKey(*U);
			CurProdName = U->DisplayName.ToUpper();
			CurProdTurns = FMath::Max(1, FMath::CeilToInt(static_cast<float>(FMath::Max(1, U->ProductionCostQuick - City->ProductionStored)) / ProdRate));
			CurProdDesc = FString::Printf(TEXT("Cost: %d  •  Moves: %d  •  Str: %d"), U->ProductionCostQuick, U->MaxMoves, U->CombatStrength);
		}
	}
	else if (City->CurrentProductionKind == EProductionKind::Building || City->CurrentProductionKind == EProductionKind::Wonder)
	{
		if (const FBuildingDef* B = Ruleset->FindBuilding(City->CurrentProductionId))
		{
			CurProdIcon = ResolveBuildingIconKey(*B);
			CurProdName = B->DisplayName.ToUpper();
			CurProdTurns = FMath::Max(1, FMath::CeilToInt(static_cast<float>(FMath::Max(1, B->ProductionCostQuick - City->ProductionStored)) / ProdRate));
			CurProdDesc = FString::Printf(TEXT("Cost: %d  •  Maint: %d Gold"), B->ProductionCostQuick, B->GoldMaintenance);
		}
	}

	auto MakeYieldStatRow = [&](FName IconKey, const FString& Label, const FString& Val, FLinearColor ValCol) -> TSharedRef<SWidget>
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 6, 0)
			[ SNew(SBox).WidthOverride(16.0f).HeightOverride(16.0f)[ SNew(SImage).Image(GetIcon(IconKey)) ] ]
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[ SNew(STextBlock).Text(FText::FromString(Label)).Font(FontBody).ColorAndOpacity(CivUI::IvoryText) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[ SNew(STextBlock).Text(FText::FromString(Val)).Font(FontYieldNum).ColorAndOpacity(ValCol) ];
	};

	// Right-Side Panel (Citizen Management, Great People, Specialist Buildings, Wonders, Buildings!)
	TSharedRef<SVerticalBox> RightCol = SNew(SVerticalBox);
	auto AddRightHeader = [&](const FString& Txt)
	{
		RightCol->AddSlot().AutoHeight().Padding(0, 6, 0, 3)
		[ SNew(SBorder).BorderImage(&BrushTealHeader).Padding(FMargin(8, 2))[ SNew(STextBlock).Text(FText::FromString(Txt)).Font(FontSerifSmall).ColorAndOpacity(CivUI::GoldBright) ] ];
	};

	// 1. Citizen Management Focus Grid
	AddRightHeader(FString::Printf(TEXT("— Citizen Management (%d/%d)"), FMath::Max(0, City->WorkedTiles.Num() - 1), City->Population));
	auto MakeFocusBtn = [&](const TCHAR* Lbl, ECityFocus Foc) -> TSharedRef<SWidget>
	{
		const bool bAct = (City->Focus == Foc);
		const int32 FocInt = static_cast<int32>(Foc);
		return MakeDecoButton(FText::FromString(Lbl), bAct ? &BrushBtnGold : &BrushBtnDark, bAct ? CivUI::GoldBright : CivUI::IvoryText, [PC, CityId, FocInt]() { PC->TriggerSetCityFocus(CityId, FocInt); }, 0, 22, 9);
	};
	RightCol->AddSlot().AutoHeight().Padding(0, 2)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(1, 0)[ MakeFocusBtn(TEXT("Default"), ECityFocus::Default) ]
		+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(1, 0)[ MakeFocusBtn(TEXT("Food"), ECityFocus::Food) ]
		+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(1, 0)[ MakeFocusBtn(TEXT("Prod"), ECityFocus::Production) ]
		+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(1, 0)[ MakeFocusBtn(TEXT("Gold"), ECityFocus::Gold) ]
	];
	RightCol->AddSlot().AutoHeight().Padding(0, 2)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(1, 0)[ MakeFocusBtn(TEXT("Sci"), ECityFocus::Science) ]
		+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(1, 0)[ MakeFocusBtn(TEXT("Cult"), ECityFocus::Culture) ]
		+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(1, 0)[ MakeFocusBtn(TEXT("Faith"), ECityFocus::Faith) ]
		+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(1, 0)[ MakeDecoButton(FText::FromString(TEXT("Reset")), &BrushBtnDark, CivUI::MutedText, [PC, CityId]() { PC->TriggerSetCityFocus(CityId, -1); }, 0, 22, 9) ]
	];

	// 2. Great People Progress Bars
	AddRightHeader(TEXT("— Great People"));
	struct FGPRow { FName Key; const TCHAR* Name; FName Icon; };
	const FGPRow GPRows[] = {
		{ TEXT("Scientist"), TEXT("Great Scientist"), TEXT("Tech_Philosophy") },
		{ TEXT("Engineer"),  TEXT("Great Engineer"),  TEXT("Tech_Industrial") },
		{ TEXT("Merchant"),  TEXT("Great Merchant"),  TEXT("Tech_Currency") },
		{ TEXT("Writer"),    TEXT("Great Writer"),    TEXT("Tech_Drama") },
	};
	const int32 GPThresh = FMath::Max(1, View.SelfPlayer.NextGreatPersonThreshold);
	for (const FGPRow& G : GPRows)
	{
		const int32 Pts = City->GreatPersonPoints.FindRef(G.Key);
		RightCol->AddSlot().AutoHeight().Padding(0, 2)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%s (%d/%d)"), G.Name, Pts, GPThresh))).Font(FontMicro).ColorAndOpacity(CivUI::IvoryText) ]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4, 0, 0, 0)
			[ SNew(SBox).WidthOverride(26.0f).HeightOverride(26.0f)[ SNew(SBorder).BorderImage(&BrushUnlockBubble).HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(2)[ SNew(SBox).WidthOverride(20.0f).HeightOverride(20.0f)[ SNew(SImage).Image(GetIcon(G.Icon)) ] ] ] ]
		];
	}

	// 3. Specialist Buildings (clickable +/- specialist slot assignment!)
	AddRightHeader(TEXT("— Specialist Buildings"));
	bool bHasSpecBldg = false;
	for (FName BId : City->Buildings)
	{
		const FBuildingDef* B = Ruleset->FindBuilding(BId);
		if (!B || B->SpecialistSlots <= 0) continue;
		bHasSpecBldg = true;
		const int32 Assigned = City->AssignedSpecialists.FindRef(BId);
		RightCol->AddSlot().AutoHeight().Padding(0, 2)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%s (%d/%d)"), *B->DisplayName, Assigned, B->SpecialistSlots))).Font(FontBody).ColorAndOpacity(CivUI::IvoryText) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(2, 0)
			[ MakeDecoButton(FText::FromString(TEXT("-")), &BrushBtnDark, CivUI::IvoryText, [PC, CityId, BId]() { PC->TriggerAssignSpecialist(CityId, BId, -1); }, 22, 22, 10) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(2, 0)
			[ MakeDecoButton(FText::FromString(TEXT("+")), &BrushBtnGold, CivUI::GoldBright, [PC, CityId, BId]() { PC->TriggerAssignSpecialist(CityId, BId, 1); }, 22, 22, 10) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4, 0, 0, 0)
			[ SNew(SBox).WidthOverride(26.0f).HeightOverride(26.0f)[ SNew(SBorder).BorderImage(&BrushUnlockBubble).HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(2)[ SNew(SBox).WidthOverride(20.0f).HeightOverride(20.0f)[ SNew(SImage).Image(GetIcon(ResolveBuildingIconKey(*B))) ] ] ] ]
		];
	}
	if (!bHasSpecBldg)
	{
		RightCol->AddSlot().AutoHeight().Padding(4, 2)[ SNew(STextBlock).Text(FText::FromString(TEXT("Build Market, Workshop, or University"))).Font(FontMicro).ColorAndOpacity(CivUI::MutedText) ];
	}

	// 4. Constructed Wonders & Buildings (with circular icons on right matching Seoul!)
	AddRightHeader(TEXT("— Buildings & Wonders"));
	for (FName BId : City->Buildings)
	{
		const FBuildingDef* B = Ruleset->FindBuilding(BId);
		if (!B) continue;
		RightCol->AddSlot().AutoHeight().Padding(0, 2)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[ SNew(STextBlock).Text(FText::FromString(B->DisplayName)).Font(FontBody).ColorAndOpacity(B->bIsWorldWonder ? CivUI::GoldBright : CivUI::IvoryText) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4, 0, 0, 0)
			[ SNew(SBox).WidthOverride(26.0f).HeightOverride(26.0f)[ SNew(SBorder).BorderImage(&BrushUnlockBubble).HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(2)[ SNew(SBox).WidthOverride(20.0f).HeightOverride(20.0f)[ SNew(SImage).Image(GetIcon(ResolveBuildingIconKey(*B))) ] ] ] ]
		];
	}

	// Bottom-Left Panel: either compact Current Production Medallion (closed) or Choose Production Drawer (open)!
	TSharedRef<SWidget> BottomLeftWidget = PC->GetCityProductionMenuOpen()
		? BuildProductionDrawerWidget(*City, false)
		: StaticCastSharedRef<SWidget>(
			SNew(SBox).WidthOverride(344.0f)
			[
				SNew(SBorder).BorderImage(&BrushGlassPanel).Padding(FMargin(10, 8))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 10, 0)
					[
						SNew(SBox).WidthOverride(82.0f).HeightOverride(82.0f)
						[
							SNew(SBorder).BorderImage(&BrushMedallionRing).HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(4)
							[ SNew(SBox).WidthOverride(74.0f).HeightOverride(74.0f)[ SNew(SImage).Image(GetIcon(CurProdIcon)) ] ]
						]
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 3)
						[ MakeDecoButton(FText::FromString(TEXT("PURCHASE")), &BrushBtnDark, CivUI::GoldYieldCol, [PC]() { if (!PC->GetCityPurchaseMode()) PC->ToggleCityPurchaseMode(); PC->ToggleCityProductionMenu(); }, 0, 22, 9) ]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 5)
						[ MakeDecoButton(FText::FromString(TEXT("CHANGE PRODUCTION")), &BrushTealHeader, CivUI::GoldBright, [PC]() { if (PC->GetCityPurchaseMode()) PC->ToggleCityPurchaseMode(); PC->ToggleCityProductionMenu(); }, 0, 24, 9) ]
						+ SVerticalBox::Slot().AutoHeight()
						[ SNew(STextBlock).Text(FText::FromString(CurProdTurns > 0 ? FString::Printf(TEXT("%s (%d Turns)"), *CurProdName, CurProdTurns) : CurProdName)).Font(FontSerifSmall).ColorAndOpacity(CivUI::GoldBright) ]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 0)
						[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%d Production / Turn  •  %s"), City->CachedYields.Production, *CurProdDesc))).Font(FontMicro).ColorAndOpacity(CivUI::IvoryText).AutoWrapText(true) ]
					]
				]
			]);

	return SNew(SOverlay)
		// Top-Center: City Defense Shield + < ★ CITY NAME > Banner
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 38, 0, 0)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 2)
			[
				SNew(SBorder).BorderImage(&BrushTealHeader).Padding(FMargin(14, 1))
				[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%d"), DefStr))).Font(FontYieldNum).ColorAndOpacity(CivUI::GoldBright) ]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(SBorder).BorderImage(&BrushTealHeader).Padding(FMargin(14, 5))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ MakeDecoButton(FText::FromString(TEXT("<")), &BrushBtnDark, CivUI::GoldBright, [PC]() { PC->TriggerCycleCity(-1); }, 24, 24, 11) ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(18, 0)
					[ SNew(STextBlock).Text(FText::FromString(City->bIsCapital ? FString::Printf(TEXT("*  %s"), *City->Name.ToUpper()) : City->Name.ToUpper())).Font(FontSerifTitle).ColorAndOpacity(CivUI::GoldBright).ShadowOffset(FVector2D(1, 1)).ShadowColorAndOpacity(CivUI::ShadowCol) ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ MakeDecoButton(FText::FromString(TEXT(">")), &BrushBtnDark, CivUI::GoldBright, [PC]() { PC->TriggerCycleCity(1); }, 24, 24, 11) ]
				]
			]
		]
		// Top-Left: Citizens & City Stats Box (matching Seoul Reference #1!)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(8, 38, 0, 0)
		[
			SNew(SBox).WidthOverride(236.0f)
			[
				SNew(SBorder).BorderImage(&BrushGlassPanel).Padding(FMargin(10, 8))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)
						[ SNew(SBox).WidthOverride(48.0f).HeightOverride(48.0f)[ SNew(SBorder).BorderImage(&BrushTechRing).HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(2)[ SNew(SBox).WidthOverride(42.0f).HeightOverride(42.0f)[ SNew(SImage).Image(GetIcon(TEXT("Portrait_Civ5_Worker"))) ] ] ] ]
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%d %s"), City->Population, City->Population == 1 ? TEXT("Citizen") : TEXT("Citizens")))).Font(FontSerifMed).ColorAndOpacity(CivUI::IvoryText) ]
							+ SVerticalBox::Slot().AutoHeight()[ SNew(STextBlock).Text(FText::FromString(GrowthTurns > 0 ? FString::Printf(TEXT("%d Turns until New Citizen"), GrowthTurns) : TEXT("Stagnant"))).Font(FontMicro).ColorAndOpacity(CivUI::FoodGreen) ]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)[ MakeYieldStatRow(TEXT("Yield_Food"),    TEXT("Food"),       FString::Printf(TEXT("%+d"), NetFood), CivUI::FoodGreen) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)[ MakeYieldStatRow(TEXT("Yield_Prod"),    TEXT("Production"), FString::Printf(TEXT("+%d"), City->CachedYields.Production), CivUI::ProdAmber) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)[ MakeYieldStatRow(TEXT("Yield_Gold"),    TEXT("Gold"),       FString::Printf(TEXT("+%d"), City->CachedYields.Gold), CivUI::GoldYieldCol) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)[ MakeYieldStatRow(TEXT("Yield_Science"), TEXT("Science"),    FString::Printf(TEXT("+%d"), City->CachedYields.Science), CivUI::ScienceCyan) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)[ MakeYieldStatRow(TEXT("Yield_Faith"),   TEXT("Faith"),      FString::Printf(TEXT("+%d"), City->CachedYields.Faith), CivUI::FaithWhite) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)[ MakeYieldStatRow(TEXT("Yield_Culture"), TEXT("Culture"),    FString::Printf(TEXT("+%d"), City->CachedYields.Culture), CivUI::CultureViolet) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)
					[
						SNew(SBorder).BorderImage(&BrushBtnDark).Padding(FMargin(6, 4))
						[ SNew(STextBlock).Text(FText::FromString(BorderTurns > 0 ? FString::Printf(TEXT("%d turns until Border Growth"), BorderTurns) : TEXT("No Border Growth"))).Font(FontMicro).ColorAndOpacity(CivUI::CultureViolet) ]
					]
				]
			]
		]
		// Bottom-Left: Current Production Medallion OR expanded Choose Production Drawer
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(8, 0, 0, 8)
		[ BottomLeftWidget ]
		// Right-Side Panel: Citizen Management, Great People, Specialists, Wonders & Buildings
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Fill).Padding(0, 38, 8, 8)
		[
			SNew(SBox).WidthOverride(254.0f)
			[
				SNew(SBorder).BorderImage(&BrushGlassPanel).Padding(FMargin(8, 6))
				[ SNew(SScrollBox) + SScrollBox::Slot()[ RightCol ] ]
			]
		]
		// Bottom-Center: "Buy a Tile" directly above "Return to Map" (exact Seoul reference #1!)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 10)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 5)
			[
				MakeDecoButton(FText::FromString(PC->GetCityBuyTileMode() ? TEXT("BUYING TILES (CLICK HEX)") : TEXT("Buy a Tile")),
					PC->GetCityBuyTileMode() ? &BrushBtnGold : &BrushTealHeader,
					CivUI::GoldBright, [PC]() { PC->ToggleCityBuyTileMode(); }, 204.0f, 32.0f, 11)
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				MakeDecoButton(FText::FromString(TEXT("Return to Map")), &BrushTealHeader, CivUI::IvoryText, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::WorldMap); }, 204.0f, 32.0f, 11)
			]
		];
}

TSharedRef<SWidget> SSocietyCivHUD::BuildTechTreeModal()
{
	ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC || !PC->GetClientRuleset()) return SNullWidget::NullWidget;
	const FSocietyPlayerView& View = PC->GetLocalView();
	const USocietyRuleset* Ruleset = PC->GetClientRuleset();
	const int32 SciPerTurn = FMath::Max(1, View.SelfPlayer.LastTurnYields.Science);

	constexpr float CardW = 242.0f;
	constexpr float CardH = 78.0f;
	constexpr float ColPitch = 286.0f;
	constexpr float RowPitch = 92.0f;
	constexpr float CanvasPadX = 24.0f;
	constexpr float EraBannerH = 34.0f;
	constexpr float CanvasPadY = 48.0f;

	struct FEraSpan
	{
		FName EraId;
		const TCHAR* Label;
		int32 StartCol;
		int32 ColCount;
	};
	const FEraSpan Eras[] = {
		{ TEXT("ERA_ANCIENT"),     TEXT("ANCIENT ERA"),     0,  3 },
		{ TEXT("ERA_CLASSICAL"),   TEXT("CLASSICAL ERA"),   3,  2 },
		{ TEXT("ERA_MEDIEVAL"),    TEXT("MEDIEVAL ERA"),    5,  2 },
		{ TEXT("ERA_RENAISSANCE"), TEXT("RENAISSANCE ERA"), 7,  2 },
		{ TEXT("ERA_INDUSTRIAL"),  TEXT("INDUSTRIAL ERA"),  9,  2 },
		{ TEXT("ERA_MODERN"),      TEXT("MODERN ERA"),     11,  2 },
		{ TEXT("ERA_ATOMIC"),      TEXT("ATOMIC ERA"),     13,  2 },
		{ TEXT("ERA_INFORMATION"), TEXT("INFORMATION ERA"),15,  3 },
	};

	auto FormatEraLabel = [&](FName EraId) -> FString
	{
		for (const FEraSpan& E : Eras) { if (E.EraId == EraId) return E.Label; }
		return EraId.ToString().Replace(TEXT("ERA_"), TEXT(""));
	};

	// Group techs by column and sort by GridY so cards never overlap vertically
	TMap<int32, TArray<const FTechDef*>> ByCol;
	int32 MaxGridX = 17;
	for (const TPair<FName, FTechDef>& Pair : Ruleset->GetAllTechs())
	{
		ByCol.FindOrAdd(Pair.Value.GridX).Add(&Pair.Value);
		MaxGridX = FMath::Max(MaxGridX, Pair.Value.GridX);
	}

	// Precompute every tech card position so prerequisite connector pipes render cleanly behind cards!
	struct FCardLayout
	{
		const FTechDef* Tech;
		float X;
		float Y;
	};
	TArray<FCardLayout> Layouts;
	TMap<FName, FVector2D> LeftAnchors;
	TMap<FName, FVector2D> RightAnchors;

	const float MaxCanvasW = CanvasPadX + (MaxGridX + 1) * ColPitch + 24.0f;
	float MaxCanvasH = CanvasPadY + RowPitch * 7.0f;

	for (TPair<int32, TArray<const FTechDef*>>& ColPair : ByCol)
	{
		ColPair.Value.Sort([](const FTechDef& A, const FTechDef& B) { return A.GridY < B.GridY; });
		const int32 GX = ColPair.Key;
		int32 NextFreeRow = 0;
		for (const FTechDef* T : ColPair.Value)
		{
			const int32 RowY = FMath::Max(NextFreeRow, T->GridY);
			NextFreeRow = RowY + 1;
			const float X = CanvasPadX + GX * ColPitch;
			const float Y = CanvasPadY + RowY * RowPitch;
			MaxCanvasH = FMath::Max(MaxCanvasH, Y + CardH + 28.0f);
			Layouts.Add({ T, X, Y });
			LeftAnchors.Add(T->Id, FVector2D(X, Y + CardH * 0.5f));
			RightAnchors.Add(T->Id, FVector2D(X + CardW, Y + CardH * 0.5f));
		}
	}

	// Build scroll-synced connector pipes and full-height vertical Era divider lines
	TArray<FTechPipeSegment> Pipes;
	for (const FCardLayout& L : Layouts)
	{
		const bool bUnlocked = View.SelfPlayer.UnlockedTechs.Contains(L.Tech->Id);
		const FVector2D* DestL = LeftAnchors.Find(L.Tech->Id);
		if (!DestL) continue;
		for (FName Pre : L.Tech->Prerequisites)
		{
			if (const FVector2D* SrcR = RightAnchors.Find(Pre))
			{
				const FLinearColor LineCol = bUnlocked ? CivUI::GoldBright : (View.SelfPlayer.UnlockedTechs.Contains(Pre) ? CivUI::ScienceCyan : CivUI::GoldMuted);
				Pipes.Add({ *SrcR, *DestL, LineCol });
			}
		}
	}

	TArray<float> DividerXs;
	for (int32 e = 1; e < UE_ARRAY_COUNT(Eras); ++e)
	{
		DividerXs.Add(CanvasPadX + Eras[e].StartCol * ColPitch - 22.0f);
	}

	TSharedRef<SOverlay> TreeCanvas = SNew(SOverlay);

	// Layer 0: Vertical Era dividers & prerequisite pipes (scroll & clip automatically with TreeCanvas!)
	TreeCanvas->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top)
	[
		SNew(STechTreeBackdropLayer)
		.CanvasSize(FVector2D(MaxCanvasW, MaxCanvasH))
		.Pipes(Pipes)
		.DividerXs(DividerXs)
	];

	// Layer 1: Touching flush Era Header Banners (turn golden when every tech in that Era is completed!)
	for (int32 e = 0; e < UE_ARRAY_COUNT(Eras); ++e)
	{
		const FEraSpan& Era = Eras[e];
		int32 TotalInEra = 0;
		int32 DoneInEra = 0;
		for (const TPair<FName, FTechDef>& Pair : Ruleset->GetAllTechs())
		{
			if (Pair.Value.Era == Era.EraId)
			{
				++TotalInEra;
				if (View.SelfPlayer.UnlockedTechs.Contains(Pair.Value.Id)) ++DoneInEra;
			}
		}
		const bool bEraComplete = (TotalInEra > 0 && DoneInEra == TotalInEra);
		const float EraLeft = (e == 0) ? 0.0f : (CanvasPadX + Era.StartCol * ColPitch - 22.0f);
		const float EraRight = (e == UE_ARRAY_COUNT(Eras) - 1) ? MaxCanvasW : (CanvasPadX + (Era.StartCol + Era.ColCount) * ColPitch - 22.0f);
		const float EraW = FMath::Max(120.0f, EraRight - EraLeft);

		TreeCanvas->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(EraLeft, 0.0f, 0.0f, 0.0f)
		[
			SNew(SBox).WidthOverride(EraW).HeightOverride(EraBannerH)
			[
				SNew(SBorder)
				.BorderImage(bEraComplete ? &BrushEraDone : &BrushEraHeader)
				.HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(FText::FromString(Era.Label))
					.Font(FontSerifMed)
					.ColorAndOpacity(bEraComplete ? CivUI::IvoryText : CivUI::GoldBright)
					.ShadowOffset(FVector2D(1, 1)).ShadowColorAndOpacity(CivUI::ShadowCol)
				]
			]
		];
	}

	auto ResolveUnitUnlockIcon = [](const FUnitDef& U) -> FName
	{
		if (U.bCanFoundCity) return TEXT("Portrait_Civ5_Settler");
		if (U.bCanBuildImprovements) return TEXT("Portrait_Civ5_Worker");
		if (U.CombatClass == EUnitCombatClass::Archery || U.CombatClass == EUnitCombatClass::MountedRanged) return TEXT("Portrait_Civ5_Archer");
		if (U.CombatClass == EUnitCombatClass::Mounted) return TEXT("Res_Horses");
		if (U.CombatClass == EUnitCombatClass::NavalMelee || U.CombatClass == EUnitCombatClass::NavalRanged) return TEXT("Res_Fish");
		if (U.CombatClass == EUnitCombatClass::Siege) return TEXT("Res_Iron");
		return TEXT("Portrait_Civ5_Warrior");
	};

	auto ResolveBuildingUnlockIcon = [](const FBuildingDef& B) -> FName
	{
		if (B.FlatYields.Science > 0) return TEXT("Tech_Philosophy");
		if (B.FlatYields.Culture > 0 || B.FlatYields.Faith > 0) return TEXT("Tech_Drama");
		if (B.FlatYields.Gold > 0) return TEXT("Tech_Currency");
		if (B.FlatYields.Food > 0) return TEXT("Res_Wheat");
		if (B.FlatYields.Production > 0) return TEXT("Tech_Industrial");
		return TEXT("Res_Stone");
	};

	auto ResolveResourcePlainIcon = [](FName ResourceId) -> FName
	{
		const FString S = ResourceId.ToString().ToUpper();
		if (S.Contains(TEXT("HORSE"))) return TEXT("Res_Horses");
		if (S.Contains(TEXT("DEER")))  return TEXT("Res_Deer");
		if (S.Contains(TEXT("IRON")) || S.Contains(TEXT("COAL")) || S.Contains(TEXT("URANIUM")) || S.Contains(TEXT("ALUMINUM"))) return TEXT("Res_Iron");
		if (S.Contains(TEXT("SALT"))) return TEXT("Res_Salt");
		if (S.Contains(TEXT("WHEAT"))) return TEXT("Res_Wheat");
		if (S.Contains(TEXT("CATTLE")) || S.Contains(TEXT("BISON")) || S.Contains(TEXT("SHEEP"))) return TEXT("Res_Cattle");
		if (S.Contains(TEXT("STONE")) || S.Contains(TEXT("MARBLE"))) return TEXT("Res_Stone");
		if (S.Contains(TEXT("FISH")) || S.Contains(TEXT("PEARL")) || S.Contains(TEXT("WHALE")) || S.Contains(TEXT("CRAB"))) return TEXT("Res_Fish");
		return TEXT("Res_Luxury");
	};

	auto MakeUnlockBubble = [&](FName IconKey, const FString& Tip) -> TSharedRef<SWidget>
	{
		return SNew(SBox).WidthOverride(24.0f).HeightOverride(24.0f)
			[
				SNew(SBorder)
				.BorderImage(&BrushUnlockBubble)
				.ToolTipText(FText::FromString(Tip))
				.HAlign(HAlign_Center).VAlign(VAlign_Center)
				.Padding(2.0f)
				[
					SNew(SBox).WidthOverride(19.0f).HeightOverride(19.0f)
					[ SNew(SImage).Image(GetIcon(IconKey)) ]
				]
			];
	};

	// Layer 2: Interactive Tech Cards with golden completed state (no "DONE" label), painted medallions,
	// circular unlock bubbles with individual tooltips, and rich tech hover tooltips (with Science Cost)!
	for (const FCardLayout& L : Layouts)
	{
		const FTechDef* T = L.Tech;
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
		const FString TurnTag = bDone ? TEXT("") : FString::Printf(TEXT("%dT"), Turns);

		// Build circular unlock bubble row (with individual hover tooltips on each circle!)
		TSharedRef<SHorizontalBox> BubbleRow = SNew(SHorizontalBox);
		int32 BubbleCount = 0;

		for (const TPair<FName, FUnitDef>& UP : Ruleset->GetAllUnits())
		{
			const FUnitDef& U = UP.Value;
			if (U.PrereqTech != T->Id || BubbleCount >= 5) continue;
			FString Tip = FString::Printf(TEXT("Unit: %s\nCost: %d Production  •  Moves: %d"), *U.DisplayName, U.ProductionCostQuick, U.MaxMoves);
			if (U.CombatStrength > 0) Tip += FString::Printf(TEXT("\nCombat Strength: %d"), U.CombatStrength);
			if (U.RangedStrength > 0) Tip += FString::Printf(TEXT("  •  Ranged: %d (Range %d)"), U.RangedStrength, U.Range);
			BubbleRow->AddSlot().AutoWidth().Padding(0, 0, 4, 0)[ MakeUnlockBubble(ResolveUnitUnlockIcon(U), Tip) ];
			++BubbleCount;
		}
		for (const TPair<FName, FBuildingDef>& BP : Ruleset->GetAllBuildings())
		{
			const FBuildingDef& B = BP.Value;
			if (B.PrereqTech != T->Id || BubbleCount >= 5) continue;
			FString YieldParts;
			if (B.FlatYields.Food > 0)       YieldParts += FString::Printf(TEXT("+%d Food  "), B.FlatYields.Food);
			if (B.FlatYields.Production > 0) YieldParts += FString::Printf(TEXT("+%d Prod  "), B.FlatYields.Production);
			if (B.FlatYields.Gold > 0)       YieldParts += FString::Printf(TEXT("+%d Gold  "), B.FlatYields.Gold);
			if (B.FlatYields.Science > 0)    YieldParts += FString::Printf(TEXT("+%d Science  "), B.FlatYields.Science);
			if (B.FlatYields.Culture > 0)    YieldParts += FString::Printf(TEXT("+%d Culture  "), B.FlatYields.Culture);
			if (B.FlatYields.Faith > 0)      YieldParts += FString::Printf(TEXT("+%d Faith  "), B.FlatYields.Faith);
			if (B.CityDefenseBonus > 0)      YieldParts += FString::Printf(TEXT("+%d City Defense  "), B.CityDefenseBonus);
			const FString KindTag = B.bIsWorldWonder ? TEXT("World Wonder") : TEXT("Building");
			const FString Tip = FString::Printf(TEXT("%s: %s\nCost: %d Production%s"),
				*KindTag, *B.DisplayName, B.ProductionCostQuick,
				YieldParts.IsEmpty() ? TEXT("") : *FString::Printf(TEXT("\n%s"), *YieldParts.TrimEnd()));
			BubbleRow->AddSlot().AutoWidth().Padding(0, 0, 4, 0)[ MakeUnlockBubble(ResolveBuildingUnlockIcon(B), Tip) ];
			++BubbleCount;
		}
		for (const TPair<FName, FResourceDef>& RP : Ruleset->GetAllResources())
		{
			const FResourceDef& R = RP.Value;
			if (R.RevealTech != T->Id || BubbleCount >= 5) continue;
			const FString Tip = FString::Printf(TEXT("Reveals Resource: %s\nAllows harvesting and trading %s on the map."), *R.DisplayName, *R.DisplayName);
			BubbleRow->AddSlot().AutoWidth().Padding(0, 0, 4, 0)[ MakeUnlockBubble(ResolveResourcePlainIcon(R.Id), Tip) ];
			++BubbleCount;
		}
		if (T->bUnlocksEmbarkation && BubbleCount < 5)
		{
			BubbleRow->AddSlot().AutoWidth().Padding(0, 0, 4, 0)
			[ MakeUnlockBubble(TEXT("Res_Fish"), TEXT("Ability: Embarkation\nLand units may embark onto Coast and Ocean tiles.")) ];
			++BubbleCount;
		}
		if (T->Id == TEXT("TECH_AGRICULTURE") && BubbleCount < 5)
		{
			BubbleRow->AddSlot().AutoWidth().Padding(0, 0, 4, 0)
			[ MakeUnlockBubble(TEXT("Act_Farm"), TEXT("Improvement: Farm\nConstructed by Workers to increase tile Food yield.")) ];
			++BubbleCount;
		}
		if (BubbleCount == 0)
		{
			const FString DescFallback = T->Description.IsEmpty() ? FString::Printf(TEXT("Advances your civilization in %s."), *T->DisplayName) : T->Description;
			BubbleRow->AddSlot().AutoWidth().Padding(0, 0, 4, 0)
			[ MakeUnlockBubble(ResolveTechIconKey(T->Id), FString::Printf(TEXT("%s\n%s"), *T->DisplayName, *DescFallback)) ];
		}

		// Rich hover tooltip on the tech card itself (displays Science Cost + Era + Description!)
		const FString StatusStr = bDone ? TEXT("Researched") : (bCur ? FString::Printf(TEXT("Researching (%d / %d Science, %d Turns)"), View.SelfPlayer.CurrentResearchProgress, T->CostQuick, Turns) : FString::Printf(TEXT("%d Turns"), Turns));
		const FString DescText = T->Description.IsEmpty() ? TEXT("Unlocks new capabilities and advances your empire.") : T->Description;
		const FString TechTooltip = FString::Printf(TEXT("%s  (%s)\nScience Cost: %d  •  %s\n\n%s"),
			*T->DisplayName, *FormatEraLabel(T->Era), T->CostQuick, *StatusStr, *DescText);

		const FName TId = T->Id;
		TreeCanvas->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(L.X, L.Y, 0, 0)
		[
			SNew(SBox).WidthOverride(CardW).HeightOverride(CardH)
			[
				SNew(SButton)
				.ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
				.ContentPadding(FMargin(0))
				.ToolTipText(FText::FromString(TechTooltip))
				.OnClicked_Lambda([PC, TId]() { PC->TriggerSelectResearch(TId); return FReply::Handled(); })
				[
					SNew(SBorder).BorderImage(CardBrush).Padding(FMargin(8, 6))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 9, 0)
						[
							SNew(SBox).WidthOverride(50.0f).HeightOverride(50.0f)
							[
								SNew(SBorder).BorderImage(&BrushTechRing).HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(2)
								[ SNew(SBox).WidthOverride(44.0f).HeightOverride(44.0f)[ SNew(SImage).Image(GetIcon(ResolveTechIconKey(TId))) ] ]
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
								[
									TurnTag.IsEmpty()
									? StaticCastSharedRef<SWidget>(SNullWidget::NullWidget)
									: StaticCastSharedRef<SWidget>(SNew(STextBlock).Text(FText::FromString(TurnTag)).Font(FontYieldNum).ColorAndOpacity(CivUI::IvoryText))
								]
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(0, 5, 0, 0)
							[ BubbleRow ]
						]
					]
				]
			]
		];
	}

	// External horizontal scrollbar positioned inline directly to the right of the far-left CLOSE button!
	SAssignNew(TechHScrollBar, SScrollBar)
		.Orientation(Orient_Horizontal)
		.AlwaysShowScrollbar(true)
		.Thickness(FVector2D(16.0f, 16.0f));

	return SNew(SBorder).BorderImage(&BrushTopBar).Padding(FMargin(10, 38, 10, 10))
		[
			SNew(SBorder).BorderImage(&BrushGlassPanel).Padding(FMargin(10, 8))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().FillHeight(1.0f)
				[
					SAssignNew(TechHScrollBox, SScrollBox)
					.Orientation(Orient_Horizontal)
					.ExternalScrollbar(TechHScrollBar)
					+ SScrollBox::Slot()
					[
						SNew(SScrollBox).Orientation(Orient_Vertical)
						+ SScrollBox::Slot()
						[
							SNew(SBox).WidthOverride(MaxCanvasW).HeightOverride(MaxCanvasH)
							[ TreeCanvas ]
						]
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 10, 0)
					[
						MakeDecoButton(FText::FromString(TEXT("CLOSE")), &BrushTealHeader, CivUI::GoldBright, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::WorldMap); }, 120, 30, 11)
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
					[
						TechHScrollBar.ToSharedRef()
					]
				]
			]
		];
}

TSharedRef<SWidget> SSocietyCivHUD::BuildPoliciesModal()
{
	// Complete 9 Social Policy Trees + 3 Ideologies (Freedom, Order, Autocracy)!
	ASocietyClientController* PC = ControllerPtr.Get();
	const USocietyRuleset* Ruleset = PC ? PC->GetClientRuleset() : nullptr;
	if (!PC || !Ruleset) return SNullWidget::NullWidget;
	const FPlayerStateSim& Self = PC->GetLocalView().SelfPlayer;
	const bool bIdeoTab = PC->GetPolicyIdeologyTab();

	TSharedRef<SHorizontalBox> BranchTabs = SNew(SHorizontalBox);
	FName ActiveBranch = PC->GetSelectedPolicyBranch();
	if (bIdeoTab)
	{
		if (!Self.AdoptedIdeology.IsNone()) ActiveBranch = Self.AdoptedIdeology;
		else if (ActiveBranch != TEXT("IDEO_FREEDOM") && ActiveBranch != TEXT("IDEO_ORDER") && ActiveBranch != TEXT("IDEO_AUTOCRACY"))
			ActiveBranch = TEXT("IDEO_FREEDOM");
	}
	else if (ActiveBranch.ToString().StartsWith(TEXT("IDEO_")))
	{
		ActiveBranch = TEXT("BRANCH_TRADITION");
	}

	for (FName BId : Ruleset->GetOrderedPolicyBranchIds())
	{
		const FPolicyBranchDef* Br = Ruleset->FindPolicyBranch(BId);
		if (!Br || Br->bIsIdeology != bIdeoTab) continue;
		int32 AdoptedInBr = 0;
		for (FName PId : Br->PolicyIds) { if (Self.AdoptedPolicies.Contains(PId)) ++AdoptedInBr; }
		const bool bSel = (ActiveBranch == BId);
		BranchTabs->AddSlot().FillWidth(1.0f).Padding(2, 0)
		[
			MakeDecoButton(FText::FromString(FString::Printf(TEXT("%s (%d/%d)"), *Br->DisplayName, AdoptedInBr, Br->PolicyIds.Num())),
				bSel ? &BrushBtnGold : &BrushBtnDark, bSel ? CivUI::GoldBright : CivUI::IvoryText,
				[PC, BId]() { PC->SetSelectedPolicyBranch(BId); }, 0, 30, 9)
		];
	}

	const FPolicyBranchDef* CurBranch = Ruleset->FindPolicyBranch(ActiveBranch);
	TSharedRef<SVerticalBox> PolicyGrid = SNew(SVerticalBox);
	if (CurBranch)
	{
		if (CurBranch->bIsIdeology && Self.AdoptedIdeology != CurBranch->Id)
		{
			const FName IdeoId = CurBranch->Id;
			PolicyGrid->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0, 6, 0, 10)
			[
				MakeDecoButton(FText::FromString(FString::Printf(TEXT("ADOPT %s IDEOLOGY"), *CurBranch->DisplayName.ToUpper())),
					&BrushBtnGold, CivUI::GoldBright, [PC, IdeoId]() { PC->TriggerAdoptIdeology(IdeoId); }, 280, 34, 11)
			];
		}

		// Render policy cards in clean rows of 3
		for (int32 i = 0; i < CurBranch->PolicyIds.Num(); i += 3)
		{
			TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
			for (int32 k = 0; k < 3; ++k)
			{
				const int32 Idx = i + k;
				if (!CurBranch->PolicyIds.IsValidIndex(Idx)) { Row->AddSlot().FillWidth(1.0f).Padding(6, 4)[ SNew(SSpacer) ]; continue; }
				const FPolicyDef* P = Ruleset->FindPolicy(CurBranch->PolicyIds[Idx]);
				if (!P) continue;
				const bool bHas = Self.AdoptedPolicies.Contains(P->Id);
				const bool bPrereqOk = (P->PrereqPolicy.IsNone() || Self.AdoptedPolicies.Contains(P->PrereqPolicy)) && (!CurBranch->bIsIdeology || Self.AdoptedIdeology == CurBranch->Id);
				const bool bCanAfford = (Self.Culture >= Self.NextPolicyCultureCost) && bPrereqOk && !bHas;
				const FName PId = P->Id;
				const FSlateBrush* CardB = bHas ? &BrushTechDone : (bCanAfford ? &BrushTechAvail : &BrushTechLocked);

				Row->AddSlot().FillWidth(1.0f).Padding(6, 4)
				[
					SNew(SBorder).BorderImage(CardB).Padding(FMargin(10, 8))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[ SNew(STextBlock).Text(FText::FromString(P->DisplayName)).Font(FontSerifMed).ColorAndOpacity(bHas ? CivUI::IvoryText : CivUI::GoldBright) ]
						+ SVerticalBox::Slot().FillHeight(1.0f).Padding(0, 4)
						[ SNew(STextBlock).Text(FText::FromString(P->Description)).Font(FontBody).ColorAndOpacity(CivUI::IvoryText).AutoWrapText(true) ]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)
						[
							bHas
							? StaticCastSharedRef<SWidget>(SNew(STextBlock).Text(FText::FromString(TEXT("ADOPTED"))).Font(FontSerifSmall).ColorAndOpacity(CivUI::GoldBright))
							: MakeDecoButton(FText::FromString(bPrereqOk ? FString::Printf(TEXT("ADOPT (%d Culture)"), Self.NextPolicyCultureCost) : TEXT("LOCKED")),
								bCanAfford ? &BrushBtnGold : &BrushBtnDark, bCanAfford ? CivUI::GoldBright : CivUI::MutedText,
								[PC, PId]() { PC->TriggerAdoptPolicy(PId); }, 0, 26, 9)
						]
					]
				];
			}
			PolicyGrid->AddSlot().AutoHeight()[ Row ];
		}

		PolicyGrid->AddSlot().AutoHeight().Padding(6, 8, 6, 0)
		[
			SNew(SBorder).BorderImage(&BrushGlassSubtle).Padding(FMargin(10, 6))
			[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("COMPLETION BONUS: %s"), *CurBranch->FinisherDescription))).Font(FontBody).ColorAndOpacity(CivUI::GoldBright).AutoWrapText(true) ]
		];
	}

	return SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(1040.0f).HeightOverride(560.0f)
			[
				SNew(SBorder).BorderImage(&BrushGlassPanel).Padding(FMargin(18, 14))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
						[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("SOCIAL POLICIES & IDEOLOGIES   •   Culture %d / %d"), Self.Culture, Self.NextPolicyCultureCost))).Font(FontSerifTitle).ColorAndOpacity(CivUI::GoldBright) ]
						+ SHorizontalBox::Slot().AutoWidth().Padding(4, 0)
						[ MakeDecoButton(TEXT("SOCIAL POLICIES (9)")[0] ? FText::FromString(TEXT("SOCIAL POLICIES (9)")) : FText::GetEmpty(), !bIdeoTab ? &BrushBtnGold : &BrushBtnDark, CivUI::GoldBright, [PC]() { PC->SetPolicyIdeologyTab(false); }, 160, 28, 10) ]
						+ SHorizontalBox::Slot().AutoWidth().Padding(4, 0)
						[ MakeDecoButton(FText::FromString(TEXT("IDEOLOGIES (3)")), bIdeoTab ? &BrushBtnGold : &BrushBtnDark, CivUI::GoldBright, [PC]() { PC->SetPolicyIdeologyTab(true); }, 140, 28, 10) ]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)[ BranchTabs ]
					+ SVerticalBox::Slot().FillHeight(1.0f)[ SNew(SScrollBox) + SScrollBox::Slot()[ PolicyGrid ] ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0, 10, 0, 0)
					[ MakeDecoButton(FText::FromString(TEXT("CLOSE")), &BrushTealHeader, CivUI::GoldBright, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::WorldMap); }, 150, 32, 11) ]
				]
			]
		];
}

TSharedRef<SWidget> SSocietyCivHUD::BuildReligionModal()
{
	ASocietyClientController* PC = ControllerPtr.Get();
	const USocietyRuleset* Ruleset = PC ? PC->GetClientRuleset() : nullptr;
	if (!PC || !Ruleset) return SNullWidget::NullWidget;
	const FPlayerStateSim& Self = PC->GetLocalView().SelfPlayer;

	TSharedRef<SVerticalBox> BeliefList = SNew(SVerticalBox);
	const bool bNeedPantheon = Self.PantheonBelief.IsNone();
	const FName FilterCat = bNeedPantheon ? TEXT("Pantheon") : (Self.ReligionBeliefs.Num() == 0 ? TEXT("Founder") : (Self.ReligionBeliefs.Num() < 3 ? TEXT("Follower") : TEXT("Enhancer")));

	BeliefList->AddSlot().AutoHeight().Padding(0, 0, 0, 8)
	[
		SNew(STextBlock).Text(FText::FromString(
			bNeedPantheon
			? FString::Printf(TEXT("CHOOSE PANTHEON BELIEF  (Cost: %d Faith  •  You have: %d Faith)"), Self.NextPantheonFaithCost, Self.Faith)
			: FString::Printf(TEXT("RELIGION: %s  —  CHOOSE %s BELIEF  (Found Cost: %d Faith)"), Self.ReligionName.IsEmpty() ? TEXT("Unfounded") : *Self.ReligionName, *FilterCat.ToString().ToUpper(), Self.NextProphetFaithCost)
		)).Font(FontSerifMed).ColorAndOpacity(CivUI::FaithWhite)
	];

	for (FName BId : Ruleset->GetOrderedBeliefIds())
	{
		const FBeliefDef* B = Ruleset->FindBelief(BId);
		if (!B || B->Category != FilterCat) continue;
		const bool bAdopted = (Self.PantheonBelief == BId || Self.ReligionBeliefs.Contains(BId));
		const int32 Cost = bNeedPantheon ? Self.NextPantheonFaithCost : (Self.ReligionName.IsEmpty() ? Self.NextProphetFaithCost : 0);
		const bool bAfford = (Self.Faith >= Cost) && !bAdopted;
		BeliefList->AddSlot().AutoHeight().Padding(0, 0, 0, 5)
		[
			SNew(SBorder).BorderImage(bAdopted ? &BrushTechDone : &BrushGlassSubtle).Padding(FMargin(10, 6))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ SNew(STextBlock).Text(FText::FromString(B->DisplayName)).Font(FontSerifSmall).ColorAndOpacity(CivUI::GoldBright) ]
					+ SVerticalBox::Slot().AutoHeight()[ SNew(STextBlock).Text(FText::FromString(B->Description)).Font(FontBody).ColorAndOpacity(CivUI::IvoryText) ]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8, 0, 0, 0)
				[ MakeDecoButton(FText::FromString(bAdopted ? TEXT("ACTIVE") : TEXT("SELECT")), bAfford ? &BrushBtnGold : &BrushBtnDark, bAfford ? CivUI::GoldBright : CivUI::MutedText, [PC, BId]() { PC->TriggerChooseBelief(BId); }, 100, 28, 10) ]
			]
		];
	}

	return SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(780.0f).HeightOverride(520.0f)
			[
				SNew(SBorder).BorderImage(&BrushGlassPanel).Padding(FMargin(20, 16))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)
					[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("RELIGION & FAITH   •   %d Faith (+%d / Turn)"), Self.Faith, Self.LastTurnYields.Faith))).Font(FontSerifTitle).ColorAndOpacity(CivUI::GoldBright) ]
					+ SVerticalBox::Slot().FillHeight(1.0f)[ SNew(SScrollBox) + SScrollBox::Slot()[ BeliefList ] ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0, 10, 0, 0)
					[ MakeDecoButton(FText::FromString(TEXT("CLOSE")), &BrushTealHeader, CivUI::GoldBright, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::WorldMap); }, 140, 32, 11) ]
				]
			]
		];
}

TSharedRef<SWidget> SSocietyCivHUD::BuildTradeRoutesModal()
{
	ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC) return SNullWidget::NullWidget;
	const FSocietyPlayerView& View = PC->GetLocalView();
	const FPlayerStateSim& Self = View.SelfPlayer;

	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	List->AddSlot().AutoHeight().Padding(0, 0, 0, 6)
	[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("ACTIVE TRADE ROUTES (%d / %d)"), Self.ActiveTradeRoutes.Num(), FMath::Max(1, Self.MaxTradeRoutes)))).Font(FontSerifMed).ColorAndOpacity(CivUI::GoldBright) ];

	if (Self.ActiveTradeRoutes.Num() == 0)
	{
		List->AddSlot().AutoHeight().Padding(0, 0, 0, 10)
		[ SNew(STextBlock).Text(FText::FromString(TEXT("No active Trade Routes. Build a Caravan (Animal Husbandry) or Cargo Ship (Sailing) to establish routes."))).Font(FontBody).ColorAndOpacity(CivUI::MutedText) ];
	}
	for (const FTradeRouteState& TR : Self.ActiveTradeRoutes)
	{
		const FCityState* OC = View.KnownCities.FindByPredicate([&](const FCityState& C) { return C.CityId == TR.OriginCityId; });
		const FCityState* DC = View.KnownCities.FindByPredicate([&](const FCityState& C) { return C.CityId == TR.DestCityId; });
		List->AddSlot().AutoHeight().Padding(0, 0, 0, 4)
		[
			SNew(SBorder).BorderImage(&BrushGlassSubtle).Padding(FMargin(10, 6))
			[
				SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%s -> %s  (%s)   |   +%d Gold  +%d Food  +%d Prod  +%d Sci   |   %d Turns Left"),
					OC ? *OC->Name : TEXT("City"), DC ? *DC->Name : TEXT("City"), TR.bIsSea ? TEXT("Sea") : TEXT("Land"),
					TR.GoldPerTurn, TR.FoodPerTurn, TR.ProdPerTurn, TR.SciencePerTurn, TR.TurnsRemaining))).Font(FontBody).ColorAndOpacity(CivUI::IvoryText)
			]
		];
	}

	// Dispatch available Caravans / Cargo Ships!
	int32 TradeUnitId = INDEX_NONE;
	for (const FUnitState& U : View.VisibleUnits)
	{
		if (U.OwnerPlayerId == View.ViewerPlayerId && (U.UnitDefId == TEXT("UNIT_CARAVAN") || U.UnitDefId == TEXT("UNIT_CARGO_SHIP")))
		{
			TradeUnitId = U.UnitId;
			break;
		}
	}
	if (TradeUnitId != INDEX_NONE && Self.ActiveTradeRoutes.Num() < FMath::Max(1, Self.MaxTradeRoutes))
	{
		List->AddSlot().AutoHeight().Padding(0, 10, 0, 6)
		[ SNew(STextBlock).Text(FText::FromString(TEXT("DISPATCH AVAILABLE TRADE UNIT:"))).Font(FontSerifMed).ColorAndOpacity(CivUI::FoodGreen) ];
		for (const FCityState& Dest : View.KnownCities)
		{
			const int32 DestId = Dest.CityId;
			const bool bDomestic = (Dest.OwnerPlayerId == View.ViewerPlayerId);
			List->AddSlot().AutoHeight().Padding(0, 0, 0, 4)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
				[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%s (%s)"), *Dest.Name, bDomestic ? TEXT("Domestic") : TEXT("International")))).Font(FontSerifSmall).ColorAndOpacity(CivUI::IvoryText) ]
				+ SHorizontalBox::Slot().AutoWidth().Padding(4, 0)
				[ bDomestic
					? MakeDecoButton(FText::FromString(TEXT("SEND FOOD")), &BrushBtnGold, CivUI::FoodGreen, [PC, TradeUnitId, DestId]() { PC->TriggerEstablishTradeRoute(TradeUnitId, DestId, TEXT("FOOD")); }, 110, 26, 9)
					: MakeDecoButton(FText::FromString(TEXT("TRADE GOLD")), &BrushBtnGold, CivUI::GoldYieldCol, [PC, TradeUnitId, DestId]() { PC->TriggerEstablishTradeRoute(TradeUnitId, DestId, TEXT("GOLD")); }, 110, 26, 9) ]
				+ SHorizontalBox::Slot().AutoWidth()
				[ bDomestic
					? MakeDecoButton(FText::FromString(TEXT("SEND PROD")), &BrushBtnDark, CivUI::ProdAmber, [PC, TradeUnitId, DestId]() { PC->TriggerEstablishTradeRoute(TradeUnitId, DestId, TEXT("PROD")); }, 110, 26, 9)
					: SNullWidget::NullWidget ]
			];
		}
	}

	return SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(760.0f).HeightOverride(460.0f)
			[
				SNew(SBorder).BorderImage(&BrushGlassPanel).Padding(FMargin(20, 16))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)[ SNew(STextBlock).Text(FText::FromString(TEXT("TRADE ROUTE OVERVIEW"))).Font(FontSerifTitle).ColorAndOpacity(CivUI::GoldBright) ]
					+ SVerticalBox::Slot().FillHeight(1.0f)[ SNew(SScrollBox) + SScrollBox::Slot()[ List ] ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0, 10, 0, 0)
					[ MakeDecoButton(FText::FromString(TEXT("CLOSE")), &BrushTealHeader, CivUI::GoldBright, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::WorldMap); }, 140, 32, 11) ]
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

	// City-States Diplomacy, Quests, Influence, Friends/Allies & Intimidation/Tribute!
	const TArray<FCityStateInfo>& CityStates = PC->GetLocalView().CityStates;
	List->AddSlot().AutoHeight().Padding(0, 10, 0, 6)
	[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("CITY-STATES (%d MET)"), CityStates.Num()))).Font(FontSerifMed).ColorAndOpacity(CivUI::GoldBright) ];

	if (CityStates.Num() == 0)
	{
		List->AddSlot().AutoHeight().Padding(4, 2)
		[ SNew(STextBlock).Text(FText::FromString(TEXT("Explore the map to meet City-States for Gold, Quests, Trade Routes & Alliances."))).Font(FontMicro).ColorAndOpacity(CivUI::MutedText) ];
	}
	for (const FCityStateInfo& CS : CityStates)
	{
		const int32 CSId = CS.CityStateId;
		const int32 Inf = CS.PlayerInfluence.FindRef(Self.PlayerId);
		const bool bAlly = (CS.AllyPlayerId == Self.PlayerId);
		const bool bFriend = (Inf >= 30 || bAlly);
		const bool bPledged = CS.PledgeToProtectPlayers.Contains(Self.PlayerId);
		const TCHAR* TypeStr = (CS.Type == ECityStateType::Cultured) ? TEXT("Cultured")
			: (CS.Type == ECityStateType::Maritime) ? TEXT("Maritime")
			: (CS.Type == ECityStateType::Mercantile) ? TEXT("Mercantile")
			: (CS.Type == ECityStateType::Militaristic) ? TEXT("Militaristic") : TEXT("Religious");
		const TCHAR* PersStr = (CS.Personality == ECityStatePersonality::Friendly) ? TEXT("Friendly")
			: (CS.Personality == ECityStatePersonality::Hostile) ? TEXT("Hostile")
			: (CS.Personality == ECityStatePersonality::Irrational) ? TEXT("Irrational")
			: (CS.Personality == ECityStatePersonality::Impoverished) ? TEXT("Impoverished") : TEXT("Neutral");
		const TCHAR* StatusStr = bAlly ? TEXT("ALLY") : (bFriend ? TEXT("FRIEND") : TEXT("NEUTRAL"));

		List->AddSlot().AutoHeight().Padding(0, 0, 0, 6)
		[
			SNew(SBorder).BorderImage(&BrushGlassSubtle).Padding(FMargin(10, 6))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(FText::FromString(FString::Printf(TEXT("%s  (%s • %s)   —   %s (%d Inf)"), *CS.Name, TypeStr, PersStr, StatusStr, Inf)))
						.Font(FontSerifSmall).ColorAndOpacity(bAlly ? CivUI::GoldBright : (bFriend ? CivUI::FoodGreen : CS.AccentColor))
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 4)
				[
					SNew(STextBlock)
					.Text(FText::FromString(CS.QuestSummary.IsEmpty() ? TEXT("No active quest.") : FString::Printf(TEXT("Quest: %s"), *CS.QuestSummary)))
					.Font(FontMicro).ColorAndOpacity(CivUI::ScienceCyan)
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0)
					[ MakeDecoButton(FText::FromString(TEXT("GIFT 250g (+20)")), &BrushBtnGold, CivUI::GoldYieldCol, [PC, CSId]() { PC->TriggerGiftCityStateGold(CSId, 250); }, 112, 24, 9) ]
					+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0)
					[ MakeDecoButton(FText::FromString(TEXT("GIFT 500g (+45)")), &BrushBtnGold, CivUI::GoldBright, [PC, CSId]() { PC->TriggerGiftCityStateGold(CSId, 500); }, 112, 24, 9) ]
					+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0)
					[ MakeDecoButton(FText::FromString(TEXT("TRIBUTE GOLD")), &BrushBtnDark, CivUI::DangerRed, [PC, CSId]() { PC->TriggerDemandCityStateTribute(CSId, false); }, 104, 24, 9) ]
					+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0)
					[ MakeDecoButton(FText::FromString(TEXT("TRIBUTE WORKER")), &BrushBtnDark, CivUI::DangerRed, [PC, CSId]() { PC->TriggerDemandCityStateTribute(CSId, true); }, 116, 24, 9) ]
					+ SHorizontalBox::Slot().AutoWidth()
					[ MakeDecoButton(FText::FromString(bPledged ? TEXT("PROTECTING") : TEXT("PLEDGE PROTECT")), bPledged ? &BrushBtnBlue : &BrushBtnDark, CivUI::IvoryText, [PC, CSId]() { PC->TriggerPledgeProtectCityState(CSId); }, 114, 24, 9) ]
				]
			]
		];
	}

	return SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(700.0f).HeightOverride(520.0f)
			[
				SNew(SBorder).BorderImage(&BrushGlassPanel).Padding(FMargin(22, 18))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)[ SNew(STextBlock).Text(FText::FromString(TEXT("DIPLOMACY, SCOREBOARD & CITY-STATES"))).Font(FontSerifTitle).ColorAndOpacity(CivUI::GoldBright) ]
					+ SVerticalBox::Slot().FillHeight(1.0f)[ SNew(SScrollBox) + SScrollBox::Slot()[ List ] ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 12, 0, 0)[ MakeDecoButton(FText::FromString(TEXT("CLOSE")), &BrushTealHeader, CivUI::GoldBright, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::WorldMap); }, 180, 34, 11) ]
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
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 2, 0, 16)[ SNew(STextBlock).Text(FText::FromString(TEXT("Grand Strategy  •  Authoritative Multiplayer"))).Font(FontMicro).ColorAndOpacity(CivUI::MutedText) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)[ MakeDecoButton(FText::FromString(TEXT("RESUME GAME")), &BrushTealHeader, CivUI::GoldBright, [PC]() { PC->SetActiveScreen(ESocietyActiveScreen::WorldMap); }, 0, 36, 12) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[ MakeDecoButton(FText::FromString(FString::Printf(TEXT("Civilization:  %s"), *PC->GetLobbyCivId().ToString().Replace(TEXT("CIV_"), TEXT("")))), &BrushBtnDark, CivUI::IvoryText, [PC, this]() { PC->CycleLobbyCiv(); RefreshFromController(); }, 0, 30, 10) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[ MakeDecoButton(FText::FromString(FString::Printf(TEXT("Map Size:  %s"), *PC->GetLobbyMapSizeLabel())), &BrushBtnDark, CivUI::IvoryText, [PC, this]() { PC->CycleLobbyMapSize(); RefreshFromController(); }, 0, 30, 10) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[ MakeDecoButton(FText::FromString(FString::Printf(TEXT("Turn Mode:  %s"), *PC->GetLobbyTurnModeLabel())), &BrushBtnDark, CivUI::IvoryText, [PC, this]() { PC->CycleLobbyTurnMode(); RefreshFromController(); }, 0, 30, 10) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[ MakeDecoButton(FText::FromString(FString::Printf(TEXT("No Destructive Recapture:  %s"), PC->GetLobbyNoDestructiveRecapture() ? TEXT("ON") : TEXT("OFF"))), &BrushBtnDark, CivUI::IvoryText, [PC, this]() { PC->ToggleLobbyNoDestructiveRecapture(); RefreshFromController(); }, 0, 30, 10) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)[ MakeDecoButton(FText::FromString(FString::Printf(TEXT("Randomized Activation Order:  %s"), PC->GetLobbyRandomActivation() ? TEXT("ON") : TEXT("OFF"))), &BrushBtnDark, CivUI::IvoryText, [PC, this]() { PC->ToggleLobbyRandomActivation(); RefreshFromController(); }, 0, 30, 10) ]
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
	case ESocietyActiveScreen::CityScreen:       return BuildCityScreenModal();
	case ESocietyActiveScreen::ChooseProduction: return BuildChooseProductionModal();
	case ESocietyActiveScreen::TechTree:         return BuildTechTreeModal();
	case ESocietyActiveScreen::SocialPolicies:   return BuildPoliciesModal();
	case ESocietyActiveScreen::Religion:         return BuildReligionModal();
	case ESocietyActiveScreen::TradeRoutes:      return BuildTradeRoutesModal();
	case ESocietyActiveScreen::Diplomacy:        return BuildDiplomacyModal();
	case ESocietyActiveScreen::MainMenu:         return BuildMainMenuModal();
	default:                                     return SNullWidget::NullWidget;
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
	if (!PC || !PC->GetHexMapActor() || (PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap && PC->GetActiveScreen() != ESocietyActiveScreen::CityScreen && PC->GetActiveScreen() != ESocietyActiveScreen::ChooseProduction)) return;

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

	// 1. Live Hold Right-Click Move Path Preview:
	//    Translucent slate-gray ribbon starting directly on the unit's current tile, with animated
	//    directional chevrons (>>>) marching smoothly toward the destination + transparent hover ring + turn badge!
	if (PC->IsMovePreviewActive())
	{
		const FHexCoord DestHex = PC->GetHoveredHex();
		const bool bAttack = PC->GetMovePreviewIsAttack();
		const FLinearColor RibbonFill = bAttack ? FLinearColor(0.86f, 0.22f, 0.20f, 0.42f) : FLinearColor(0.74f, 0.77f, 0.80f, 0.44f);
		const FLinearColor ChevronCol = bAttack ? FLinearColor(1.00f, 0.86f, 0.84f, 0.86f) : FLinearColor(0.95f, 0.96f, 0.98f, 0.82f);
		const FLinearColor HoverFill  = bAttack ? FLinearColor(0.92f, 0.22f, 0.22f, 0.22f) : FLinearColor(0.86f, 0.89f, 0.92f, 0.20f);
		const FLinearColor HoverRing  = bAttack ? CivUI::DangerRed : FLinearColor(0.88f, 0.90f, 0.94f, 0.72f);

		// Transparent selection ring on hovered destination tile
		DrawHexRing(DestHex, HoverFill, HoverRing, 2.8f);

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
				// Translucent gray/crimson ribbon body with subtle dark outer edge
				FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 1, AllottedGeometry.ToPaintGeometry(), ScreenPts, ESlateDrawEffect::None, FLinearColor(0.06f, 0.08f, 0.10f, 0.28f), true, 13.0f);
				FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 2, AllottedGeometry.ToPaintGeometry(), ScreenPts, ESlateDrawEffect::None, RibbonFill, true, 9.0f);

				// Compute cumulative screen-space path length and march animated chevrons (>>>) toward destination!
				TArray<float> CumLen;
				CumLen.SetNumUninitialized(ScreenPts.Num());
				CumLen[0] = 0.0f;
				for (int32 i = 1; i < ScreenPts.Num(); ++i)
				{
					CumLen[i] = CumLen[i - 1] + FVector2D::Distance(ScreenPts[i - 1], ScreenPts[i]);
				}
				const float TotalLen = CumLen.Last();
				const float TimeSec = PC->GetWorld() ? static_cast<float>(PC->GetWorld()->GetTimeSeconds()) : 0.0f;
				constexpr float Spacing = 26.0f;
				const float Phase = FMath::Fmod(TimeSec * 48.0f, Spacing);

				int32 SegIdx = 0;
				for (float D = Phase; D < TotalLen - 16.0f; D += Spacing)
				{
					if (D < 10.0f) continue;
					while (SegIdx + 1 < ScreenPts.Num() - 1 && CumLen[SegIdx + 1] < D) ++SegIdx;
					const float SegStart = CumLen[SegIdx];
					const float SegEnd = CumLen[SegIdx + 1];
					const float SegLen = FMath::Max(0.001f, SegEnd - SegStart);
					const float Alpha = FMath::Clamp((D - SegStart) / SegLen, 0.0f, 1.0f);
					const FVector2D P = FMath::Lerp(ScreenPts[SegIdx], ScreenPts[SegIdx + 1], Alpha);
					const FVector2D Dir = (ScreenPts[SegIdx + 1] - ScreenPts[SegIdx]).GetSafeNormal();
					const FVector2D Perp(-Dir.Y, Dir.X);

					TArray<FVector2D> Chev = {
						P - Dir * 6.5f + Perp * 6.5f,
						P + Dir * 4.5f,
						P - Dir * 6.5f - Perp * 6.5f
					};
					FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 2, AllottedGeometry.ToPaintGeometry(), Chev, ESlateDrawEffect::None, FLinearColor(0.04f, 0.05f, 0.06f, 0.42f), true, 4.2f);
					FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 3, AllottedGeometry.ToPaintGeometry(), Chev, ESlateDrawEffect::None, ChevronCol, true, 2.2f);
				}

				// Turn-Count Circle Badge at destination hex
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

	// 2. City Bombard Mode: highlight all valid enemies / Barbarian Encampments within range 2 in glowing crimson,
	//    AND when hovering any valid target, draw a vivid animated RED directional attack arrow from City -> Target!
	if (PC->GetBombardingCityId() != INDEX_NONE)
	{
		TArray<FHexCoord> Targets;
		PC->GetCityBombardTargets(PC->GetBombardingCityId(), Targets);
		for (const FHexCoord& T : Targets)
		{
			const bool bHov = PC->HasHoveredHex() && (PC->GetHoveredHex() == T);
			DrawHexRing(T, FLinearColor(0.95f, 0.14f, 0.14f, bHov ? 0.36f : 0.22f), CivUI::DangerRed, bHov ? 4.4f : 3.2f);
		}

		// Animated Red Attack Arrow when hovering over a valid bombard target!
		if (PC->HasHoveredHex() && Targets.Contains(PC->GetHoveredHex()))
		{
			const FCityState* BCity = PC->GetLocalView().KnownCities.FindByPredicate([&](const FCityState& C) { return C.CityId == PC->GetBombardingCityId(); });
			if (BCity)
			{
				const FVector StartW = BCity->Coord.ToWorldPosition(MapActor->HexRadius, MapActor->GetHexCenterSurfaceZ(BCity->Coord) + 32.0f);
				const FVector EndW   = PC->GetHoveredHex().ToWorldPosition(MapActor->HexRadius, MapActor->GetHexCenterSurfaceZ(PC->GetHoveredHex()) + 20.0f);
				FVector2D P0Px, P1Px;
				if (PC->ProjectWorldLocationToScreen(StartW, P0Px, true) && PC->ProjectWorldLocationToScreen(EndW, P1Px, true))
				{
					const FVector2D P0 = P0Px * InvScale;
					const FVector2D P1 = P1Px * InvScale;
					const FVector2D Mid = (P0 + P1) * 0.5f + FVector2D(0.0f, -38.0f); // Graceful parabolic bombardment arc!
					TArray<FVector2D> ArcPts;
					const int32 Segs = 16;
					for (int32 s = 0; s <= Segs; ++s)
					{
						const float t = s / static_cast<float>(Segs);
						const float omt = 1.0f - t;
						ArcPts.Add(omt * omt * P0 + 2.0f * omt * t * Mid + t * t * P1);
					}
					FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 2, AllottedGeometry.ToPaintGeometry(), ArcPts, ESlateDrawEffect::None, FLinearColor(0.25f, 0.0f, 0.0f, 0.65f), true, 12.0f);
					FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 3, AllottedGeometry.ToPaintGeometry(), ArcPts, ESlateDrawEffect::None, FLinearColor(0.96f, 0.16f, 0.14f, 0.85f), true, 7.0f);

					// Animated marching bright crimson/gold arrowheads along the bombardment arc!
					const float TimeSec = PC->GetWorld() ? static_cast<float>(PC->GetWorld()->GetTimeSeconds()) : 0.0f;
					for (int32 k = 0; k < 4; ++k)
					{
						const float t = FMath::Fmod(k * 0.25f + TimeSec * 0.65f, 0.94f) + 0.04f;
						const float omt = 1.0f - t;
						const FVector2D Pt = omt * omt * P0 + 2.0f * omt * t * Mid + t * t * P1;
						const FVector2D Tan = (2.0f * omt * (Mid - P0) + 2.0f * t * (P1 - Mid)).GetSafeNormal();
						const FVector2D Perp(-Tan.Y, Tan.X);
						TArray<FVector2D> Chev = { Pt - Tan * 9.0f + Perp * 9.0f, Pt + Tan * 6.0f, Pt - Tan * 9.0f - Perp * 9.0f };
						FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 4, AllottedGeometry.ToPaintGeometry(), Chev, ESlateDrawEffect::None, FLinearColor(1.0f, 0.92f, 0.72f, 0.95f), true, 3.2f);
					}
					// Bold arrowhead at destination target!
					const FVector2D EndDir = (P1 - Mid).GetSafeNormal();
					const FVector2D EndPerp(-EndDir.Y, EndDir.X);
					TArray<FVector2D> Head = { P1 - EndDir * 18.0f + EndPerp * 13.0f, P1, P1 - EndDir * 18.0f - EndPerp * 13.0f };
					FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 5, AllottedGeometry.ToPaintGeometry(), Head, ESlateDrawEffect::None, CivUI::DangerRed, true, 5.5f);
				}
			}
		}
	}
}

void SSocietyCivHUD::PaintCityScreenOverlays(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const
{
	const ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC || !PC->GetHexMapActor() || PC->GetActiveScreen() != ESocietyActiveScreen::CityScreen) return;
	const FSocietyPlayerView& View = PC->GetLocalView();
	const FCityState* City = View.KnownCities.FindByPredicate([&](const FCityState& C) { return C.CityId == PC->GetSelectedCityId(); });
	if (!City) return;

	const ASocietyHexMapActor* MapActor = PC->GetHexMapActor();
	const float InvScale = (AllottedGeometry.Scale > 0.01f) ? (1.0f / AllottedGeometry.Scale) : 1.0f;
	const TSharedRef<FSlateFontMeasure> FontMeasure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();

	auto DrawHexBorder = [&](const FHexCoord& Hex, const FLinearColor& Col, float Thick)
	{
		const FVector CW = Hex.ToWorldPosition(MapActor->HexRadius, 0.0f);
		TArray<FVector2D> Pts;
		for (int32 i = 0; i <= 6; ++i)
		{
			const float Ang = FMath::DegreesToRadians(60.0f * (i % 6) - 30.0f);
			const float WX = CW.X + MapActor->HexRadius * 0.94f * FMath::Cos(Ang);
			const float WY = CW.Y + MapActor->HexRadius * 0.94f * FMath::Sin(Ang);
			FVector2D SPx;
			if (!PC->ProjectWorldLocationToScreen(FVector(WX, WY, FMath::Max(1.0f, MapActor->SampleTerrainHeight(WX, WY)) + 6.0f), SPx, true)) return;
			Pts.Add(SPx * InvScale);
		}
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(), Pts, ESlateDrawEffect::None, Col, true, Thick);
	};

	// 1. Magenta Border-Growth preview hex outline (matching Seoul Reference #1!)
	if (City->bHasNextBorderGrowth)
	{
		DrawHexBorder(City->NextBorderGrowthHex, FLinearColor(0.92f, 0.14f, 0.88f, 0.88f), 4.2f);
	}

	// 2. Clickable Buy-a-Tile Gold Overlays (Gold Coin + exact Gold cost on every adjacent purchasable hex!)
	if (PC->GetCityBuyTileMode())
	{
		TArray<TPair<FHexCoord, int32>> Purchasable;
		PC->GetPurchasableTilesForCity(City->CityId, Purchasable);
		for (const TPair<FHexCoord, int32>& P : Purchasable)
		{
			const bool bAfford = (View.SelfPlayer.Gold >= P.Value);
			DrawHexBorder(P.Key, bAfford ? CivUI::GoldBright : FLinearColor(0.85f, 0.35f, 0.25f, 0.65f), 3.0f);
			const FVector W = P.Key.ToWorldPosition(MapActor->HexRadius, MapActor->GetHexCenterSurfaceZ(P.Key) + 18.0f);
			FVector2D SPx;
			if (PC->ProjectWorldLocationToScreen(W, SPx, true))
			{
				const FVector2D Pos = SPx * InvScale;
				const float CoinSz = 30.0f;
				FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 2,
					AllottedGeometry.ToPaintGeometry(FVector2D(CoinSz, CoinSz), FSlateLayoutTransform(Pos - FVector2D(CoinSz * 0.5f, CoinSz * 0.5f + 6.0f))),
					GetIcon(TEXT("Yield_Gold")), ESlateDrawEffect::None, bAfford ? FLinearColor::White : FLinearColor(0.6f, 0.5f, 0.5f, 0.85f));
				const FString CostStr = FString::Printf(TEXT("%d"), P.Value);
				const FVector2D CSz = FontMeasure->Measure(CostStr, FontYieldNum);
				FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 2,
					AllottedGeometry.ToPaintGeometry(CSz + FVector2D(10.0f, 3.0f), FSlateLayoutTransform(FVector2D(Pos.X - CSz.X * 0.5f - 5.0f, Pos.Y + 11.0f))),
					&BrushTooltip, ESlateDrawEffect::None, CivUI::TealDark);
				FSlateDrawElement::MakeText(OutDrawElements, LayerId + 3,
					AllottedGeometry.ToPaintGeometry(CSz, FSlateLayoutTransform(FVector2D(Pos.X - CSz.X * 0.5f, Pos.Y + 12.0f))),
					CostStr, FontYieldNum, ESlateDrawEffect::None, bAfford ? CivUI::GoldBright : CivUI::DangerRed);
			}
		}
		return;
	}

	// 3. Interactive Citizen Placement Medallions on every owned tile within radius 3!
	for (const FHexCoord& Hex : City->Coord.GetSpiral(3, View.MapWidth, View.MapHeight, View.bWrapX))
	{
		if (Hex == City->Coord) continue;
		const FPlayerViewTile* T = View.GetTile(Hex);
		if (!T || T->OwnerPlayerId != View.ViewerPlayerId || T->Elevation == EPlotElevation::Mountain) continue;

		const bool bWorked = City->WorkedTiles.Contains(Hex);
		const bool bLocked = City->LockedTiles.Contains(Hex);
		const FVector W = Hex.ToWorldPosition(MapActor->HexRadius, MapActor->GetHexCenterSurfaceZ(Hex) + 28.0f);
		FVector2D SPx;
		if (!PC->ProjectWorldLocationToScreen(W, SPx, true)) continue;
		const FVector2D Pos = SPx * InvScale - FVector2D(0.0f, 22.0f);
		const float Diam = bWorked ? 30.0f : 24.0f;
		const FVector2D TL = Pos - FVector2D(Diam * 0.5f, Diam * 0.5f);
		const FLinearColor FillCol = bLocked ? FLinearColor(0.20f, 0.78f, 0.30f, 0.96f)
			: (bWorked ? FLinearColor(0.28f, 0.68f, 0.28f, 0.92f) : FLinearColor(0.14f, 0.18f, 0.22f, 0.80f));
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 2,
			AllottedGeometry.ToPaintGeometry(FVector2D(Diam, Diam), FSlateLayoutTransform(TL)),
			bLocked ? &BrushPopCircle : &BrushUnitFlagCircle, ESlateDrawEffect::None, FillCol);
		const FString Mark = bLocked ? TEXT("L") : (bWorked ? TEXT("*") : TEXT("+"));
		const FVector2D MSz = FontMeasure->Measure(Mark, FontYieldNum);
		FSlateDrawElement::MakeText(OutDrawElements, LayerId + 3,
			AllottedGeometry.ToPaintGeometry(MSz, FSlateLayoutTransform(TL + FVector2D((Diam - MSz.X) * 0.5f, (Diam - MSz.Y) * 0.5f))),
			Mark, FontYieldNum, ESlateDrawEffect::None, bWorked ? CivUI::GoldBright : CivUI::MutedText);
	}
}

void SSocietyCivHUD::PaintOnMapYieldsAndResources(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const
{
	const ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC || !PC->GetHexMapActor() || (PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap && PC->GetActiveScreen() != ESocietyActiveScreen::CityScreen && PC->GetActiveScreen() != ESocietyActiveScreen::ChooseProduction)) return;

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

		// 2. East-pointing Resource Speech-Bubble Pin placed on the WEST side of the tile, vertically centered
		//    in line with the middle of the tile — HIDDEN when settled under a City (yields roll into the city)!
		if (bResources && !Tile.ResourceId.IsNone() && Tile.CityId == INDEX_NONE)
		{
			const FName ResKey = ResolveResourceIconKey(Tile.ResourceId);
			const float PinSz = 56.0f;
			// Sprite pointer tip is at (0.97, 0.50); anchor it cleanly at (Pos.X - 24, Pos.Y + 4) right beside the yields!
			const FVector2D ResPos(Pos.X - 24.0f - PinSz * 0.97f, (Pos.Y + 4.0f) - PinSz * 0.50f);
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 1,
				AllottedGeometry.ToPaintGeometry(FVector2D(PinSz, PinSz), FSlateLayoutTransform(ResPos)),
				GetIcon(ResKey), ESlateDrawEffect::None, FLinearColor::White);
		}
	}
}

void SSocietyCivHUD::PaintWorldBannersAndFlags(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const
{
	const ASocietyClientController* PC = ControllerPtr.Get();
	if (!PC || !PC->GetHexMapActor() || (PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap && PC->GetActiveScreen() != ESocietyActiveScreen::ChooseProduction)) return;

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
		else if (PlayerId <= -100)
		{
			OutPrim = FLinearColor(0.08f, 0.08f, 0.10f, 0.96f);
			OutSec  = CivUI::GoldBright;
			for (const FCityStateInfo& CS : View.CityStates)
			{
				if (CS.OwnerSlotId == PlayerId) { OutSec = CS.AccentColor; break; }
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

int32 SSocietyCivHUD::OnPaint(
	const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	PaintOnMapYieldsAndResources(AllottedGeometry, OutDrawElements, LayerId);
	PaintMovePreviewAndBombardTargets(AllottedGeometry, OutDrawElements, LayerId + 2);
	PaintCityScreenOverlays(AllottedGeometry, OutDrawElements, LayerId + 4);
	PaintWorldBannersAndFlags(AllottedGeometry, OutDrawElements, LayerId + 6);
	int32 OutLayer = SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId + 12, InWidgetStyle, bParentEnabled);
	PaintMinimap(AllottedGeometry, OutDrawElements, OutLayer + 1);
	PaintTechProgressArc(AllottedGeometry, OutDrawElements, OutLayer + 2);
	return OutLayer + 4;
}

FReply SSocietyCivHUD::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape)
	{
		if (ASocietyClientController* PC = ControllerPtr.Get())
		{
			if (PC->GetActiveScreen() != ESocietyActiveScreen::WorldMap)
			{
				PC->SetActiveScreen(ESocietyActiveScreen::WorldMap);
				return FReply::Handled();
			}
		}
	}
	return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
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
			const bool bOwnCity = (City.OwnerPlayerId == View.ViewerPlayerId);
			const bool bCityState = (City.OwnerPlayerId <= -100);
			if (!bOwnCity && !bCityState) continue;
			FVector2D ScreenPx;
			const FVector WorldPos = City.Coord.ToWorldPosition(MapActor->HexRadius, MapActor->GetHexCenterSurfaceZ(City.Coord) + 80.0f);
			if (!PC->ProjectWorldLocationToScreen(WorldPos, ScreenPx, true)) continue;
			const FVector2D Pos = ScreenPx * InvScale;
			if (LocalPos.X >= Pos.X - 98.0f && LocalPos.X <= Pos.X + 98.0f && LocalPos.Y >= Pos.Y - 32.0f && LocalPos.Y <= Pos.Y)
			{
				if (bOwnCity) PC->OpenCityScreen(City.CityId);
				else PC->SetActiveScreen(ESocietyActiveScreen::Diplomacy);
				return FReply::Handled();
			}
		}
	}
	return FReply::Unhandled();
}
