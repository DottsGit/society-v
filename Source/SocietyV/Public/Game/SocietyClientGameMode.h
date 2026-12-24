#pragma once

#include "CoreMinimal.h"
#include "Net/SocietyGameMode.h"
#include "SocietyClientGameMode.generated.h"

/**
 * Listen-Server / PIE GameMode extending ASocietyGameMode with Client Camera, Controller, and HUD.
 */
UCLASS()
class SOCIETYV_API ASocietyClientGameMode : public ASocietyGameMode
{
	GENERATED_BODY()

public:
	ASocietyClientGameMode();
};
