#include <RulesCore/Dice.h>

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <cstring>

using namespace rulescore;

namespace
{
constexpr std::uint64_t MasterSeed = 0;
constexpr std::uint64_t Natural20Seed = 0x657EECDD3CB13D09ULL; // r = 11
constexpr std::uint64_t Natural1Seed = 0x6E789E6AA1B965F4ULL;  // r = 2
constexpr std::uint64_t LowRollSeed = 0x1B39896A51A8749BULL;   // r = 5, d20 = 5
}

TEST_CASE("DICE-01/DICE-03: roll_seed(r) = mix(master + r*G)", "[dice]")
{
	REQUIRE(RollSeed(MasterSeed, 1) == 0xE220A8397B1DCDAFULL);
	REQUIRE(RollSeed(MasterSeed, 2) == 0x6E789E6AA1B965F4ULL);
	REQUIRE(RollSeed(MasterSeed, 3) == 0x06C45D188009454FULL);
	REQUIRE(RollSeed(MasterSeed, 4) == 0xF88BB8A8724C81ECULL);
}

TEST_CASE("DICE-02: primeiro next() de cada fluxo", "[dice]")
{
	REQUIRE(FDiceStream(RollSeed(MasterSeed, 1)).Next() == 0xA706DD2F4D197E6FULL);
	REQUIRE(FDiceStream(RollSeed(MasterSeed, 2)).Next() == 0x46B73E79F0C37C00ULL);
	REQUIRE(FDiceStream(RollSeed(MasterSeed, 3)).Next() == 0xEE2751B92135351CULL);
	REQUIRE(FDiceStream(RollSeed(MasterSeed, 4)).Next() == 0x4E213BB3324A7B38ULL);
}

TEST_CASE("DICE-04/DICE-10: frozen d20 sequence", "[dice]")
{
	const std::int32_t Expected[4][4] = {
		{ 16, 15, 12, 19 },
		{  1, 19, 17,  7 },
		{  1,  7, 12,  8 },
		{ 13, 14, 10, 18 },
	};

	for (std::int32_t R = 1; R <= 4; ++R)
	{
		FDiceStream Stream(RollSeed(MasterSeed, R));
		for (std::int32_t Index = 0; Index < 4; ++Index)
		{
			REQUIRE(Stream.Die(20) == Expected[R - 1][Index]);
		}
	}
}

TEST_CASE("DICE-10: dice order in one stream (2d8, 2d6, d10, d4, d100)", "[dice]")
{
	FDiceStream Stream(RollSeed(MasterSeed, 1));
	REQUIRE(Stream.Die(8) == 8);
	REQUIRE(Stream.Die(8) == 7);
	REQUIRE(Stream.Die(6) == 6);
	REQUIRE(Stream.Die(6) == 1);
	REQUIRE(Stream.Die(10) == 4);
	REQUIRE(Stream.Die(4) == 2);
	REQUIRE(Stream.Die(100) == 91);
}

TEST_CASE("DICE-05: advantage keeps max, disadvantage keeps min", "[dice]")
{
	const std::uint64_t Seed = RollSeed(MasterSeed, 1); // d20 = [16, 15]

	const FRollRecord Advantage = Roll(Seed, 1, 20, 0, EAdvantage::Advantage);
	REQUIRE(Advantage.DieCount == 2);
	REQUIRE(Advantage.Dice[0] == 16);
	REQUIRE(Advantage.Dice[1] == 15);
	REQUIRE(Advantage.KeptCount == 1);
	REQUIRE(Advantage.Kept[0] == 16);
	REQUIRE(Advantage.Total == 16);

	const FRollRecord Disadvantage = Roll(Seed, 1, 20, 0, EAdvantage::Disadvantage);
	REQUIRE(Disadvantage.DieCount == 2);
	REQUIRE(Disadvantage.Kept[0] == 15);
	REQUIRE(Disadvantage.Total == 15);

	// Vantagem e desvantagem cancelam: um dado só.
	const FRollRecord Plain = Roll(Seed, 1, 20, 0, EAdvantage::None);
	REQUIRE(Plain.DieCount == 1);
	REQUIRE(Plain.Dice[0] == 16);
	REQUIRE(Plain.Kept[0] == 16);
	REQUIRE(Plain.KeptCount == 1);

	// Fontes de vantagem/desvantagem nao acumulam; vantagem cancela desvantagem.
	REQUIRE(ResolveAdvantage(false, false) == EAdvantage::None);
	REQUIRE(ResolveAdvantage(true, false) == EAdvantage::Advantage);
	REQUIRE(ResolveAdvantage(false, true) == EAdvantage::Disadvantage);
	REQUIRE(ResolveAdvantage(true, true) == EAdvantage::None);
}

