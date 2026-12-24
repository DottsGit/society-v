#include "SocietyVNetModule.h"

DEFINE_LOG_CATEGORY(LogSocietyVNet);

void FSocietyVNetModule::StartupModule()
{
	UE_LOG(LogSocietyVNet, Log, TEXT("SocietyVNet module started (Authoritative Server + FoW Delta Sync)."));
}

void FSocietyVNetModule::ShutdownModule()
{
}

IMPLEMENT_MODULE(FSocietyVNetModule, SocietyVNet)
