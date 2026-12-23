#pragma once

#include "RulesCore/Dice.h"
#include "RulesCore/rulescore_api.h"

#include <cstdint>

namespace rulescore
{

enum class EAttribute : std::uint8_t
{
	Strength,
	Dexterity,
	Constitution,
	Intelligence,
	Wisdom,
	Charisma,
	Count,
};

/** CONV-06 — floor((score - 10) / 2), inclusive para valores ímpares negativos. */
RULESCORE_API std::int32_t AbilityModifier(std::int32_t Score) noexcept;

/** CONV-07 — níveis 1-4: +2 · 5-8: +3 · 9-12: +4 (fora da faixa, limita a +4). */
RULESCORE_API std::int32_t ProficiencyBonus(std::int32_t Level) noexcept;

/** ATTR-02/03 — mod + proficiência quando proficiente. */
RULESCORE_API std::int32_t SavingThrowBonus(std::int32_t Score, std::int32_t Level, bool bProficient) noexcept;
RULESCORE_API std::int32_t SkillBonus(std::int32_t Score, std::int32_t Level, bool bProficient) noexcept;

/** ATTR-04 — 10 + bônus de Percepção. */
RULESCORE_API std::int32_t PassivePerception(std::int32_t WisdomScore, std::int32_t Level, bool bProficient) noexcept;

struct RULESCORE_API FAttributeSet
{
	std::int32_t Scores[static_cast<std::int32_t>(EAttribute::Count)] = { 10, 10, 10, 10, 10, 10 };

	void Set(EAttribute Attribute, std::int32_t Score) noexcept;
	std::int32_t Get(EAttribute Attribute) const noexcept;
	std::int32_t Modifier(EAttribute Attribute) const noexcept;
};

/** ATTR-05 — iniciativa é d20 + mod DES, sem crítico/falha automáticos (DICE-08). */
RULESCORE_API FRollRecord RollInitiative(std::uint64_t Seed, std::int32_t DexModifier) noexcept;

/** ATTR-06 — 1) maior mod DES · 2) maior rolada bruta · 3) jogador · 4) menor id. */
struct RULESCORE_API FInitiativeEntry
{
	std::int32_t DexModifier = 0;
	std::int32_t RawRoll = 0;
	bool bPlayer = false;
	std::int32_t EntityId = 0;
};

/** Retorna true se A vem antes de B (ordenável por std::sort). */
RULESCORE_API bool InitiativeComesAfter(const FInitiativeEntry& A, const FInitiativeEntry& B) noexcept;

enum class EContestResult : std::uint8_t
{
	AttackerWins,
	DefenderWins,
};

/** ATTR-07 — maior total vence; empate mantém o status quo (defensor vence). */
RULESCORE_API EContestResult ResolveContest(std::int32_t AttackTotal, std::int32_t DefenseTotal) noexcept;

} // namespace rulescore
