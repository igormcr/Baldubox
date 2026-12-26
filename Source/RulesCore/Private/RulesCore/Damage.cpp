#include "RulesCore/Damage.h"

namespace rulescore
{

EDamageResponse FDamageProfile::Response(EDamageType Type) const noexcept
{
	switch (Type)
	{
	case EDamageType::Slashing: return Slashing;
	case EDamageType::Piercing: return Piercing;
	case EDamageType::Bludgeoning: return Bludgeoning;
	case EDamageType::Fire: return Fire;
	case EDamageType::Cold: return Cold;
	case EDamageType::Lightning: return Lightning;
	case EDamageType::Poison: return Poison;
	default: return EDamageResponse::Normal;
	}
}

std::int32_t ApplyDamageModifiers(std::int32_t Amount,
	const FDamageProfile& Profile, EDamageType Type) noexcept
{
	if (Amount <= 0)
	{
		return 0;
	}

	std::int32_t Result = Amount;
	switch (Profile.Response(Type))
	{
	case EDamageResponse::Immune:
		return 0;
	case EDamageResponse::Resistant:
		Result /= 2; // CONV-08: floor para positivos
		break;
	case EDamageResponse::Vulnerable:
		Result *= 2;
		break;
	case EDamageResponse::Normal:
		break;
	}

	// Imunidade não é cumulativa com resistência/vulnerabilidade (DMG-04).
	return Result > 0 ? Result : 0;
}

std::int32_t ApplyDamageToHp(std::int32_t& Hp, std::int32_t Damage) noexcept
{
	if (Damage <= 0)
	{
		return 0;
	}
	const std::int32_t Before = Hp > 0 ? Hp : 0;
	const std::int32_t After = Before - Damage > 0 ? Before - Damage : 0;
	Hp = After;
	return Before - After;
}

std::int32_t WoundedHpCap(std::int32_t MaxHp) noexcept
{
	return MaxHp / 2;
}

std::int32_t ApplyHealing(std::int32_t& Hp, std::int32_t MaxHp, std::int32_t Amount) noexcept
{
	if (Amount <= 0)
	{
		return 0;
	}
	// COND-07 é rastreado pelo chamador; ele limita MaxHp antes de chamar aqui.
	const std::int32_t Target = Hp + Amount < MaxHp ? Hp + Amount : MaxHp;
	const std::int32_t Healed = Target > Hp ? Target - Hp : 0;
	Hp = Target;
	return Healed;
}

FFallResult ResolveFall(std::int32_t HeightDm, std::int32_t MaxHp,
	const FDamageProfile& Profile) noexcept
{
	FFallResult Result;
	if (HeightDm < 40 || MaxHp <= 0)
	{
		return Result; // DMG-10: H < 40 dm → 0 dano e sem Caído
	}

	// ((HPmax + HPtemp) * (H - 40)) div 170 + 1; HPtemp = 0 no M0.
	Result.RawDamage = (MaxHp * (HeightDm - 40)) / 170 + 1;
	Result.FinalDamage = ApplyDamageModifiers(Result.RawDamage, Profile, EDamageType::Bludgeoning);

	// O limiar de Caído usa o dano bruto, não o mitigado (DMG-10).
	Result.bProne = (4 * Result.RawDamage) > MaxHp;
	return Result;
}

std::int32_t DownedDeathFailures(bool bCritical) noexcept
{
	return bCritical ? 2 : 1;
}

} // namespace rulescore
