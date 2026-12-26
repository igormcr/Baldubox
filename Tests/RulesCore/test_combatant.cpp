#include <RulesCore/ActionEconomy.h>
#include <RulesCore/Combatant.h>
#include <RulesCore/Conditions.h>
#include <RulesCore/Damage.h>
#include <RulesCore/Dice.h>
#include <RulesCore/Grid.h>
#include <RulesCore/Movement.h>
#include <RulesCore/Surfaces.h>

#include <catch2/catch_test_macros.hpp>

#include <cstdint>

using namespace rulescore;

namespace
{
constexpr std::uint64_t KTestMaster = 0xE220A8397B1DCDAFULL;

FCharacterStats DefaultWarriorStats()
{
	FCharacterStats Stats;
	Stats.Attributes.Set(EAttribute::Strength, 16);
	Stats.Attributes.Set(EAttribute::Dexterity, 14);
	Stats.Attributes.Set(EAttribute::Constitution, 14);
	Stats.Level = 1;
	Stats.Species = ESpecies::Human;
	return Stats;
}

FSurfaceLayer MakeLayer()
{
	FGridMap Map(4, 4);
	FSurfaceLayer Layer;
	Layer.InitFromMap(Map);
	return Layer;
}

std::uint64_t FindSeedForCheck(std::int32_t Bonus, std::int32_t DC, ERollOutcome Desired)
{
	for (std::uint64_t Seed = 1; Seed < 100000; ++Seed)
	{
		const FRollRecord Roll = RollCheck(Seed, Bonus, DC, EAdvantage::None);
		if (Roll.Outcome == Desired)
		{
			return Seed;
		}
	}
	return 0;
}
} // namespace

TEST_CASE("ACT-06b/ACT-11: movement percent, Dash and stand up gated by Prone", "[combatant]")
{
	REQUIRE(MovementCostForTiles(1, false, 100) == 1);
	REQUIRE(MovementCostForTiles(1, false, 150) == 2); // 1,5 arredonda para cima
	REQUIRE(MovementCostForTiles(1, true, 150) == 3);
	REQUIRE(MovementCostForTiles(1, false, 300) == 3);
	REQUIRE(MovementCostForTiles(1, true, 300) == 6);

	FActionEconomy Economy;
	Economy.ResetTurn(6);
	REQUIRE(Economy.Dash() == ERulesError::None);
	REQUIRE(Economy.Available(EActionResource::Action) == 0);
	REQUIRE(Economy.Available(EActionResource::Movement) == 12);
	REQUIRE(Economy.Dash() == ERulesError::NoResource);
	REQUIRE(Economy.Available(EActionResource::Movement) == 12);

	Economy.ResetTurn(6);
	FConditions Conditions;
	REQUIRE(Economy.StandUp(Conditions) == ERulesError::InvalidTarget); // não está Caído
	REQUIRE(Economy.Available(EActionResource::Movement) == 6);
	Conditions.Apply(ECondition::Prone, EDurationUnit::Turns, 1);
	REQUIRE(Economy.StandUp(Conditions) == ERulesError::None);
	REQUIRE_FALSE(Conditions.Has(ECondition::Prone));
	REQUIRE(Economy.Available(EActionResource::Movement) == 3);

	Conditions.Apply(ECondition::Downed, EDurationUnit::Permanent, 1);
	REQUIRE(Economy.StandUp(Conditions) == ERulesError::InvalidTarget);
	REQUIRE(Conditions.Has(ECondition::Prone));
	REQUIRE(Economy.Available(EActionResource::Movement) == 3);
}

