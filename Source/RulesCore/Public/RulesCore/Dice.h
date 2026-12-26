#pragma once

#include "RulesCore/rulescore_api.h"

#include <cstdint>

namespace rulescore
{

inline constexpr std::uint64_t KGamma = 0x9E3779B97F4A7C15ULL;
inline constexpr std::int32_t KMaxDicePerRoll = 16;
inline constexpr std::int32_t KMaxExpressionLength = 32;

enum class EAdvantage : std::uint8_t
{
	None,
	Advantage,
	Disadvantage,
};

/** Subconjunto de `outcome` da spec (§12) usado pelo RulesCore. */
enum class ERollOutcome : std::uint8_t
{
	None,
	CritHit,
	Hit,
	Miss,
	AutoMiss,
	Success,
	Failure,
};

struct RULESCORE_API FRollRecord
{
	std::int32_t Seq = 0;
	std::uint64_t Seed = 0;
	char Expression[KMaxExpressionLength] = {};
	std::int32_t Dice[KMaxDicePerRoll] = {};
	std::int32_t Kept[KMaxDicePerRoll] = {};
	std::int32_t DieCount = 0;
	std::int32_t KeptCount = 0;
	std::int32_t KeptSum = 0;
	std::int32_t Modifier = 0;
	std::int32_t Total = 0;
	ERollOutcome Outcome = ERollOutcome::None;
};

/** DICE-01 — finalizador SplitMix64 (toda a aritmética é mod 2^64). */
RULESCORE_API std::uint64_t Mix64(std::uint64_t Value) noexcept;

/** DICE-03 — seed da r-ésima rolagem do encontro (r começa em 1). */
RULESCORE_API std::uint64_t RollSeed(std::uint64_t MasterSeed, std::int32_t Seq) noexcept;

/** DICE-05 — vantagem e desvantagem se cancelam; fontes nao acumulam. */
RULESCORE_API EAdvantage ResolveAdvantage(bool bHasAdvantage, bool bHasDisadvantage) noexcept;

class RULESCORE_API FDiceStream
{
public:
	explicit FDiceStream(std::uint64_t Seed) noexcept : State(Seed) {}

	/** DICE-02 — state += G; retorna mix(state). */
	std::uint64_t Next() noexcept
	{
		State += KGamma;
		return Mix64(State);
	}

	/** DICE-04 — dN sem viés por rejeição (N em [2, 255]). */
	std::int32_t Die(std::int32_t Sides) noexcept;

private:
	std::uint64_t State;
};

/**
 * DICE-10 — rola Count dados de Sides na ordem escrita.
 * DICE-05 — vantagem/desvantagem rola 2d20 e guarda os 2 em Dice, mantendo 1 em Kept.
 */
RULESCORE_API FRollRecord Roll(std::uint64_t Seed, std::int32_t Count, std::int32_t Sides,
	std::int32_t Modifier, EAdvantage Advantage) noexcept;

/** DICE-06/07 — ataque: 20 natural no dado mantido é crítico; 1 natural é erro automático. */
RULESCORE_API FRollRecord RollAttack(std::uint64_t Seed, std::int32_t Modifier,
	std::int32_t TargetAC, EAdvantage Advantage) noexcept;

/** DICE-08 — teste/salvaguarda: sem sucesso/falha automáticos por 1 ou 20 naturais. */
RULESCORE_API FRollRecord RollCheck(std::uint64_t Seed, std::int32_t Modifier,
	std::int32_t DC, EAdvantage Advantage) noexcept;

/** DICE-09 — death save: d20 sem modificadores; >=10 sucesso, <=9 falha, 1 falha, 20 sucesso. */
RULESCORE_API FRollRecord RollDeathSave(std::uint64_t Seed) noexcept;

} // namespace rulescore
