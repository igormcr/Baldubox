#include <RulesCore/Abilities.h>
#include <RulesCore/Conditions.h>

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <cstring>

using namespace rulescore;

namespace
{
constexpr std::uint64_t KTestMaster = 0xE220A8397B1DCDAFULL;

FCharacterStats GoblinStats(std::int32_t Dex = 14)
{
	FCharacterStats Stats;
	Stats.Level = 1;
	Stats.Species = ESpecies::Human;
	Stats.Attributes.Set(EAttribute::Strength, 8);
	Stats.Attributes.Set(EAttribute::Dexterity, Dex);
	Stats.Attributes.Set(EAttribute::Constitution, 10);
	Stats.Attributes.Set(EAttribute::Intelligence, 10);
	Stats.Attributes.Set(EAttribute::Wisdom, 8);
	Stats.Attributes.Set(EAttribute::Charisma, 8);
	return Stats;
}

void AdvanceTo(FCombatTurnManager& Turn, FSurfaceLayer& Layer, std::int32_t EntityId)
{
	for (std::int32_t Step = 0; Step < 64; ++Step)
	{
		const FCombatantSlot* Current = Turn.CurrentSlot();
		if (Current != nullptr && Current->EntityId == EntityId)
		{
			return;
		}
		REQUIRE(Turn.EndCurrentTurn(&Layer));
	}
	FAIL("ator nao chegou ao turno");
}

template <typename Predicate>
std::uint64_t FindMaster(Predicate Pred)
{
	for (std::uint64_t Master = 1; Master < 200000; ++Master)
	{
		if (Pred(Master))
		{
			return Master;
		}
	}
	return 0;
}

void SetACAndWeight(FCombatTurnManager& Turn, std::int32_t EntityId, std::int32_t AC, std::int32_t WeightGrams)
{
	FCombatantSlot* Slot = Turn.FindSlot(EntityId);
	REQUIRE(Slot != nullptr);
	Slot->State.ArmorClass = AC;
	Slot->State.WeightGrams = WeightGrams;
}
} // namespace

TEST_CASE("Abilities: data-driven definitions and pregen stats", "[abilities]")
{
	const FAbilityDefinition& SecondWind = AbilityDefinition(EAbilityId::SecondWind);
	REQUIRE(SecondWind.Cost == EAbilityCost::BonusAction);
	REQUIRE(SecondWind.Target == EAbilityTarget::Self);
	REQUIRE(SecondWind.HealDiceCount == 1);
	REQUIRE(SecondWind.HealDiceSides == 10);
	REQUIRE(SecondWind.bHealAddsLevel);

	const FAbilityDefinition& ActionSurge = AbilityDefinition(EAbilityId::ActionSurge);
	REQUIRE(ActionSurge.Cost == EAbilityCost::None);
	REQUIRE(ActionSurge.MinLevel == 2);

	const FAbilityDefinition& HunterMark = AbilityDefinition(EAbilityId::HunterMark);
	REQUIRE(HunterMark.Cost == EAbilityCost::BonusAction);
	REQUIRE(HunterMark.RangeTiles == 12);
	REQUIRE(HunterMark.bRequiresConcentration);

	const FAbilityDefinition& PreciseShot = AbilityDefinition(EAbilityId::PreciseShot);
	REQUIRE(PreciseShot.Cost == EAbilityCost::Action);
	REQUIRE(PreciseShot.bDoublesProficiency);
	REQUIRE_FALSE(PreciseShot.bAddsAbilityModifierToDamage);
	REQUIRE(PreciseShot.bRangedWeaponRequired);

	const FAbilityDefinition& Shove = AbilityDefinition(EAbilityId::Shove);
	REQUIRE(Shove.Cost == EAbilityCost::BonusAction);
	REQUIRE(Shove.RangeTiles == 1);

	const FAbilityDefinition& Trip = AbilityDefinition(EAbilityId::TripAttack);
	REQUIRE(Trip.Cost == EAbilityCost::Action);
	REQUIRE(Trip.MinLevel == 2);
	REQUIRE(Trip.SuperiorityCost == 1);
	REQUIRE(Trip.bHasSave);
	REQUIRE(Trip.SaveAttribute == EAttribute::Strength);
	REQUIRE(Trip.SaveDC == 13);
	REQUIRE(Trip.Condition == ECondition::Prone);
	REQUIRE(Trip.ConditionDuration == 2);

	const FAbilityDefinition& Riposte = AbilityDefinition(EAbilityId::Riposte);
	REQUIRE(Riposte.Cost == EAbilityCost::Reaction);
	REQUIRE(Riposte.MinLevel == 2);
	REQUIRE(Riposte.SuperiorityCost == 1);

	// SHV-03/04/07/08
	REQUIRE(ShoveWeightLimitGrams(16) == 192000);
	REQUIRE(ShoveWeightLimitGrams(8) == 96000);
	REQUIRE(ShoveDistanceTiles(16, 35000) == 3);
	REQUIRE(ShoveDistanceTiles(16, 80000) == 2);
	REQUIRE(ShoveDistanceTiles(16, 110000) == 1);
	REQUIRE(ShoveDistanceTiles(10, 35000) == 1);
	REQUIRE(ShoveDistanceTiles(15, 35000) == 2);
	REQUIRE(ShoveDistanceTiles(15, 55000) == 1);
	REQUIRE(ShoveDistanceTiles(8, 35000) == 1);

	// Pregens (Â§8.1/Â§8.2): pericias e salvaguardas.
	const FCharacterStats Warrior = PregenWarriorStats(1);
	REQUIRE(Warrior.SkillBonusFor(ESkill::Athletics) == 5);
	REQUIRE(Warrior.SkillBonusFor(ESkill::Acrobatics) == 1);
	REQUIRE(Warrior.SkillBonusFor(ESkill::Perception) == 3);
	REQUIRE(Warrior.SavingThrowBonusFor(EAttribute::Strength) == 5);
	REQUIRE(Warrior.SavingThrowBonusFor(EAttribute::Constitution) == 4);
	REQUIRE(Warrior.SavingThrowBonusFor(EAttribute::Dexterity) == 1);

	const FCharacterStats Ranger = PregenRangerStats(1);
	REQUIRE(Ranger.SkillBonusFor(ESkill::Athletics) == 0);
	REQUIRE(Ranger.SkillBonusFor(ESkill::Acrobatics) == 3);
	REQUIRE(Ranger.SkillBonusFor(ESkill::Perception) == 4);
	REQUIRE(Ranger.SkillBonusFor(ESkill::Stealth) == 5);
	REQUIRE(Ranger.SkillBonusFor(ESkill::Survival) == 4);
	REQUIRE(Ranger.SavingThrowBonusFor(EAttribute::Dexterity) == 5);
	REQUIRE(Ranger.SavingThrowBonusFor(EAttribute::Strength) == 2);
}