TEST_CASE("DMG-04/06: combatant damage, downed, death failures and heal", "[combatant]")
{
	FCombatantState Combatant;
	Combatant.Init(DefaultWarriorStats(), 12);
	Combatant.DamageProfile.Slashing = EDamageResponse::Resistant;

	FDamageResult Result = Combatant.ApplyDamage(7, EDamageType::Slashing);
	REQUIRE(Result.ModifiedAmount == 3);
	REQUIRE(Result.AppliedDamage == 3);
	REQUIRE(Combatant.Hp == 9);
	REQUIRE_FALSE(Result.bDroppedToZero);

	Result = Combatant.ApplyDamage(20, EDamageType::Piercing);
	REQUIRE(Result.AppliedDamage == 9);
	REQUIRE(Combatant.Hp == 0);
	REQUIRE(Result.bDroppedToZero);
	REQUIRE(Combatant.Conditions.Has(ECondition::Downed));
	REQUIRE(Combatant.Conditions.Has(ECondition::Prone));

	// Dano enquanto Downed: 1 falha (2 em crítico), HP continua 0.
	Result = Combatant.ApplyDamage(5, EDamageType::Piercing);
	REQUIRE(Result.AppliedDamage == 0);
	REQUIRE(Result.bDeathFailureAdded);
	REQUIRE(Combatant.Conditions.DeathFailures() == 1);
	REQUIRE(Combatant.Hp == 0);
	Result = Combatant.ApplyDamage(5, EDamageType::Piercing, true);
	REQUIRE(Combatant.Conditions.DeathFailures() == 3);
	REQUIRE(Combatant.Conditions.IsDead());
	REQUIRE(Combatant.Heal(5) == 0); // morto não cura

	// Cura em 0 HP: remove Downed/Caído, zera death saves, aplica Ferido (teto floor(12/2)).
	FCombatantState Revived;
	Revived.Init(DefaultWarriorStats(), 12);
	Revived.ApplyDamage(12, EDamageType::Fire);
	REQUIRE(Revived.Conditions.Has(ECondition::Downed));
	REQUIRE(Revived.Heal(8) == 6);
	REQUIRE(Revived.Hp == 6);
	REQUIRE_FALSE(Revived.Conditions.Has(ECondition::Downed));
	REQUIRE_FALSE(Revived.Conditions.Has(ECondition::Prone));
	REQUIRE(Revived.Conditions.DeathSuccesses() == 0);
	REQUIRE(Revived.Conditions.DeathFailures() == 0);
	REQUIRE(Revived.Conditions.Has(ECondition::Wounded));
	REQUIRE(Revived.CurrentMaxHp() == 6);
}

TEST_CASE("COND-04: concentration check DC uses damage and breaks on failure", "[combatant]")
{
	FCombatantState Combatant;
	Combatant.Init(DefaultWarriorStats(), 12);
	REQUIRE(Combatant.Conditions.BeginConcentration());

	const std::uint64_t SuccessSeed = FindSeedForCheck(Combatant.ConstitutionSaveBonus(), 10, ERollOutcome::Success);
	REQUIRE(SuccessSeed != 0);
	REQUIRE(Combatant.RollConcentrationCheck(SuccessSeed, 0).Outcome == ERollOutcome::Success);
	REQUIRE(Combatant.Conditions.Has(ECondition::Concentrating));

	const std::uint64_t FailureSeed = FindSeedForCheck(Combatant.ConstitutionSaveBonus(), 20, ERollOutcome::Failure);
	REQUIRE(FailureSeed != 0);
	Combatant.RollConcentrationCheck(FailureSeed, 40); // CD 20
	REQUIRE_FALSE(Combatant.Conditions.Has(ECondition::Concentrating));
}

