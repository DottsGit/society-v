#include "SocietyVCoreModule.h"

DEFINE_LOG_CATEGORY(LogSocietyVCore);

void FSocietyVCoreModule::StartupModule()
{
	UE_LOG(LogSocietyVCore, Log, TEXT("SocietyVCore module started (headless Civ V + Lekmod v35.4 simulation)."));
}

void FSocietyVCoreModule::ShutdownModule()
{
}

IMPLEMENT_MODULE(FSocietyVCoreModule, SocietyVCore)