TEST_CASE("CHR-F-04: Second Wind costs bonus action, heals 1d10+level and recharges on rest", "[abilities]")
{
	FGridMap Map(8, 8);
	FSurfaceLayer Layer(Map);
	FCombatTurnManager Turn;
	Turn.Init(KTestMaster);
	REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
	REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(8), 7));
	Turn.SetCombatantCoord(1, { 1, 1 });
	Turn.SetCombatantCoord(2, { 2, 1 });
	SetACAndWeight(Turn, 1, 18, 90000);
	SetACAndWeight(Turn, 2, 15, 35000);
	REQUIRE(Turn.StartEncounter(&Layer));
	AdvanceTo(Turn, Layer, 1);

	FAbilityRuntime Runtime;
	Runtime.Init(Turn, Map, &Layer);
	REQUIRE(Runtime.Register(1, 0, EAbilityClass::Warrior, 1, WeaponLongSword()));
	REQUIRE(Runtime.Register(2, 1, EAbilityClass::Monster, 1, WeaponUnarmed()));

	FCombatantState& Warrior = Turn.FindSlot(1)->State;
	REQUIRE(Warrior.Hp == 12);
	Warrior.ApplyDamage(10, EDamageType::Slashing); // Hp 2
	REQUIRE(Warrior.Hp == 2);

	FAbilityResult Result = Runtime.UseSecondWind(1);
	REQUIRE(Result.Error == ERulesError::None);
	REQUIRE(Result.RollCount == 1);
	REQUIRE(Result.Rolls[0].Kind == ELogKind::Heal);
	REQUIRE(Result.Rolls[0].Roll.DieCount == 1);
	REQUIRE(Result.Rolls[0].Roll.Modifier == 1); // nivel 1
	REQUIRE(Result.Rolls[0].Roll.Dice[0] >= 1);
	REQUIRE(Result.Rolls[0].Roll.Dice[0] <= 10);
	const std::int32_t ExpectedHp = (2 + Result.Rolls[0].Roll.Total > 12) ? 12 : 2 + Result.Rolls[0].Roll.Total;
	REQUIRE(Warrior.Hp == ExpectedHp);
	REQUIRE(Result.Healed == ExpectedHp - 2);
	REQUIRE(Warrior.Economy.Available(EActionResource::BonusAction) == 0);
	REQUIRE(Runtime.FindUser(1)->SecondWindUses == 0);

	// Sem usos restantes e sem acao bonus: NoUse sem mutar estado.
	REQUIRE(Runtime.UseSecondWind(1).Error == ERulesError::NoUse);

	// Com uso restaurado, mas sem acao bonus: NoResource sem gastar o uso.
	Runtime.ShortRest();
	REQUIRE(Runtime.UseSecondWind(1).Error == ERulesError::NoResource);
	REQUIRE(Runtime.FindUser(1)->SecondWindUses == 1);

	// Proximo turno: o uso restaurado pelo ShortRest pode ser gasto normalmente.
	AdvanceTo(Turn, Layer, 2);
	AdvanceTo(Turn, Layer, 1);
	const FAbilityResult NextTurn = Runtime.UseSecondWind(1);
	REQUIRE(NextTurn.Error == ERulesError::None);
	REQUIRE(Warrior.Economy.Available(EActionResource::BonusAction) == 0);
	REQUIRE(Runtime.FindUser(1)->SecondWindUses == 0);

	// TIME-08: descanso curto restaura Second Wind.
	Runtime.ShortRest();
	REQUIRE(Runtime.FindUser(1)->SecondWindUses == 1);
}

TEST_CASE("CHR-F-07/ACT-12: Action Surge requires level 2, grants +1 action once per rest", "[abilities]")
{
	FGridMap Map(8, 8);
	FSurfaceLayer Layer(Map);

	// Nivel 1: RequiresLevel sem mutar estado.
	{
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(8), 7));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 2, 1 });
		SetACAndWeight(Turn, 2, 15, 35000);
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);
		FAbilityRuntime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		REQUIRE(Runtime.Register(1, 0, EAbilityClass::Warrior, 1, WeaponLongSword()));
		REQUIRE(Runtime.Register(2, 1, EAbilityClass::Monster, 1, WeaponUnarmed()));

		const FAbilityResult Result = Runtime.UseActionSurge(1);
		REQUIRE(Result.Error == ERulesError::RequiresLevel);
		REQUIRE_FALSE(Result.bActionGranted);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Action) == 1);
	}

	// Nivel 2: +1 acao, 1 uso por descanso curto.
	{
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(2), 20));
		REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(8), 7));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 2, 1 });
		SetACAndWeight(Turn, 2, 15, 35000);
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);
		FAbilityRuntime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		REQUIRE(Runtime.Register(1, 0, EAbilityClass::Warrior, 2, WeaponLongSword()));
		REQUIRE(Runtime.Register(2, 1, EAbilityClass::Monster, 1, WeaponUnarmed()));

		FCombatantState& Warrior = Turn.FindSlot(1)->State;
		const FAbilityResult Result = Runtime.UseActionSurge(1);
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE(Result.bActionGranted);
		REQUIRE(Warrior.Economy.Available(EActionResource::Action) == 2);
		REQUIRE(Runtime.FindUser(1)->ActionSurgeUses == 0);

		const FAbilityResult Second = Runtime.UseActionSurge(1);
		REQUIRE(Second.Error == ERulesError::NoUse);
		REQUIRE(Warrior.Economy.Available(EActionResource::Action) == 2);

		// Duas acoes permitem dois ataques; o terceiro pede acao inexistente.
		REQUIRE(Runtime.Attack(1, 2).Error == ERulesError::None);
		REQUIRE(Runtime.Attack(1, 2).Error == ERulesError::None);
		REQUIRE(Runtime.Attack(1, 2).Error == ERulesError::NoResource);
		REQUIRE(Warrior.Economy.Available(EActionResource::Action) == 0);

		// Descanso curto restaura o uso para o proximo turno.
		Runtime.ShortRest();
		AdvanceTo(Turn, Layer, 2);
		AdvanceTo(Turn, Layer, 1);
		const FAbilityResult AfterRest = Runtime.UseActionSurge(1);
		REQUIRE(AfterRest.Error == ERulesError::None);
		REQUIRE(Warrior.Economy.Available(EActionResource::Action) == 2);
	}
}