TEST_CASE("COND-09: fire applies Burning, water removes, tick damages on next turn", "[combatant]")
{
	FCombatantState Combatant;
	Combatant.Init(DefaultWarriorStats(), 12);
	FSurfaceLayer Layer = MakeLayer();
	Layer.SetSurface({ 0, 0 }, ESurface::Fire);
	std::int32_t Seq = 0;

	FTurnStartResult Start = Combatant.StartTurn(KTestMaster, Seq, &Layer, { 0, 0 });
	REQUIRE(Start.EventCount == 0); // fogo não causa dano no instante em que é aplicado
	REQUIRE(Combatant.Conditions.Has(ECondition::Burning));
	REQUIRE(Combatant.Hp == 12);

	// Sai do fogo: próximo início de turno rola 1d4 de fogo e Queimando expira.
	Layer.SetSurface({ 0, 0 }, ESurface::None);
	Start = Combatant.StartTurn(KTestMaster, Seq, &Layer, { 0, 0 });
	REQUIRE(Start.EventCount == 1);
	REQUIRE(Start.Events[0].Kind == ETurnStartRollKind::ConditionTick);
	REQUIRE(Start.Events[0].DamageType == EDamageType::Fire);
	const FRollRecord Expected = Roll(RollSeed(KTestMaster, 1), 1, 4, 0, EAdvantage::None);
	REQUIRE(Start.Events[0].Roll.Total == Expected.Total);
	REQUIRE(Start.Events[0].Damage == Expected.Total);
	REQUIRE(Combatant.Hp == 12 - Expected.Total);
	REQUIRE_FALSE(Combatant.Conditions.Has(ECondition::Burning));

	// Água remove Queimando imediatamente.
	Combatant.Conditions.Apply(ECondition::Burning, EDurationUnit::Turns, 1);
	const FSurfaceEntryResult Entry = Combatant.EnterSurface(ESurface::Water, KTestMaster, Seq);
	REQUIRE(Entry.bRemovedBurning);
	REQUIRE_FALSE(Combatant.Conditions.Has(ECondition::Burning));
}

TEST_CASE("COND-10/11: electrified water and poison tick apply real HP damage", "[combatant]")
{
	FCombatantState Combatant;
	Combatant.Init(DefaultWarriorStats(), 12);
	FSurfaceLayer Layer = MakeLayer();
	Layer.SetTimedSurface({ 1, 1 }, ESurface::ElectrifiedWater, 2, ESurface::Water);
	std::int32_t Seq = 0;

	FTurnStartResult Start = Combatant.StartTurn(KTestMaster, Seq, &Layer, { 1, 1 });
	REQUIRE(Start.EventCount == 1);
	REQUIRE(Start.Events[0].Kind == ETurnStartRollKind::SurfaceTick);
	REQUIRE(Start.Events[0].DamageType == EDamageType::Lightning);
	REQUIRE(Start.Events[0].Roll.DieCount == 1);
	REQUIRE(Start.Events[0].Roll.Kept[0] >= 1);
	REQUIRE(Start.Events[0].Roll.Kept[0] <= 4);
	REQUIRE(Start.HpAfter == 12 - Start.Events[0].Damage);
	REQUIRE(Combatant.Hp == Start.HpAfter);

	FCombatantState Poisoned;
	Poisoned.Init(DefaultWarriorStats(), 12);
	Layer.SetSurface({ 2, 2 }, ESurface::PoisonWyvern);
	std::int32_t PoisonSeq = 0;
	const FTurnStartResult PoisonStart = Poisoned.StartTurn(KTestMaster, PoisonSeq, &Layer, { 2, 2 });
	REQUIRE(PoisonStart.EventCount == 1);
	REQUIRE(PoisonStart.Events[0].Kind == ETurnStartRollKind::SurfaceTick);
	REQUIRE(PoisonStart.Events[0].DamageType == EDamageType::Poison);
	REQUIRE(PoisonStart.Events[0].Roll.DieCount == 1);
	REQUIRE(PoisonStart.Events[0].Roll.Kept[0] >= 1);
	REQUIRE(PoisonStart.Events[0].Roll.Kept[0] <= 8);
	REQUIRE(Poisoned.Hp == 12 - PoisonStart.Events[0].Damage);

	// Imunidade a veneno zera o dano sofrido.
	Poisoned.DamageProfile.Poison = EDamageResponse::Immune;
	Poisoned.Hp = 12;
	PoisonSeq = 0;
	const FTurnStartResult ImmuneStart = Poisoned.StartTurn(KTestMaster, PoisonSeq, &Layer, { 2, 2 });
	REQUIRE(ImmuneStart.Events[0].Damage == 0);
	REQUIRE(Poisoned.Hp == 12);
}

