#include <RulesCore/Log.h>

#include <catch2/catch_test_macros.hpp>

#include <cstring>

using namespace rulescore;

TEST_CASE("LOG: JSON lines uses the fixed 22-key order", "[log]")
{
	const FRollRecord Roll = RollAttack(0xE220A8397B1DCDAFULL, 5, 15, EAdvantage::None);
	FLogEntry Entry = MakeLogEntry(Roll);
	Entry.Seq = 7;
	Entry.Round = 1;
	Entry.Turn = 3;
	Entry.Actor = "guerreiro";
	Entry.Target = "goblin-a";
	Entry.Kind = ELogKind::Attack;
	Entry.Ability = "espada_longa";
	Entry.bHasTargetValue = true;
	Entry.TargetValue = 15;
	Entry.bHasHpBefore = true;
	Entry.HpBefore = 7;
	Entry.bHasHpAfter = true;
	Entry.HpAfter = 7;

	char Line[1024];
	WriteJsonLine(Entry, Line, sizeof(Line));

	REQUIRE(std::strncmp(Line,
		"{\"seq\":7,\"round\":1,\"turn\":3,\"actor\":\"guerreiro\",\"target\":\"goblin-a\","
		"\"kind\":\"attack\",\"ability\":\"espada_longa\",\"seed\":\"0xE220A8397B1DCDAF\","
		"\"expression\":\"1d20+5\",\"dice\":[16],\"kept\":[16],\"modifier\":5,\"total\":21,"
		"\"target_value\":15,\"outcome\":\"hit\",\"ref\":null,\"damage\":null,"
		"\"damage_type\":null,\"hp_before\":7,\"hp_after\":7,\"conditions\":[],\"note\":\"\"}\n",
		std::strlen(Line)) == 0);
}

TEST_CASE("LOG: deterministic output for the same seed and inputs", "[log]")
{
	const FRollRecord Record = Roll(0x6E789E6AA1B965F4ULL, 2, 6, 3, EAdvantage::None);
	FLogEntry Entry = MakeLogEntry(Record);
	Entry.Actor = "ranger";
	Entry.Kind = ELogKind::Damage;

	char First[512];
	char Second[512];
	WriteJsonLine(Entry, First, sizeof(First));
	WriteJsonLine(Entry, Second, sizeof(Second));
	REQUIRE(std::strcmp(First, Second) == 0);
}

TEST_CASE("LOG: outcome names and text line", "[log]")
{
	REQUIRE(std::strcmp(ToString(ELogOutcome::CritHit), "crit_hit") == 0);
	REQUIRE(std::strcmp(ToString(ELogOutcome::AutoMiss), "auto_miss") == 0);
	REQUIRE(std::strcmp(ToString(ELogKind::DeathSave), "death_save") == 0);

	const FRollRecord Record = Roll(RollSeed(0, 1), 1, 20, 0, EAdvantage::None);
	FLogEntry Entry = MakeLogEntry(Record);
	Entry.Actor = "guerreiro";
	Entry.Kind = ELogKind::DeathSave;
	Entry.Outcome = ELogOutcome::Success;

	char Line[512];
	WriteTextLine(Entry, Line, sizeof(Line));
	REQUIRE(std::strstr(Line, "[seq 0 · R1 T0] guerreiro death_save") != nullptr);
	REQUIRE(std::strstr(Line, "-> success") != nullptr);
}