TEST_CASE("DICE-04: dN stays within [1, N]", "[dice]")
{
	FDiceStream Stream(RollSeed(MasterSeed, 7));
	for (std::int32_t I = 0; I < 1000; ++I)
	{
		const std::int32_t Value = Stream.Die(20);
		REQUIRE(Value >= 1);
		REQUIRE(Value <= 20);
	}
}

TEST_CASE("DICE-06: natural 20 on kept die is a critical hit", "[dice]")
{
	const FRollRecord Attack = RollAttack(Natural20Seed, 0, 15, EAdvantage::None);
	REQUIRE(Attack.Kept[0] == 20);
	REQUIRE(Attack.Outcome == ERollOutcome::CritHit);
}

TEST_CASE("DICE-07: natural 1 is an automatic miss even when total beats AC", "[dice]")
{
	const FRollRecord Attack = RollAttack(Natural1Seed, 5, 5, EAdvantage::None);
	REQUIRE(Attack.Kept[0] == 1);
	REQUIRE(Attack.Total == 6);
	REQUIRE(Attack.Total >= 5);
	REQUIRE(Attack.Outcome == ERollOutcome::AutoMiss);
}

TEST_CASE("DICE-08: checks have no automatic success or failure", "[dice]")
{
	// 1 natural +10 still succeeds against DC 5.
	const FRollRecord Low = RollCheck(Natural1Seed, 10, 5, EAdvantage::None);
	REQUIRE(Low.Outcome == ERollOutcome::Success);

	// 20 natural -25 still fails against DC 30.
	const FRollRecord High = RollCheck(Natural20Seed, -25, 30, EAdvantage::None);
	REQUIRE(High.Outcome == ERollOutcome::Failure);
}

TEST_CASE("DICE-09: death save thresholds", "[dice]")
{
	REQUIRE(RollDeathSave(Natural1Seed).Outcome == ERollOutcome::Failure);
	REQUIRE(RollDeathSave(Natural20Seed).Outcome == ERollOutcome::Success);
	REQUIRE(RollDeathSave(RollSeed(MasterSeed, 1)).Outcome == ERollOutcome::Success); // 16 >= 10
	REQUIRE(RollDeathSave(LowRollSeed).Outcome == ERollOutcome::Failure);              // 5 <= 9
	REQUIRE(RollDeathSave(LowRollSeed).Modifier == 0);
}

TEST_CASE("DICE-10: RollRecord carries expression and all dice", "[dice]")
{
	const FRollRecord Damage = Roll(RollSeed(MasterSeed, 1), 2, 6, 3, EAdvantage::None);
	REQUIRE(std::strcmp(Damage.Expression, "2d6+3") == 0);
	REQUIRE(Damage.DieCount == 2);
	REQUIRE(Damage.KeptCount == 2);
	// Fluxo novo: 2d6 = 4,3 (o 6,1 da spec vem depois de 2d8 no fluxo misto).
	REQUIRE(Damage.Dice[0] == 4);
	REQUIRE(Damage.Dice[1] == 3);
	REQUIRE(Damage.Kept[0] == 4);
	REQUIRE(Damage.Kept[1] == 3);
	REQUIRE(Damage.Total == 10);

	const FRollRecord Negative = Roll(RollSeed(MasterSeed, 1), 1, 20, -1, EAdvantage::None);
	REQUIRE(std::strcmp(Negative.Expression, "1d20-1") == 0);
	REQUIRE(Negative.Total == 15);
}
