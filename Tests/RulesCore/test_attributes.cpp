#include <RulesCore/Attributes.h>

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cstdint>
#include <vector>

using namespace rulescore;

TEST_CASE("CONV-06: ability modifier uses floor for negative odd values", "[attributes]")
{
	REQUIRE(AbilityModifier(7) == -2);
	REQUIRE(AbilityModifier(8) == -1);
	REQUIRE(AbilityModifier(9) == -1);
	REQUIRE(AbilityModifier(10) == 0);
	REQUIRE(AbilityModifier(11) == 0);
	REQUIRE(AbilityModifier(12) == 1);
	REQUIRE(AbilityModifier(13) == 1);
	REQUIRE(AbilityModifier(14) == 2);
	REQUIRE(AbilityModifier(15) == 2);
	REQUIRE(AbilityModifier(16) == 3);
	REQUIRE(AbilityModifier(18) == 4);
	REQUIRE(AbilityModifier(20) == 5);
}

TEST_CASE("CONV-07: proficiency bonus by level band", "[attributes]")
{
	REQUIRE(ProficiencyBonus(1) == 2);
	REQUIRE(ProficiencyBonus(4) == 2);
	REQUIRE(ProficiencyBonus(5) == 3);
	REQUIRE(ProficiencyBonus(8) == 3);
	REQUIRE(ProficiencyBonus(9) == 4);
	REQUIRE(ProficiencyBonus(12) == 4);
}

TEST_CASE("ATTR-02/ATTR-03/ATTR-04: save, skill and passive perception", "[attributes]")
{
	REQUIRE(SavingThrowBonus(14, 1, true) == 4);
	REQUIRE(SavingThrowBonus(14, 1, false) == 2);
	REQUIRE(SkillBonus(8, 5, true) == 2);
	REQUIRE(SkillBonus(8, 5, false) == -1);
	REQUIRE(PassivePerception(14, 1, true) == 14);
	REQUIRE(PassivePerception(14, 1, false) == 12);
}

TEST_CASE("ATTR-01: attribute set stores six scores", "[attributes]")
{
	FAttributeSet Attributes;
	REQUIRE(Attributes.Get(EAttribute::Strength) == 10);
	Attributes.Set(EAttribute::Strength, 16);
	REQUIRE(Attributes.Get(EAttribute::Strength) == 16);
	REQUIRE(Attributes.Modifier(EAttribute::Strength) == 3);
	Attributes.Set(EAttribute::Dexterity, 8);
	REQUIRE(Attributes.Modifier(EAttribute::Dexterity) == -1);
}

TEST_CASE("ATTR-05: initiative is d20 + DEX with no auto crit/fail", "[attributes]")
{
	// r = 1 -> d20 = 16
	const FRollRecord Initiative = RollInitiative(0xE220A8397B1DCDAFULL, 3);
	REQUIRE(Initiative.Total == 19);
	REQUIRE(Initiative.Modifier == 3);
	REQUIRE(Initiative.Outcome == ERollOutcome::None);
}

TEST_CASE("ATTR-06: initiative tie-break order is stable for the whole round", "[attributes]")
{
	std::vector<FInitiativeEntry> Order = {
		{ 2, 15, false, 4 },
		{ 3, 10, false, 3 },
		{ 2, 15, true, 5 },
		{ 2, 15, false, 2 },
		{ 2, 14, true, 6 },
	};
	std::sort(Order.begin(), Order.end(), InitiativeComesAfter);

	REQUIRE(Order[0].DexModifier == 3);       // maior mod DES
	REQUIRE(Order[1].bPlayer);                // DES e rolada iguais: jogador
	REQUIRE(Order[2].EntityId == 2);          // depois, menor id
	REQUIRE(Order[3].EntityId == 4);
	REQUIRE(Order[4].RawRoll == 14);
}

TEST_CASE("ATTR-07: contested roll keeps status quo on a tie", "[attributes]")
{
	REQUIRE(ResolveContest(15, 12) == EContestResult::AttackerWins);
	REQUIRE(ResolveContest(12, 15) == EContestResult::DefenderWins);
	REQUIRE(ResolveContest(12, 12) == EContestResult::DefenderWins);
}
