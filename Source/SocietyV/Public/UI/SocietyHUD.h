#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "SocietyHUD.generated.h"

/**
 * Civ V-inspired Art Deco HUD drawn directly via Canvas for instant zero-blueprint vertical slice playability.
 * Displays Top Yield Bar, Turn/Timer/Revision status, Multiplayer Ready pills,
 * Selected Unit/City panel, and Hovered Tile Inspector.
 */
UCLASS()
class SOCIETYV_API ASocietyHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
};
