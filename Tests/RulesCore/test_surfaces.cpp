#include <RulesCore/Damage.h>
#include <RulesCore/Dice.h>
#include <RulesCore/Grid.h>
#include <RulesCore/Surfaces.h>

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <string>

using namespace rulescore;

TEST_CASE("GRID-11/GRID-14: surface traits and turn-start effects", "[surfaces]")
{
	REQUIRE(IsWaterSurface(ESurface::Water));
	REQUIRE(IsWaterSurface(ESurface::ElectrifiedWater));
	REQUIRE_FALSE(IsWaterSurface(ESurface::Blood));
	REQUIRE(IsBloodSurface(ESurface::Blood));
	REQUIRE(IsBloodSurface(ESurface::ElectrifiedBlood));
	REQUIRE(IsElectrifiedSurface(ESurface::ElectrifiedWater));
	REQUIRE(IsElectrifiedSurface(ESurface::ElectrifiedBlood));
	REQUIRE_FALSE(IsElectrifiedSurface(ESurface::Water));

	REQUIRE(IsPoisonSurface(ESurface::PoisonSimple));
	REQUIRE(IsPoisonSurface(ESurface::PoisonSerpent));
	REQUIRE(IsPoisonSurface(ESurface::PoisonWyvern));
	REQUIRE(IsPoisonSurface(ESurface::PoisonPurpleWorm));
	REQUIRE_FALSE(IsPoisonSurface(ESurface::Fire));

	REQUIRE(IsFlammableSurface(ESurface::Grease));
	REQUIRE(IsFlammableSurface(ESurface::Oil));
	REQUIRE(IsFlammableSurface(ESurface::Alcohol));
	REQUIRE_FALSE(IsFlammableSurface(ESurface::Water));

	REQUIRE(IsDifficultSurface(ESurface::Water));
	REQUIRE(IsDifficultSurface(ESurface::ElectrifiedWater));
	REQUIRE(IsDifficultSurface(ESurface::Ice));
	REQUIRE(IsDifficultSurface(ESurface::Grease));
	REQUIRE_FALSE(IsDifficultSurface(ESurface::Blood));
	REQUIRE_FALSE(IsDifficultSurface(ESurface::ElectrifiedBlood));
	REQUIRE_FALSE(IsDifficultSurface(ESurface::PoisonSimple));
	REQUIRE_FALSE(IsDifficultSurface(ESurface::Steam));

	REQUIRE(IsDippableSurface(ESurface::Fire));
	REQUIRE(IsDippableSurface(ESurface::PoisonSimple));
	REQUIRE_FALSE(IsDippableSurface(ESurface::PoisonSerpent));
	REQUIRE_FALSE(IsDippableSurface(ESurface::Water));

	REQUIRE(RemovesBurning(ESurface::Water));
	REQUIRE(RemovesBurning(ESurface::ElectrifiedWater));
	REQUIRE_FALSE(RemovesBurning(ESurface::Fire));
	REQUIRE_FALSE(RemovesBurning(ESurface::Blood));
	REQUIRE(RemovesDips(ESurface::Water));
	REQUIRE(RemovesDips(ESurface::ElectrifiedWater));
	REQUIRE_FALSE(RemovesDips(ESurface::Blood));

	REQUIRE(SurfaceEffectFor(ESurface::Fire) == ESurfaceEffect::Burning);
	REQUIRE(SurfaceEffectFor(ESurface::Ice) == ESurfaceEffect::DexteritySave);
	REQUIRE(SurfaceEffectFor(ESurface::Grease) == ESurfaceEffect::DexteritySave);
	REQUIRE(SurfaceEffectFor(ESurface::ElectrifiedWater) == ESurfaceEffect::Electrocuted);
	REQUIRE(SurfaceEffectFor(ESurface::ElectrifiedBlood) == ESurfaceEffect::Electrocuted);
	REQUIRE(SurfaceEffectFor(ESurface::PoisonSimple) == ESurfaceEffect::PoisonTick);
	REQUIRE(SurfaceEffectFor(ESurface::PoisonPurpleWorm) == ESurfaceEffect::PoisonTick);
	REQUIRE(SurfaceEffectFor(ESurface::Water) == ESurfaceEffect::None);

	const FSurfaceTurnStart Fire = TurnStartForSurface(ESurface::Fire);
	REQUIRE(Fire.bAppliesBurning);
	REQUIRE(Fire.BurningTurns == 1);
	REQUIRE_FALSE(Fire.bDealsDamage);
	REQUIRE_FALSE(Fire.bDifficultTerrain);

	const FSurfaceTurnStart Water = TurnStartForSurface(ESurface::Water);
	REQUIRE(Water.bRemovesBurning);
	REQUIRE(Water.bRemovesDips);
	REQUIRE(Water.bGrantsBurningImmunity);
	REQUIRE_FALSE(Water.bDealsDamage);
	REQUIRE(Water.bDifficultTerrain);

	const FSurfaceTurnStart ElectrifiedWater = TurnStartForSurface(ESurface::ElectrifiedWater);
	REQUIRE(ElectrifiedWater.bDealsDamage);
	REQUIRE(ElectrifiedWater.bElectrified);
	REQUIRE(ElectrifiedWater.DamageType == EDamageType::Lightning);
	REQUIRE(ElectrifiedWater.DamageDiceSides == 4);
	REQUIRE(ElectrifiedWater.bRemovesBurning);
	REQUIRE(ElectrifiedWater.bRemovesDips);
	REQUIRE(ElectrifiedWater.bGrantsBurningImmunity);
	REQUIRE(ElectrifiedWater.bDifficultTerrain);

	const FSurfaceTurnStart ElectrifiedBlood = TurnStartForSurface(ESurface::ElectrifiedBlood);
	REQUIRE(ElectrifiedBlood.bDealsDamage);
	REQUIRE(ElectrifiedBlood.bElectrified);
	REQUIRE(ElectrifiedBlood.DamageType == EDamageType::Lightning);
	REQUIRE(ElectrifiedBlood.DamageDiceSides == 4);
	REQUIRE_FALSE(ElectrifiedBlood.bRemovesBurning);
	REQUIRE_FALSE(ElectrifiedBlood.bDifficultTerrain);

	const FSurfaceTurnStart Ice = TurnStartForSurface(ESurface::Ice);
	REQUIRE(Ice.bNeedsDexSave);
	REQUIRE(Ice.bDifficultTerrain);
	const FSurfaceTurnStart Grease = TurnStartForSurface(ESurface::Grease);
	REQUIRE(Grease.bNeedsDexSave);
	REQUIRE(Grease.bDifficultTerrain);

	const FSurfaceTurnStart Simple = TurnStartForSurface(ESurface::PoisonSimple);
	REQUIRE(Simple.bDealsDamage);
	REQUIRE(Simple.bPoisonTick);
	REQUIRE(Simple.DamageType == EDamageType::Poison);
	REQUIRE(Simple.DamageDiceSides == 4);
	REQUIRE(TurnStartForSurface(ESurface::PoisonSerpent).DamageDiceSides == 6);
	REQUIRE(TurnStartForSurface(ESurface::PoisonWyvern).DamageDiceSides == 8);
	REQUIRE(TurnStartForSurface(ESurface::PoisonPurpleWorm).DamageDiceSides == 10);

	const FSurfaceTurnStart Steam = TurnStartForSurface(ESurface::Steam);
	REQUIRE(Steam.bObscures);
	REQUIRE_FALSE(Steam.bDealsDamage);
	REQUIRE_FALSE(Steam.bDifficultTerrain);
}