TEST_CASE("CHR-R-04/05: Hunter Mark adds 1d6 and Precise Shot doubles proficiency without ability mod", "[abilities]")
{
	FGridMap Map(16, 4);
	FSurfaceLayer Layer(Map);
	FCombatTurnManager Turn;
	Turn.Init(KTestMaster);
	REQUIRE(Turn.AddCombatant(1, "Ranger", true, PregenRangerStats(1), 12));
	REQUIRE(Turn.AddCombatant(2, "Dummy", false, GoblinStats(8), 40));
	REQUIRE(Turn.AddCombatant(3, "Dummy2", false, GoblinStats(8), 40));
	Turn.SetCombatantCoord(1, { 1, 1 });
	Turn.SetCombatantCoord(2, { 8, 1 });
	Turn.SetCombatantCoord(3, { 9, 1 });
	SetACAndWeight(Turn, 1, 15, 65000);
	SetACAndWeight(Turn, 2, 15, 35000);
	SetACAndWeight(Turn, 3, 15, 35000);
	REQUIRE(Turn.StartEncounter(&Layer));
	AdvanceTo(Turn, Layer, 1);

	FAbilityRuntime Runtime;
	Runtime.Init(Turn, Map, &Layer);
	REQUIRE(Runtime.Register(1, 0, EAbilityClass::Ranger, 1, WeaponLongBow()));
	REQUIRE(Runtime.Register(2, 1, EAbilityClass::Monster, 1, WeaponUnarmed()));
	REQUIRE(Runtime.Register(3, 1, EAbilityClass::Monster, 1, WeaponUnarmed()));

	// Marca: acao bonus, concentracao, alcance 12.
	const FAbilityResult Mark = Runtime.UseHunterMark(1, 2);
	REQUIRE(Mark.Error == ERulesError::None);
	REQUIRE(Mark.bMarkApplied);
	REQUIRE(Runtime.FindUser(1)->MarkTargetId == 2);
	REQUIRE(Turn.FindSlot(1)->State.Conditions.Has(ECondition::Concentrating));
	REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::BonusAction) == 0);
	REQUIRE(Mark.RollCount == 0);

	// Nao pode remarcar alvo vivo enquanto concentra.
	const FAbilityResult ReMark = Runtime.UseHunterMark(1, 2);
	REQUIRE(ReMark.Error == ERulesError::InvalidTarget);
	REQUIRE(Runtime.FindUser(1)->MarkTargetId == 2);

	// Tiro Certeiro (acerto normal): +7 de ataque, dano 1d8 + 1d6 da marca (sem mod DES).
	const std::uint64_t HitMaster = FindMaster([](std::uint64_t Master)
	{
		return RollAttack(RollSeed(Master, 3), 7, 15, EAdvantage::None).Outcome == ERollOutcome::Hit;
	});
	REQUIRE(HitMaster != 0);
	Turn.Init(HitMaster);
	REQUIRE(Turn.AddCombatant(1, "Ranger", true, PregenRangerStats(1), 12));
	REQUIRE(Turn.AddCombatant(2, "Dummy", false, GoblinStats(8), 40));
	Turn.SetCombatantCoord(1, { 1, 1 });
	Turn.SetCombatantCoord(2, { 8, 1 });
	SetACAndWeight(Turn, 2, 15, 35000);
	REQUIRE(Turn.StartEncounter(&Layer));
	AdvanceTo(Turn, Layer, 1);
	Runtime.Init(Turn, Map, &Layer);
	REQUIRE(Runtime.Register(1, 0, EAbilityClass::Ranger, 1, WeaponLongBow()));
	REQUIRE(Runtime.Register(2, 1, EAbilityClass::Monster, 1, WeaponUnarmed()));
	REQUIRE(Runtime.UseHunterMark(1, 2).Error == ERulesError::None);

	FCombatantState& Dummy = Turn.FindSlot(2)->State;
	const FAbilityResult Shot = Runtime.UsePreciseShot(1, 2);
	REQUIRE(Shot.Error == ERulesError::None);
	REQUIRE(Shot.bHit);
	REQUIRE_FALSE(Shot.bCritical);
	REQUIRE(Shot.RollCount == 3);
	REQUIRE(Shot.Rolls[0].Kind == ELogKind::Attack);
	REQUIRE(Shot.Rolls[0].Roll.Modifier == 7); // DES +3 + 2*prof(2)
	REQUIRE(Shot.Rolls[0].TargetValue == 15);
	REQUIRE(Shot.Rolls[0].Roll.Seq == 3);
	REQUIRE(std::strcmp(Shot.Rolls[0].Ability, "tiro_certeiro") == 0);
	REQUIRE(Shot.Rolls[1].Kind == ELogKind::Damage);
	REQUIRE(Shot.Rolls[1].Roll.DieCount == 1);
	REQUIRE(Shot.Rolls[1].Roll.Modifier == 0); // sem modificador de atributo
	REQUIRE(Shot.Rolls[1].Ref == 3);
	REQUIRE(Shot.Rolls[2].Kind == ELogKind::Damage);
	REQUIRE(std::strcmp(Shot.Rolls[2].Ability, "marca_do_cacador") == 0);
	REQUIRE(Shot.Rolls[2].Roll.DieCount == 1);
	REQUIRE(Shot.Rolls[2].Roll.Dice[0] >= 1);
	REQUIRE(Shot.Rolls[2].Roll.Dice[0] <= 6);
	REQUIRE(Shot.Rolls[2].Ref == 3);
	const std::int32_t ShotRaw = Shot.Rolls[1].Roll.Total + Shot.Rolls[2].Roll.Total;
	REQUIRE(Shot.Damage.RawAmount == ShotRaw);
	REQUIRE(Shot.Damage.AppliedDamage == ShotRaw);
	REQUIRE(Dummy.Hp == 40 - ShotRaw);
	REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Action) == 0);

	// Critico: dobra os dados do arma e da Marca (DICE-06).
	const std::uint64_t CritMaster = FindMaster([](std::uint64_t Master)
	{
		return RollAttack(RollSeed(Master, 3), 7, 15, EAdvantage::None).Outcome == ERollOutcome::CritHit;
	});
	REQUIRE(CritMaster != 0);
	Turn.Init(CritMaster);
	REQUIRE(Turn.AddCombatant(1, "Ranger", true, PregenRangerStats(1), 12));
	REQUIRE(Turn.AddCombatant(2, "Dummy", false, GoblinStats(8), 40));
	Turn.SetCombatantCoord(1, { 1, 1 });
	Turn.SetCombatantCoord(2, { 8, 1 });
	SetACAndWeight(Turn, 2, 15, 35000);
	REQUIRE(Turn.StartEncounter(&Layer));
	AdvanceTo(Turn, Layer, 1);
	Runtime.Init(Turn, Map, &Layer);
	REQUIRE(Runtime.Register(1, 0, EAbilityClass::Ranger, 1, WeaponLongBow()));
	REQUIRE(Runtime.Register(2, 1, EAbilityClass::Monster, 1, WeaponUnarmed()));
	REQUIRE(Runtime.UseHunterMark(1, 2).Error == ERulesError::None);
	const FAbilityResult CritShot = Runtime.UsePreciseShot(1, 2);
	REQUIRE(CritShot.bCritical);
	REQUIRE(CritShot.RollCount == 3);
	REQUIRE(CritShot.Rolls[1].Roll.DieCount == 2);
	REQUIRE(CritShot.Rolls[2].Roll.DieCount == 2);
	REQUIRE(CritShot.Damage.RawAmount == CritShot.Rolls[1].Roll.Total + CritShot.Rolls[2].Roll.Total);

	// Sem concentracao a marca nao soma; e o disparo custa acao sem dado extra.
	{
		FCombatTurnManager FreshTurn;
		FreshTurn.Init(HitMaster);
		REQUIRE(FreshTurn.AddCombatant(1, "Ranger", true, PregenRangerStats(1), 12));
		REQUIRE(FreshTurn.AddCombatant(2, "Dummy", false, GoblinStats(8), 40));
		FreshTurn.SetCombatantCoord(1, { 1, 1 });
		FreshTurn.SetCombatantCoord(2, { 8, 1 });
		SetACAndWeight(FreshTurn, 2, 15, 35000);
		REQUIRE(FreshTurn.StartEncounter(&Layer));
		AdvanceTo(FreshTurn, Layer, 1);
		FAbilityRuntime FreshRuntime;
		FreshRuntime.Init(FreshTurn, Map, &Layer);
		REQUIRE(FreshRuntime.Register(1, 0, EAbilityClass::Ranger, 1, WeaponLongBow()));
		REQUIRE(FreshRuntime.Register(2, 1, EAbilityClass::Monster, 1, WeaponUnarmed()));

		const FAbilityResult UnmarkedShot = FreshRuntime.UsePreciseShot(1, 2);
		REQUIRE(UnmarkedShot.Error == ERulesError::None);
		REQUIRE(UnmarkedShot.bHit);
		REQUIRE(UnmarkedShot.RollCount == 2);
		REQUIRE(UnmarkedShot.Damage.RawAmount == UnmarkedShot.Rolls[1].Roll.Total);
	}
}

