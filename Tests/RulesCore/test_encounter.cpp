#include <RulesCore/Encounter.h>

#include <catch2/catch_test_macros.hpp>

using namespace rulescore;

TEST_CASE("ENC-01/02/03: fixed budget table", "[encounter]")
{
	REQUIRE(BaseSolo(1) == 100);
	REQUIRE(BaseSolo(5) == 1100);
	REQUIRE(BaseSolo(12) == 4500);

	REQUIRE(FixedMultiplier(1) == 1000000);
	REQUIRE(FixedMultiplier(2) == 1866066);
	REQUIRE(FixedMultiplier(6) == 5015753);

	// Casos de fumaça obrigatórios (§13).
	REQUIRE(EncounterBudget(1, 1) == 100);
	REQUIRE(EncounterBudget(2, 1) == 200);
	REQUIRE(EncounterBudget(1, 2) == 186);
	REQUIRE(EncounterBudget(2, 2) == 373);

	// Tabela fechada (amostras).
	REQUIRE(EncounterBudget(3, 3) == 1075);
	REQUIRE(EncounterBudget(12, 6) == 22570);
}

TEST_CASE("ENC-04: caps of 6 players and 24 units", "[encounter]")
{
	REQUIRE(EncounterBudget(1, 9) == EncounterBudget(1, 6));
	REQUIRE(ClampUnitCount(23) == 23);
	REQUIRE(ClampUnitCount(24) == 24);
	REQUIRE(ClampUnitCount(25) == 24);
}

TEST_CASE("ENC-05/06: budget freezes at opening, late player gives reinforcement", "[encounter]")
{
	FEncounter Encounter;
	Encounter.Open(1, 1);
	REQUIRE(Encounter.IsOpen());
	REQUIRE(Encounter.FrozenBudget() == 100);

	std::int32_t Reinforcement = 0;
	REQUIRE(Encounter.AddLatePlayer(Reinforcement));
	REQUIRE(Reinforcement == 86); // 186 - 100
	REQUIRE(Encounter.FrozenBudget() == 100);
	REQUIRE(Encounter.ReinforcementXp(3) == 168); // 268 - 100

	// k já no teto: ninguém mais entra.
	Encounter.Open(1, 6);
	REQUIRE_FALSE(Encounter.AddLatePlayer(Reinforcement));
	REQUIRE(Reinforcement == 0);
}

TEST_CASE("ENC-07: composition validity", "[encounter]")
{
	FEncounter Encounter;
	Encounter.Open(1, 1);
	REQUIRE(Encounter.IsCompositionValid(100, 2));  // 2 goblins
	REQUIRE(Encounter.IsCompositionValid(100, 4));  // 4 lacaios
	REQUIRE_FALSE(Encounter.IsCompositionValid(150, 3));
	REQUIRE_FALSE(Encounter.IsCompositionValid(100, 25));
}

TEST_CASE("ENC-09/10/11: levers never scale AC or DC", "[encounter]")
{
	REQUIRE(FEncounter::LackeyCost(50) == 25);
	REQUIRE(FEncounter::LackeyCost(100) == 50);
	REQUIRE(FEncounter::LackeyCost(200) == 100);

	REQUIRE(FEncounter::VeteranCost(50) == 100);
	REQUIRE(FEncounter::VeteranCost(100) == 200);

	REQUIRE(FEncounter::HpMultiplierCost(100, 1) == 125);
	REQUIRE(FEncounter::HpMultiplierCost(100, 2) == 150);
	REQUIRE(FEncounter::HpMultiplierCost(100, 5) == 150); // máximo 2 passos
}

TEST_CASE("ENC blueprints from the spec are all within budget", "[encounter]")
{
	struct FBlueprint
	{
		int32_t Level;
		int32_t K;
		int32_t Xp;
		int32_t Units;
	};

	const FBlueprint Blueprints[] = {
		{ 1, 1, 100, 2 }, { 1, 1, 100, 4 },
		{ 2, 1, 200, 4 }, { 2, 1, 200, 5 },
		{ 1, 2, 150, 3 }, { 1, 2, 175, 4 },
		{ 2, 2, 350, 7 }, { 2, 2, 350, 4 },
	};

	for (const FBlueprint& Blueprint : Blueprints)
	{
		FEncounter Encounter;
		Encounter.Open(Blueprint.Level, Blueprint.K);
		REQUIRE(Encounter.IsCompositionValid(Blueprint.Xp, Blueprint.Units));
	}
}
