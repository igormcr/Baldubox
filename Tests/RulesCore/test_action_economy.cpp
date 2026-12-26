#include <RulesCore/ActionEconomy.h>

#include <catch2/catch_test_macros.hpp>

using namespace rulescore;

TEST_CASE("ACT-01: turn start grants 1 action, 1 bonus, 1 reaction and movement", "[actions]")
{
	FActionEconomy Economy;
	Economy.ResetTurn(6);

	REQUIRE(Economy.Available(EActionResource::Action) == 1);
	REQUIRE(Economy.Available(EActionResource::BonusAction) == 1);
	REQUIRE(Economy.Available(EActionResource::Reaction) == 1);
	REQUIRE(Economy.Available(EActionResource::Movement) == 6);
	REQUIRE(Economy.MaxMovement() == 6);
}

TEST_CASE("ACT-07: at most one bonus action per turn", "[actions]")
{
	FActionEconomy Economy;
	Economy.ResetTurn(6);

	REQUIRE(Economy.Spend(EActionResource::BonusAction) == ERulesError::None);
	REQUIRE(Economy.Available(EActionResource::BonusAction) == 0);
	REQUIRE(Economy.Spend(EActionResource::BonusAction) == ERulesError::NoResource);
	REQUIRE(Economy.Available(EActionResource::BonusAction) == 0);
}

TEST_CASE("ACT-03: one reaction between turn starts", "[actions]")
{
	FActionEconomy Economy;
	Economy.ResetTurn(6);

	REQUIRE(Economy.UseReaction());
	REQUIRE_FALSE(Economy.UseReaction());
	REQUIRE(Economy.Available(EActionResource::Reaction) == 0);

	Economy.ResetTurn(6);
	REQUIRE(Economy.UseReaction());
}

TEST_CASE("ACT-08/ACT-09: movement can be split and difficult terrain costs double", "[actions]")
{
	FActionEconomy Economy;
	Economy.ResetTurn(6);

	REQUIRE(Economy.SpendMovement(2) == ERulesError::None);
	REQUIRE(Economy.Available(EActionResource::Movement) == 4);
	REQUIRE(Economy.SpendMovement(2, true) == ERulesError::None);
	REQUIRE(Economy.Available(EActionResource::Movement) == 0);
	REQUIRE(Economy.SpendMovement(1) == ERulesError::NoMovement);
	REQUIRE(Economy.Available(EActionResource::Movement) == 0);
}

TEST_CASE("ACT-06b/ACT-06c: dash and disengage flags", "[actions]")
{
	FActionEconomy Economy;
	Economy.ResetTurn(6);
	Economy.SetDisengaged(true);
	REQUIRE(Economy.IsDisengaged());

	REQUIRE(Economy.Spend(EActionResource::Action) == ERulesError::None); // Correr
	Economy.GainMovement(6);
	REQUIRE(Economy.Available(EActionResource::Movement) == 12);

	Economy.ResetTurn(6);
	REQUIRE_FALSE(Economy.IsDisengaged());
}

TEST_CASE("ACT-11: standing up costs half of maximum speed", "[actions]")
{
	FActionEconomy Economy;
	Economy.ResetTurn(6);
	REQUIRE(Economy.StandUp() == ERulesError::None);
	REQUIRE(Economy.Available(EActionResource::Movement) == 3); // floor(6/2)

	Economy.ResetTurn(8);
	REQUIRE(Economy.StandUp() == ERulesError::None);
	REQUIRE(Economy.Available(EActionResource::Movement) == 4); // floor(8/2)

	// Sem movimento suficiente para metade do deslocamento: erro sem mutar.
	Economy.ResetTurn(6);
	REQUIRE(Economy.SpendMovement(4) == ERulesError::None); // restam 2
	REQUIRE(Economy.StandUp() == ERulesError::NoMovement);
	REQUIRE(Economy.Available(EActionResource::Movement) == 2);
}

TEST_CASE("ACT-12: action surge grants one action once per short rest", "[actions]")
{
	FActionEconomy Economy;
	Economy.ResetTurn(6);
	REQUIRE(Economy.GrantActionSurge() == ERulesError::None);
	REQUIRE(Economy.Available(EActionResource::Action) == 2);
	REQUIRE(Economy.GrantActionSurge() == ERulesError::NoResource);
	REQUIRE(Economy.Available(EActionResource::Action) == 2);

	Economy.ResetShortRest();
	REQUIRE(Economy.GrantActionSurge() == ERulesError::None);
	REQUIRE(Economy.Available(EActionResource::Action) == 3);
}

TEST_CASE("ACT-13: failed spends never mutate state", "[actions]")
{
	FActionEconomy Economy;
	Economy.ResetTurn(6);
	Economy.Spend(EActionResource::Action);
	Economy.SpendMovement(5);

	const int32_t Actions = Economy.Available(EActionResource::Action);
	const int32_t Movement = Economy.Available(EActionResource::Movement);

	REQUIRE(Economy.Spend(EActionResource::Action) == ERulesError::NoResource);
	REQUIRE(Economy.SpendMovement(4) == ERulesError::NoMovement);
	REQUIRE(Economy.Spend(EActionResource::BonusAction, 2) == ERulesError::NoResource);
	REQUIRE(Economy.Available(EActionResource::Action) == Actions);
	REQUIRE(Economy.Available(EActionResource::Movement) == Movement);
}

TEST_CASE("ACT-14: ready ends the turn and discards unused resources", "[actions]")
{
	FActionEconomy Economy;
	Economy.ResetTurn(6);
	Economy.Spend(EActionResource::BonusAction);
	Economy.EndTurn();

	REQUIRE(Economy.Available(EActionResource::Action) == 0);
	REQUIRE(Economy.Available(EActionResource::BonusAction) == 0);
	// ACT-03: a reação só é renovada no próximo início do próprio turno.
	REQUIRE(Economy.Available(EActionResource::Reaction) == 1);
	REQUIRE(Economy.Available(EActionResource::Movement) == 0);
}