TEST_CASE("CHR-R-04: mark range/LoS errors and re-mark after target hits 0 HP", "[abilities]")
{
	FGridMap Map(16, 4);
	FSurfaceLayer Layer(Map);
	FCombatTurnManager Turn;
	Turn.Init(KTestMaster);
	REQUIRE(Turn.AddCombatant(1, "Ranger", true, PregenRangerStats(1), 12));
	REQUIRE(Turn.AddCombatant(2, "Far", false, GoblinStats(8), 7));
	REQUIRE(Turn.AddCombatant(3, "Near", false, GoblinStats(8), 7));
	Turn.SetCombatantCoord(1, { 1, 1 });
	Turn.SetCombatantCoord(2, { 14, 1 }); // 13 tiles: fora do alcance 12
	Turn.SetCombatantCoord(3, { 4, 1 });
	SetACAndWeight(Turn, 2, 15, 35000);
	SetACAndWeight(Turn, 3, 15, 35000);
	REQUIRE(Turn.StartEncounter(&Layer));
	AdvanceTo(Turn, Layer, 1);

	FAbilityRuntime Runtime;
	Runtime.Init(Turn, Map, &Layer);
	REQUIRE(Runtime.Register(1, 0, EAbilityClass::Ranger, 1, WeaponLongBow()));
	REQUIRE(Runtime.Register(2, 1, EAbilityClass::Monster, 1, WeaponUnarmed()));
	REQUIRE(Runtime.Register(3, 1, EAbilityClass::Monster, 1, WeaponUnarmed()));

	const FAbilityResult TooFar = Runtime.UseHunterMark(1, 2);
	REQUIRE(TooFar.Error == ERulesError::OutOfRange);
	REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::BonusAction) == 1);
	REQUIRE_FALSE(Runtime.FindUser(1)->IsMarkActive());

	// Marca o Near, derruba o alvo a 0 HP e troca a marca na rodada seguinte (CHR-R-04).
	REQUIRE(Runtime.UseHunterMark(1, 3).Error == ERulesError::None);
	REQUIRE(Runtime.FindUser(1)->MarkTargetId == 3);
	Turn.FindSlot(3)->State.ApplyDamage(100, EDamageType::Piercing);
	REQUIRE(Turn.FindSlot(3)->State.IsDowned());

	AdvanceTo(Turn, Layer, 2);
	AdvanceTo(Turn, Layer, 3);
	AdvanceTo(Turn, Layer, 1);
	// Move o alvo para dentro do alcance e testa a remarcacao.
	Turn.SetCombatantCoord(2, { 8, 1 });
	const FAbilityResult ReMark = Runtime.UseHunterMark(1, 2);
	REQUIRE(ReMark.Error == ERulesError::None);
	REQUIRE(Runtime.FindUser(1)->MarkTargetId == 2);
	REQUIRE(ReMark.bMarkApplied);
}

TEST_CASE("CHR-R-05: Precise Shot is blocked by wrong weapon and spend nothing on errors", "[abilities]")
{
	FGridMap Map(16, 4);
	FSurfaceLayer Layer(Map);
	FCombatTurnManager Turn;
	Turn.Init(KTestMaster);
	REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
	REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(8), 7));
	Turn.SetCombatantCoord(1, { 1, 1 });
	Turn.SetCombatantCoord(2, { 2, 1 });
	SetACAndWeight(Turn, 2, 15, 35000);
	REQUIRE(Turn.StartEncounter(&Layer));
	AdvanceTo(Turn, Layer, 1);

	FAbilityRuntime Runtime;
	Runtime.Init(Turn, Map, &Layer);
	REQUIRE(Runtime.Register(1, 0, EAbilityClass::Warrior, 1, WeaponLongSword()));
	REQUIRE(Runtime.Register(2, 1, EAbilityClass::Monster, 1, WeaponUnarmed()));

	const FAbilityResult Result = Runtime.UsePreciseShot(1, 2);
	REQUIRE(Result.Error == ERulesError::WrongWeapon);
	REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Action) == 1);
	REQUIRE(Result.RollCount == 0);
}

TEST_CASE("ACT-05/Abilities: base weapon attack logs attack and damage with weapon id", "[abilities]")
{
	FGridMap Map(8, 8);
	FSurfaceLayer Layer(Map);
	const std::uint64_t HitMaster = FindMaster([](std::uint64_t Master)
	{
		return RollAttack(RollSeed(Master, 3), 5, 15, EAdvantage::None).Outcome == ERollOutcome::Hit;
	});
	REQUIRE(HitMaster != 0);
	FCombatTurnManager Turn;
	Turn.Init(HitMaster);
	REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
	REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(8), 30));
	Turn.SetCombatantCoord(1, { 1, 1 });
	Turn.SetCombatantCoord(2, { 2, 1 });
	SetACAndWeight(Turn, 1, 18, 90000);
	SetACAndWeight(Turn, 2, 15, 35000);
	REQUIRE(Turn.StartEncounter(&Layer));
	AdvanceTo(Turn, Layer, 1);

	FAbilityRuntime Runtime;
	Runtime.Init(Turn, Map, &Layer);
	REQUIRE(Runtime.Register(1, 0, EAbilityClass::Warrior, 1, WeaponLongSword()));
	REQUIRE(Runtime.Register(2, 1, EAbilityClass::Monster, 1, WeaponUnarmed()));

	const FAbilityResult Result = Runtime.Attack(1, 2);
	REQUIRE(Result.Error == ERulesError::None);
	REQUIRE(Result.bHit);
	REQUIRE(Result.RollCount == 2);
	REQUIRE(Result.Rolls[0].Kind == ELogKind::Attack);
	REQUIRE(std::strcmp(Result.Rolls[0].Ability, "espada_longa") == 0);
	REQUIRE(Result.Rolls[0].Roll.Modifier == 5); // FOR +3 + prof +2
	REQUIRE(Result.Rolls[0].TargetValue == 15);
	REQUIRE(Result.Rolls[1].Kind == ELogKind::Damage);
	REQUIRE(Result.Rolls[1].Roll.DieCount == 1);
	REQUIRE(Result.Rolls[1].Roll.Modifier == 3);
	REQUIRE(Result.Rolls[1].Ref == Result.Rolls[0].Roll.Seq);
	REQUIRE(Result.Damage.AppliedDamage == Result.Rolls[1].Roll.Total);
	REQUIRE(Turn.FindSlot(2)->State.Hp == 30 - Result.Rolls[1].Roll.Total);
	REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Action) == 0);
}

