#pragma once

#include "RulesCore/rulescore_api.h"

#include <cstdint>

namespace rulescore
{

inline constexpr std::uint64_t KGamma = 0x9E3779B97F4A7C15ULL;
inline constexpr std::int32_t KMaxDicePerRoll = 16;

/** DICE-01 — finalizador SplitMix64 (toda a aritmética é mod 2^64). */
RULESCORE_API std::uint64_t Mix64(std::uint64_t Value) noexcept;

/** DICE-03 — seed da r-ésima rolagem do encontro (r começa em 1). */
RULESCORE_API std::uint64_t RollSeed(std::uint64_t MasterSeed, std::int32_t Seq) noexcept;

enum class EAdvantage : std::uint8_t
{
	None,
	Advantage,
	Disadvantage,
};

struct RULESCORE_API FRollRecord
{
	std::int32_t Seq = 0;
	std::uint64_t Seed = 0;
	std::int32_t Dice[KMaxDicePerRoll] = {};
	std::int32_t DieCount = 0;
	std::int32_t Kept = 0;
	std::int32_t Modifier = 0;
	std::int32_t Total = 0;
};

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
 * DICE-05/10 — rola Count dados de Sides na ordem escrita.
 * Vantagem/desvantagem rola 2d20 e mantém o maior/menor (dice guarda os 2).
 */
RULESCORE_API FRollRecord Roll(std::uint64_t Seed, std::int32_t Count, std::int32_t Sides,
	std::int32_t Modifier, EAdvantage Advantage) noexcept;

} // namespace rulescore
