#include "RulesCore/Movement.h"

namespace rulescore
{

std::int32_t BaseSpeedDm(ESpeedTier Tier) noexcept
{
	switch (Tier)
	{
	case ESpeedTier::Slow: return KSlowSpeedDm;
	case ESpeedTier::Fast: return KFastSpeedDm;
	default: return KNormalSpeedDm;
	}
}

ESpeedTier SpeedTierForSpecies(ESpecies Species) noexcept
{
	switch (Species)
	{
	case ESpecies::Dwarf:
	case ESpecies::Halfling:
	case ESpecies::Gnome:
		return ESpeedTier::Slow;
	case ESpecies::WoodElf: // Wood Elf e Wood Half-Elf: 10,5 m em BG3
	case ESpecies::WoodHalfElf:
		return ESpeedTier::Fast;
	default:
		return ESpeedTier::Normal;
	}
}

std::int32_t BaseSpeedDmForSpecies(ESpecies Species) noexcept
{
	return BaseSpeedDm(SpeedTierForSpecies(Species));
}

std::int32_t CarryingCapacityKg(std::int32_t StrengthScore) noexcept
{
	// BG3: (40 + 10 x FOR) kg.
	const std::int32_t Strength = StrengthScore > 0 ? StrengthScore : 0;
	return 40 + 10 * Strength;
}

EEncumbrance EncumbranceForWeight(std::int32_t StrengthScore, float WeightKg) noexcept
{
	if (WeightKg <= 0.0f)
	{
		return EEncumbrance::None;
	}
	const float Capacity = static_cast<float>(CarryingCapacityKg(StrengthScore));
	if (WeightKg > Capacity * (14.0f / 15.0f)) // > 93,33%
	{
		return EEncumbrance::HeavilyEncumbered;
	}
	if (WeightKg > Capacity * 0.8f) // > 80%
	{
		return EEncumbrance::Encumbered;
	}
	return EEncumbrance::None;
}

std::int32_t MovementCostPercent(EEncumbrance Encumbrance) noexcept
{
	switch (Encumbrance)
	{
	case EEncumbrance::Encumbered: return 150;
	case EEncumbrance::HeavilyEncumbered: return 300;
	default: return 100;
	}
}

bool FCharacterStats::IsSaveProficient(EAttribute Attribute) const noexcept
{
	const std::uint32_t Bit = 1u << static_cast<std::uint32_t>(Attribute);
	return (SaveProficientMask & Bit) != 0;
}

void FCharacterStats::SetSaveProficient(EAttribute Attribute, bool bProficient) noexcept
{
	const std::uint32_t Bit = 1u << static_cast<std::uint32_t>(Attribute);
	SaveProficientMask = bProficient ? (SaveProficientMask | Bit) : (SaveProficientMask & ~Bit);
}

bool FCharacterStats::IsSkillProficient(ESkill Skill) const noexcept
{
	const std::uint32_t Bit = 1u << static_cast<std::uint32_t>(Skill);
	return (SkillProficientMask & Bit) != 0;
}

void FCharacterStats::SetSkillProficient(ESkill Skill, bool bProficient) noexcept
{
	const std::uint32_t Bit = 1u << static_cast<std::uint32_t>(Skill);
	SkillProficientMask = bProficient ? (SkillProficientMask | Bit) : (SkillProficientMask & ~Bit);
}

std::int32_t FCharacterStats::SavingThrowBonusFor(EAttribute Attribute) const noexcept
{
	return SavingThrowBonus(Attributes.Get(Attribute), Level, IsSaveProficient(Attribute));
}

std::int32_t FCharacterStats::SkillBonusFor(ESkill Skill) const noexcept
{
	EAttribute Attribute = EAttribute::Strength;
	switch (Skill)
	{
	case ESkill::Athletics: Attribute = EAttribute::Strength; break;
	case ESkill::Acrobatics:
	case ESkill::Stealth: Attribute = EAttribute::Dexterity; break;
	case ESkill::Perception:
	case ESkill::Survival: Attribute = EAttribute::Wisdom; break;
	default: break;
	}
	return SkillBonus(Attributes.Get(Attribute), Level, IsSkillProficient(Skill));
}

std::int32_t FCharacterStats::MovementSpeedDm() const noexcept
{
	std::int32_t Speed = BaseSpeedDmForSpecies(Species);

	// Bonus aditivos de buffs/itens (nunca multiplicam).
	Speed += Movement.LongstriderDm;
	Speed += Movement.MobileFeatDm;
	Speed += Movement.HasteDm;

	// Fast Movement (Barbaro): suspenso com armadura pesada.
	if (bFastMovementFeature && Armor != EArmorCategory::Heavy)
	{
		Speed += KFastMovementBonusDm;
	}
	// Unarmored Movement (Monge): suspenso com armadura ou escudo.
	if (bUnarmoredMovementFeature && Armor == EArmorCategory::None && !bHasShield)
	{
		Speed += KUnarmoredMovementBonusDm;
	}

	// DES nao entra aqui (regra 5e/BG3); armadura pesada nao tem penalidade de FOR em BG3.
	return Speed > 0 ? Speed : 0;
}

std::int32_t FCharacterStats::CarryingCapacityKg() const noexcept
{
	return rulescore::CarryingCapacityKg(Attributes.Get(EAttribute::Strength));
}

EEncumbrance FCharacterStats::Encumbrance() const noexcept
{
	return EncumbranceForWeight(Attributes.Get(EAttribute::Strength), CarriedWeightKg);
}

std::int32_t FCharacterStats::MovementCostPercent() const noexcept
{
	return rulescore::MovementCostPercent(Encumbrance());
}

} // namespace rulescore
