#include <RulesCore/Movement.h>

#include <catch2/catch_test_macros.hpp>

using namespace rulescore;

TEST_CASE("BG3: base speed by species", "[movement]")
{
	// Lentas: 7,5 m (5 tiles)
	for (const ESpecies Species : { ESpecies::Dwarf, ESpecies::Halfling, ESpecies::Gnome })
	{
		REQUIRE(BaseSpeedDmForSpecies(Species) == 75);
	}
	// Normais: 9 m (6 tiles)
	for (const ESpecies Species : { ESpecies::Human, ESpecies::Elf, ESpecies::Drow, ESpecies::HalfElf,
		ESpecies::Tiefling, ESpecies::Githyanki, ESpecies::HalfOrc, ESpecies::Dragonborn })
	{
		REQUIRE(BaseSpeedDmForSpecies(Species) == 90);
	}
	// Rapidas: 10,5 m (7 tiles) — Wood Elf e Wood Half-Elf
	REQUIRE(BaseSpeedDmForSpecies(ESpecies::WoodElf) == 105);
	REQUIRE(BaseSpeedDmForSpecies(ESpecies::WoodHalfElf) == 105);
}

TEST_CASE("BG3: species speed converts exactly to tiles", "[movement]")
{
	FCharacterStats Stats;
	Stats.Species = ESpecies::Human;
	REQUIRE(Stats.MovementSpeedDm() == 90);
	REQUIRE(Stats.MovementSpeedTiles() == 6);

	Stats.Species = ESpecies::Dwarf;
	REQUIRE(Stats.MovementSpeedDm() == 75);
	REQUIRE(Stats.MovementSpeedTiles() == 5);

	Stats.Species = ESpecies::WoodElf;
	REQUIRE(Stats.MovementSpeedDm() == 105);
	REQUIRE(Stats.MovementSpeedTiles() == 7);
}

TEST_CASE("BG3: Dexterity does not change movement speed", "[movement]")
{
	FCharacterStats Weak;
	Weak.Species = ESpecies::Human;
	Weak.Attributes.Set(EAttribute::Dexterity, 8);

	FCharacterStats Nimble = Weak;
	Nimble.Attributes.Set(EAttribute::Dexterity, 20);

	REQUIRE(Weak.MovementSpeedDm() == Nimble.MovementSpeedDm());
	REQUIRE(Weak.MovementSpeedTiles() == 6);
	// DES continua valendo para iniciativa (e CA/ataques/salvaguardas/pericias).
	REQUIRE(Weak.InitiativeModifier() == -1);
	REQUIRE(Nimble.InitiativeModifier() == 5);
}

TEST_CASE("BG3: additive movement bonuses (Longstrider, Mobile, Haste)", "[movement]")
{
	FCharacterStats Stats;
	Stats.Species = ESpecies::Human;

	Stats.Movement.LongstriderDm = KLongstriderBonusDm;
	REQUIRE(Stats.MovementSpeedDm() == 120); // 12 m -> 8 tiles

	Stats.Movement.MobileFeatDm = KMobileFeatBonusDm;
	REQUIRE(Stats.MovementSpeedDm() == 150); // 15 m -> 10 tiles

	// BG3: Haste soma +9 m ao total (nao dobra). Humano: 9 + 3 + 3 + 9 = 24 m.
	Stats.Movement.HasteDm = KHasteBonusDm;
	REQUIRE(Stats.MovementSpeedDm() == 240);
}

TEST_CASE("BG3: Haste is additive, not a multiplier", "[movement]")
{
	FCharacterStats Dwarf;
	Dwarf.Species = ESpecies::Dwarf;
	Dwarf.Movement.HasteDm = KHasteBonusDm;
	// 7,5 + 9 = 16,5 m (11 tiles). Se dobrasse seria 15 m (10 tiles).
	REQUIRE(Dwarf.MovementSpeedDm() == 165);
	REQUIRE(Dwarf.MovementSpeedTiles() == 11);
}

TEST_CASE("BG3: class movement features respect armor restrictions", "[movement]")
{
	FCharacterStats Barbarian;
	Barbarian.bFastMovementFeature = true;
	REQUIRE(Barbarian.MovementSpeedDm() == 120); // 9 + 3
	Barbarian.Armor = EArmorCategory::Heavy;
	REQUIRE(Barbarian.MovementSpeedDm() == 90); // sem bonus com armadura pesada

	FCharacterStats Monk;
	Monk.bUnarmoredMovementFeature = true;
	REQUIRE(Monk.MovementSpeedDm() == 120); // 9 + 3
	Monk.Armor = EArmorCategory::Light;
	REQUIRE(Monk.MovementSpeedDm() == 90); // qualquer armadura suspende
	Monk.Armor = EArmorCategory::None;
	Monk.bHasShield = true;
	REQUIRE(Monk.MovementSpeedDm() == 90); // escudo tambem suspende
}

TEST_CASE("BG3: Dash adds the current movement speed", "[movement]")
{
	FCharacterStats Stats;
	Stats.Species = ESpecies::WoodElf;
	Stats.Movement.LongstriderDm = KLongstriderBonusDm;
	REQUIRE(Stats.DashBonusDm() == 135); // 10,5 + 3 = 13,5 m (9 tiles) de movimento extra
}

TEST_CASE("BG3: carrying capacity is 40 + 10 x STR kg", "[movement]")
{
	REQUIRE(CarryingCapacityKg(10) == 140);
	REQUIRE(CarryingCapacityKg(16) == 200);

	FCharacterStats Stats;
	Stats.Attributes.Set(EAttribute::Strength, 10);
	REQUIRE(Stats.CarryingCapacityKg() == 140);
}

TEST_CASE("BG3: encumbrance thresholds and cost multipliers", "[movement]")
{
	// Capacidade com FOR 10 = 140 kg; 80% = 112 kg; 93,33% = 130,67 kg.
	REQUIRE(EncumbranceForWeight(10, 112.0f) == EEncumbrance::None); // exceder, nao igualar
	REQUIRE(EncumbranceForWeight(10, 112.5f) == EEncumbrance::Encumbered);
	REQUIRE(EncumbranceForWeight(10, 130.0f) == EEncumbrance::Encumbered);
	REQUIRE(EncumbranceForWeight(10, 131.0f) == EEncumbrance::HeavilyEncumbered);

	REQUIRE(MovementCostPercent(EEncumbrance::None) == 100);
	REQUIRE(MovementCostPercent(EEncumbrance::Encumbered) == 150);
	REQUIRE(MovementCostPercent(EEncumbrance::HeavilyEncumbered) == 300);

	FCharacterStats Stats;
	Stats.Attributes.Set(EAttribute::Strength, 10);
	Stats.CarriedWeightKg = 120.0f;
	REQUIRE(Stats.Encumbrance() == EEncumbrance::Encumbered);
	REQUIRE(Stats.MovementCostPercent() == 150);
	// Sobrecarga nao muda o deslocamento base; muda o custo por tile.
	REQUIRE(Stats.MovementSpeedDm() == 90);
}