TEST_CASE("SHV-02/04: shove success moves target by formula distance, failure spends bonus only", "[abilities]")
{
	FGridMap Map(8, 4);
	FSurfaceLayer Layer(Map);

	// Sucesso: Guerreiro FOR 16 contra goblin 35 kg -> 3 tiles; Atletismo +5 vs CD 12.
	const std::uint64_t SuccessMaster = FindMaster([](std::uint64_t Master)
	{
		return RollCheck(RollSeed(Master, 3), 5, 12, EAdvantage::None).Outcome == ERollOutcome::Success;
	});
	REQUIRE(SuccessMaster != 0);
	{
		FCombatTurnManager Turn;
		Turn.Init(SuccessMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 7));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 2, 1 });
		SetACAndWeight(Turn, 1, 18, 90000);
		SetACAndWeight(Turn, 2, 15, 35000);
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FAbilityRuntime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		REQUIRE(Runtime.Register(1, 0, EAbilityClass::Warrior, 1, WeaponLongSword()));
		REQUIRE(Runtime.Register(2, 1, EAbilityClass::Monster, 1, WeaponUnarmed()));

		const FAbilityResult Result = Runtime.UseShove(1, 2);
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE(Result.bHit);
		REQUIRE(Result.RollCount == 1);
		REQUIRE(Result.Rolls[0].Kind == ELogKind::Check);
		REQUIRE(Result.Rolls[0].Roll.Modifier == 5);
		REQUIRE(Result.Rolls[0].TargetValue == 12);
		REQUIRE(Result.Rolls[0].Outcome == ELogOutcome::Success);
		REQUIRE(std::strcmp(Result.Rolls[0].Ability, "empurrar") == 0);
		REQUIRE(Result.bTargetMoved);
		REQUIRE((Result.TargetFrom.X == 2 && Result.TargetFrom.Y == 1));
		REQUIRE((Result.TargetTo.X == 5 && Result.TargetTo.Y == 1));
		REQUIRE(Turn.FindSlot(2)->Coord.X == 5);
		REQUIRE(Turn.FindSlot(2)->Coord.Y == 1);
		REQUIRE(Turn.FindSlot(2)->State.Hp == 7);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::BonusAction) == 0);
		REQUIRE(Result.Damage.RawAmount == 0);
	}

	// Falha no teste: gastou a acao bonus e o alvo nao se moveu.
	const std::uint64_t FailMaster = FindMaster([](std::uint64_t Master)
	{
		return RollCheck(RollSeed(Master, 3), 5, 12, EAdvantage::None).Outcome == ERollOutcome::Failure;
	});
	REQUIRE(FailMaster != 0);
	{
		FCombatTurnManager Turn;
		Turn.Init(FailMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 7));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 2, 1 });
		SetACAndWeight(Turn, 1, 18, 90000);
		SetACAndWeight(Turn, 2, 15, 35000);
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FAbilityRuntime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		REQUIRE(Runtime.Register(1, 0, EAbilityClass::Warrior, 1, WeaponLongSword()));
		REQUIRE(Runtime.Register(2, 1, EAbilityClass::Monster, 1, WeaponUnarmed()));

		const FAbilityResult Result = Runtime.UseShove(1, 2);
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE_FALSE(Result.bHit);
		REQUIRE(Result.Rolls[0].Outcome == ELogOutcome::Failure);
		REQUIRE_FALSE(Result.bTargetMoved);
		REQUIRE(Turn.FindSlot(2)->Coord.X == 2);
		REQUIRE(Turn.FindSlot(2)->Coord.Y == 1);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::BonusAction) == 0);
	}

	// Peso acima de FOR*12 kg (192 kg): TooHeavy, sem rolagem e sem gastar acao bonus.
	{
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		REQUIRE(Turn.AddCombatant(2, "Heavy", false, GoblinStats(), 7));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 2, 1 });
		SetACAndWeight(Turn, 1, 18, 90000);
		SetACAndWeight(Turn, 2, 15, 200000);
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FAbilityRuntime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		REQUIRE(Runtime.Register(1, 0, EAbilityClass::Warrior, 1, WeaponLongSword()));
		REQUIRE(Runtime.Register(2, 1, EAbilityClass::Monster, 1, WeaponUnarmed()));

		const FAbilityResult Result = Runtime.UseShove(1, 2);
		REQUIRE(Result.Error == ERulesError::TooHeavy);
		REQUIRE(Result.RollCount == 0);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::BonusAction) == 1);
		REQUIRE_FALSE(Result.bTargetMoved);
	}
}

TEST_CASE("SHV: ally automatic success, obstacles/occupants stop, fire applies Burning", "[abilities]")
{
	const std::uint64_t SuccessMaster = FindMaster([](std::uint64_t Master)
	{
		return RollCheck(RollSeed(Master, 3), 5, 12, EAdvantage::None).Outcome == ERollOutcome::Success;
	});
	REQUIRE(SuccessMaster != 0);

	// Aliado: sucesso automatico, sem rolagem; FOR 16 x 65 kg -> 2 tiles na diagonal.
	{
		FGridMap Map(6, 6);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		REQUIRE(Turn.AddCombatant(2, "Ally", true, PregenWarriorStats(1), 12));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 2, 2 });
		SetACAndWeight(Turn, 1, 18, 90000);
		SetACAndWeight(Turn, 2, 18, 65000);
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FAbilityRuntime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		REQUIRE(Runtime.Register(1, 0, EAbilityClass::Warrior, 1, WeaponLongSword()));
		REQUIRE(Runtime.Register(2, 0, EAbilityClass::Warrior, 1, WeaponLongSword()));

		const FAbilityResult Result = Runtime.UseShove(1, 2);
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE(Result.bHit);
		REQUIRE(Result.RollCount == 0);
		REQUIRE(Result.bTargetMoved);
		REQUIRE((Result.TargetTo.X == 4 && Result.TargetTo.Y == 4));
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::BonusAction) == 0);
	}

	// Parede no meio do trajeto: para antes do obstaculo.
	{
		FGridMap Map = []() { FGridMap M(8, 4); M.SetTile({ 4, 1 }, ETile::Wall); return M; }();
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(SuccessMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 7));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 2, 1 });
		SetACAndWeight(Turn, 1, 18, 90000);
		SetACAndWeight(Turn, 2, 15, 35000);
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);
		FAbilityRuntime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		REQUIRE(Runtime.Register(1, 0, EAbilityClass::Warrior, 1, WeaponLongSword()));
		REQUIRE(Runtime.Register(2, 1, EAbilityClass::Monster, 1, WeaponUnarmed()));

		const FAbilityResult Result = Runtime.UseShove(1, 2);
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE(Result.bHit);
		REQUIRE((Result.TargetTo.X == 3 && Result.TargetTo.Y == 1));
	}

	// Ocupante no tile seguinte: para sem sair do lugar (3 combatentes: empurrao na seq 4).
	{
		const std::uint64_t BlockMaster = FindMaster([](std::uint64_t Master)
		{
			return RollCheck(RollSeed(Master, 4), 5, 12, EAdvantage::None).Outcome == ERollOutcome::Success;
		});
		REQUIRE(BlockMaster != 0);
		FGridMap Map(8, 4);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(BlockMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 7));
		REQUIRE(Turn.AddCombatant(3, "Blocker", false, GoblinStats(8), 7));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 2, 1 });
		Turn.SetCombatantCoord(3, { 3, 1 });
		SetACAndWeight(Turn, 1, 18, 90000);
		SetACAndWeight(Turn, 2, 15, 35000);
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);
		FAbilityRuntime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		REQUIRE(Runtime.Register(1, 0, EAbilityClass::Warrior, 1, WeaponLongSword()));
		REQUIRE(Runtime.Register(2, 1, EAbilityClass::Monster, 1, WeaponUnarmed()));

		const FAbilityResult Result = Runtime.UseShove(1, 2);
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE(Result.bHit);
		REQUIRE_FALSE(Result.bTargetMoved);
		REQUIRE((Result.TargetTo.X == 2 && Result.TargetTo.Y == 1));
	}

	// Fogo no trajeto: alvo avanca e fica Queimando por 1 turno (SHV-05).
	{
		FGridMap Map(8, 4);
		Map.SetTile({ 3, 1 }, ETile::Fire);
		Map.SetTile({ 4, 1 }, ETile::Fire);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(SuccessMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 7));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 2, 1 });
		SetACAndWeight(Turn, 1, 18, 90000);
		SetACAndWeight(Turn, 2, 15, 35000);
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);
		FAbilityRuntime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		REQUIRE(Runtime.Register(1, 0, EAbilityClass::Warrior, 1, WeaponLongSword()));
		REQUIRE(Runtime.Register(2, 1, EAbilityClass::Monster, 1, WeaponUnarmed()));

		const FAbilityResult Result = Runtime.UseShove(1, 2);
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE(Result.bHit);
		REQUIRE(Result.bTargetBurning);
		REQUIRE((Result.TargetTo.X == 5 && Result.TargetTo.Y == 1));
		const FCombatantState& TargetState = Turn.FindSlot(2)->State;
		REQUIRE(TargetState.Conditions.Has(ECondition::Burning));
		REQUIRE(TargetState.Conditions.Duration(ECondition::Burning) == 1);
	}
}

