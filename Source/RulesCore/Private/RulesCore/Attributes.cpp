#include "RulesCore/Attributes.h"

namespace rulescore
{

std::int32_t AbilityModifier(std::int32_t Score) noexcept
{
	const std::int32_t Difference = Score - 10;
	// Divisão inteira em C++ trunca para zero; o spec pede floor (CONV-08).
	if (Difference >= 0)
	{
		return Difference / 2;
	}
	return -((-Difference + 1) / 2);
}

std::int32_t ProficiencyBonus(std::int32_t Level) noexcept
{
	if (Level <= 4)
	{
		return 2;
	}
	if (Level <= 8)
	{
		return 3;
	}
	return 4;
}

std::int32_t SavingThrowBonus(std::int32_t Score, std::int32_t Level, bool bProficient) noexcept
{
	return AbilityModifier(Score) + (bProficient ? ProficiencyBonus(Level) : 0);
}

std::int32_t SkillBonus(std::int32_t Score, std::int32_t Level, bool bProficient) noexcept
{
	return AbilityModifier(Score) + (bProficient ? ProficiencyBonus(Level) : 0);
}

std::int32_t PassivePerception(std::int32_t WisdomScore, std::int32_t Level, bool bProficient) noexcept
{
	return 10 + SkillBonus(WisdomScore, Level, bProficient);
}

void FAttributeSet::Set(EAttribute Attribute, std::int32_t Score) noexcept
{
	const std::int32_t Index = static_cast<std::int32_t>(Attribute);
	if (Index >= 0 && Index < static_cast<std::int32_t>(EAttribute::Count))
	{
		Scores[Index] = Score;
	}
}

std::int32_t FAttributeSet::Get(EAttribute Attribute) const noexcept
{
	const std::int32_t Index = static_cast<std::int32_t>(Attribute);
	return Index >= 0 && Index < static_cast<std::int32_t>(EAttribute::Count) ? Scores[Index] : 10;
}

std::int32_t FAttributeSet::Modifier(EAttribute Attribute) const noexcept
{
	return AbilityModifier(Get(Attribute));
}

FRollRecord RollInitiative(std::uint64_t Seed, std::int32_t DexModifier) noexcept
{
	return Roll(Seed, 1, 20, DexModifier, EAdvantage::None);
}

bool InitiativeComesAfter(const FInitiativeEntry& A, const FInitiativeEntry& B) noexcept
{
	if (A.DexModifier != B.DexModifier)
	{
		return A.DexModifier > B.DexModifier;
	}
	if (A.RawRoll != B.RawRoll)
	{
		return A.RawRoll > B.RawRoll;
	}
	if (A.bPlayer != B.bPlayer)
	{
		return A.bPlayer;
	}
	return A.EntityId < B.EntityId;
}

EContestResult ResolveContest(std::int32_t AttackTotal, std::int32_t DefenseTotal) noexcept
{
	return AttackTotal > DefenseTotal ? EContestResult::AttackerWins : EContestResult::DefenderWins;
}

} // namespace rulescore
