#include "RulesCore/Conditions.h"

#include <algorithm>

namespace rulescore
{
namespace
{
constexpr std::int32_t Index(ECondition Condition) noexcept
{
	return static_cast<std::int32_t>(Condition);
}
} // namespace

void FConditions::Reset() noexcept
{
	for (FConditionState& State : States)
	{
		State = FConditionState{};
	}
	ResetDeathSaves();
}

bool FConditions::Apply(ECondition Condition, EDurationUnit Unit, std::int32_t Duration) noexcept
{
	const std::int32_t Idx = Index(Condition);
	if (Idx < 0 || Idx >= static_cast<std::int32_t>(ECondition::Count) || Duration <= 0)
	{
		return false;
	}
	States[Idx].Condition = Condition;
	States[Idx].Unit = Unit;
	States[Idx].Duration = Duration;
	States[Idx].bActive = true;

	// COND-06: Downed implica Caído (sem custo de movimento para levantar).
	if (Condition == ECondition::Downed)
	{
		Apply(ECondition::Prone, EDurationUnit::Turns, Duration);
	}
	// COND-01/03/04: ficar caído ou incapacitado quebra concentração.
	if (Condition == ECondition::Prone || Condition == ECondition::Stunned)
	{
		BreakConcentration();
	}
	return true;
}

bool FConditions::Remove(ECondition Condition) noexcept
{
	const std::int32_t Idx = Index(Condition);
	if (Idx < 0 || Idx >= static_cast<std::int32_t>(ECondition::Count))
	{
		return false;
	}
	const bool bWasActive = States[Idx].bActive;
	States[Idx] = FConditionState{};
	return bWasActive;
}

bool FConditions::Has(ECondition Condition) const noexcept
{
	const std::int32_t Idx = Index(Condition);
	return Idx >= 0 && Idx < static_cast<std::int32_t>(ECondition::Count) && States[Idx].bActive;
}

std::int32_t FConditions::Duration(ECondition Condition) const noexcept
{
	const std::int32_t Idx = Index(Condition);
	return Idx >= 0 && Idx < static_cast<std::int32_t>(ECondition::Count)
		? (States[Idx].bActive ? States[Idx].Duration : 0)
		: 0;
}

bool FConditions::IsIncapacitated() const noexcept
{
	return Has(ECondition::Stunned) || Has(ECondition::Downed);
}

bool FConditions::HasZeroSpeed() const noexcept
{
	return Has(ECondition::Restrained) || Has(ECondition::Stunned) || Has(ECondition::Prone);
}

bool FConditions::HasDisadvantageOnPhysicalSaves() const noexcept
{
	return Has(ECondition::Prone) || Has(ECondition::Restrained) || Has(ECondition::Stunned);
}

bool FConditions::IsAdvantageousTarget() const noexcept
{
	return Has(ECondition::Prone) || Has(ECondition::Restrained) || Has(ECondition::Stunned);
}

bool FConditions::HasDisadvantageOnAttacks() const noexcept
{
	return Has(ECondition::Restrained) || Has(ECondition::Stunned);
}

bool FConditions::BeginConcentration() noexcept
{
	if (IsIncapacitated())
	{
		return false;
	}
	// 1 efeito por vez: começar outra concentração encerra a anterior.
	Apply(ECondition::Concentrating, EDurationUnit::Rounds, 1);
	return true;
}

void FConditions::BreakConcentration() noexcept
{
	Remove(ECondition::Concentrating);
}

void FConditions::TickStartOfTurn() noexcept
{
	for (FConditionState& State : States)
	{
		if (!State.bActive || State.Unit != EDurationUnit::Turns)
		{
			continue;
		}
		// COND-01: Caído reduz a duração no tick (2 -> 1 -> 0).
		State.Duration -= 1;
		if (State.Duration <= 0)
		{
			State = FConditionState{};
		}
	}
}

void FConditions::TickEndOfTurn() noexcept
{
	for (FConditionState& State : States)
	{
		if (!State.bActive || State.Unit != EDurationUnit::Rounds)
		{
			continue;
		}
		State.Duration -= 1;
		if (State.Duration <= 0)
		{
			State = FConditionState{};
		}
	}
}

void FConditions::AdvanceTime(std::int64_t DeltaMs) noexcept
{
	for (FConditionState& State : States)
	{
		if (!State.bActive || State.Unit != EDurationUnit::Milliseconds)
		{
			continue;
		}
		State.Duration -= static_cast<std::int32_t>(std::min<std::int64_t>(DeltaMs, State.Duration));
		if (State.Duration <= 0)
		{
			State = FConditionState{};
		}
	}
}

void FConditions::ResetDeathSaves() noexcept
{
	DeathSuccessesCount = 0;
	DeathFailuresCount = 0;
	bStable = false;
}

void FConditions::AddDeathSave(bool bSuccess) noexcept
{
	if (bStable)
	{
		// Estável: não rola mais, mas 3 falhas mesmo estável = morto (COND-06).
		if (!bSuccess)
		{
			DeathFailuresCount += 1;
		}
		return;
	}

	if (bSuccess)
	{
		DeathSuccessesCount += 1;
		if (DeathSuccessesCount >= 3)
		{
			bStable = true;
		}
	}
	else
	{
		DeathFailuresCount += 1;
	}
}

std::int32_t ConcentrationDC(std::int32_t Damage) noexcept
{
	const std::int32_t Half = Damage > 0 ? Damage / 2 : 0;
	return std::max(10, Half);
}

} // namespace rulescore