TEST_CASE("SHV-05/DMG-10: shove off a ledge applies falling damage and Prone for 2 turns", "[abilities]")
{
	const std::uint64_t SuccessMaster = FindMaster([](std::uint64_t Master)
	{
		return RollCheck(RollSeed(Master, 3), 5, 12, EAdvantage::None).Outcome == ERollOutcome::Success;
	});
	REQUIRE(SuccessMaster != 0);

	FGridMap Map(6, 6);
	Map.SetTile({ 1, 1 }, ETile::Level2);
	Map.SetTile({ 2, 1 }, ETile::Level2); // 9,0 m: mesma altura do empurrador
	FSurfaceLayer Layer(Map);
	FCombatTurnManager Turn;
	Turn.Init(SuccessMaster);
	REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
	REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 7));
	Turn.SetCombatantCoord(1, { 1, 1 });
	Turn.SetCombatantCoord(2, { 2, 1 });
	SetACAndWeight(Turn, 1, 18, 90000);
	SetACAndWeight(Turn, 2, 15, 35000);
	REQUIRE(Turn.StartEncounter(&Layer));
	AdvanceTo(Turn, Layer, 1);

	FAbilityRuntime Runtime;
	Runtime.Init(Turn, Map, &Layer);
	REQUIRE(Runtime.Register(1, 0, EAbilityClass::Warrior, 1, WeaponLongSword()));
	REQUIRE(Runtime.Register(2, 1, EAbilityClass::Monster, 1, WeaponUnarmed()));

	const FAbilityResult Result = Runtime.UseShove(1, 2);
	REQUIRE(Result.Error == ERulesError::None);
	REQUIRE(Result.bHit);
	REQUIRE(Result.bTargetFell);
	REQUIRE((Result.TargetTo.X == 3 && Result.TargetTo.Y == 1));
	REQUIRE(Result.Fall.RawDamage == 3); // (7 * 50) div 170 + 1
	REQUIRE(Result.Fall.FinalDamage == 3);
	REQUIRE(Result.Fall.bProne);
	REQUIRE(Result.Damage.AppliedDamage == 3);
	REQUIRE(Result.RollCount == 2); // teste de empurrar + evento de queda
	REQUIRE(Result.Rolls[1].Kind == ELogKind::Damage);
	REQUIRE(std::strcmp(Result.Rolls[1].Ability, "queda") == 0);
	REQUIRE(std::strcmp(Result.Rolls[1].DamageType, "bludgeoning") == 0);
	REQUIRE(Result.Rolls[1].Ref == Result.Rolls[0].Roll.Seq);
	REQUIRE(Result.Rolls[1].Damage == 3);
	REQUIRE(Result.Rolls[1].HpBefore == 7);
	REQUIRE(Result.Rolls[1].HpAfter == 4);

	const FCombatantSlot* Goblin = Turn.FindSlot(2);
	REQUIRE(Goblin->State.Hp == 4);
	REQUIRE(Goblin->State.Conditions.Has(ECondition::Prone));
	REQUIRE(Goblin->State.Conditions.Duration(ECondition::Prone) == 2);
	REQUIRE((Goblin->Coord.X == 3 && Goblin->Coord.Y == 1));
}

