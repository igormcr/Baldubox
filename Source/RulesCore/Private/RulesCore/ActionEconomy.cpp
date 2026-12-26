#include "RulesCore/ActionEconomy.h"

#include "RulesCore/Conditions.h"

namespace rulescore
{

std::int32_t MovementCostForTiles(std::int32_t Tiles, bool bDifficultTerrain,
	std::int32_t CostPercent) noexcept
{
	if (Tiles <= 0)
	{
		return 0;
	}
	const std::int32_t Percent = CostPercent > 0 ? CostPercent : 100;
	const std::int64_t Base = static_cast<std::int64_t>(Tiles) * (bDifficultTerrain ? 2 : 1) * Percent;
	return static_cast<std::int32_t>((Base + 99) / 100);
}

void FActionEconomy::ResetTurn(std::int32_t SpeedTiles) noexcept
{
	MaxMovementTiles = SpeedTiles > 0 ? SpeedTiles : 0;
	MovementTiles = MaxMovementTiles;
	Actions = 1;
	BonusActions = 1;
	Reactions = 1;
	bDisengagedFlag = false;
}

void FActionEconomy::EndTurn() noexcept
{
	Actions = 0;
	BonusActions = 0;
	// ACT-03: a reação dura entre dois inícios do próprio turno; não é descartada no fim do turno.
	MovementTiles = 0;
	bDisengagedFlag = false;
}

std::int32_t FActionEconomy::Available(EActionResource Resource) const noexcept
{
	switch (Resource)
	{
	case EActionResource::Action: return Actions;
	case EActionResource::BonusAction: return BonusActions;
	case EActionResource::Reaction: return Reactions;
	case EActionResource::Movement: return MovementTiles;
	default: return 0;
	}
}

bool FActionEconomy::CanSpend(EActionResource Resource, std::int32_t Amount) const noexcept
{
	return Amount > 0 && Available(Resource) >= Amount;
}

ERulesError FActionEconomy::Spend(EActionResource Resource, std::int32_t Amount) noexcept
{
	if (Amount <= 0)
	{
		return ERulesError::InvalidTarget;
	}
	if (Resource == EActionResource::Movement)
	{
		return SpendMovement(Amount);
	}
	if (!CanSpend(Resource, Amount))
	{
		return ERulesError::NoResource;
	}

	switch (Resource)
	{
	case EActionResource::Action: Actions -= Amount; break;
	case EActionResource::BonusAction: BonusActions -= Amount; break;
	case EActionResource::Reaction: Reactions -= Amount; break;
	default: return ERulesError::InvalidTarget;
	}
	return ERulesError::None;
}

ERulesError FActionEconomy::SpendMovement(std::int32_t Tiles, bool bDifficultTerrain,
	std::int32_t CostPercent) noexcept
{
	if (Tiles <= 0)
	{
		return ERulesError::InvalidTarget;
	}
	const std::int32_t Cost = MovementCostForTiles(Tiles, bDifficultTerrain, CostPercent);
	if (MovementTiles < Cost)
	{
		return ERulesError::NoMovement;
	}
	MovementTiles -= Cost;
	return ERulesError::None;
}

void FActionEconomy::GainMovement(std::int32_t ExtraTiles) noexcept
{
	if (ExtraTiles > 0)
	{
		MovementTiles += ExtraTiles;
	}
}

ERulesError FActionEconomy::Dash() noexcept
{
	if (!CanSpend(EActionResource::Action))
	{
		return ERulesError::NoResource;
	}
	Actions -= 1;
	GainMovement(MaxMovementTiles);
	return ERulesError::None;
}

ERulesError FActionEconomy::StandUp() noexcept
{
	const std::int32_t Cost = MaxMovementTiles / 2; // CONV-08: floor
	if (MovementTiles < Cost)
	{
		return ERulesError::NoMovement;
	}
	MovementTiles -= Cost;
	return ERulesError::None;
}

ERulesError FActionEconomy::StandUp(FConditions& Conditions) noexcept
{
	// COND-06: Downed implica Caído, mas não se levanta gastando movimento.
	if (Conditions.Has(ECondition::Downed) || !Conditions.Has(ECondition::Prone))
	{
		return ERulesError::InvalidTarget;
	}
	const ERulesError Error = StandUp();
	if (Error == ERulesError::None)
	{
		Conditions.Remove(ECondition::Prone);
	}
	return Error;
}

ERulesError FActionEconomy::GrantActionSurge() noexcept
{
	if (SurgesUsed > 0)
	{
		return ERulesError::NoResource;
	}
	SurgesUsed = 1;
	Actions += 1;
	return ERulesError::None;
}

void FActionEconomy::ResetShortRest() noexcept
{
	SurgesUsed = 0;
}

bool FActionEconomy::UseReaction() noexcept
{
	return Spend(EActionResource::Reaction) == ERulesError::None;
}

} // namespace rulescore