TEST_CASE("GRID-14/COND-10/COND-11: surface tick rolls 1d4 lightning or poison dice", "[surfaces]")
{
	// r = 1 (master_seed 0) -> deterministic d4/d6/d8/d10.
	const std::uint64_t Seed = RollSeed(0, 1);

	const FRollRecord ExpectedD4 = Roll(Seed, 1, 4, 0, EAdvantage::None);
	const FRollRecord WaterTick = RollSurfaceTick(Seed, ESurface::ElectrifiedWater);
	REQUIRE(WaterTick.DieCount == 1);
	REQUIRE(WaterTick.KeptCount == 1);
	REQUIRE(WaterTick.Total == ExpectedD4.Total);
	REQUIRE(WaterTick.Dice[0] == ExpectedD4.Dice[0]);
	REQUIRE(WaterTick.Total >= 1);
	REQUIRE(WaterTick.Total <= 4);

	const FRollRecord BloodTick = RollSurfaceTick(Seed, ESurface::ElectrifiedBlood);
	REQUIRE(BloodTick.Total == ExpectedD4.Total);

	REQUIRE(RollSurfaceTick(Seed, ESurface::PoisonSimple).Total == Roll(Seed, 1, 4, 0, EAdvantage::None).Total);
	REQUIRE(RollSurfaceTick(Seed, ESurface::PoisonSerpent).Total == Roll(Seed, 1, 6, 0, EAdvantage::None).Total);
	REQUIRE(RollSurfaceTick(Seed, ESurface::PoisonWyvern).Total == Roll(Seed, 1, 8, 0, EAdvantage::None).Total);
	REQUIRE(RollSurfaceTick(Seed, ESurface::PoisonPurpleWorm).Total == Roll(Seed, 1, 10, 0, EAdvantage::None).Total);

	// Surfaces sem tick de dano nao rolam dados.
	REQUIRE(RollSurfaceTick(Seed, ESurface::Fire).DieCount == 0);
	REQUIRE(RollSurfaceTick(Seed, ESurface::Water).DieCount == 0);
	REQUIRE(RollSurfaceTick(Seed, ESurface::Ice).DieCount == 0);
	REQUIRE(RollSurfaceTick(Seed, ESurface::Steam).DieCount == 0);

	// Novos tipos de dano (raio, frio, veneno) usam o mesmo perfil de resposta (DMG-02/03/04).
	FDamageProfile Profile;
	Profile.Lightning = EDamageResponse::Resistant;
	Profile.Cold = EDamageResponse::Vulnerable;
	Profile.Poison = EDamageResponse::Immune;
	REQUIRE(ApplyDamageModifiers(9, Profile, EDamageType::Lightning) == 4);
	REQUIRE(ApplyDamageModifiers(9, Profile, EDamageType::Cold) == 18);
	REQUIRE(ApplyDamageModifiers(9, Profile, EDamageType::Poison) == 0);
	REQUIRE(Profile.Response(EDamageType::Lightning) == EDamageResponse::Resistant);
}

