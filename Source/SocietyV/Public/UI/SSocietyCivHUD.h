#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Fonts/SlateFontInfo.h"
#include "Ruleset/SocietyRulesetTypes.h"

class ASocietyClientController;
class SVerticalBox;
class SHorizontalBox;
class SOverlay;

/**
 * Pure Native Unreal Slate Civilization V Art Deco HUD.
 * Zero stretched raster panel PNGs — every bar, corner dock, medallion, progress arc,
 * tooltip, minimap, and modal screen uses crisp resolution-independent Slate vector brushes,
 * 1px/1.5px brushed antique-gold borders, frosted obsidian glass, and anti-aliased classical
 * TrueType fonts (Palatino / Constantia / Corbel).
 */
class SSocietyCivHUD : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SSocietyCivHUD) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ASocietyClientController>, Controller)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void RefreshFromController();

	virtual int32 OnPaint(
		const FPaintArgs& Args,
		const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements,
		int32 LayerId,
		const FWidgetStyle& InWidgetStyle,
		bool bParentEnabled) const override;

	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;

private:
	TWeakObjectPtr<ASocietyClientController> ControllerPtr;

	// Resolution-independent Art Deco Slate Brushes (owned directly so pointers stay valid)
	FSlateRoundedBoxBrush BrushTopBar         = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushGlassPanel     = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushGlassSubtle    = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushMedallionRing  = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushMedallionInner = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushActionCircle   = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushBtnDark        = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushBtnGold        = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushBtnBlue        = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushCityBanner     = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushPopCircle      = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushUnitFlagCircle = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushUnitFlagSquare = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushDefenseBadge   = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushParchmentBg    = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushTooltip        = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);

	// Classical TrueType Fonts (Palatino Bold, Constantia Bold, Corbel)
	FSlateFontInfo FontSerifTitle;
	FSlateFontInfo FontSerifMed;
	FSlateFontInfo FontSerifSmall;
	FSlateFontInfo FontYieldNum;
	FSlateFontInfo FontBody;
	FSlateFontInfo FontMicro;

	// Dynamic containers rebuilt cleanly when view or screen changes
	TSharedPtr<SOverlay> RootOverlay;
	TSharedPtr<SBox> ModalLayerHost;
	TSharedPtr<SBox> WorldOverlayHost;

	// Cached minimap screen bounds for click-to-pan
	mutable FBox2D CachedMinimapBox = FBox2D(ForceInit);

	void InitBrushesAndFonts();
	TSharedRef<SWidget> BuildTopBar();
	TSharedRef<SWidget> BuildTopLeftTechDock();
	TSharedRef<SWidget> BuildBottomLeftUnitDock();
	TSharedRef<SWidget> BuildBottomRightMinimapDock();
	TSharedRef<SWidget> BuildRightNotifications();
	TSharedRef<SWidget> BuildHoveredTileTooltip();
	TSharedRef<SWidget> BuildCombatPreviewCard();
	TSharedRef<SWidget> BuildActiveModalScreen();

	TSharedRef<SWidget> BuildCityScreenModal();
	TSharedRef<SWidget> BuildTechTreeModal();
	TSharedRef<SWidget> BuildPoliciesModal();
	TSharedRef<SWidget> BuildDiplomacyModal();
	TSharedRef<SWidget> BuildMainMenuModal();

	TSharedRef<SWidget> MakeDecoButton(const FText& Label, const FSlateBrush* BgBrush, FLinearColor TextCol, TFunction<void()> OnClicked, float MinW = 0.0f, float Height = 30.0f, int32 FontSize = 11);
	TSharedRef<SWidget> MakeCircularActionBtn(const FString& Glyph, const FString& TooltipStr, FLinearColor AccentCol, TFunction<void()> OnClicked);
	TSharedRef<SWidget> MakeYieldBadge(const FString& Glyph, FLinearColor BadgeCol, const FString& ValueText, FLinearColor ValueCol);

	void PaintMinimap(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const;
	void PaintWorldBannersAndFlags(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const;
	void PaintTechProgressArc(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const;
};
