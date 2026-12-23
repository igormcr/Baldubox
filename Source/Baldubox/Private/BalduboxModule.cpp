#include "Baldubox.h"

// Prova de que a UE consome o RulesCore. Isolado por macro: desligado por padrão
// para não poluir o log do jogo (remover/ativar conforme o aceite da §2.6).
#ifndef WITH_BALDUBOX_SMOKE_TEST
	#define WITH_BALDUBOX_SMOKE_TEST 0
#endif

#if WITH_BALDUBOX_SMOKE_TEST
	#include "RulesCore/Dice.h"
#endif

#define LOCTEXT_NAMESPACE "FBalduboxModule"

void FBalduboxModule::StartupModule()
{
#if WITH_BALDUBOX_SMOKE_TEST
	using namespace rulescore;

	// master_seed = 0, r = 1 -> roll_seed 0xE220A8397B1DCDAF, d20 = 16 (spec §2).
	constexpr std::uint64_t MasterSeed = 0;
	const FRollRecord Record = Roll(RollSeed(MasterSeed, 1), 1, 20, 5, EAdvantage::None);

	UE_LOG(LogTemp, Display,
		TEXT("[Baldubox/RulesCore smoke] seed=0x%016llX expr=%s dice=%d kept=%d mod=%d total=%d"),
		static_cast<unsigned long long>(Record.Seed),
		ANSI_TO_TCHAR(Record.Expression),
		Record.Dice[0], Record.Kept[0], Record.Modifier, Record.Total);
#endif
}

void FBalduboxModule::ShutdownModule()
{
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_PRIMARY_GAME_MODULE(FBalduboxModule, Baldubox, "Baldubox");
