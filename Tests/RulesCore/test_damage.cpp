#include <RulesCore/Damage.h>

#include <catch2/catch_test_macros.hpp>

using namespace rulescore;

TEST_CASE("DMG-01/02/03/04: damage modifier order", "[damage]")
{
	FDamageProfile Profile;
	REQUIRE(ApplyDamageModifiers(10, Profile, EDamageType::Slashing) == 10);

	Profile.Fire = EDamageResponse::Resistant;
	REQUIRE(ApplyDamageModifiers(9, Profile, EDamageType::Fire) == 4); // floor(9/2)

	Profile.Fire = EDamageResponse::Vulnerable;
	REQUIRE(ApplyDamageModifiers(9, Profile, EDamageType::Fire) == 18);

	Profile.Fire = EDamageResponse::Immune;
	REQUIRE(ApplyDamageModifiers(9, Profile, EDamageType::Fire) == 0);

	// Imunidade não cumula com vulnerabilidade resistida etc.
	Profile.Fire = EDamageResponse::Normal;
	REQUIRE(ApplyDamageModifiers(0, Profile, EDamageType::Fire) == 0);
}

TEST_CASE("DMG-04/09: HP never goes negative, healing caps at maximum", "[damage]")
{
	int32_t Hp = 6;
	REQUIRE(ApplyDamageToHp(Hp, 10) == 6);
	REQUIRE(Hp == 0);

	REQUIRE(ApplyHealing(Hp, 12, 20) == 12);
	REQUIRE(Hp == 12);
	REQUIRE(ApplyHealing(Hp, 12, 5) == 0);
	REQUIRE(Hp == 12);
}

TEST_CASE("COND-07: wounded halves the maximum HP for healing", "[damage]")
{
	REQUIRE(WoundedHpCap(12) == 6);
	REQUIRE(WoundedHpCap(20) == 10);
	REQUIRE(WoundedHpCap(7) == 3);

	int32_t Hp = 0;
	REQUIRE(ApplyHealing(Hp, WoundedHpCap(12), 10) == 6);
	REQUIRE(Hp == 6);
}

TEST_CASE("DMG-10/11: fall vectors from the spec", "[damage]")
{
	FDamageProfile Resistant;
	Resistant.Bludgeoning = EDamageResponse::Resistant;

	struct FVector
	{
		int32_t Hp;
		int32_t HeightDm;
		int32_t Raw;
		int32_t Final;
		bool bProne;
	};

	const FVector Vectors[] = {
		{ 12,  15,  0, 0, false },
		{ 12,  75,  3, 3, false },
		{ 12,  90,  4, 4, true  },
		{ 12, 210, 13, 6, true  }, // 13 -> 6 com resistência a contundente
		{ 20,   0,  0, 0, false },
		{ 20,   5,  0, 0, false },
		{ 20,   6,  0, 0, false },
		{ 20,  21,  0, 0, false },
		{  7,  75,  2, 2, true  },
		{  7,  90,  3, 3, true  },
		{ 11,  75,  3, 3, true  },
		{ 11,  90,  4, 4, true  },
		{ 27,  75,  6, 6, false },
		{ 27,  90,  8, 8, true  },
	};

	for (const FVector& Entry : Vectors)
	{
		// Resistência só é aplicada explicitamente no caso HP 12 / 210 dm.
		const FDamageProfile& Profile = Entry.Hp == 12 && Entry.HeightDm == 210
			? Resistant
			: FDamageProfile{};
		const FFallResult Result = ResolveFall(Entry.HeightDm, Entry.Hp, Profile);
		REQUIRE(Result.RawDamage == Entry.Raw);
		REQUIRE(Result.FinalDamage == Entry.Final);
		REQUIRE(Result.bProne == Entry.bProne);
	}
}

TEST_CASE("DMG-10: prone threshold uses raw damage even when resisted", "[damage]")
{
	FDamageProfile Resistant;
	Resistant.Bludgeoning = EDamageResponse::Resistant;
	const FFallResult Result = ResolveFall(90, 12, Resistant);
	REQUIRE(Result.RawDamage == 4);
	REQUIRE(Result.FinalDamage == 2);
	REQUIRE(Result.bProne); // 4*4 = 16 > 12
}

TEST_CASE("COND-06: downed damage adds 1 failure, critical adds 2", "[damage]")
{
	REQUIRE(DownedDeathFailures(false) == 1);
	REQUIRE(DownedDeathFailures(true) == 2);
}
