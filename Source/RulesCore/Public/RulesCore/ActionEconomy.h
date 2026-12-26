#pragma once

#include "RulesCore/rulescore_api.h"

#include <cstdint>

namespace rulescore
{

class FConditions;

/** Custo de entrada em Tiles com terreno dificil (x2) e sobrecarga em percentual (100/150/300).
 *  Arredonda para cima para que nenhum passo fique mais barato que o normal. */
RULESCORE_API std::int32_t MovementCostForTiles(std::int32_t Tiles, bool bDifficultTerrain,
	std::int32_t CostPercent = 100) noexcept;

enum class EActionResource : std::uint8_t
{
	Action,
	BonusAction,
	Reaction,
	Movement,
};

/** ACT-13 — erros não mutam estado. */
enum class ERulesError : std::uint8_t
{
	None,
	NoResource,
	NoMovement,
	TooHeavy,
	InvalidTarget,
	// Erros do runtime de habilidades (Abilities): nunca mutam estado.
	OutOfRange,
	NotYourTurn,
	NoUse,
	WrongWeapon,
	NoLineOfSight,
	RequiresLevel,
};

class RULESCORE_API FActionEconomy
{
public:
	/** ACT-01/02/03 — início do turno: 1 ação, 1 bônus, 1 reação, movimento = deslocamento. */
	void ResetTurn(std::int32_t SpeedTiles) noexcept;

	/** ACT-14 — "Pronto": recursos não usados são perdidos. */
	void EndTurn() noexcept;

	std::int32_t Available(EActionResource Resource) const noexcept;
	std::int32_t MaxMovement() const noexcept { return MaxMovementTiles; }
	bool CanSpend(EActionResource Resource, std::int32_t Amount = 1) const noexcept;

	/** ACT-01/07/13 — gasta ação/bônus/reação; falha sem mutar se não houver recurso. */
	ERulesError Spend(EActionResource Resource, std::int32_t Amount = 1) noexcept;

	/** ACT-08/09/13 — 1 por tile (2 em terreno difícil), multiplicado por CostPercent (sobrecarga);
	 *  falha sem mutar se não houver movimento. */
	ERulesError SpendMovement(std::int32_t Tiles, bool bDifficultTerrain = false,
		std::int32_t CostPercent = 100) noexcept;

	/** ACT-06b — Correr: movimento extra igual ao deslocamento deste turno. */
	void GainMovement(std::int32_t ExtraTiles) noexcept;

	/** ACT-06b — Dash (Correr): gasta a ação e ganha movimento extra igual ao deslocamento máximo. */
	ERulesError Dash() noexcept;

	/** ACT-11 — levantar custa floor(deslocamento máximo / 2); não mexe em condições. */
	ERulesError StandUp() noexcept;

	/** ACT-11 — levantar exige Caído (e não Downed) e remove Caído só após pagar o custo. */
	ERulesError StandUp(FConditions& Conditions) noexcept;

	/** ACT-12 — Action Surge: +1 ação, 1× por descanso curto/longo. */
	ERulesError GrantActionSurge() noexcept;
	void ResetShortRest() noexcept;

	/** ACT-03/10 — consome a reação no gatilho. */
	bool UseReaction() noexcept;

	/** ACT-06c — Desengajar: sinalização para a resolução de ataque de oportunidade. */
	void SetDisengaged(bool bDisengaged) noexcept { bDisengagedFlag = bDisengaged; }
	bool IsDisengaged() const noexcept { return bDisengagedFlag; }

private:
	std::int32_t Actions = 0;
	std::int32_t BonusActions = 0;
	std::int32_t Reactions = 0;
	std::int32_t MovementTiles = 0;
	std::int32_t MaxMovementTiles = 0;
	std::int32_t SurgesUsed = 0;
	bool bDisengagedFlag = false;
};

} // namespace rulescore