TEST_CASE("GRID-11: dynamic surface layer initializes from map and clears", "[surfaces]")
{
	FGridMap Map(4, 3);
	Map.SetTile({ 0, 0 }, ETile::Ice);
	Map.SetTile({ 1, 1 }, ETile::Water);
	Map.SetTile({ 2, 1 }, ETile::Fire);
	Map.SetTile({ 3, 2 }, ETile::Grease);

	FSurfaceLayer Layer(Map);
	REQUIRE(Layer.Width() == 4);
	REQUIRE(Layer.Height() == 3);
	REQUIRE(Layer.SurfaceAt({ 0, 0 }) == ESurface::Ice);
	REQUIRE(Layer.SurfaceAt({ 1, 1 }) == ESurface::Water);
	REQUIRE(Layer.SurfaceAt({ 2, 1 }) == ESurface::Fire);
	REQUIRE(Layer.SurfaceAt({ 3, 2 }) == ESurface::Grease);
	REQUIRE(Layer.SurfaceAt({ 0, 2 }) == ESurface::None);
	REQUIRE(Layer.SurfaceAt({ -1, 0 }) == ESurface::None);
	REQUIRE(Layer.SurfaceAt({ 4, 0 }) == ESurface::None);
	REQUIRE(Layer.RemainingTurnsAt({ 1, 1 }) == 0);

	Layer.SetTimedSurface({ 1, 1 }, ESurface::ElectrifiedWater, 2, ESurface::Water);
	REQUIRE(Layer.SurfaceAt({ 1, 1 }) == ESurface::ElectrifiedWater);
	REQUIRE(Layer.RemainingTurnsAt({ 1, 1 }) == 2);
	Layer.RemoveSurface({ 1, 1 });
	REQUIRE(Layer.SurfaceAt({ 1, 1 }) == ESurface::None);
	REQUIRE(Layer.RemainingTurnsAt({ 1, 1 }) == 0);

	Layer.Clear();
	REQUIRE(Layer.SurfaceAt({ 0, 0 }) == ESurface::None);
	REQUIRE(Layer.SurfaceAt({ 2, 1 }) == ESurface::None);

	REQUIRE(FSurfaceLayer{}.Width() == 0);
	REQUIRE(FSurfaceLayer{}.SurfaceAt({ 0, 0 }) == ESurface::None);
}

