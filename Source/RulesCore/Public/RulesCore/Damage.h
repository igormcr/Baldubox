#pragma once

#include "RulesCore/Conditions.h"
#include "RulesCore/Dice.h"
#include "RulesCore/rulescore_api.h"

#include <cstdint>

namespace rulescore
{

/** DMG-01 — tipos do M0. */
enum class EDamageType : std::uint8_t
{
	Slashing,
	Piercing,
	Bludgeoning,
	Fire,
	Cold,
	Lightning,
	Poison,
};

enum class EDamageResponse : std::uint8_t
{
	Immune,
	Resistant,
	Vulnerable,
	Normal,
};

struct RULESCORE_API FDamageProfile
{
	EDamageResponse Slashing = EDamageResponse::Normal;
	EDamageResponse Piercing = EDamageResponse::Normal;
	EDamageResponse Bludgeoning = EDamageResponse::Normal;
	EDamageResponse Fire = EDamageResponse::Normal;
	EDamageResponse Cold = EDamageResponse::Normal;
	EDamageResponse Lightning = EDamageResponse::Normal;
	EDamageResponse Poison = EDamageResponse::Normal;

	EDamageResponse Response(EDamageType Type) const noexcept;
};

struct RULESCORE_API FFallResult
{
	std::int32_t RawDamage = 0;
	std::int32_t FinalDamage = 0;
	bool bProne = false;
};

/** DMG-02/03/04 — imunidade → resistência (floor/2) → vulnerabilidade (×2). */
RULESCORE_API std::int32_t ApplyDamageModifiers(std::int32_t Amount,
	const FDamageProfile& Profile, EDamageType Type) noexcept;

/** DMG-04/09 — aplica em HP (mínimo 0) e devolve o dano realmente sofrido. */
RULESCORE_API std::int32_t ApplyDamageToHp(std::int32_t& Hp, std::int32_t Damage) noexcept;

/** DMG-09 — cura limitada ao HP máximo (ou teto de COND-07). */
RULESCORE_API std::int32_t ApplyHealing(std::int32_t& Hp, std::int32_t MaxHp, std::int32_t Amount) noexcept;

/** DMG-10/11 — queda por altura em dm (H < 40 → 0 e sem Caído). */
RULESCORE_API FFallResult ResolveFall(std::int32_t HeightDm, std::int32_t MaxHp,
	const FDamageProfile& Profile) noexcept;

/** COND-07 — teto de cura de quem está Ferido. */
RULESCORE_API std::int32_t WoundedHpCap(std::int32_t MaxHp) noexcept;

/** DMG-06 + COND-06 — dano recebido Downed: +1 falha, crítico = +2. */
RULESCORE_API std::int32_t DownedDeathFailures(bool bCritical) noexcept;

} // namespace rulescore
