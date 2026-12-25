#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "SocietyHUD.generated.h"

struct FHUDButtonRect
{
	FString ActionId;
	FString Label;
	float X = 0.0f;
	float Y = 0.0f;
	float W = 0.0f;
	float H = 0.0f;
	bool bHighlight = false;

	bool Contains(float PX, float PY) const
	{
		return PX >= X && PX <= (X + W) && PY >= Y && PY <= (Y + H);
	}
};

/**
 * Civ V Art Deco HUD:
 * - Burnished gold-trimmed Top Yield & Era/Turn bar
 * - World-projected Civ V City Nameplates (Population badge, Defense Shield, Name, Production, HP bar)
 * - World-projected Civ V Unit Flag Emblems (Civ colors, Icon letter, HP bar)
 * - Interactive Bottom-Right Minimap (click to pan!) & Golden NEXT TURN button
 * - Bottom-Left Clickable Unit Action Panel & Selected Inspector
 * - In-Game ESC Menu (Singleplayer / Host Multiplayer / Join Localhost)
 */
UCLASS()
class SOCIETYV_API ASocietyHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

	/** Process mouse clicks on buttons or minimap. Returns true if click was consumed by HUD. */
	bool HandleLeftClick(float MouseX, float MouseY);

private:
	TArray<FHUDButtonRect> ActiveButtons;
	FBox2D MinimapRect = FBox2D(ForceInit);

	void DrawArtDecoPanel(float X, float Y, float W, float H, const FLinearColor& Fill, const FLinearColor& Border);
	void DrawButton(const FString& ActionId, const FString& Label, float X, float Y, float W, float H, bool bGoldAccent = false);
	void DrawWorldCityBanners();
	void DrawWorldUnitFlags();
	void DrawMinimap(float PanelX, float PanelY, float PanelW, float PanelH);
	void DrawInGameMenu();
};
