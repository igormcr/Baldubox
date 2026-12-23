#pragma once

#include "RulesCore/Dice.h"
#include "RulesCore/rulescore_api.h"

#include <cstdint>

namespace rulescore
{

/** §12 — valores de `kind` e `outcome` no log. */
enum class ELogKind : std::uint8_t
{
	Initiative,
	Attack,
	Damage,
	Save,
	Check,
	Heal,
	DeathSave,
	Condition,
};

enum class ELogOutcome : std::uint8_t
{
	None,
	CritHit,
	Hit,
	Miss,
	AutoMiss,
	Success,
	Failure,
	Applied,
	Resisted,
	Vulnerable,
	Immune,
	Healed,
};

const char* ToString(ELogKind Kind) noexcept;
const char* ToString(ELogOutcome Outcome) noexcept;

/** §12 — 22 campos, todos presentes, ordem fixa, null quando não se aplica. */
struct RULESCORE_API FLogEntry
{
	std::int32_t Seq = 0;
	std::int32_t Round = 1;
	std::int32_t Turn = 0;
	const char* Actor = "";
	const char* Target = nullptr;
	ELogKind Kind = ELogKind::Check;
	const char* Ability = nullptr;
	std::uint64_t Seed = 0;
	const char* Expression = "";
	const FRollRecord* Roll = nullptr;
	std::int32_t TargetValue = 0;
	bool bHasTargetValue = false;
	ELogOutcome Outcome = ELogOutcome::None;
	std::int32_t Ref = 0;
	bool bHasRef = false;
	std::int32_t Damage = 0;
	bool bHasDamage = false;
	const char* DamageType = nullptr;
	std::int32_t HpBefore = 0;
	bool bHasHpBefore = false;
	std::int32_t HpAfter = 0;
	bool bHasHpAfter = false;
	const char* Conditions = "[]"; // JSON array serializado, ex.: ["+prone"]
	const char* Note = "";
};

/** Seta `entry.Roll` a partir de um FRollRecord e devolve a entrada. */
RULESCORE_API FLogEntry MakeLogEntry(const FRollRecord& Roll) noexcept;

/** JSON Lines, UTF-8, 1 objeto por rolagem, terminado por '\n'. */
RULESCORE_API void WriteJsonLine(const FLogEntry& Entry, char* Out, std::int32_t Capacity) noexcept;

/** Texto legível na forma do exemplo da spec. */
RULESCORE_API void WriteTextLine(const FLogEntry& Entry, char* Out, std::int32_t Capacity) noexcept;

} // namespace rulescore
