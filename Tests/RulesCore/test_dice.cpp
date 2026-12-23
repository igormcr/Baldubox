#include <RulesCore/Dice.h>

#include <catch2/catch_test_macros.hpp>

#include <cstdint>

using namespace rulescore;

namespace
{
constexpr std::uint64_t MasterSeed = 0;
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
	REQUIRE(Advantage.Kept == 16);
	REQUIRE(Advantage.Total == 16);

	const FRollRecord Disadvantage = Roll(Seed, 1, 20, 0, EAdvantage::Disadvantage);
	REQUIRE(Disadvantage.Kept == 15);
	REQUIRE(Disadvantage.Total == 15);

	// Vantagem e desvantagem cancelam: um dado só.
	const FRollRecord Plain = Roll(Seed, 1, 20, 0, EAdvantage::None);
	REQUIRE(Plain.DieCount == 1);
	REQUIRE(Plain.Dice[0] == 16);
	REQUIRE(Plain.Kept == 16);
}

TEST_CASE("DICE-04: dN nunca sai do intervalo [1, N]", "[dice]")
{
	FDiceStream Stream(RollSeed(MasterSeed, 7));
	for (std::int32_t I = 0; I < 1000; ++I)
	{
		const std::int32_t Value = Stream.Die(20);
		REQUIRE(Value >= 1);
		REQUIRE(Value <= 20);
	}
}
