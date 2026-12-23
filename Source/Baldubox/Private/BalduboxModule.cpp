#include "Baldubox.h"

#define LOCTEXT_NAMESPACE "FBalduboxModule"

void FBalduboxModule::StartupModule()
{
	// Teste de fumaça da ponte UE <-> RulesCore entra aqui (§2.6).
}

void FBalduboxModule::ShutdownModule()
{
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_PRIMARY_GAME_MODULE(FBalduboxModule, Baldubox, "Baldubox");
