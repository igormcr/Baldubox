#pragma once

#include "RulesCore/rulescore_api.h"

#include <cstdint>

namespace rulescore
{

enum class ECondition : std::uint8_t
{
	Prone,
	Restrained,
	Stunned,
	Concentrating,
	Downed,
	Wounded,
	Burning,
	Count,
};

/** COND-08 — unidade de duração da condição. */
enum class EDurationUnit : std::uint8_t
{
	Turns,
	Rounds,
	Milliseconds,
	Permanent, // não expira por tick (ex.: Downed até cura/Help/morte)
};

struct RULESCORE_API FConditionState
{
	ECondition Condition = ECondition::Prone;
	EDurationUnit Unit = EDurationUnit::Turns;
	std::int32_t Duration = 0;
	bool bActive = false;
};

class RULESCORE_API FConditions
{
public:
	void Reset() noexcept;

	/** COND-08 — aplica (ou atualiza) condição; duração <= 0 nunca é aplicada. */
	bool Apply(ECondition Condition, EDurationUnit Unit, std::int32_t Duration) noexcept;
	bool Remove(ECondition Condition) noexcept;
	bool Has(ECondition Condition) const noexcept;
	std::int32_t Duration(ECondition Condition) const noexcept;

	/** COND-01/03 — incapacitado: sem ação, bônus ou reação. */
	bool IsIncapacitated() const noexcept;
	/** COND-02 — deslocamento 0. */
	bool HasZeroSpeed() const noexcept;
	/** COND-01/03 — desvantagem em salvaguardas de FOR/DES. */
	bool HasDisadvantageOnPhysicalSaves() const noexcept;
	/** COND-01/02/03 — ataques contra são com vantagem. */
	bool IsAdvantageousTarget() const noexcept;
	/** COND-02/03 — ataques feitos têm desvantagem. */
	bool HasDisadvantageOnAttacks() const noexcept;

	/** COND-04 — concentração: 1 efeito por vez. */
	bool BeginConcentration() noexcept;
	void BreakConcentration() noexcept;

	/** COND-08 — tick no início do turno do portador (ACT-02.3). */
	void TickStartOfTurn() noexcept;
	/** COND-08 — tick no fim do turno do portador (ACT-04). */
	void TickEndOfTurn() noexcept;
	/** COND-07/08 — tempo real é injetado pelo runtime (ms), nunca lido do relógio. */
	void AdvanceTime(std::int64_t DeltaMs) noexcept;

	/** COND-06 — progresso de death saves. */
	void ResetDeathSaves() noexcept;
	bool IsStable() const noexcept { return bStable; }
	bool IsDead() const noexcept { return DeathFailuresCount >= 3; }
	std::int32_t DeathSuccesses() const noexcept { return DeathSuccessesCount; }
	std::int32_t DeathFailures() const noexcept { return DeathFailuresCount; }

	/** DICE-09 — contabiliza 1 sucesso ou 1 falha; 20 natural não recupera HP. */
	void AddDeathSave(bool bSuccess) noexcept;

private:
	FConditionState States[static_cast<std::int32_t>(ECondition::Count)];
	std::int32_t DeathSuccessesCount = 0;
	std::int32_t DeathFailuresCount = 0;
	bool bStable = false;
};

/** COND-04 — CD de concentração = max(10, floor(dano/2)). */
RULESCORE_API std::int32_t ConcentrationDC(std::int32_t Damage) noexcept;

} // namespace rulescore
