#pragma once

#include "RulesCore/rulescore_api.h"

#include <cstdint>

namespace rulescore
{

inline constexpr std::int32_t KMaxPlayers = 6;
inline constexpr std::int32_t KMaxUnits = 24;

/** ENC-01 — base_solo por nível (regra do projeto; coluna "mortal"). */
RULESCORE_API std::int32_t BaseSolo(std::int32_t Level) noexcept;

/** ENC-02/03 — orçamento(n,k) pela tabela fechada da spec. */
RULESCORE_API std::int32_t EncounterBudget(std::int32_t Level, std::int32_t PlayerCount) noexcept;
RULESCORE_API std::int64_t EncounterBudget64(std::int32_t Level, std::int32_t PlayerCount) noexcept;

/** ENC-04 — teto de 24 unidades: composição para no 24º e ignora a sobra. */
RULESCORE_API std::int32_t ClampUnitCount(std::int32_t Count) noexcept;

/** ENC-02 — M(k) em ponto fixo, para auditoria. */
RULESCORE_API std::int32_t FixedMultiplier(std::int32_t PlayerCount) noexcept;

class RULESCORE_API FEncounter
{
public:
	/** ENC-05 — congela k e o orçamento na abertura. */
	void Open(std::int32_t Level, std::int32_t PlayerCount) noexcept;

	bool IsOpen() const noexcept { return bOpen; }
	std::int32_t OpenLevel() const noexcept { return Level; }
	std::int32_t OpenPlayerCount() const noexcept { return OpenK; }
	std::int32_t FrozenBudget() const noexcept { return FrozenBudgetXp; }
	std::int64_t FrozenBudget64() const noexcept { return FrozenBudgetXp; }

	/** ENC-06 — XP extra para reforço anunciado quando novo jogador entra. */
	std::int32_t ReinforcementXp(std::int32_t NewPlayerCount) const noexcept;

	/** ENC-06 — um jogador entra depois: orçamento congelado não muda. */
	bool AddLatePlayer(std::int32_t& OutReinforcementXp) noexcept;

	/** ENC-07 — composição válida se Σ custos ≤ orçamento e unidades ≤ 24. */
	bool IsCompositionValid(std::int32_t TotalXp, std::int32_t UnitCount) const noexcept;

	/** ENC-09/10/11 — custos das alavancas (nunca escalar CA/DC). */
	static std::int32_t LackeyCost(std::int32_t BaseXp) noexcept;
	static std::int32_t VeteranCost(std::int32_t BaseXp) noexcept;
	static std::int32_t HpMultiplierCost(std::int32_t BaseXp, std::int32_t Steps) noexcept;

private:
	std::int32_t Level = 0;
	std::int32_t OpenK = 0;
	std::int64_t FrozenBudgetXp = 0;
	bool bOpen = false;
};

} // namespace rulescore