TEST_CASE("GRID-14: lightning electrifies connected water region for 2 turns", "[surfaces]")
{
	FGridMap Map(6, 5);
	FSurfaceLayer Layer(Map);

	// Regiao principal em L (3 tiles) + regiao separada (2 tiles) + gelo + seco.
	Layer.SetSurface({ 1, 1 }, ESurface::Water);
	Layer.SetSurface({ 2, 1 }, ESurface::Water);
	Layer.SetSurface({ 2, 2 }, ESurface::Water);
	Layer.SetSurface({ 4, 1 }, ESurface::Water);
	Layer.SetSurface({ 4, 2 }, ESurface::Water);
	Layer.SetSurface({ 3, 1 }, ESurface::Ice);

	const FSurfaceComboResult Result = Layer.ApplyElementalDamage({ 2, 2 }, EDamageType::Lightning);
	REQUIRE(Result.bConverted);
	REQUIRE(Result.Combo == ESurfaceCombo::WaterElectrified);
	REQUIRE(Result.From == ESurface::Water);
	REQUIRE(Result.To == ESurface::ElectrifiedWater);
	REQUIRE(Result.ConvertedTiles == 3);

	for (const FGridCoord Coord : { FGridCoord{ 1, 1 }, FGridCoord{ 2, 1 }, FGridCoord{ 2, 2 } })
	{
		REQUIRE(Layer.SurfaceAt(Coord) == ESurface::ElectrifiedWater);
		REQUIRE(Layer.RemainingTurnsAt(Coord) == KElectrifiedSurfaceDurationTurns);
	}
	// Diagonal/regiao separada, gelo e chao seco nao sao atingidos.
	REQUIRE(Layer.SurfaceAt({ 4, 1 }) == ESurface::Water);
	REQUIRE(Layer.SurfaceAt({ 4, 2 }) == ESurface::Water);
	REQUIRE(Layer.RemainingTurnsAt({ 4, 1 }) == 0);
	REQUIRE(Layer.SurfaceAt({ 3, 1 }) == ESurface::Ice);

	// Apos 1 fim de rodada ainda eletrificado; apos 2 volta a agua comum.
	Layer.AdvanceRoundEnd();
	REQUIRE(Layer.SurfaceAt({ 1, 1 }) == ESurface::ElectrifiedWater);
	REQUIRE(Layer.RemainingTurnsAt({ 1, 1 }) == 1);
	Layer.AdvanceRoundEnd();
	REQUIRE(Layer.SurfaceAt({ 1, 1 }) == ESurface::Water);
	REQUIRE(Layer.SurfaceAt({ 2, 1 }) == ESurface::Water);
	REQUIRE(Layer.SurfaceAt({ 2, 2 }) == ESurface::Water);
	REQUIRE(Layer.RemainingTurnsAt({ 2, 2 }) == 0);

	// Novo dano de raio renova a duracao de toda a regiao (inclusive tiles ja eletrificados).
	REQUIRE(Layer.ApplyElementalDamage({ 1, 1 }, EDamageType::Lightning).ConvertedTiles == 3);
	Layer.AdvanceRoundEnd();
	REQUIRE(Layer.RemainingTurnsAt({ 1, 1 }) == 1);
	const FSurfaceComboResult Renewed = Layer.ApplyElementalDamage({ 2, 1 }, EDamageType::Lightning);
	REQUIRE(Renewed.bConverted);
	REQUIRE(Renewed.From == ESurface::ElectrifiedWater);
	REQUIRE(Renewed.To == ESurface::ElectrifiedWater);
	REQUIRE(Renewed.ConvertedTiles == 3);
	REQUIRE(Layer.RemainingTurnsAt({ 1, 1 }) == 2);
	REQUIRE(Layer.RemainingTurnsAt({ 2, 1 }) == 2);
	REQUIRE(Layer.RemainingTurnsAt({ 2, 2 }) == 2);

	// Raio em chao seco nao cria superficie.
	REQUIRE_FALSE(Layer.ApplyElementalDamage({ 0, 0 }, EDamageType::Lightning).bConverted);
	REQUIRE(Layer.SurfaceAt({ 0, 0 }) == ESurface::None);
	REQUIRE_FALSE(Layer.ApplyElementalDamage({ -1, 0 }, EDamageType::Lightning).bConverted);
}

