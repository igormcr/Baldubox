#include "RulesCore/Combatant.h"

#include "RulesCore/Surfaces.h"

namespace rulescore
{
namespace
{
constexpr std::int32_t KBurningDiceSides = 4; // COND-09
constexpr std::int32_t KWoundedDurationMs = 600000; // COND-07: 600 s
} // namespace

void FCombatantState::Init(const FCharacterStats& InStats, std::int32_t InMaxHp,
	std::int32_t StartHp, std::int32_t InArmorClass, std::int32_t InWeightGrams) noexcept
{
	Stats = InStats;
	MaxHp = InMaxHp > 0 ? InMaxHp : 0;
	ArmorClass = InArmorClass;
	WeightGrams = InWeightGrams > 0 ? InWeightGrams : 0;
	Hp = StartHp < 0 ? MaxHp : (StartHp > MaxHp ? MaxHp : StartHp);
	if (Hp < 0)
	{
		Hp = 0;
	}
	DamageProfile = FDamageProfile{};
	Conditions.Reset();
	SurfaceTests.ResetTurn();
	Economy = FActionEconomy{};
	WeaponDip = EWeaponDip::None;
	WeaponDipTurns = 0;
	bBonusActionOnly = false;
	if (Hp == 0 && MaxHp > 0)
	{
		Conditions.Apply(ECondition::Downed, EDurationUnit::Permanent, 1);
	}
}

std::int32_t FCombatantState::CurrentMaxHp() const noexcept
{
	return Conditions.Has(ECondition::Wounded) ? WoundedHpCap(MaxHp) : MaxHp;
}

bool FCombatantState::IsDead() const noexcept
{
	return Conditions.IsDead();
}

bool FCombatantState::IsDowned() const noexcept
{
	return Conditions.Has(ECondition::Downed) || (Hp <= 0 && MaxHp > 0);
}

bool FCombatantState::IsAlive() const noexcept
{
	return !IsDead();
}

std::int32_t FCombatantState::DexSaveBonus() const noexcept
{
	return Stats.SavingThrowBonusFor(EAttribute::Dexterity);
}

std::int32_t FCombatantState::ConstitutionSaveBonus() const noexcept
{
	return Stats.SavingThrowBonusFor(EAttribute::Constitution);
}

std::int32_t FCombatantState::StrengthSaveBonus() const noexcept
{
	return Stats.SavingThrowBonusFor(EAttribute::Strength);
}

std::int32_t FCombatantState::AthleticsBonus() const noexcept
{
	return Stats.SkillBonusFor(ESkill::Athletics);
}

std::int32_t FCombatantState::AcrobaticsBonus() const noexcept
{
	return Stats.SkillBonusFor(ESkill::Acrobatics);
}

std::int32_t FCombatantState::PassiveShoveDC() const noexcept
{
	const std::int32_t Athletics = AthleticsBonus();
	const std::int32_t Acrobatics = AcrobaticsBonus();
	return 10 + (Athletics > Acrobatics ? Athletics : Acrobatics);
}

FDamageResult FCombatantState::ApplyDamage(std::int32_t Amount, EDamageType Type,
	bool bCritical) noexcept
{
	FDamageResult Result;
	Result.RawAmount = Amount > 0 ? Amount : 0;
	Result.HpBefore = Hp;
	Result.HpAfter = Hp;

	if (IsDead())
	{
		Result.bDead = true;
		return Result;
	}

	// COND-06: dano recebido Downed não zera HP de novo; 1 falha (2 em crítico).
	if (IsDowned() || Hp <= 0)
	{
		const std::int32_t Failures = DownedDeathFailures(bCritical);
		for (std::int32_t Index = 0; Index < Failures; ++Index)
		{
			Conditions.AddDeathSave(false);
		}
		Result.bDeathFailureAdded = true;
		Result.bDead = Conditions.IsDead();
		Result.HpAfter = Hp;
		return Result;
	}

	Result.ModifiedAmount = ApplyDamageModifiers(Result.RawAmount, DamageProfile, Type);
	return ApplyPreparedDamage(Result.RawAmount, Result.ModifiedAmount, bCritical);
}

FDamageResult FCombatantState::ApplyPreparedDamage(std::int32_t RawAmount,
	std::int32_t ModifiedAmount, bool bCritical) noexcept
{
	FDamageResult Result;
	Result.RawAmount = RawAmount > 0 ? RawAmount : 0;
	Result.ModifiedAmount = ModifiedAmount > 0 ? ModifiedAmount : 0;
	Result.HpBefore = Hp;
	Result.HpAfter = Hp;

	if (IsDead())
	{
		Result.bDead = true;
		return Result;
	}

	if (IsDowned() || Hp <= 0)
	{
		const std::int32_t Failures = DownedDeathFailures(bCritical);
		for (std::int32_t Index = 0; Index < Failures; ++Index)
		{
			Conditions.AddDeathSave(false);
		}
		Result.bDeathFailureAdded = true;
		Result.bDead = Conditions.IsDead();
		Result.HpAfter = Hp;
		return Result;
	}

	Result.AppliedDamage = ApplyDamageToHp(Hp, Result.ModifiedAmount);
	Result.HpAfter = Hp;

	if (Hp <= 0 && MaxHp > 0)
	{
		Hp = 0;
		Result.HpAfter = 0;
		Result.bDroppedToZero = true;
		Conditions.Apply(ECondition::Downed, EDurationUnit::Permanent, 1);
	}
	Result.bDead = Conditions.IsDead();
	return Result;
}

std::int32_t FCombatantState::Heal(std::int32_t Amount) noexcept
{
	if (Amount <= 0 || IsDead())
	{
		return 0;
	}
	const bool bWasDowned = IsDowned();
	if (bWasDowned)
	{
		Hp = 0;
		// COND-07: Ferido antes da cura para o teto (metade do HP maximo) valer ja nesta cura.
		Conditions.Apply(ECondition::Wounded, EDurationUnit::Milliseconds, KWoundedDurationMs);
	}
	const std::int32_t Healed = rulescore::ApplyHealing(Hp, CurrentMaxHp(), Amount);
	if (Healed > 0)
	{
		// COND-09: qualquer cura remove Queimando.
		Conditions.Remove(ECondition::Burning);
		if (bWasDowned)
		{
			// COND-06/DMG-09: cura em 0 HP torna consciente e zera death saves.
			Conditions.Remove(ECondition::Downed);
			Conditions.Remove(ECondition::Prone);
			Conditions.ResetDeathSaves();
			bBonusActionOnly = true;
		}
	}
	return Healed;
}

FRollRecord FCombatantState::RollConcentrationCheck(std::uint64_t Seed,
	std::int32_t DamageTaken) noexcept
{
	if (!Conditions.Has(ECondition::Concentrating))
	{
		return FRollRecord{};
	}
	const std::int32_t Dc = ConcentrationDC(DamageTaken);
	FRollRecord Record = RollCheck(Seed, ConstitutionSaveBonus(), Dc, EAdvantage::None);
	if (Record.Outcome != ERollOutcome::Success)
	{
		Conditions.BreakConcentration();
	}
	return Record;
}

FTurnStartResult FCombatantState::StartTurn(std::uint64_t MasterSeed, std::int32_t& InOutRollSeq,
	const FSurfaceLayer* Surfaces, FGridCoord Coord) noexcept
{
	FTurnStartResult Result;
	Result.HpBefore = Hp;
	Result.HpAfter = Hp;

	if (IsDead())
	{
		Result.bDead = true;
		Result.bTurnConsumed = true;
		return Result;
	}

	// ACT-02.1 — reseta ação, bônus, reação e movimento. Incapacitado/Caído não age; Caído
	// ainda recebe o deslocamento máximo para poder gastar metade em ACT-11 (TryStandUp).
	const std::int32_t Speed = (Conditions.IsIncapacitated() || Conditions.Has(ECondition::Restrained))
		? 0
		: Stats.MovementSpeedTiles();
	Economy.ResetTurn(Speed);
	SurfaceTests.ResetTurn();

	// ACT-02.2 / DIP-02 — Dip dura 3 turnos do portador (tick no início do turno).
	if (WeaponDip != EWeaponDip::None)
	{
		--WeaponDipTurns;
		if (WeaponDipTurns <= 0)
		{
			ClearWeaponDip();
		}
	}

	// ACT-02.3 — Queimando: 1d4 de fogo e então a duração diminui no tick.
	if (Conditions.Has(ECondition::Burning))
	{
		const std::uint64_t Seed = RollSeed(MasterSeed, ++InOutRollSeq);
		FRollRecord Roll = rulescore::Roll(Seed, 1, KBurningDiceSides, 0, EAdvantage::None);
		Roll.Seq = InOutRollSeq;
		const FDamageResult Damage = ApplyDamage(Roll.Total, EDamageType::Fire, false);
		FTurnRollEvent Event;
		Event.Kind = ETurnStartRollKind::ConditionTick;
		Event.Roll = Roll;
		Event.DamageType = EDamageType::Fire;
		Event.Damage = Damage.AppliedDamage;
		Event.HpBefore = Damage.HpBefore;
		Event.HpAfter = Damage.HpAfter;
		Event.bApplied = Damage.AppliedDamage > 0 || Damage.bDeathFailureAdded;
		Result.AddEvent(Event);
	}
	Conditions.TickStartOfTurn();

	// ACT-02.4 — efeito da superfície do tile atual.
	if (Surfaces != nullptr && Surfaces->InBounds(Coord))
	{
		const ESurface Surface = Surfaces->SurfaceAt(Coord);
		Result.Surface = Surface;
		const FSurfaceTurnStart Info = TurnStartForSurface(Surface);

		if (Info.bRemovesBurning && Conditions.Has(ECondition::Burning))
		{
			Conditions.Remove(ECondition::Burning);
		}
		if (Info.bRemovesDips)
		{
			ClearWeaponDip();
		}
		if (Info.bAppliesBurning && !IsDowned())
		{
			Conditions.Apply(ECondition::Burning, EDurationUnit::Turns, Info.BurningTurns);
		}
		if (Info.bNeedsDexSave && SurfaceTests.ConsumeSurfaceTest(Surface, false) && !IsDowned())
		{
			const std::uint64_t Seed = RollSeed(MasterSeed, ++InOutRollSeq);
			FSurfaceSaveResult Save = RollSurfaceSave(Seed, Surface, DexSaveBonus());
			Save.Roll.Seq = InOutRollSeq;
			FTurnRollEvent Event;
			Event.Kind = ETurnStartRollKind::SurfaceSave;
			Event.Roll = Save.Roll;
			Event.Surface = Surface;
			Event.HpBefore = Hp;
			Event.HpAfter = Hp;
			Event.bApplied = Save.bProne;
			Event.bSuccess = Save.bValid && !Save.bProne;
			Result.AddEvent(Event);
			if (Save.bProne)
			{
				Conditions.Apply(ECondition::Prone, EDurationUnit::Turns, KSurfaceProneDurationTurns);
			}
		}
		if (Info.bDealsDamage && !IsDowned())
		{
			const std::uint64_t Seed = RollSeed(MasterSeed, ++InOutRollSeq);
			FRollRecord Roll = RollSurfaceTick(Seed, Surface);
			Roll.Seq = InOutRollSeq;
			const FDamageResult Damage = ApplyDamage(Roll.Total, Info.DamageType, false);
			FTurnRollEvent Event;
			Event.Kind = ETurnStartRollKind::SurfaceTick;
			Event.Roll = Roll;
			Event.DamageType = Info.DamageType;
			Event.Surface = Surface;
			Event.Damage = Damage.AppliedDamage;
			Event.HpBefore = Damage.HpBefore;
			Event.HpAfter = Damage.HpAfter;
			Event.bApplied = Damage.AppliedDamage > 0 || Damage.bDeathFailureAdded;
			Event.bSuccess = Damage.bDeathFailureAdded;
			Result.AddEvent(Event);
		}
	}

	// ACT-02.5 — Downed e não estável: gasta o turno e rola 1 death save.
	if (IsDowned() && !Conditions.IsStable())
	{
		const std::uint64_t Seed = RollSeed(MasterSeed, ++InOutRollSeq);
		FRollRecord Roll = RollDeathSave(Seed);
		Roll.Seq = InOutRollSeq;
		const bool bSuccess = Roll.Outcome == ERollOutcome::Success;
		Conditions.AddDeathSave(bSuccess);
		FTurnRollEvent Event;
		Event.Kind = ETurnStartRollKind::DeathSave;
		Event.Roll = Roll;
		Event.HpBefore = Hp;
		Event.HpAfter = Hp;
		Event.bSuccess = bSuccess;
		Event.bApplied = true;
		Result.AddEvent(Event);
	}

	Result.HpAfter = Hp;
	Result.bDowned = IsDowned();
	Result.bDead = IsDead();
	Result.bTurnConsumed = IsDowned() || Conditions.Has(ECondition::Stunned);
	return Result;
}

FSurfaceEntryResult FCombatantState::EnterSurface(ESurface Surface, std::uint64_t MasterSeed,
	std::int32_t& InOutRollSeq) noexcept
{
	FSurfaceEntryResult Result;
	Result.Surface = Surface;
	if (Surface == ESurface::None || IsDead())
	{
		return Result;
	}

	const FSurfaceTurnStart Info = TurnStartForSurface(Surface);
	Result.bRemovesDips = Info.bRemovesDips;
	if (Info.bRemovesBurning && Conditions.Has(ECondition::Burning))
	{
		Conditions.Remove(ECondition::Burning);
		Result.bRemovedBurning = true;
	}
	if (Info.bRemovesDips)
	{
		ClearWeaponDip();
	}
	if (Info.bAppliesBurning && !IsDowned())
	{
		Conditions.Apply(ECondition::Burning, EDurationUnit::Turns, Info.BurningTurns);
		Result.bBurningApplied = true;
	}
	if (Info.bNeedsDexSave && !IsDowned()
		&& SurfaceTests.ConsumeSurfaceTest(Surface, false))
	{
		const std::uint64_t Seed = RollSeed(MasterSeed, ++InOutRollSeq);
		Result.Save = RollSurfaceSave(Seed, Surface, DexSaveBonus());
		Result.Save.Roll.Seq = InOutRollSeq;
		Result.bSaveTested = true;
		if (Result.Save.bProne)
		{
			Conditions.Apply(ECondition::Prone, EDurationUnit::Turns, KSurfaceProneDurationTurns);
			Result.bProne = true;
			// COND-01: cair durante o próprio turno encerra o turno imediatamente.
			Result.bTurnEndedByProne = true;
		}
	}
	return Result;
}

ERulesError FCombatantState::SpendAction(EActionResource Resource, std::int32_t Amount) noexcept
{
	if (IsDead() || Conditions.IsIncapacitated() || Conditions.Has(ECondition::Prone))
	{
		return ERulesError::InvalidTarget;
	}
	// COND-06 — curado/ajudado de Downed: só ação bônus até o fim da rodada.
	if (bBonusActionOnly && Resource != EActionResource::BonusAction)
	{
		return ERulesError::NoResource;
	}
	return Economy.Spend(Resource, Amount);
}

ERulesError FCombatantState::SpendStep(std::int32_t Tiles, bool bDifficultTerrain) noexcept
{
	if (IsDead() || Conditions.IsIncapacitated() || Conditions.HasZeroSpeed())
	{
		return ERulesError::NoMovement;
	}
	return Economy.SpendMovement(Tiles, bDifficultTerrain, Stats.MovementCostPercent());
}

ERulesError FCombatantState::Dash() noexcept
{
	if (IsDead() || Conditions.IsIncapacitated() || Conditions.Has(ECondition::Prone))
	{
		return ERulesError::InvalidTarget;
	}
	// COND-06 — curado/ajudado de Downed: só ação bônus até o fim da rodada.
	if (bBonusActionOnly)
	{
		return ERulesError::NoResource;
	}
	return Economy.Dash();
}

ERulesError FCombatantState::TryStandUp() noexcept
{
	if (IsDead() || Conditions.IsIncapacitated() || !Conditions.Has(ECondition::Prone))
	{
		return ERulesError::InvalidTarget;
	}
	return Economy.StandUp(Conditions);
}

void FCombatantState::EndTurn() noexcept
{
	Conditions.TickEndOfTurn();
	Economy.EndTurn();
	// COND-06 — "só ação bônus" dura até o fim da rodada (reset em TurnManager::EndCurrentTurn).
}

void FCombatantState::ApplyWeaponDip(EWeaponDip Dip, std::int32_t Turns) noexcept
{
	if (Dip == EWeaponDip::None || Turns <= 0)
	{
		ClearWeaponDip();
		return;
	}
	WeaponDip = Dip;
	WeaponDipTurns = Turns;
}

void FCombatantState::ClearWeaponDip() noexcept
{
	WeaponDip = EWeaponDip::None;
	WeaponDipTurns = 0;
}

} // namespace rulescore