TEST_CASE("CHR-F-06: Trip Attack adds d8, spends die only on hit and saves STR DC 13", "[abilities]")
{
	FSurfaceLayer Layer([]() { FGridMap M(8, 8); return M; }());
	FGridMap Map(8, 8);

	const auto FindForSave = [](ERollOutcome SaveOutcome) -> std::uint64_t
	{
		return FindMaster([SaveOutcome](std::uint64_t Master)
		{
			const bool bHit = RollAttack(RollSeed(Master, 3), 5, 15, EAdvantage::None).Outcome == ERollOutcome::Hit;
			const bool bSave = RollCheck(RollSeed(Master, 6), -1, 13, EAdvantage::None).Outcome == SaveOutcome;
			return bHit && bSave;
		});
	};
	const std::uint64_t FailSaveMaster = FindForSave(ERollOutcome::Failure);
	const std::uint64_t PassSaveMaster = FindForSave(ERollOutcome::Success);
	REQUIRE(FailSaveMaster != 0);
	REQUIRE(PassSaveMaster != 0);

	auto Setup = [&Map, &Layer](std::uint64_t Master, FCombatTurnManager& Turn,
		FAbilityRuntime& Runtime, std::int32_t Level)
	{
		Turn.Init(Master);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(Level), Level >= 2 ? 20 : 12));
		REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 30));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 2, 1 });
		SetACAndWeight(Turn, 1, 18, 90000);
		SetACAndWeight(Turn, 2, 15, 35000);
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);
		Runtime.Init(Turn, Map, &Layer);
		REQUIRE(Runtime.Register(1, 0, EAbilityClass::Warrior, Level, WeaponLongSword()));
		REQUIRE(Runtime.Register(2, 1, EAbilityClass::Monster, 1, WeaponUnarmed()));
	};

	// Acerto + falha na salvaguarda: 1d8 de manobra, Caido 2 turnos, 1 dado gasto.
	{
		FCombatTurnManager Turn;
		FAbilityRuntime Runtime;
		Setup(FailSaveMaster, Turn, Runtime, 2);
		const FAbilityResult Result = Runtime.UseTripAttack(1, 2);
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE(Result.bHit);
		REQUIRE(Result.bSuperioritySpent);
		REQUIRE(Result.bTargetProne);
		REQUIRE_FALSE(Result.bTargetSaved);
		REQUIRE(Runtime.FindUser(1)->SuperiorityDice == 1);
		REQUIRE(Result.RollCount == 4);
		REQUIRE(Result.Rolls[0].Roll.Seq == 3);
		REQUIRE(Result.Rolls[1].Kind == ELogKind::Damage);
		REQUIRE(Result.Rolls[1].Roll.DieCount == 1);
		REQUIRE(Result.Rolls[1].Roll.Modifier == 3);
		REQUIRE(Result.Rolls[2].Kind == ELogKind::Damage);
		REQUIRE(Result.Rolls[2].Roll.DieCount == 1); // d8 de superioridade somado ao dano
		REQUIRE(Result.Rolls[3].Kind == ELogKind::Save);
		REQUIRE(Result.Rolls[3].Outcome == ELogOutcome::Failure);
		REQUIRE(Result.Rolls[3].TargetValue == 13);
		REQUIRE(Result.Rolls[3].Roll.Modifier == -1); // FOR 8 sem proficiencia
		REQUIRE(std::strcmp(Result.Rolls[3].Conditions, "[\"+prone\"]") == 0);
		const std::int32_t Raw = Result.Rolls[1].Roll.Total + Result.Rolls[2].Roll.Total;
		REQUIRE(Result.Damage.RawAmount == Raw);
		REQUIRE(Turn.FindSlot(2)->State.Hp == 30 - Raw);
		REQUIRE(Turn.FindSlot(2)->State.Conditions.Has(ECondition::Prone));
		REQUIRE(Turn.FindSlot(2)->State.Conditions.Duration(ECondition::Prone) == 2);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Action) == 0);
	}

	// Acerto + sucesso na salvaguarda: dano com d8, sem Caido, dado gasto.
	{
		FCombatTurnManager Turn;
		FAbilityRuntime Runtime;
		Setup(PassSaveMaster, Turn, Runtime, 2);
		const FAbilityResult Result = Runtime.UseTripAttack(1, 2);
		REQUIRE(Result.bHit);
		REQUIRE(Result.bSuperioritySpent);
		REQUIRE(Result.bTargetSaved);
		REQUIRE_FALSE(Result.bTargetProne);
		REQUIRE(Runtime.FindUser(1)->SuperiorityDice == 1);
		REQUIRE(Result.Rolls[3].Outcome == ELogOutcome::Success);
		REQUIRE_FALSE(Turn.FindSlot(2)->State.Conditions.Has(ECondition::Prone));
	}

	// Erro no ataque: nao gasta dado de superioridade nem causa dano.
	{
		const std::uint64_t MissMaster = FindMaster([](std::uint64_t Master)
		{
			return RollAttack(RollSeed(Master, 3), 5, 15, EAdvantage::None).Outcome == ERollOutcome::Miss;
		});
		REQUIRE(MissMaster != 0);
		FCombatTurnManager Turn;
		FAbilityRuntime Runtime;
		Setup(MissMaster, Turn, Runtime, 2);
		const FAbilityResult Result = Runtime.UseTripAttack(1, 2);
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE_FALSE(Result.bHit);
		REQUIRE_FALSE(Result.bSuperioritySpent);
		REQUIRE(Runtime.FindUser(1)->SuperiorityDice == 2);
		REQUIRE(Result.RollCount == 1);
		REQUIRE(Turn.FindSlot(2)->State.Hp == 30);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Action) == 0);
	}

	// Nivel 1 e sem dados: bloqueio sem mutar estado.
	{
		FCombatTurnManager Turn;
		FAbilityRuntime Runtime;
		Setup(KTestMaster, Turn, Runtime, 1);
		const FAbilityResult Result = Runtime.UseTripAttack(1, 2);
		REQUIRE(Result.Error == ERulesError::RequiresLevel);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Action) == 1);
	}
	{
		FCombatTurnManager Turn;
		FAbilityRuntime Runtime;
		Setup(KTestMaster, Turn, Runtime, 2);
		Runtime.FindUser(1)->SuperiorityDice = 0;
		const FAbilityResult Result = Runtime.UseTripAttack(1, 2);
		REQUIRE(Result.Error == ERulesError::NoUse);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Action) == 1);
	}
}

TEST_CASE("CHR-F-06: Riposte works out of turn, spends reaction and die, adds d8 on hit", "[abilities]")
{
	FGridMap Map(8, 8);
	FSurfaceLayer Layer(Map);

	auto Setup = [&Map, &Layer](std::uint64_t Master, FCombatTurnManager& Turn,
		FAbilityRuntime& Runtime, std::int32_t Level, std::int32_t TargetX = 2)
	{
		Turn.Init(Master);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(Level), Level >= 2 ? 20 : 12));
		REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 30));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { TargetX, 1 });
		SetACAndWeight(Turn, 1, 18, 90000);
		SetACAndWeight(Turn, 2, 15, 35000);
		REQUIRE(Turn.StartEncounter(&Layer));
		// Avanca ate o Guerreiro agir (reacao refrescada) e volta ao turno do Goblin.
		AdvanceTo(Turn, Layer, 1);
		AdvanceTo(Turn, Layer, 2);
		Runtime.Init(Turn, Map, &Layer);
		REQUIRE(Runtime.Register(1, 0, EAbilityClass::Warrior, Level, WeaponLongSword()));
		REQUIRE(Runtime.Register(2, 1, EAbilityClass::Monster, 1, WeaponUnarmed()));
	};

	// Turno atual e do goblin (DES 14 > 12), mas a Riposte e reacao do Guerreiro.
	{
		const std::uint64_t HitMaster = FindMaster([](std::uint64_t Master)
		{
			return RollAttack(RollSeed(Master, 3), 5, 15, EAdvantage::None).Outcome == ERollOutcome::Hit;
		});
		REQUIRE(HitMaster != 0);
		FCombatTurnManager Turn;
		FAbilityRuntime Runtime;
		Setup(HitMaster, Turn, Runtime, 2);
		REQUIRE(Turn.CurrentSlot()->EntityId == 2);
		const FAbilityResult Result = Runtime.UseRiposte(1, 2);
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE(Result.bHit);
		REQUIRE(Result.bSuperioritySpent);
		REQUIRE(Result.RollCount == 3);
		REQUIRE(Result.Rolls[0].Ability != nullptr);
		REQUIRE(std::strcmp(Result.Rolls[0].Ability, "riposte") == 0);
		REQUIRE(Result.Damage.RawAmount == Result.Rolls[1].Roll.Total + Result.Rolls[2].Roll.Total);
		REQUIRE(Runtime.FindUser(1)->SuperiorityDice == 1);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Reaction) == 0);
		REQUIRE(Turn.FindSlot(2)->State.Hp == 30 - Result.Damage.RawAmount);

		// Segunda reacao no mesmo turno: sem recurso e sem gastar dado.
		const FAbilityResult Again = Runtime.UseRiposte(1, 2);
		REQUIRE(Again.Error == ERulesError::NoResource);
		REQUIRE(Runtime.FindUser(1)->SuperiorityDice == 1);
	}

	// Erro no ataque: reacao e dado ainda sao gastos (CHR-F-06).
	{
		const std::uint64_t MissMaster = FindMaster([](std::uint64_t Master)
		{
			return RollAttack(RollSeed(Master, 3), 5, 15, EAdvantage::None).Outcome == ERollOutcome::Miss;
		});
		REQUIRE(MissMaster != 0);
		FCombatTurnManager Turn;
		FAbilityRuntime Runtime;
		Setup(MissMaster, Turn, Runtime, 2);
		const FAbilityResult Result = Runtime.UseRiposte(1, 2);
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE_FALSE(Result.bHit);
		REQUIRE(Result.bSuperioritySpent);
		REQUIRE(Runtime.FindUser(1)->SuperiorityDice == 1);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Reaction) == 0);
		REQUIRE(Turn.FindSlot(2)->State.Hp == 30);
	}

	// Fora de alcance, nivel 1 e arma a distancia: erros sem mutar estado.
	{
		FCombatTurnManager Turn;
		FAbilityRuntime Runtime;
		Setup(KTestMaster, Turn, Runtime, 2, 3);
		const FAbilityResult Result = Runtime.UseRiposte(1, 2);
		REQUIRE(Result.Error == ERulesError::OutOfRange);
		REQUIRE(Runtime.FindUser(1)->SuperiorityDice == 2);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Reaction) == 1);
	}
	{
		FCombatTurnManager Turn;
		FAbilityRuntime Runtime;
		Setup(KTestMaster, Turn, Runtime, 1);
		const FAbilityResult Result = Runtime.UseRiposte(1, 2);
		REQUIRE(Result.Error == ERulesError::RequiresLevel);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Reaction) == 1);
	}
	{
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(2), 20));
		REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 7));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 2, 1 });
		SetACAndWeight(Turn, 2, 15, 35000);
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);
		AdvanceTo(Turn, Layer, 2);
		FAbilityRuntime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		REQUIRE(Runtime.Register(1, 0, EAbilityClass::Warrior, 2, WeaponLongBow()));
		REQUIRE(Runtime.Register(2, 1, EAbilityClass::Monster, 1, WeaponUnarmed()));
		Runtime.FindUser(1)->SuperiorityDice = 2;
		const FAbilityResult Result = Runtime.UseRiposte(1, 2);
		REQUIRE(Result.Error == ERulesError::WrongWeapon);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Reaction) == 1);
	}
}

