#include <RulesCore/Conditions.h>

#include <catch2/catch_test_macros.hpp>

using namespace rulescore;

TEST_CASE("COND-01/02/03: derived condition effects", "[conditions]")
{
	FConditions Conditions;
	Conditions.Apply(ECondition::Prone, EDurationUnit::Turns, 2);
	REQUIRE(Conditions.Has(ECondition::Prone));
	REQUIRE(Conditions.HasZeroSpeed());
	REQUIRE(Conditions.HasDisadvantageOnPhysicalSaves());
	REQUIRE(Conditions.IsAdvantageousTarget());
	REQUIRE_FALSE(Conditions.IsIncapacitated());

	FConditions Restrained;
	Restrained.Apply(ECondition::Restrained, EDurationUnit::Turns, 2);
	REQUIRE(Restrained.HasZeroSpeed());
	REQUIRE(Restrained.HasDisadvantageOnAttacks());
	REQUIRE(Restrained.HasDisadvantageOnPhysicalSaves());

	FConditions Stunned;
	Stunned.Apply(ECondition::Stunned, EDurationUnit::Turns, 1);
	REQUIRE(Stunned.IsIncapacitated());
	REQUIRE(Stunned.HasZeroSpeed());
	REQUIRE(Stunned.IsAdvantageousTarget());
}

TEST_CASE("COND-08: turn durations tick at the correct moment", "[conditions]")
{
	FConditions Conditions;
	Conditions.Apply(ECondition::Prone, EDurationUnit::Turns, 2);
	Conditions.Apply(ECondition::Concentrating, EDurationUnit::Rounds, 2);

	Conditions.TickStartOfTurn(); // Caído: 2 -> 1
	REQUIRE(Conditions.Duration(ECondition::Prone) == 1);
	REQUIRE(Conditions.Duration(ECondition::Concentrating) == 2);

	Conditions.TickEndOfTurn(); // Concentração: 2 -> 1
	REQUIRE(Conditions.Duration(ECondition::Concentrating) == 1);

	Conditions.TickStartOfTurn(); // Caído: 1 -> 0 (remove)
	REQUIRE_FALSE(Conditions.Has(ECondition::Prone));
}

TEST_CASE("COND-04: one concentration at a time, broken by prone/stun", "[conditions]")
{
	FConditions Conditions;
	REQUIRE(Conditions.BeginConcentration());
	REQUIRE(Conditions.Has(ECondition::Concentrating));
	REQUIRE(Conditions.BeginConcentration()); // encerra a anterior e começa nova

	Conditions.Apply(ECondition::Prone, EDurationUnit::Turns, 1);
	REQUIRE_FALSE(Conditions.Has(ECondition::Concentrating));

	FConditions Incapacitated;
	Incapacitated.Apply(ECondition::Stunned, EDurationUnit::Turns, 1);
	REQUIRE_FALSE(Incapacitated.BeginConcentration());
	REQUIRE(ConcentrationDC(7) == 10);
	REQUIRE(ConcentrationDC(21) == 10);
	REQUIRE(ConcentrationDC(22) == 11);
}

TEST_CASE("COND-06: downed implies prone and death-save progress", "[conditions]")
{
	FConditions Conditions;
	Conditions.Apply(ECondition::Downed, EDurationUnit::Turns, 1);
	REQUIRE(Conditions.Has(ECondition::Downed));
	REQUIRE(Conditions.Has(ECondition::Prone));
	REQUIRE(Conditions.IsIncapacitated());

	Conditions.AddDeathSave(true);
	Conditions.AddDeathSave(true);
	Conditions.AddDeathSave(true);
	REQUIRE(Conditions.IsStable());
	REQUIRE(Conditions.DeathSuccesses() == 3);

	// Estável mantém falhas acumuladas; 3 falhas ainda matam.
	Conditions.AddDeathSave(false);
	Conditions.AddDeathSave(false);
	REQUIRE_FALSE(Conditions.IsDead());
	Conditions.AddDeathSave(false);
	REQUIRE(Conditions.IsDead());

	Conditions.ResetDeathSaves();
	REQUIRE_FALSE(Conditions.IsStable());
	REQUIRE_FALSE(Conditions.IsDead());
	REQUIRE(Conditions.DeathFailures() == 0);
}

TEST_CASE("COND-07: wounded duration is driven by injected time", "[conditions]")
{
	FConditions Conditions;
	Conditions.Apply(ECondition::Wounded, EDurationUnit::Milliseconds, 600000);
	REQUIRE(Conditions.Has(ECondition::Wounded));

	Conditions.AdvanceTime(599999);
	REQUIRE(Conditions.Has(ECondition::Wounded));
	Conditions.AdvanceTime(1);
	REQUIRE_FALSE(Conditions.Has(ECondition::Wounded));
}

TEST_CASE("COND-09: burning ticks down per turn", "[conditions]")
{
	FConditions Conditions;
	Conditions.Apply(ECondition::Burning, EDurationUnit::Turns, 1);
	REQUIRE(Conditions.Has(ECondition::Burning));
	Conditions.TickStartOfTurn();
	REQUIRE_FALSE(Conditions.Has(ECondition::Burning));
}
