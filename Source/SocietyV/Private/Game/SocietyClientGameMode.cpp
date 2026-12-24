#include "Game/SocietyClientGameMode.h"
#include "Camera/SocietyCameraPawn.h"
#include "Player/SocietyClientController.h"
#include "UI/SocietyHUD.h"

ASocietyClientGameMode::ASocietyClientGameMode()
{
	DefaultPawnClass = ASocietyCameraPawn::StaticClass();
	PlayerControllerClass = ASocietyClientController::StaticClass();
	HUDClass = ASocietyHUD::StaticClass();
}