TEST_CASE("GRID-14: lightning electrifies blood and reverts to blood after 2 turns", "[surfaces]")
{
	FGridMap Map(6, 3);
	FSurfaceLayer Layer(Map);
	Layer.SetSurface({ 1, 1 }, ESurface::Blood);
	Layer.SetSurface({ 2, 1 }, ESurface::Blood);
	Layer.SetSurface({ 2, 2 }, ESurface::ElectrifiedBlood);
	Layer.SetSurface({ 5, 1 }, ESurface::Blood);

	const FSurfaceComboResult Result = Layer.ApplyElementalDamage({ 1, 1 }, EDamageType::Lightning);
	REQUIRE(Result.bConverted);
	REQUIRE(Result.Combo == ESurfaceCombo::BloodElectrified);
	REQUIRE(Result.To == ESurface::ElectrifiedBlood);
	REQUIRE(Result.ConvertedTiles == 3);
	REQUIRE(Layer.SurfaceAt({ 1, 1 }) == ESurface::ElectrifiedBlood);
	REQUIRE(Layer.SurfaceAt({ 2, 2 }) == ESurface::ElectrifiedBlood);
	REQUIRE(Layer.RemainingTurnsAt({ 2, 2 }) == 2);
	REQUIRE(Layer.SurfaceAt({ 5, 1 }) == ESurface::Blood);
	REQUIRE(TurnStartForSurface(Layer.SurfaceAt({ 1, 1 })).bDealsDamage);
	REQUIRE(TurnStartForSurface(Layer.SurfaceAt({ 1, 1 })).DamageType == EDamageType::Lightning);

	Layer.AdvanceRoundEnd();
	REQUIRE(Layer.SurfaceAt({ 1, 1 }) == ESurface::ElectrifiedBlood);
	Layer.AdvanceRoundEnd();
	REQUIRE(Layer.SurfaceAt({ 1, 1 }) == ESurface::Blood);
	REQUIRE(Layer.SurfaceAt({ 2, 1 }) == ESurface::Blood);
	REQUIRE(Layer.SurfaceAt({ 2, 2 }) == ESurface::Blood);
	REQUIRE(Layer.RemainingTurnsAt({ 1, 1 }) == 0);
	REQUIRE_FALSE(TurnStartForSurface(Layer.SurfaceAt({ 1, 1 })).bDealsDamage);

	// Fogo nao converte sangue; frio congela sangue.
	REQUIRE_FALSE(Layer.ApplyElementalDamage({ 1, 1 }, EDamageType::Fire).bConverted);
	REQUIRE(Layer.SurfaceAt({ 1, 1 }) == ESurface::Blood);
	const FSurfaceComboResult Frozen = Layer.ApplyElementalDamage({ 1, 1 }, EDamageType::Cold);
	REQUIRE(Frozen.bConverted);
	REQUIRE(Frozen.Combo == ESurfaceCombo::BloodFrozen);
	REQUIRE(Frozen.To == ESurface::Ice);
}

