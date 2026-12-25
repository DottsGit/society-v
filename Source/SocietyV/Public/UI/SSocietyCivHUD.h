#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Brushes/SlateImageBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Fonts/SlateFontInfo.h"
#include "Ruleset/SocietyRulesetTypes.h"

class ASocietyClientController;
class SOverlay;
class SScrollBar;
class SScrollBox;
class UTexture2D;
struct FCityState;

/**
 * Exact Sid Meier's Civilization V (Brave New World) Native Unreal Slate HUD:
 * - Deep forest-teal & brushed champagne-gold Art Deco vector chrome (zero stretched panel PNGs)
 * - Icon-driven Top Bar (Science, Gold, Happiness, Culture, Faith + Strategic Resources Horses & Iron)
 *   + Top-Right circular gilded icon buttons (Tech, Policies, Diplomacy, Menu)
 * - Top-Left collapsible Tech Research panel with (v) chevron + 3D-rendered circular medallion & cyan arc
 * - Bottom-Left 92px circular 3D-rendered Unit Portrait medallion + < UNIT > cycle header + vertical icon-only action strip
 * - Bottom-Right antique parchment Minimap + dynamic Turn Action Banner + Map Options Popout Menu
 *   (Hide Recommendations, Resource Icons, Yield Icons, Hex Grid, Trade Routes)
 * - On-Map projected Yield Orbs, circular Resource Medallions, Military Circle / Civilian Pennant Unit Flags, & City Banners
 */
class SSocietyCivHUD : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SSocietyCivHUD) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ASocietyClientController>, Controller)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void RefreshFromController();
	void RefreshHoverWidgets();

	virtual int32 OnPaint(
		const FPaintArgs& Args,
		const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements,
		int32 LayerId,
		const FWidgetStyle& InWidgetStyle,
		bool bParentEnabled) const override;

	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual bool SupportsKeyboardFocus() const override { return true; }

private:
	TWeakObjectPtr<ASocietyClientController> ControllerPtr;

	// Resolution-independent Civ V BNW forest-teal & champagne-gold vector brushes
	FSlateRoundedBoxBrush BrushTopBar         = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushGlassPanel     = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushGlassSubtle    = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushTealHeader     = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushActionStrip    = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushMedallionRing  = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushTechRing       = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushCheckDot       = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushActionCircle   = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushBtnDark        = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushBtnGold        = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushBtnBlue        = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushTechDone       = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushTechAvail      = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushTechLocked     = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushEraHeader      = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushEraDone        = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushUnlockBubble   = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushBombardBtn     = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushGlowHalo       = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushCityBanner     = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushPopCircle      = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushUnitFlagCircle = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushUnitFlagCiv    = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushDefenseBadge   = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushParchmentBg    = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushTooltip        = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushNotifCircle    = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);
	FSlateRoundedBoxBrush BrushMinimapDot     = FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f);

	// Crisp 4x-supersampled Civ V icons & 3D studio-rendered portraits loaded from /Game/UI/Icons/
	TMap<FName, TSharedPtr<FSlateImageBrush>> IconBrushes;
	TArray<TStrongObjectPtr<UTexture2D>> KeepAliveTextures;

	// Classical TrueType Fonts (Palatino Bold, Constantia Bold, Corbel)
	FSlateFontInfo FontSerifTitle;
	FSlateFontInfo FontSerifMed;
	FSlateFontInfo FontSerifSmall;
	FSlateFontInfo FontYieldNum;
	FSlateFontInfo FontBody;
	FSlateFontInfo FontMicro;

	TSharedPtr<SOverlay> RootOverlay;
	TSharedPtr<SBox> HoverTooltipBox;
	TSharedPtr<SBox> CombatPreviewBox;
	TSharedPtr<SScrollBox> TechHScrollBox;
	TSharedPtr<SScrollBar> TechHScrollBar;
	mutable FBox2D CachedMinimapBox = FBox2D(ForceInit);
	struct FBombardHitRect { int32 CityId; FBox2D Box; };
	mutable TArray<FBombardHitRect> CachedBombardButtons;

	void InitBrushesAndFonts();
	void LoadCivIcons();
	const FSlateBrush* GetIcon(FName Key) const;
	FName ResolveResourceIconKey(FName ResourceId) const;
	FName ResolveTechIconKey(FName TechId) const;
	FName ResolveUnitIconKey(const FUnitDef& U) const;
	FName ResolveBuildingIconKey(const FBuildingDef& B) const;

	TSharedRef<SWidget> BuildTopBar();
	TSharedRef<SWidget> BuildTopLeftTechDock();
	TSharedRef<SWidget> BuildBottomLeftUnitDock();
	TSharedRef<SWidget> BuildBottomRightMinimapDock();
	TSharedRef<SWidget> BuildMapOptionsPopout();
	TSharedRef<SWidget> BuildRightNotifications();
	TSharedRef<SWidget> BuildHoveredTileTooltip();
	TSharedRef<SWidget> BuildCombatPreviewCard();
	TSharedRef<SWidget> BuildActiveModalScreen();

	TSharedRef<SWidget> BuildProductionDrawerWidget(const FCityState& City, bool bStandaloneChooseProd);
	TSharedRef<SWidget> BuildCityScreenModal();
	TSharedRef<SWidget> BuildChooseProductionModal();
	TSharedRef<SWidget> BuildTechTreeModal();
	TSharedRef<SWidget> BuildPoliciesModal();
	TSharedRef<SWidget> BuildReligionModal();
	TSharedRef<SWidget> BuildTradeRoutesModal();
	TSharedRef<SWidget> BuildDiplomacyModal();
	TSharedRef<SWidget> BuildMainMenuModal();

	TSharedRef<SWidget> MakeDecoButton(const FText& Label, const FSlateBrush* BgBrush, FLinearColor TextCol, TFunction<void()> OnClicked, float MinW = 0.0f, float Height = 30.0f, int32 FontSize = 11);
	TSharedRef<SWidget> MakeCircularIconButton(FName IconKey, const FString& TooltipStr, float Diameter, float IconSize, TFunction<void()> OnClicked, const FSlateBrush* RingBrush = nullptr);
	TSharedRef<SWidget> MakeTopYieldItem(FName IconKey, const FString& ValueText, FLinearColor ValueCol);
	TSharedRef<SWidget> MakeMapOptionRow(const FString& Label, bool bChecked, TFunction<void()> OnToggle);

	void PaintOnMapYieldsAndResources(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const;
	void PaintCityScreenOverlays(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const;
	void PaintMovePreviewAndBombardTargets(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const;
	void PaintWorldBannersAndFlags(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const;
	void PaintMinimap(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const;
	void PaintTechProgressArc(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const;
};
