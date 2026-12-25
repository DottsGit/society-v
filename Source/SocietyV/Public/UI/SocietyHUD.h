#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Hex/SocietyHexCoord.h"
#include "SocietyHUD.generated.h"

class SSocietyCivHUD;

/**
 * Lightweight AHUD host that mounts our pure native Unreal Slate Civilization V Art Deco HUD
 * (SSocietyCivHUD) onto the GameViewport and refreshes it cleanly on state/hover changes.
 */
UCLASS()
class SOCIETYV_API ASocietyHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void DrawHUD() override;

	void RefreshSlateHUD();
	bool HandleLeftClick(float MouseX, float MouseY) { return false; }

private:
	TSharedPtr<SSocietyCivHUD> SlateHUD;
	int64 LastRenderedRevision = -1;
	int32 LastRenderedScreen = -1;
	int32 LastRenderedUnit = INDEX_NONE;
	int32 LastHUDNonce = -1;
	FHexCoord LastHoveredHex = FHexCoord(-999, -999);
	bool LastCtrlState = false;
};