TEST_CASE("GRID-14: cold freezes water/blood/alcohol into ice", "[surfaces]")
{
	FGridMap Map(6, 2);
	FSurfaceLayer Layer(Map);
	Layer.SetSurface({ 1, 1 }, ESurface::Water);
	Layer.SetSurface({ 2, 1 }, ESurface::Blood);
	Layer.SetSurface({ 3, 1 }, ESurface::Alcohol);
	Layer.SetTimedSurface({ 4, 1 }, ESurface::ElectrifiedWater, 2, ESurface::Water);
	Layer.SetSurface({ 5, 1 }, ESurface::Grease);

	const FSurfaceComboResult FrozenWater = Layer.ApplyElementalDamage({ 1, 1 }, EDamageType::Cold);
	REQUIRE(FrozenWater.bConverted);
	REQUIRE(FrozenWater.Combo == ESurfaceCombo::WaterFrozen);
	REQUIRE(FrozenWater.From == ESurface::Water);
	REQUIRE(FrozenWater.To == ESurface::Ice);
	REQUIRE(FrozenWater.ConvertedTiles == 1);

	const FSurfaceComboResult FrozenBlood = Layer.ApplyElementalDamage({ 2, 1 }, EDamageType::Cold);
	REQUIRE(FrozenBlood.Combo == ESurfaceCombo::BloodFrozen);
	REQUIRE(FrozenBlood.To == ESurface::Ice);

	const FSurfaceComboResult FrozenAlcohol = Layer.ApplyElementalDamage({ 3, 1 }, EDamageType::Cold);
	REQUIRE(FrozenAlcohol.Combo == ESurfaceCombo::AlcoholFrozen);
	REQUIRE(FrozenAlcohol.To == ESurface::Ice);

	const FSurfaceComboResult FrozenElectrified = Layer.ApplyElementalDamage({ 4, 1 }, EDamageType::Cold);
	REQUIRE(FrozenElectrified.bConverted);
	REQUIRE(FrozenElectrified.To == ESurface::Ice);
	REQUIRE(Layer.RemainingTurnsAt({ 4, 1 }) == 0);

	REQUIRE_FALSE(Layer.ApplyElementalDamage({ 5, 1 }, EDamageType::Cold).bConverted);
	REQUIRE(Layer.SurfaceAt({ 5, 1 }) == ESurface::Grease);

	REQUIRE(Layer.SurfaceAt({ 1, 1 }) == ESurface::Ice);
	REQUIRE(Layer.SurfaceAt({ 2, 1 }) == ESurface::Ice);
	REQUIRE(Layer.SurfaceAt({ 3, 1 }) == ESurface::Ice);
	REQUIRE(Layer.SurfaceAt({ 4, 1 }) == ESurface::Ice);
}

TEST_CASE("GRID-14: fire converts water/ice/flammables and ignores others", "[surfaces]")
{
	FGridMap Map(8, 2);
	FSurfaceLayer Layer(Map);
	Layer.SetSurface({ 0, 1 }, ESurface::Water);
	Layer.SetSurface({ 1, 1 }, ESurface::ElectrifiedWater);
	Layer.SetTimedSurface({ 1, 1 }, ESurface::ElectrifiedWater, 2, ESurface::Water);
	Layer.SetSurface({ 2, 1 }, ESurface::Ice);
	Layer.SetSurface({ 3, 1 }, ESurface::Grease);
	Layer.SetSurface({ 4, 1 }, ESurface::Oil);
	Layer.SetSurface({ 5, 1 }, ESurface::Alcohol);
	Layer.SetSurface({ 6, 1 }, ESurface::PoisonSimple);
	Layer.SetSurface({ 7, 1 }, ESurface::Steam);

	const FSurfaceComboResult Vaporized = Layer.ApplyElementalDamage({ 0, 1 }, EDamageType::Fire);
	REQUIRE(Vaporized.bConverted);
	REQUIRE(Vaporized.Combo == ESurfaceCombo::WaterVaporized);
	REQUIRE(Vaporized.To == ESurface::Steam);
	REQUIRE(Layer.SurfaceAt({ 0, 1 }) == ESurface::Steam);

	const FSurfaceComboResult VaporizedElectrified = Layer.ApplyElementalDamage({ 1, 1 }, EDamageType::Fire);
	REQUIRE(VaporizedElectrified.bConverted);
	REQUIRE(VaporizedElectrified.To == ESurface::Steam);
	REQUIRE(Layer.RemainingTurnsAt({ 1, 1 }) == 0);

	const FSurfaceComboResult Melted = Layer.ApplyElementalDamage({ 2, 1 }, EDamageType::Fire);
	REQUIRE(Melted.bConverted);
	REQUIRE(Melted.Combo == ESurfaceCombo::IceMelted);
	REQUIRE(Melted.To == ESurface::Water);

	for (const FGridCoord Coord : { FGridCoord{ 3, 1 }, FGridCoord{ 4, 1 }, FGridCoord{ 5, 1 } })
	{
		const FSurfaceComboResult Ignited = Layer.ApplyElementalDamage(Coord, EDamageType::Fire);
		REQUIRE(Ignited.bConverted);
		REQUIRE(Ignited.Combo == ESurfaceCombo::FlammableIgnited);
		REQUIRE(Ignited.To == ESurface::Fire);
		REQUIRE(Layer.SurfaceAt(Coord) == ESurface::Fire);
	}

	REQUIRE_FALSE(Layer.ApplyElementalDamage({ 6, 1 }, EDamageType::Fire).bConverted);
	REQUIRE(Layer.SurfaceAt({ 6, 1 }) == ESurface::PoisonSimple);
	REQUIRE_FALSE(Layer.ApplyElementalDamage({ 7, 1 }, EDamageType::Fire).bConverted);
	REQUIRE(Layer.SurfaceAt({ 7, 1 }) == ESurface::Steam);
}