TEST_CASE("LOG: ability rolls become 22-field FLogEntry with kind/ability/outcome/damage", "[abilities]")
{
	FGridMap Map(16, 4);
	FSurfaceLayer Layer(Map);
	const std::uint64_t HitMaster = FindMaster([](std::uint64_t Master)
	{
		return RollAttack(RollSeed(Master, 3), 7, 15, EAdvantage::None).Outcome == ERollOutcome::Hit;
	});
	REQUIRE(HitMaster != 0);

	FCombatTurnManager Turn;
	Turn.Init(HitMaster);
	REQUIRE(Turn.AddCombatant(1, "Ranger", true, PregenRangerStats(1), 12));
	REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(8), 40));
	Turn.SetCombatantCoord(1, { 1, 1 });
	Turn.SetCombatantCoord(2, { 8, 1 });
	SetACAndWeight(Turn, 2, 15, 35000);
	REQUIRE(Turn.StartEncounter(&Layer));
	AdvanceTo(Turn, Layer, 1);
	FAbilityRuntime Runtime;
	Runtime.Init(Turn, Map, &Layer);
	REQUIRE(Runtime.Register(1, 0, EAbilityClass::Ranger, 1, WeaponLongBow()));
	REQUIRE(Runtime.Register(2, 1, EAbilityClass::Monster, 1, WeaponUnarmed()));
	REQUIRE(Runtime.UseHunterMark(1, 2).Error == ERulesError::None);
	const FAbilityResult Result = Runtime.UsePreciseShot(1, 2);
	REQUIRE(Result.Error == ERulesError::None);
	REQUIRE(Result.RollCount == 3);

	FLogEntry Entries[8] = {};
	const std::int32_t Count = BuildAbilityLogEntries(Result, "ranger", "goblin", 1, 1, Entries, 8);
	REQUIRE(Count == 3);

	REQUIRE(Entries[0].Kind == ELogKind::Attack);
	REQUIRE(std::strcmp(Entries[0].Actor, "ranger") == 0);
	REQUIRE(std::strcmp(Entries[0].Target, "goblin") == 0);
	REQUIRE(std::strcmp(Entries[0].Ability, "tiro_certeiro") == 0);
	REQUIRE(Entries[0].Outcome == ELogOutcome::Hit);
	REQUIRE(Entries[0].bHasTargetValue);
	REQUIRE(Entries[0].TargetValue == 15);
	REQUIRE(Entries[0].Round == 1);
	REQUIRE(Entries[0].Turn == 1);
	REQUIRE(Entries[0].Roll == &Result.Rolls[0].Roll);

	REQUIRE(Entries[1].Kind == ELogKind::Damage);
	REQUIRE(Entries[1].bHasDamage);
	REQUIRE(Entries[1].Damage == Result.Damage.AppliedDamage);
	REQUIRE(std::strcmp(Entries[1].DamageType, "piercing") == 0);
	REQUIRE(Entries[1].bHasHpBefore);
	REQUIRE(Entries[1].HpBefore == 40);
	REQUIRE(Entries[1].bHasHpAfter);
	REQUIRE(Entries[1].HpAfter == Turn.FindSlot(2)->State.Hp);
	REQUIRE(Entries[1].bHasRef);
	REQUIRE(Entries[1].Ref == Result.Rolls[0].Roll.Seq);

	REQUIRE(Entries[2].Kind == ELogKind::Damage);
	REQUIRE(std::strcmp(Entries[2].Ability, "marca_do_cacador") == 0);
	REQUIRE(Entries[2].DamageType != nullptr);

	char Json[1024] = {};
	WriteJsonLine(Entries[0], Json, static_cast<std::int32_t>(sizeof(Json)));
	REQUIRE(std::strstr(Json, "\"kind\":\"attack\"") != nullptr);
	REQUIRE(std::strstr(Json, "\"ability\":\"tiro_certeiro\"") != nullptr);
	REQUIRE(std::strstr(Json, "\"target_value\":15") != nullptr);
	REQUIRE(std::strstr(Json, "\"actor\":\"ranger\"") != nullptr);
	REQUIRE(std::strstr(Json, "\"target\":\"goblin\"") != nullptr);
	REQUIRE(std::strstr(Json, "\"outcome\":\"hit\"") != nullptr);

	char DamageJson[1024] = {};
	WriteJsonLine(Entries[1], DamageJson, static_cast<std::int32_t>(sizeof(DamageJson)));
	REQUIRE(std::strstr(DamageJson, "\"kind\":\"damage\"") != nullptr);
	REQUIRE(std::strstr(DamageJson, "\"damage_type\":\"piercing\"") != nullptr);
	REQUIRE(std::strstr(DamageJson, "\"ref\":3") != nullptr);

	char Text[1024] = {};
	WriteTextLine(Entries[0], Text, static_cast<std::int32_t>(sizeof(Text)));
	REQUIRE(std::strstr(Text, "tiro_certeiro") != nullptr);

	// Resultado de erro nao gera rolagens.
	const FAbilityResult Blocked = Runtime.UseTripAttack(1, 2);
	REQUIRE(Blocked.Error != ERulesError::None);
	REQUIRE(Blocked.RollCount == 0);
	REQUIRE(BuildAbilityLogEntries(Blocked, "ranger", "goblin", 1, 1, Entries, 8) == 0);
}
