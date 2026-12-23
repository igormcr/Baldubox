#include "RulesCore/Encounter.h"

#include <algorithm>

namespace rulescore
{
namespace
{
constexpr std::int32_t KBaseSolo[12] = {
	100, 200, 400, 500, 1100, 1400, 1700, 2100, 2400, 2800, 3600, 4500
};

// ENC-02 — M(k) = round(k^0.9 * 1e6), congelado na spec para k = 1..6.
constexpr std::int32_t KMultiplier[6] = {
	1000000, 1866066, 2687875, 3482202, 4256700, 5015753
};
} // namespace

std::int32_t BaseSolo(std::int32_t Level) noexcept
{
	if (Level < 1 || Level > 12)
	{
		return 0;
	}
	return KBaseSolo[Level - 1];
}

std::int32_t FixedMultiplier(std::int32_t PlayerCount) noexcept
{
	if (PlayerCount < 1)
	{
		return 0;
	}
	return PlayerCount > KMaxPlayers ? KMultiplier[KMaxPlayers - 1] : KMultiplier[PlayerCount - 1];
}

std::int64_t EncounterBudget64(std::int32_t Level, std::int32_t PlayerCount) noexcept
{
	// ENC-04 — k limitado a 6 jogadores.
	const std::int32_t K = std::clamp(PlayerCount, 1, KMaxPlayers);
	return (static_cast<std::int64_t>(BaseSolo(Level)) * FixedMultiplier(K)) / 1000000;
}

std::int32_t EncounterBudget(std::int32_t Level, std::int32_t PlayerCount) noexcept
{
	return static_cast<std::int32_t>(EncounterBudget64(Level, PlayerCount));
}

std::int32_t ClampUnitCount(std::int32_t Count) noexcept
{
	if (Count <= 0)
	{
		return 0;
	}
	return std::min(Count, KMaxUnits);
}

void FEncounter::Open(std::int32_t InLevel, std::int32_t PlayerCount) noexcept
{
	Level = InLevel;
	OpenK = std::clamp(PlayerCount, 1, KMaxPlayers);
	FrozenBudgetXp = EncounterBudget64(Level, OpenK);
	bOpen = true;
}

std::int32_t FEncounter::ReinforcementXp(std::int32_t NewPlayerCount) const noexcept
{
	if (!bOpen)
	{
		return 0;
	}
	const std::int32_t Capped = std::clamp(NewPlayerCount, 1, KMaxPlayers);
	if (Capped <= OpenK)
	{
		return 0;
	}
	return static_cast<std::int32_t>(EncounterBudget64(Level, Capped) - FrozenBudgetXp);
}

bool FEncounter::AddLatePlayer(std::int32_t& OutReinforcementXp) noexcept
{
	OutReinforcementXp = 0;
	if (!bOpen || OpenK >= KMaxPlayers)
	{
		return false;
	}
	OutReinforcementXp = ReinforcementXp(OpenK + 1);
	OpenK += 1;
	// ENC-05: FrozenBudgetXp não é recalculado.
	return true;
}

bool FEncounter::IsCompositionValid(std::int32_t TotalXp, std::int32_t UnitCount) const noexcept
{
	return bOpen && TotalXp >= 0 && UnitCount >= 0
		&& TotalXp <= FrozenBudgetXp
		&& ClampUnitCount(UnitCount) == UnitCount;
}

std::int32_t FEncounter::LackeyCost(std::int32_t BaseXp) noexcept
{
	return (BaseXp * 50) / 100;
}

std::int32_t FEncounter::VeteranCost(std::int32_t BaseXp) noexcept
{
	return BaseXp * 2;
}

std::int32_t FEncounter::HpMultiplierCost(std::int32_t BaseXp, std::int32_t Steps) noexcept
{
	const std::int32_t CappedSteps = std::clamp(Steps, 0, 2);
	return (BaseXp * (100 + 25 * CappedSteps)) / 100;
}

} // namespace rulescore