TEST_CASE("GRID-11/GRID-14: round start water+fire creates steam and fire ignites flammables", "[surfaces]")
{
	FGridMap Map(8, 5);
	FSurfaceLayer Layer(Map);

	// Agua adjacente apaga fogo: ambos viram Vapor.
	Layer.SetSurface({ 1, 1 }, ESurface::Water);
	Layer.SetSurface({ 1, 2 }, ESurface::Fire);
	// Fogo extinto nao acende alcool adjacente.
	Layer.SetSurface({ 0, 2 }, ESurface::Alcohol);
	// Fogo sobrevivente acende graxa ortogonal.
	Layer.SetSurface({ 3, 2 }, ESurface::Fire);
	Layer.SetSurface({ 4, 2 }, ESurface::Grease);
	// Oleo a 2 tiles do fogo sobrevivente (so adjacente a graxa) nao acende em cadeia.
	Layer.SetSurface({ 5, 2 }, ESurface::Oil);
	// Alcool diagonal ao fogo sobrevivente nao acende.
	Layer.SetSurface({ 4, 3 }, ESurface::Alcohol);
	// Fogo diagonal a agua nao apaga.
	Layer.SetSurface({ 6, 1 }, ESurface::Water);
	Layer.SetSurface({ 7, 2 }, ESurface::Fire);

	Layer.AdvanceRoundStart();

	REQUIRE(Layer.SurfaceAt({ 1, 1 }) == ESurface::Steam);
	REQUIRE(Layer.SurfaceAt({ 1, 2 }) == ESurface::Steam);
	REQUIRE(Layer.SurfaceAt({ 0, 2 }) == ESurface::Alcohol);
	REQUIRE(Layer.SurfaceAt({ 3, 2 }) == ESurface::Fire);
	REQUIRE(Layer.SurfaceAt({ 4, 2 }) == ESurface::Fire);
	REQUIRE(Layer.SurfaceAt({ 5, 2 }) == ESurface::Oil);
	REQUIRE(Layer.SurfaceAt({ 4, 3 }) == ESurface::Alcohol);
	REQUIRE(Layer.SurfaceAt({ 6, 1 }) == ESurface::Water);
	REQUIRE(Layer.SurfaceAt({ 7, 2 }) == ESurface::Fire);

	// Superficie permanente nao expira no fim de rodada.
	Layer.AdvanceRoundEnd();
	REQUIRE(Layer.SurfaceAt({ 1, 1 }) == ESurface::Steam);
	REQUIRE(Layer.SurfaceAt({ 4, 2 }) == ESurface::Fire);

	// Agua eletrificada tambem e agua para apagar fogo (e o fogo a converte em Vapor).
	FSurfaceLayer Electrified(Map);
	Electrified.SetSurface({ 1, 1 }, ESurface::Water);
	Electrified.SetSurface({ 1, 2 }, ESurface::Fire);
	Electrified.ApplyElementalDamage({ 1, 1 }, EDamageType::Lightning);
	REQUIRE(Electrified.SurfaceAt({ 1, 1 }) == ESurface::ElectrifiedWater);
	Electrified.AdvanceRoundStart();
	REQUIRE(Electrified.SurfaceAt({ 1, 1 }) == ESurface::Steam);
	REQUIRE(Electrified.SurfaceAt({ 1, 2 }) == ESurface::Steam);
	REQUIRE(Electrified.RemainingTurnsAt({ 1, 1 }) == 0);
}

