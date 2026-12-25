#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Ruleset/SocietyRulesetTypes.h"
#include "SocietyHUD.generated.h"

class UTexture2D;

struct FHUDClickTarget
{
	FString ActionId;
	FName PayloadName;
	int32 PayloadInt = INDEX_NONE;
	EProductionKind ProdKind = EProductionKind::None;
	float X = 0.0f;
	float Y = 0.0f;
	float W = 0.0f;
	float H = 0.0f;

	bool Contains(float PX, float PY) const
	{
		return PX >= X && PX <= (X + W) && PY >= Y && PY <= (Y + H);
	}
};

/**
 * Full Civilization V Art Deco UI rendered with authored 2x supersampled metallic/gold textures & painted icons:
 * - Brushed-obsidian & gold Top Yield Bar with painted resource icons & calendar year
 * - Top-Left Circular Tech Research Medallion -> Full Interactive Tech Tree Screen
 * - Bottom-Left Circular Unit Portrait Medallion + Circular Gilded Action Buttons
 * - Bottom-Right Ornate Framed Interactive Minimap + Curved Gilded NEXT TURN / Action Banner
 * - Clickable World-Projected City Banners -> Full Interactive City Screen (Production & Gold Purchase)
 * - Social Policies Screen (Tradition / Liberty / Honor / Piety), Diplomacy Scoreboard, & Main Menu
 */
UCLASS()
class SOCIETYV_API ASocietyHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void DrawHUD() override;
	bool HandleLeftClick(float MouseX, float MouseY);

private:
	UPROPERTY()
	TMap<FName, TObjectPtr<UTexture2D>> UITextures;

	TArray<FHUDClickTarget> ClickTargets;
	FBox2D MinimapRect = FBox2D(ForceInit);

	UTexture2D* GetTex(FName Key) const;
	void LoadArtDecoTextures();
	void DrawTex(FName Key, float X, float Y, float W, float H, FLinearColor Tint = FLinearColor::White);
	void DrawTexturedButton(const FString& ActionId, const FString& Label, FName BgTex, float X, float Y, float W, float H, FName PayloadName = NAME_None, int32 PayloadInt = INDEX_NONE, EProductionKind Kind = EProductionKind::None);
	void DrawCircularAction(const FString& ActionId, FName IconKey, const FString& ShortLabel, float CX, float CY, float Diameter);

	void DrawTopYieldBar();
	void DrawTopLeftTechMedallion();
	void DrawBottomLeftUnitPanel();
	void DrawBottomRightMinimapAndTurnButton();
	void DrawHoveredTileTooltip();
	void DrawCombatPreviewCard();
	void DrawNotifications();
	void DrawWorldCityBanners();
	void DrawWorldUnitFlags();

	// Full Civ V Modal Screens
	void DrawCityScreen();
	void DrawTechTreeScreen();
	void DrawSocialPoliciesScreen();
	void DrawDiplomacyScreen();
	void DrawMainMenuScreen();
};
