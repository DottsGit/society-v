#include "SocietyVModule.h"

DEFINE_LOG_CATEGORY(LogSocietyV);

void FSocietyVModule::StartupModule()
{
	UE_LOG(LogSocietyV, Log, TEXT("SocietyV client module started."));
}

void FSocietyVModule::ShutdownModule()
{
}

IMPLEMENT_PRIMARY_GAME_MODULE(FSocietyVModule, SocietyV, "SocietyV")