TEST_CASE("GRID-11/GRID-14: dynamic surfaces drive movement cost and path budget", "[surfaces]")
{
	// Mapa de uma linha: sem rota diagonal, o caminho e obrigado a passar por (1,0) e (2,0).
	FGridMap Map(5, 1);
	FSurfaceLayer Layer(Map);
	// Agua eletrificada criada dinamicamente sobre piso comum custa 2; piso comum custa 1.
	Layer.SetSurface({ 1, 0 }, ESurface::ElectrifiedWater);
	Layer.SetSurface({ 2, 0 }, ESurface::Water);

	REQUIRE(Map.StepCost({ 0, 0 }, { 1, 0 }) == 1); // sem camada: piso comum
	REQUIRE(Map.StepCost({ 0, 0 }, { 1, 0 }, &Layer) == 2);
	REQUIRE(Map.StepCost({ 1, 0 }, { 2, 0 }, &Layer) == 2);

	FGridPath Path;
	REQUIRE(Map.FindPath({ 0, 0 }, { 2, 0 }, 2, Path));
	REQUIRE(Path.Cost == 2); // sem camada: 1 + 1
	REQUIRE(Map.FindPath({ 0, 0 }, { 2, 0 }, 4, Path, &Layer));
	REQUIRE(Path.Cost == 4); // com camada: 2 + 2

	std::int32_t Costs[KMaxGridTiles];
	Map.ComputeMovementCosts({ 0, 0 }, 2, Costs, &Layer);
	REQUIRE(Costs[0] == 0);
	REQUIRE(Costs[1] == 2);
	REQUIRE(Costs[2] == -1); // custaria 4 > 2

	// Fogo sobre agua vira Vapor (superficie normal): o tile deixa de ser terreno dificil.
	REQUIRE(Layer.ApplyElementalDamage({ 2, 0 }, EDamageType::Fire).bConverted);
	REQUIRE(Layer.SurfaceAt({ 2, 0 }) == ESurface::Steam);
	REQUIRE(Map.StepCost({ 1, 0 }, { 2, 0 }, &Layer) == 1);
	REQUIRE(Map.FindPath({ 0, 0 }, { 2, 0 }, 3, Path, &Layer));
	REQUIRE(Path.Cost == 3); // 2 (agua eletrificada) + 1 (vapor)

	// Gelo criado por frio sobre agua tambem e terreno dificil.
	Layer.SetSurface({ 1, 0 }, ESurface::Water);
	REQUIRE(Layer.ApplyElementalDamage({ 1, 0 }, EDamageType::Cold).bConverted);
	REQUIRE(Map.StepCost({ 0, 0 }, { 1, 0 }, &Layer) == 2);
}

TEST_CASE("GRID-11: steam and poison/electrified surfaces names are stable", "[surfaces]")
{
	REQUIRE(SurfaceName(ESurface::ElectrifiedWater) == std::string("electrified_water"));
	REQUIRE(SurfaceName(ESurface::ElectrifiedBlood) == std::string("electrified_blood"));
	REQUIRE(SurfaceName(ESurface::PoisonPurpleWorm) == std::string("poison_purple_worm"));
	REQUIRE(SurfaceName(ESurface::Steam) == std::string("steam"));
}