TEST_CASE("GRID-11: ice save is capped at one test per turn and applies Prone", "[combatant]")
{
	// Procura uma seed em que a salvaguarda de DES CD 12 falha.
	std::uint64_t FailingSeed = 0;
	for (std::uint64_t Seed = 1; Seed < 100000; ++Seed)
	{
		if (RollSurfaceSave(Seed, ESurface::Ice, 1).bProne)
		{
			FailingSeed = Seed;
			break;
		}
	}
	REQUIRE(FailingSeed != 0);
	// FailingSeed = RollSeed(Master, 1): encontra o Master correspondente via busca direta no turno.
	std::uint64_t FailingMaster = 0;
	for (std::uint64_t Master = 0; Master < 100000; ++Master)
	{
		if (RollSurfaceSave(RollSeed(Master, 1), ESurface::Ice, 1).bProne)
		{
			FailingMaster = Master;
			break;
		}
	}
	REQUIRE(FailingMaster != 0);

	FCombatantState Combatant;
	Combatant.Init(DefaultWarriorStats(), 12);
	FSurfaceLayer Layer = MakeLayer();
	Layer.SetSurface({ 0, 0 }, ESurface::Ice);
	std::int32_t Seq = 0;

	const FTurnStartResult Start = Combatant.StartTurn(FailingMaster, Seq, &Layer, { 0, 0 });
	REQUIRE(Start.EventCount == 1);
	REQUIRE(Start.Events[0].Kind == ETurnStartRollKind::SurfaceSave);
	REQUIRE(Start.Events[0].bApplied);
	REQUIRE(Start.Events[0].Roll.Outcome == ERollOutcome::Failure);
	REQUIRE(Combatant.Conditions.Has(ECondition::Prone));
	REQUIRE(Combatant.Conditions.Duration(ECondition::Prone) == 1);

	// Mesmo turno: entrar em gelo de novo não rola outra vez.
	FSurfaceEntryResult Entry = Combatant.EnterSurface(ESurface::Ice, KTestMaster, Seq);
	REQUIRE_FALSE(Entry.bSaveTested);

	// Outro combatente no mesmo tile: máximo 1 teste no turno dele também.
	FCombatantState Standing;
	Standing.Init(DefaultWarriorStats(), 12);
	Entry = Standing.EnterSurface(ESurface::Ice, KTestMaster, Seq);
	REQUIRE(Entry.bSaveTested);
	Entry = Standing.EnterSurface(ESurface::Ice, KTestMaster, Seq);
	REQUIRE_FALSE(Entry.bSaveTested);
}

TEST_CASE("COND-06: downed combatant rolls death saves at turn start and loses the turn", "[combatant]")
{
	FCombatantState Combatant;
	Combatant.Init(DefaultWarriorStats(), 12);
	Combatant.ApplyDamage(12, EDamageType::Fire);
	REQUIRE(Combatant.IsDowned());
	FSurfaceLayer Layer = MakeLayer();
	Layer.SetSurface({ 0, 0 }, ESurface::ElectrifiedWater);
	std::int32_t Seq = 0;

	// Downed não sofre tick de superfície; só rola death save.
	const FTurnStartResult Start = Combatant.StartTurn(KTestMaster, Seq, &Layer, { 0, 0 });
	REQUIRE(Start.bTurnConsumed);
	REQUIRE(Start.EventCount == 1);
	REQUIRE(Start.Events[0].Kind == ETurnStartRollKind::DeathSave);
	REQUIRE(Start.HpAfter == 0);
	const bool bSuccess = Start.Events[0].Roll.Outcome == ERollOutcome::Success;
	REQUIRE(Combatant.Conditions.DeathSuccesses() == (bSuccess ? 1 : 0));
	REQUIRE(Combatant.Conditions.DeathFailures() == (bSuccess ? 0 : 1));
	REQUIRE(Combatant.Economy.Available(EActionResource::Movement) == 0);

	// TryStandUp não levanta quem está Downed; ações bloqueadas.
	REQUIRE(Combatant.TryStandUp() == ERulesError::InvalidTarget);
	REQUIRE(Combatant.SpendAction(EActionResource::Action) == ERulesError::InvalidTarget);
	REQUIRE(Combatant.Conditions.Has(ECondition::Prone));
}
