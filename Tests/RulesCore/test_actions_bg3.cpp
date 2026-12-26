#include <RulesCore/ActionsBg3.h>
#include <RulesCore/Abilities.h>
#include <RulesCore/Conditions.h>

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <cstring>

using namespace rulescore;

namespace
{
constexpr std::uint64_t KTestMaster = 0xE220A8397B1DCDAFULL;

FCharacterStats GoblinStats(std::int32_t Dex = 14)
{
	FCharacterStats Stats;
	Stats.Level = 1;
	Stats.Species = ESpecies::Human;
	Stats.Attributes.Set(EAttribute::Strength, 8);
	Stats.Attributes.Set(EAttribute::Dexterity, Dex);
	Stats.Attributes.Set(EAttribute::Constitution, 10);
	Stats.Attributes.Set(EAttribute::Intelligence, 10);
	Stats.Attributes.Set(EAttribute::Wisdom, 8);
	Stats.Attributes.Set(EAttribute::Charisma, 8);
	return Stats;
}

FCharacterStats HobgoblinStats()
{
	FCharacterStats Stats;
	Stats.Level = 1;
	Stats.Species = ESpecies::Human;
	Stats.Attributes.Set(EAttribute::Strength, 13);
	Stats.Attributes.Set(EAttribute::Dexterity, 12);
	Stats.Attributes.Set(EAttribute::Constitution, 12);
	Stats.Attributes.Set(EAttribute::Intelligence, 10);
	Stats.Attributes.Set(EAttribute::Wisdom, 10);
	Stats.Attributes.Set(EAttribute::Charisma, 9);
	return Stats;
}

FCharacterStats BugbearStats()
{
	FCharacterStats Stats;
	Stats.Level = 1;
	Stats.Species = ESpecies::Human;
	Stats.Attributes.Set(EAttribute::Strength, 15);
	Stats.Attributes.Set(EAttribute::Dexterity, 14);
	Stats.Attributes.Set(EAttribute::Constitution, 13);
	Stats.Attributes.Set(EAttribute::Intelligence, 8);
	Stats.Attributes.Set(EAttribute::Wisdom, 11);
	Stats.Attributes.Set(EAttribute::Charisma, 9);
	return Stats;
}

FCharacterStats WolfStats()
{
	FCharacterStats Stats;
	Stats.Level = 1;
	Stats.Species = ESpecies::Human;
	Stats.Attributes.Set(EAttribute::Strength, 12);
	Stats.Attributes.Set(EAttribute::Dexterity, 15);
	Stats.Attributes.Set(EAttribute::Constitution, 12);
	Stats.Attributes.Set(EAttribute::Intelligence, 3);
	Stats.Attributes.Set(EAttribute::Wisdom, 12);
	Stats.Attributes.Set(EAttribute::Charisma, 6);
	return Stats;
}

FCharacterStats WithStrength(FCharacterStats Stats, std::int32_t Strength)
{
	Stats.Attributes.Set(EAttribute::Strength, Strength);
	return Stats;
}

FCharacterStats WithDexterity(FCharacterStats Stats, std::int32_t Dexterity)
{
	Stats.Attributes.Set(EAttribute::Dexterity, Dexterity);
	return Stats;
}

void AdvanceTo(FCombatTurnManager& Turn, FSurfaceLayer& Layer, std::int32_t EntityId)
{
	for (std::int32_t Step = 0; Step < 64; ++Step)
	{
		const FCombatantSlot* Current = Turn.CurrentSlot();
		if (Current != nullptr && Current->EntityId == EntityId)
		{
			return;
		}
		REQUIRE(Turn.EndCurrentTurn(&Layer));
	}
	FAIL("ator nao chegou ao turno");
}

template <typename Predicate>
std::uint64_t FindMaster(Predicate Pred)
{
	for (std::uint64_t Master = 1; Master < 200000; ++Master)
	{
		if (Pred(Master))
		{
			return Master;
		}
	}
	return 0;
}

void SetACAndWeight(FCombatTurnManager& Turn, std::int32_t EntityId, std::int32_t AC, std::int32_t WeightGrams)
{
	FCombatantSlot* Slot = Turn.FindSlot(EntityId);
	REQUIRE(Slot != nullptr);
	Slot->State.ArmorClass = AC;
	Slot->State.WeightGrams = WeightGrams;
}
} // namespace

TEST_CASE("JMP-01/02/08: jump range vectors, bonus action and 2 movement tiles", "[actions_bg3]")
{
	// JMP-02/08 — vetores de alcance.
	REQUIRE(JumpRangeTiles(8) == 3);
	REQUIRE(JumpRangeTiles(10) == 3);
	REQUIRE(JumpRangeTiles(12) == 3);
	REQUIRE(JumpRangeTiles(13) == 3);
	REQUIRE(JumpRangeTiles(14) == 4);
	REQUIRE(JumpRangeTiles(15) == 4);
	REQUIRE(JumpRangeTiles(16) == 5);
	REQUIRE(JumpRangeTiles(19) == 5);
	REQUIRE(JumpRangeTiles(20) == 6);

	const FAbilityDefinition& JumpDef = AbilityDefinition(EAbilityId::Jump);
	REQUIRE(JumpDef.Cost == EAbilityCost::BonusAction);
	REQUIRE(JumpDef.MovementCostTiles == 2);
	REQUIRE(JumpDef.RangeTiles == 0);

	// JMP-01 — Guerreiro FOR 16 salta 5 tiles: gasta acao bonus e 2 tiles de movimento.
	{
		FGridMap Map(8, 8);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 7));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 7, 7 });
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);

		const FAbilityResult Result = Runtime.Jump(1, { 6, 1 });
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE(Result.Ability == EAbilityId::Jump);
		REQUIRE(Result.RollCount == 0);
		REQUIRE(Result.bActorMoved);
		REQUIRE((Result.ActorFrom.X == 1 && Result.ActorFrom.Y == 1));
		REQUIRE((Result.ActorTo.X == 6 && Result.ActorTo.Y == 1));
		REQUIRE((Turn.FindSlot(1)->Coord.X == 6 && Turn.FindSlot(1)->Coord.Y == 1));
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::BonusAction) == 0);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Movement) == 4);
		REQUIRE(Turn.FindSlot(1)->State.Hp == 12);
		REQUIRE(Result.HpAfter == 12);
	}

	// JMP-02 — Ranger FOR 10 (alcance 3) nao alcanca 4 tiles: OutOfRange sem mutar estado.
	{
		FGridMap Map(8, 8);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Ranger", true, PregenRangerStats(1), 12));
		Turn.SetCombatantCoord(1, { 1, 1 });
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);

		const FAbilityResult Result = Runtime.Jump(1, { 5, 1 });
		REQUIRE(Result.Error == ERulesError::OutOfRange);
		REQUIRE_FALSE(Result.bActorMoved);
		REQUIRE((Turn.FindSlot(1)->Coord.X == 1 && Turn.FindSlot(1)->Coord.Y == 1));
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::BonusAction) == 1);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Movement) == 6);
	}

	// JMP-01 — sem movimento suficiente: ErrNoMovement, sem gastar bonus nem mover.
	{
		FGridMap Map(4, 4);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		Turn.SetCombatantCoord(1, { 1, 1 });
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		REQUIRE(Turn.FindSlot(1)->State.SpendStep(5) == ERulesError::None);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Movement) == 1);

		const FAbilityResult Result = Runtime.Jump(1, { 2, 1 });
		REQUIRE(Result.Error == ERulesError::NoMovement);
		REQUIRE((Turn.FindSlot(1)->Coord.X == 1 && Turn.FindSlot(1)->Coord.Y == 1));
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::BonusAction) == 1);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Movement) == 1);
	}

	// JMP-01 — sem acao bonus: ErrNoResource, sem mutar estado.
	{
		FGridMap Map(4, 4);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		Turn.SetCombatantCoord(1, { 1, 1 });
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		REQUIRE(Turn.FindSlot(1)->State.SpendAction(EActionResource::BonusAction) == ERulesError::None);

		const FAbilityResult Result = Runtime.Jump(1, { 2, 1 });
		REQUIRE(Result.Error == ERulesError::NoResource);
		REQUIRE((Turn.FindSlot(1)->Coord.X == 1 && Turn.FindSlot(1)->Coord.Y == 1));
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Movement) == 6);
	}
}

TEST_CASE("JMP-03/04/05/07: jump path, height limit, falling and landing effects", "[actions_bg3]")
{
	// JMP-03 — salta por cima de `=`, `~` e nao paga terreno dificil.
	{
		FGridMap Map(8, 4);
		Map.SetTile({ 2, 1 }, ETile::LowWall);
		Map.SetTile({ 3, 1 }, ETile::Water);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		Turn.SetCombatantCoord(1, { 1, 1 });
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		const FAbilityResult Result = Runtime.Jump(1, { 4, 1 });
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE(Result.RollCount == 0);
		REQUIRE((Turn.FindSlot(1)->Coord.X == 4 && Turn.FindSlot(1)->Coord.Y == 1));
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Movement) == 4);
	}

	// JMP-03/07 — salta por cima de criatura.
	{
		FGridMap Map(8, 4);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 7));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 2, 1 });
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		const FAbilityResult Result = Runtime.Jump(1, { 4, 1 });
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE((Turn.FindSlot(1)->Coord.X == 4 && Turn.FindSlot(1)->Coord.Y == 1));
		REQUIRE((Turn.FindSlot(2)->Coord.X == 2 && Turn.FindSlot(2)->Coord.Y == 1));
	}

	// JMP-03/07/04 — nao atravessa `#` nem `P`; destino ocupado/`=`/fora de linha/altura invalidos.
	{
		FGridMap Map(10, 6);
		Map.SetTile({ 3, 1 }, ETile::Wall);
		Map.SetTile({ 3, 3 }, ETile::Pillar);
		Map.SetTile({ 4, 2 }, ETile::LowWall);
		Map.SetTile({ 3, 2 }, ETile::Level2);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 7));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 6, 1 });
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);

		FAbilityResult Result = Runtime.Jump(1, { 5, 1 }); // atravessa # em (3,1)
		REQUIRE(Result.Error == ERulesError::InvalidTarget);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::BonusAction) == 1);
		REQUIRE((Turn.FindSlot(1)->Coord.X == 1 && Turn.FindSlot(1)->Coord.Y == 1));

		Turn.FindSlot(1)->State.Economy.ResetTurn(6);
		Turn.FindSlot(1)->State.Economy.EndTurn();
		Turn.FindSlot(1)->State.Economy.ResetTurn(6);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::BonusAction) == 1);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Movement) == 6);

		// Atravessar P a partir de (1,3) nao e possivel sem mover; usa destino diagonal equivalente.
		// Aqui testamos apenas destinos invalidos a partir de (1,1).
		Result = Runtime.Jump(1, { 3, 2 }); // Level2 em (3,2) acima do alcance (90 dm > 75 dm)
		REQUIRE(Result.Error == ERulesError::InvalidTarget);
		Result = Runtime.Jump(1, { 4, 2 }); // destino `=` invalido
		REQUIRE(Result.Error == ERulesError::InvalidTarget);
		Result = Runtime.Jump(1, { 6, 1 }); // destino ocupado
		REQUIRE(Result.Error == ERulesError::InvalidTarget);
		Result = Runtime.Jump(1, { 3, 3 }); // 2,2 fora de linha reta
		REQUIRE(Result.Error == ERulesError::InvalidTarget);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::BonusAction) == 1);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Movement) == 6);
	}

	// JMP-04 — FOR 20 (alcance 6) alcanca Level2 (90 dm); descida de 9 m causa queda.
	{
		FGridMap Map(6, 4);
		Map.SetTile({ 1, 1 }, ETile::Level2);
		Map.SetTile({ 2, 1 }, ETile::Floor);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, WithStrength(PregenWarriorStats(1), 20), 12));
		Turn.SetCombatantCoord(1, { 1, 1 });
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);

		const FAbilityResult Result = Runtime.Jump(1, { 2, 1 });
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE((Turn.FindSlot(1)->Coord.X == 2 && Turn.FindSlot(1)->Coord.Y == 1));
		REQUIRE(Result.bActorFell);
		REQUIRE(Result.ActorFall.RawDamage == 4); // HP 12, 90 dm: (12*50) div 170 + 1
		REQUIRE(Result.ActorFall.bProne);
		REQUIRE(Result.Damage.AppliedDamage == 4);
		REQUIRE(Turn.FindSlot(1)->State.Hp == 8);
		REQUIRE(Turn.FindSlot(1)->State.Conditions.Has(ECondition::Prone));
		REQUIRE(Turn.FindSlot(1)->State.Conditions.Duration(ECondition::Prone) == 2);
		REQUIRE(Result.bActorProne);
		REQUIRE(Result.RollCount == 1);
		REQUIRE(Result.Rolls[0].Kind == ELogKind::Damage);
		REQUIRE(std::strcmp(Result.Rolls[0].Ability, "queda") == 0);
		REQUIRE(Result.Rolls[0].Damage == 4);
	}

	// JMP-04 — FOR 16 nao alcanca Level2 (90 dm > 75 dm).
	{
		FGridMap Map(4, 4);
		Map.SetTile({ 2, 1 }, ETile::Level2);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		Turn.SetCombatantCoord(1, { 1, 1 });
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		const FAbilityResult Result = Runtime.Jump(1, { 2, 1 });
		REQUIRE(Result.Error == ERulesError::InvalidTarget);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::BonusAction) == 1);
	}

	// JMP-05 — pousar em fogo aplica Queimando; pousar em agua remove Queimando e Dip.
	{
		FGridMap Map(5, 4);
		Map.SetTile({ 2, 1 }, ETile::Fire);
		Map.SetTile({ 2, 3 }, ETile::Water);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		Turn.SetCombatantCoord(1, { 1, 1 });
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		FAbilityResult Result = Runtime.Jump(1, { 2, 1 });
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE(Turn.FindSlot(1)->State.Conditions.Has(ECondition::Burning));
		REQUIRE(Turn.FindSlot(1)->State.Conditions.Duration(ECondition::Burning) == 1);

		// Prepara agua: move o ator para (1,3) via estado de coordenada e aplica dip/queimando.
		Turn.SetCombatantCoord(1, { 1, 3 });
		FCombatantState& State = Turn.FindSlot(1)->State;
		State.Economy.ResetTurn(6);
		State.Conditions.Apply(ECondition::Burning, EDurationUnit::Turns, 2);
		State.ApplyWeaponDip(EWeaponDip::Fire, 3);
		REQUIRE(State.IsDipped());

		Result = Runtime.Jump(1, { 2, 3 });
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE_FALSE(State.Conditions.Has(ECondition::Burning));
		REQUIRE_FALSE(State.IsDipped());
		REQUIRE(State.Economy.Available(EActionResource::Movement) == 4);
	}
}

TEST_CASE("SHV-01..09: shove formulas, DCs, success/failure, ally and errors", "[actions_bg3]")
{
	// SHV-03/04/08 — formulas e vetores de distancia.
	REQUIRE(ShoveWeightLimitGrams(16) == 192000);
	REQUIRE(ShoveWeightLimitGrams(8) == 96000);
	REQUIRE(ShoveDistanceTiles(16, 35000) == 3);
	REQUIRE(ShoveDistanceTiles(16, 80000) == 2);
	REQUIRE(ShoveDistanceTiles(16, 110000) == 1);
	REQUIRE(ShoveDistanceTiles(16, 65000) == 2);
	REQUIRE(ShoveDistanceTiles(16, 60000) == 2);
	REQUIRE(ShoveDistanceTiles(10, 35000) == 1);
	REQUIRE(ShoveDistanceTiles(15, 35000) == 2);
	REQUIRE(ShoveDistanceTiles(15, 55000) == 1);
	REQUIRE(ShoveDistanceTiles(8, 35000) == 1);

	// SHV-07 — CDs passivas do elenco M0.
	{
		FCombatantState State;
		State.Init(PregenWarriorStats(1), 12);
		REQUIRE(State.PassiveShoveDC() == 15);
		State.Init(PregenRangerStats(1), 12);
		REQUIRE(State.PassiveShoveDC() == 13);
		State.Init(WolfStats(), 11);
		REQUIRE(State.PassiveShoveDC() == 12);
		State.Init(GoblinStats(), 7);
		REQUIRE(State.PassiveShoveDC() == 12);
		State.Init(HobgoblinStats(), 11);
		REQUIRE(State.PassiveShoveDC() == 11);
		State.Init(BugbearStats(), 27);
		REQUIRE(State.PassiveShoveDC() == 12);
	}

	const FAbilityDefinition& ShoveDef = AbilityDefinition(EAbilityId::Shove);
	REQUIRE(ShoveDef.Cost == EAbilityCost::BonusAction);
	REQUIRE(ShoveDef.RangeTiles == 1);

	// SHV-02/04 — sucesso: Guerreiro FOR 16 contra goblin 35 kg -> 3 tiles.
	const std::uint64_t SuccessMaster = FindMaster([](std::uint64_t Master)
	{
		return RollCheck(RollSeed(Master, 3), 5, 12, EAdvantage::None).Outcome == ERollOutcome::Success;
	});
	const std::uint64_t FailMaster = FindMaster([](std::uint64_t Master)
	{
		return RollCheck(RollSeed(Master, 3), 5, 12, EAdvantage::None).Outcome == ERollOutcome::Failure;
	});
	REQUIRE(SuccessMaster != 0);
	REQUIRE(FailMaster != 0);

	{
		FGridMap Map(8, 4);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(SuccessMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 7));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 2, 1 });
		SetACAndWeight(Turn, 1, 18, 90000);
		SetACAndWeight(Turn, 2, 15, 35000);
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		REQUIRE(Runtime.Register(1, 0));
		REQUIRE(Runtime.Register(2, 1));

		const FAbilityResult Result = Runtime.Shove(1, 2);
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE(Result.Ability == EAbilityId::Shove);
		REQUIRE(Result.bHit);
		REQUIRE(Result.RollCount == 1);
		REQUIRE(Result.Rolls[0].Kind == ELogKind::Check);
		REQUIRE(std::strcmp(Result.Rolls[0].Ability, "empurrar") == 0);
		REQUIRE(Result.Rolls[0].Roll.Modifier == 5);
		REQUIRE(Result.Rolls[0].TargetValue == 12);
		REQUIRE(Result.Rolls[0].Outcome == ELogOutcome::Success);
		REQUIRE(Result.bTargetMoved);
		REQUIRE((Result.TargetFrom.X == 2 && Result.TargetFrom.Y == 1));
		REQUIRE((Result.TargetTo.X == 5 && Result.TargetTo.Y == 1));
		REQUIRE((Turn.FindSlot(2)->Coord.X == 5 && Turn.FindSlot(2)->Coord.Y == 1));
		REQUIRE(Turn.FindSlot(2)->State.Hp == 7);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::BonusAction) == 0);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Action) == 1);
	}

	// SHV-02 — falha: acao bonus gasta, alvo nao se mexe.
	{
		FGridMap Map(8, 4);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(FailMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 7));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 2, 1 });
		SetACAndWeight(Turn, 1, 18, 90000);
		SetACAndWeight(Turn, 2, 15, 35000);
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		REQUIRE(Runtime.Register(1, 0));
		REQUIRE(Runtime.Register(2, 1));

		const FAbilityResult Result = Runtime.Shove(1, 2);
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE_FALSE(Result.bHit);
		REQUIRE(Result.RollCount == 1);
		REQUIRE(Result.Rolls[0].Outcome == ELogOutcome::Failure);
		REQUIRE_FALSE(Result.bTargetMoved);
		REQUIRE((Turn.FindSlot(2)->Coord.X == 2 && Turn.FindSlot(2)->Coord.Y == 1));
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::BonusAction) == 0);
	}

	// SHV-02 — aliado: sucesso automatico, sem rolagem; distancia na diagonal.
	{
		FGridMap Map(6, 6);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		REQUIRE(Turn.AddCombatant(2, "Ally", true, PregenWarriorStats(1), 12));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 2, 2 });
		SetACAndWeight(Turn, 1, 18, 90000);
		SetACAndWeight(Turn, 2, 18, 65000);
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		REQUIRE(Runtime.Register(1, 0));
		REQUIRE(Runtime.Register(2, 0));
		REQUIRE(Runtime.IsAlly(1, 2));

		const FAbilityResult Result = Runtime.Shove(1, 2);
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE(Result.bHit);
		REQUIRE(Result.RollCount == 0);
		REQUIRE(Result.bTargetMoved);
		REQUIRE((Result.TargetTo.X == 4 && Result.TargetTo.Y == 4));
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::BonusAction) == 0);
	}

	// SHV-01/03 — erros: TooHeavy, fora de alcance e desnivel > 1,5 m; nunca mutam estado.
	{
		FGridMap Map(6, 6);
		Map.SetTile({ 2, 3 }, ETile::Level1);
		Map.SetTile({ 2, 2 }, ETile::Level2);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		REQUIRE(Turn.AddCombatant(2, "Heavy", false, GoblinStats(), 7));
		REQUIRE(Turn.AddCombatant(3, "Far", false, GoblinStats(), 7));
		REQUIRE(Turn.AddCombatant(4, "High", false, GoblinStats(), 7));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 2, 1 });
		Turn.SetCombatantCoord(3, { 3, 1 });
		Turn.SetCombatantCoord(4, { 2, 2 });
		SetACAndWeight(Turn, 1, 18, 90000);
		SetACAndWeight(Turn, 2, 15, 200000);
		SetACAndWeight(Turn, 3, 15, 35000);
		SetACAndWeight(Turn, 4, 15, 35000);
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		REQUIRE(Runtime.Register(1, 0));
		REQUIRE(Runtime.Register(2, 1));
		REQUIRE(Runtime.Register(3, 1));

		FAbilityResult Result = Runtime.Shove(1, 2);
		REQUIRE(Result.Error == ERulesError::TooHeavy);
		REQUIRE(Result.RollCount == 0);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::BonusAction) == 1);
		REQUIRE_FALSE(Result.bTargetMoved);

		Result = Runtime.Shove(1, 3);
		REQUIRE(Result.Error == ERulesError::OutOfRange);
		REQUIRE(Result.RollCount == 0);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::BonusAction) == 1);

		Result = Runtime.Shove(1, 4);
		REQUIRE(Result.Error == ERulesError::InvalidTarget); // desnivel 90 dm > 15 dm
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::BonusAction) == 1);
	}
}

TEST_CASE("SHV-05/06/09: shove forced path, fire/water, fall from ledge and lower level", "[actions_bg3]")
{
	const std::uint64_t SuccessMaster = FindMaster([](std::uint64_t Master)
	{
		return RollCheck(RollSeed(Master, 3), 5, 12, EAdvantage::None).Outcome == ERollOutcome::Success;
	});
	REQUIRE(SuccessMaster != 0);

	// SHV-09 — Guerreiro empurra goblin da plataforma nivel 2 (9 m): anda 1 tile, cai no seguinte.
	{
		FGridMap Map(7, 5);
		Map.SetTile({ 1, 1 }, ETile::Level2);
		Map.SetTile({ 2, 1 }, ETile::Level2);
		Map.SetTile({ 3, 1 }, ETile::Level2);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(SuccessMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 7));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 2, 1 });
		SetACAndWeight(Turn, 1, 18, 90000);
		SetACAndWeight(Turn, 2, 15, 35000);
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		REQUIRE(Runtime.Register(1, 0));
		REQUIRE(Runtime.Register(2, 1));

		const FAbilityResult Result = Runtime.Shove(1, 2);
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE(Result.bHit);
		REQUIRE(Result.bTargetFell);
		REQUIRE((Result.TargetTo.X == 4 && Result.TargetTo.Y == 1));
		REQUIRE(Result.Fall.RawDamage == 3);
		REQUIRE(Result.Fall.FinalDamage == 3);
		REQUIRE(Result.Fall.bProne);
		REQUIRE(Result.Damage.AppliedDamage == 3);
		REQUIRE(Result.RollCount == 2);
		REQUIRE(std::strcmp(Result.Rolls[1].Ability, "queda") == 0);
		REQUIRE(std::strcmp(Result.Rolls[1].DamageType, "bludgeoning") == 0);
		REQUIRE(Result.Rolls[1].Ref == Result.Rolls[0].Roll.Seq);
		REQUIRE(Result.Rolls[1].Damage == 3);
		const FCombatantSlot* Goblin = Turn.FindSlot(2);
		REQUIRE(Goblin->State.Hp == 4);
		REQUIRE(Goblin->State.Conditions.Has(ECondition::Prone));
		REQUIRE(Goblin->State.Conditions.Duration(ECondition::Prone) == 2);
		REQUIRE((Goblin->Coord.X == 4 && Goblin->Coord.Y == 1));
	}

	// SHV-05 — fogo no trajeto aplica Queimando; agua remove Queimando/Dip; parede para o empurrao.
	{
		FGridMap Map(8, 5);
		Map.SetTile({ 3, 1 }, ETile::Fire);
		Map.SetTile({ 4, 1 }, ETile::Fire);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(SuccessMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 7));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 2, 1 });
		SetACAndWeight(Turn, 1, 18, 90000);
		SetACAndWeight(Turn, 2, 15, 35000);
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		REQUIRE(Runtime.Register(1, 0));
		REQUIRE(Runtime.Register(2, 1));

		const FAbilityResult Result = Runtime.Shove(1, 2);
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE(Result.bHit);
		REQUIRE(Result.bTargetBurning);
		REQUIRE((Result.TargetTo.X == 5 && Result.TargetTo.Y == 1));
		REQUIRE(Turn.FindSlot(2)->State.Conditions.Has(ECondition::Burning));
		REQUIRE(Turn.FindSlot(2)->State.Conditions.Duration(ECondition::Burning) == 1);
	}

	{
		FGridMap Map(8, 5);
		Map.SetTile({ 3, 1 }, ETile::Water);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(SuccessMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 7));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 2, 1 });
		SetACAndWeight(Turn, 1, 18, 90000);
		SetACAndWeight(Turn, 2, 15, 35000);
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);
		FCombatantState& Target = Turn.FindSlot(2)->State;
		Target.Conditions.Apply(ECondition::Burning, EDurationUnit::Turns, 2);
		Target.ApplyWeaponDip(EWeaponDip::Fire, 3);
		REQUIRE(Target.Conditions.Has(ECondition::Burning));
		REQUIRE(Target.IsDipped());

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		REQUIRE(Runtime.Register(1, 0));
		REQUIRE(Runtime.Register(2, 1));

		const FAbilityResult Result = Runtime.Shove(1, 2);
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE(Result.bTargetMoved);
		REQUIRE((Result.TargetTo.X == 5 && Result.TargetTo.Y == 1));
		REQUIRE_FALSE(Target.Conditions.Has(ECondition::Burning));
		REQUIRE_FALSE(Target.IsDipped());
	}

	// SHV-05 — parede interrompe o trajeto antes do obstaculo.
	{
		FGridMap Map(8, 5);
		Map.SetTile({ 4, 1 }, ETile::Wall);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(SuccessMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 7));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 2, 1 });
		SetACAndWeight(Turn, 1, 18, 90000);
		SetACAndWeight(Turn, 2, 15, 35000);
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		const FAbilityResult Result = Runtime.Shove(1, 2);
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE(Result.bHit);
		REQUIRE((Result.TargetTo.X == 3 && Result.TargetTo.Y == 1));
	}

	// SHV-05 — nivel menor: cai no tile (15 dm < 4 m: sem dano e sem Caido) e o empurrao termina.
	{
		FGridMap Map(6, 4);
		Map.SetTile({ 2, 1 }, ETile::Level1);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(SuccessMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 7));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 2, 1 });
		SetACAndWeight(Turn, 1, 18, 90000);
		SetACAndWeight(Turn, 2, 15, 35000);
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		const FAbilityResult Result = Runtime.Shove(1, 2);
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE(Result.bTargetFell);
		REQUIRE((Result.TargetTo.X == 3 && Result.TargetTo.Y == 1));
		REQUIRE(Result.Fall.RawDamage == 0);
		REQUIRE_FALSE(Result.bTargetProne);
		REQUIRE(Turn.FindSlot(2)->State.Hp == 7);
	}
}

TEST_CASE("THR-01..10: throw formulas, weights, errors, attack classes and crits", "[actions_bg3]")
{
	// THR-02/03/10 — formulas e vetores.
	REQUIRE(ThrowMaxWeightGrams(8) == 12800);
	REQUIRE(ThrowMaxWeightGrams(10) == 20000);
	REQUIRE(ThrowMaxWeightGrams(13) == 33800);
	REQUIRE(ThrowMaxWeightGrams(15) == 45000);
	REQUIRE(ThrowMaxWeightGrams(16) == 51200);
	REQUIRE(ThrowMaxWeightGrams(20) == 80000);

	REQUIRE(ThrowRangeMeters(16, 35000) == 6);
	REQUIRE(ThrowRangeTiles(16, 35000) == 4);
	REQUIRE(ThrowRangeMeters(16, 900) == 18);
	REQUIRE(ThrowRangeTiles(16, 900) == 12);
	REQUIRE(ThrowRangeMeters(20, 35000) == 13);
	REQUIRE(ThrowRangeTiles(20, 35000) == 8);
	REQUIRE(ThrowRangeMeters(13, 33800) == 3);
	REQUIRE(ThrowRangeTiles(13, 33800) == 2);

	REQUIRE(AbilityDefinition(EAbilityId::Throw).Cost == EAbilityCost::Action);
	REQUIRE(AbilityDefinition(EAbilityId::Help).Cost == EAbilityCost::Action);
	REQUIRE(AbilityDefinition(EAbilityId::Dip).Cost == EAbilityCost::BonusAction);
	REQUIRE(AbilityDefinition(EAbilityId::Dip).RangeTiles == 2);

	const FWeaponProfile Javelin = WeaponJavelin();
	REQUIRE(std::strcmp(Javelin.Id, "azagaia") == 0);
	REQUIRE(Javelin.DamageDiceCount == 2);
	REQUIRE(Javelin.DamageDiceSides == 6);
	REQUIRE(Javelin.FlatDamageBonus == 2);
	REQUIRE(Javelin.DamageType == EDamageType::Piercing);
	REQUIRE(Javelin.WeightGrams == 900);
	REQUIRE(Javelin.bThrowable);

	// THR-01/04 — arremesso para tile vazio: valido, sem dano e sem rolagem.
	{
		FGridMap Map(6, 4);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		Turn.SetCombatantCoord(1, { 1, 1 });
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		const FAbilityResult Result = Runtime.ThrowObject(1, 5000, { 3, 1 });
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE_FALSE(Result.bHit);
		REQUIRE(Result.RollCount == 0);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Action) == 0);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::BonusAction) == 1);
	}

	// THR-02/10 — Ranger FOR 10 nao arremessa goblin de 35 kg: TooHeavy sem gastar acao.
	{
		FGridMap Map(6, 4);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Ranger", true, PregenRangerStats(1), 12));
		REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 7));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 2, 1 });
		SetACAndWeight(Turn, 2, 15, 35000);
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		const FAbilityResult Result = Runtime.ThrowCreature(1, 2, { 3, 1 });
		REQUIRE(Result.Error == ERulesError::TooHeavy);
		REQUIRE(Result.RollCount == 0);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Action) == 1);
		REQUIRE((Turn.FindSlot(2)->Coord.X == 2 && Turn.FindSlot(2)->Coord.Y == 1));
	}

	// THR-03/04 — fora de alcance e sem LoS: erros sem mutar estado.
	{
		FGridMap Map(8, 4);
		Map.SetTile({ 3, 2 }, ETile::Wall);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		Turn.SetCombatantCoord(1, { 1, 1 });
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);

		FAbilityResult Result = Runtime.ThrowObject(1, 35000, { 6, 1 }); // 5 tiles > 4
		REQUIRE(Result.Error == ERulesError::OutOfRange);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Action) == 1);

		Result = Runtime.ThrowObject(1, 35000, { 4, 2 }); // parede em (3,2) bloqueia LoS
		REQUIRE(Result.Error == ERulesError::NoLineOfSight);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Action) == 1);
	}

	// THR-05 — < 10 kg: 1 contundente (critico nao dobra dano fixo).
	{
		const std::uint64_t HitMaster = FindMaster([](std::uint64_t Master)
		{
			return RollAttack(RollSeed(Master, 3), 5, 10, EAdvantage::None).Outcome == ERollOutcome::Hit;
		});
		const std::uint64_t CritMaster = FindMaster([](std::uint64_t Master)
		{
			return RollAttack(RollSeed(Master, 3), 5, 10, EAdvantage::None).Outcome == ERollOutcome::CritHit;
		});
		REQUIRE(HitMaster != 0);
		REQUIRE(CritMaster != 0);

		for (int Mode = 0; Mode < 2; ++Mode)
		{
			FGridMap Map(6, 4);
			FSurfaceLayer Layer(Map);
			FCombatTurnManager Turn;
			Turn.Init(Mode == 0 ? HitMaster : CritMaster);
			REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
			REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 7));
			Turn.SetCombatantCoord(1, { 1, 1 });
			Turn.SetCombatantCoord(2, { 3, 1 });
			SetACAndWeight(Turn, 1, 18, 90000);
			SetACAndWeight(Turn, 2, 10, 35000);
			REQUIRE(Turn.StartEncounter(&Layer));
			AdvanceTo(Turn, Layer, 1);

			FActionsBg3Runtime Runtime;
			Runtime.Init(Turn, Map, &Layer);
			const FAbilityResult Result = Runtime.ThrowObject(1, 5000, { 3, 1 });
			REQUIRE(Result.Error == ERulesError::None);
			REQUIRE(Result.bHit);
			REQUIRE(Result.bCritical == (Mode == 1));
			REQUIRE(Result.RollCount == 2);
			REQUIRE(Result.Rolls[0].Kind == ELogKind::Attack);
			REQUIRE(Result.Rolls[0].Roll.Modifier == 5);
			REQUIRE(Result.Rolls[0].TargetValue == 10);
			REQUIRE(Result.Rolls[1].Kind == ELogKind::Damage);
			REQUIRE(std::strcmp(Result.Rolls[1].DamageType, "bludgeoning") == 0);
			REQUIRE(Result.Damage.RawAmount == 1);
			REQUIRE(Result.Damage.AppliedDamage == 1);
			REQUIRE(Turn.FindSlot(2)->State.Hp == 6);
			REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Action) == 0);
		}
	}

	// THR-05/08 — 10 a 50 kg: 1d4 (critico 2d4) e empurrao de 1 tile se peso > peso_alvo/2.
	{
		const std::uint64_t HitMaster = FindMaster([](std::uint64_t Master)
		{
			return RollAttack(RollSeed(Master, 3), 5, 10, EAdvantage::None).Outcome == ERollOutcome::Hit;
		});
		const std::uint64_t CritMaster = FindMaster([](std::uint64_t Master)
		{
			return RollAttack(RollSeed(Master, 3), 5, 10, EAdvantage::None).Outcome == ERollOutcome::CritHit;
		});
		REQUIRE(HitMaster != 0);
		REQUIRE(CritMaster != 0);

		// Normal: 35 kg contra alvo 35 kg -> 1d4, empurra 1 tile, nao deixa Caido (nao > peso_alvo).
		{
			FGridMap Map(7, 4);
			FSurfaceLayer Layer(Map);
			FCombatTurnManager Turn;
			Turn.Init(HitMaster);
			REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
			REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 7));
			Turn.SetCombatantCoord(1, { 1, 1 });
			Turn.SetCombatantCoord(2, { 3, 1 });
			SetACAndWeight(Turn, 1, 18, 90000);
			SetACAndWeight(Turn, 2, 10, 35000);
			REQUIRE(Turn.StartEncounter(&Layer));
			AdvanceTo(Turn, Layer, 1);

			FActionsBg3Runtime Runtime;
			Runtime.Init(Turn, Map, &Layer);
			const FAbilityResult Result = Runtime.ThrowObject(1, 35000, { 3, 1 });
			REQUIRE(Result.Error == ERulesError::None);
			REQUIRE(Result.bHit);
			REQUIRE_FALSE(Result.bCritical);
			REQUIRE(Result.RollCount == 2);
			REQUIRE(Result.Rolls[1].Kind == ELogKind::Damage);
			REQUIRE(Result.Rolls[1].Roll.DieCount == 1);
			REQUIRE(std::strcmp(Result.Rolls[1].Roll.Expression, "1d4") == 0);
			REQUIRE(std::strcmp(Result.Rolls[1].DamageType, "bludgeoning") == 0);
			REQUIRE(Result.Damage.RawAmount == Result.Rolls[1].Roll.Total);
			REQUIRE(Turn.FindSlot(2)->State.Hp == 7 - Result.Rolls[1].Roll.Total);
			REQUIRE(Result.bTargetMoved);
			REQUIRE((Result.TargetFrom.X == 3 && Result.TargetFrom.Y == 1));
			REQUIRE((Result.TargetTo.X == 4 && Result.TargetTo.Y == 1));
			REQUIRE((Turn.FindSlot(2)->Coord.X == 4 && Turn.FindSlot(2)->Coord.Y == 1));
			REQUIRE_FALSE(Result.bTargetProne);
			REQUIRE_FALSE(Turn.FindSlot(2)->State.Conditions.Has(ECondition::Prone));
		}

		// Critico: 2d4.
		{
			FGridMap Map(7, 4);
			FSurfaceLayer Layer(Map);
			FCombatTurnManager Turn;
			Turn.Init(CritMaster);
			REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
			REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 7));
			Turn.SetCombatantCoord(1, { 1, 1 });
			Turn.SetCombatantCoord(2, { 3, 1 });
			SetACAndWeight(Turn, 1, 18, 90000);
			SetACAndWeight(Turn, 2, 10, 35000);
			REQUIRE(Turn.StartEncounter(&Layer));
			AdvanceTo(Turn, Layer, 1);

			FActionsBg3Runtime Runtime;
			Runtime.Init(Turn, Map, &Layer);
			const FAbilityResult Result = Runtime.ThrowObject(1, 35000, { 3, 1 });
			REQUIRE(Result.Error == ERulesError::None);
			REQUIRE(Result.bHit);
			REQUIRE(Result.bCritical);
			REQUIRE(Result.RollCount == 2);
			REQUIRE(Result.Rolls[1].Roll.DieCount == 2);
			REQUIRE(std::strcmp(Result.Rolls[1].Roll.Expression, "2d4") == 0);
			REQUIRE(Result.Damage.RawAmount == Result.Rolls[1].Roll.Total);
		}
	}

	// THR-05 — > 50 kg (FOR 20): 2d4; e > peso_alvo deixa Caido 1 turno.
	{
		const std::uint64_t HitMaster = FindMaster([](std::uint64_t Master)
		{
			return RollAttack(RollSeed(Master, 3), 7, 10, EAdvantage::None).Outcome == ERollOutcome::Hit;
		});
		REQUIRE(HitMaster != 0);

		FGridMap Map(7, 4);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(HitMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, WithStrength(PregenWarriorStats(1), 20), 12));
		REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 7));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 3, 1 });
		SetACAndWeight(Turn, 1, 18, 90000);
		SetACAndWeight(Turn, 2, 10, 20000); // 20 kg: 60 kg > 20 kg => Caido 1 turno
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		const FAbilityResult Result = Runtime.ThrowObject(1, 60000, { 3, 1 });
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE(Result.bHit);
		REQUIRE(Result.RollCount == 2);
		REQUIRE(Result.Rolls[0].Roll.Modifier == 7); // FOR +5 + prof +2
		REQUIRE(Result.Rolls[1].Roll.DieCount == 2);
		REQUIRE(std::strcmp(Result.Rolls[1].Roll.Expression, "2d4") == 0);
		REQUIRE(Result.Damage.RawAmount == Result.Rolls[1].Roll.Total);
		REQUIRE(Result.bTargetProne);
		REQUIRE(Result.bTargetMoved);
		REQUIRE((Turn.FindSlot(2)->Coord.X == 4 && Turn.FindSlot(2)->Coord.Y == 1));
		REQUIRE(Turn.FindSlot(2)->State.Conditions.Has(ECondition::Prone));
		REQUIRE(Turn.FindSlot(2)->State.Conditions.Duration(ECondition::Prone) == 1);
	}

	// THR-04 — erro no ataque: acao gasta, nada acontece.
	{
		const std::uint64_t MissMaster = FindMaster([](std::uint64_t Master)
		{
			return RollAttack(RollSeed(Master, 3), 5, 30, EAdvantage::None).Outcome == ERollOutcome::Miss;
		});
		REQUIRE(MissMaster != 0);

		FGridMap Map(6, 4);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(MissMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 7));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 3, 1 });
		SetACAndWeight(Turn, 1, 18, 90000);
		SetACAndWeight(Turn, 2, 30, 35000);
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		const FAbilityResult Result = Runtime.ThrowObject(1, 35000, { 3, 1 });
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE_FALSE(Result.bHit);
		REQUIRE(Result.RollCount == 1);
		REQUIRE(Result.Rolls[0].Outcome == ELogOutcome::Miss);
		REQUIRE(Turn.FindSlot(2)->State.Hp == 7);
		REQUIRE((Turn.FindSlot(2)->Coord.X == 3 && Turn.FindSlot(2)->Coord.Y == 1));
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Action) == 0);
	}
}

TEST_CASE("THR-06/07/09: thrown weapon, creature athletics check, landing and fall", "[actions_bg3]")
{
	// THR-06/DIP-05 — Bugbear arremessa azagaia: +4, 2d6+2 perfurante, 12 tiles, sem Dip.
	{
		const std::uint64_t HitMaster = FindMaster([](std::uint64_t Master)
		{
			return RollAttack(RollSeed(Master, 3), 4, 10, EAdvantage::None).Outcome == ERollOutcome::Hit;
		});
		const std::uint64_t CritMaster = FindMaster([](std::uint64_t Master)
		{
			return RollAttack(RollSeed(Master, 3), 4, 10, EAdvantage::None).Outcome == ERollOutcome::CritHit;
		});
		REQUIRE(HitMaster != 0);
		REQUIRE(CritMaster != 0);

		for (int Mode = 0; Mode < 2; ++Mode)
		{
			FGridMap Map(16, 4);
			FSurfaceLayer Layer(Map);
			FCombatTurnManager Turn;
			Turn.Init(Mode == 0 ? HitMaster : CritMaster);
			REQUIRE(Turn.AddCombatant(1, "Bugbear", false, BugbearStats(), 27));
			REQUIRE(Turn.AddCombatant(2, "Target", false, GoblinStats(), 7));
			Turn.SetCombatantCoord(1, { 1, 1 });
			Turn.SetCombatantCoord(2, { 13, 1 }); // 12 tiles
			SetACAndWeight(Turn, 1, 16, 110000);
			SetACAndWeight(Turn, 2, 10, 30000);
			REQUIRE(Turn.StartEncounter(&Layer));
			AdvanceTo(Turn, Layer, 1);
			Turn.FindSlot(1)->State.ApplyWeaponDip(EWeaponDip::Fire, 3);

			FActionsBg3Runtime Runtime;
			Runtime.Init(Turn, Map, &Layer);
			const FAbilityResult Result = Runtime.ThrowWeapon(1, WeaponJavelin(), { 13, 1 });
			REQUIRE(Result.Error == ERulesError::None);
			REQUIRE(Result.bHit);
			REQUIRE(Result.bCritical == (Mode == 1));
			REQUIRE(Result.RollCount == 2); // ataque + dano da arma; Dip nao entra
			REQUIRE(Result.Rolls[0].Kind == ELogKind::Attack);
			REQUIRE(Result.Rolls[0].Roll.Modifier == 4);
			REQUIRE(Result.Rolls[0].TargetValue == 10);
			REQUIRE(Result.Rolls[1].Kind == ELogKind::Damage);
			REQUIRE(std::strcmp(Result.Rolls[1].DamageType, "piercing") == 0);
			REQUIRE(Result.Rolls[1].Roll.DieCount == (Mode == 0 ? 2 : 4));
			REQUIRE(Result.Rolls[1].Roll.Modifier == 2);
			REQUIRE(std::strcmp(Result.Rolls[1].Roll.Expression, Mode == 0 ? "2d6+2" : "4d6+2") == 0);
			REQUIRE(Result.Damage.RawAmount == Result.Rolls[1].Roll.Total);
		}
	}

	// THR-07 — criatura arremessada para tile vazio: Atletismo +5 vs CD 12, sempre Caida 1 turno.
	{
		const std::uint64_t SuccessMaster = FindMaster([](std::uint64_t Master)
		{
			return RollCheck(RollSeed(Master, 3), 5, 12, EAdvantage::None).Outcome == ERollOutcome::Success;
		});
		const std::uint64_t FailMaster = FindMaster([](std::uint64_t Master)
		{
			return RollCheck(RollSeed(Master, 3), 5, 12, EAdvantage::None).Outcome == ERollOutcome::Failure;
		});
		REQUIRE(SuccessMaster != 0);
		REQUIRE(FailMaster != 0);

		{
			FGridMap Map(6, 4);
			FSurfaceLayer Layer(Map);
			FCombatTurnManager Turn;
			Turn.Init(SuccessMaster);
			REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
			REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 7));
			Turn.SetCombatantCoord(1, { 1, 1 });
			Turn.SetCombatantCoord(2, { 2, 1 });
			SetACAndWeight(Turn, 1, 18, 90000);
			SetACAndWeight(Turn, 2, 15, 35000);
			REQUIRE(Turn.StartEncounter(&Layer));
			AdvanceTo(Turn, Layer, 1);

			FActionsBg3Runtime Runtime;
			Runtime.Init(Turn, Map, &Layer);
			const FAbilityResult Result = Runtime.ThrowCreature(1, 2, { 3, 1 });
			REQUIRE(Result.Error == ERulesError::None);
			REQUIRE_FALSE(Result.bHit);
			REQUIRE(Result.RollCount == 1);
			REQUIRE(Result.Rolls[0].Kind == ELogKind::Check);
			REQUIRE(std::strcmp(Result.Rolls[0].Ability, "arremessar") == 0);
			REQUIRE(Result.Rolls[0].Roll.Modifier == 5);
			REQUIRE(Result.Rolls[0].TargetValue == 12);
			REQUIRE(Result.Rolls[0].Outcome == ELogOutcome::Success);
			REQUIRE(Result.bPayloadMoved);
			REQUIRE((Result.PayloadFrom.X == 2 && Result.PayloadFrom.Y == 1));
			REQUIRE((Result.PayloadTo.X == 3 && Result.PayloadTo.Y == 1));
			REQUIRE((Turn.FindSlot(2)->Coord.X == 3 && Turn.FindSlot(2)->Coord.Y == 1));
			REQUIRE(Result.bPayloadProne);
			REQUIRE(Turn.FindSlot(2)->State.Conditions.Has(ECondition::Prone));
			REQUIRE(Turn.FindSlot(2)->State.Conditions.Duration(ECondition::Prone) == 1);
			REQUIRE(Turn.FindSlot(2)->State.Hp == 7);
			REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Action) == 0);
		}

		// THR-07 — falha no Atletismo: acao gasta, criatura nao se move.
		{
			FGridMap Map(6, 4);
			FSurfaceLayer Layer(Map);
			FCombatTurnManager Turn;
			Turn.Init(FailMaster);
			REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
			REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 7));
			Turn.SetCombatantCoord(1, { 1, 1 });
			Turn.SetCombatantCoord(2, { 2, 1 });
			SetACAndWeight(Turn, 1, 18, 90000);
			SetACAndWeight(Turn, 2, 15, 35000);
			REQUIRE(Turn.StartEncounter(&Layer));
			AdvanceTo(Turn, Layer, 1);

			FActionsBg3Runtime Runtime;
			Runtime.Init(Turn, Map, &Layer);
			const FAbilityResult Result = Runtime.ThrowCreature(1, 2, { 3, 1 });
			REQUIRE(Result.Error == ERulesError::None);
			REQUIRE(Result.RollCount == 1);
			REQUIRE(Result.Rolls[0].Outcome == ELogOutcome::Failure);
			REQUIRE_FALSE(Result.bPayloadMoved);
			REQUIRE((Turn.FindSlot(2)->Coord.X == 2 && Turn.FindSlot(2)->Coord.Y == 1));
			REQUIRE_FALSE(Turn.FindSlot(2)->State.Conditions.Has(ECondition::Prone));
			REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Action) == 0);
		}
	}

	// THR-07/08/10 — Guerreiro arremessa goblin (35 kg) contra goblin (30 kg): ataque +5,
	// dano 1d4 contundente, empurra 1 tile e deixa o alvo Caido 1 turno.
	{
		const std::uint64_t Master = FindMaster([](std::uint64_t Master)
		{
			return RollCheck(RollSeed(Master, 4), 5, 12, EAdvantage::None).Outcome == ERollOutcome::Success
				&& RollAttack(RollSeed(Master, 5), 5, 10, EAdvantage::None).Outcome == ERollOutcome::Hit;
		});
		REQUIRE(Master != 0);

		FGridMap Map(8, 4);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(Master);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		REQUIRE(Turn.AddCombatant(2, "Payload", false, GoblinStats(), 7));
		REQUIRE(Turn.AddCombatant(3, "Target", false, GoblinStats(), 7));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 2, 1 });
		Turn.SetCombatantCoord(3, { 4, 1 });
		SetACAndWeight(Turn, 1, 18, 90000);
		SetACAndWeight(Turn, 2, 15, 35000);
		SetACAndWeight(Turn, 3, 10, 30000);
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		const FAbilityResult Result = Runtime.ThrowCreature(1, 2, { 4, 1 });
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE(Result.bHit);
		REQUIRE(Result.RollCount == 3);
		REQUIRE(Result.Rolls[0].Kind == ELogKind::Check);
		REQUIRE(Result.Rolls[0].Outcome == ELogOutcome::Success);
		REQUIRE(Result.Rolls[1].Kind == ELogKind::Attack);
		REQUIRE(std::strcmp(Result.Rolls[1].Ability, "arremessar") == 0);
		REQUIRE(Result.Rolls[1].Roll.Modifier == 5);
		REQUIRE(Result.Rolls[1].TargetValue == 10);
		REQUIRE(Result.Rolls[1].Outcome == ELogOutcome::Hit);
		REQUIRE(Result.Rolls[2].Kind == ELogKind::Damage);
		REQUIRE(Result.Rolls[2].Roll.DieCount == 1);
		REQUIRE(std::strcmp(Result.Rolls[2].Roll.Expression, "1d4") == 0);
		REQUIRE(std::strcmp(Result.Rolls[2].DamageType, "bludgeoning") == 0);
		REQUIRE(Result.Damage.RawAmount == Result.Rolls[2].Roll.Total);
		REQUIRE(Turn.FindSlot(3)->State.Hp == 7 - Result.Rolls[2].Roll.Total);
		REQUIRE(Result.bTargetMoved);
		REQUIRE((Result.TargetFrom.X == 4 && Result.TargetTo.X == 5));
		REQUIRE((Turn.FindSlot(3)->Coord.X == 5 && Turn.FindSlot(3)->Coord.Y == 1));
		REQUIRE(Result.bTargetProne);
		REQUIRE(Turn.FindSlot(3)->State.Conditions.Has(ECondition::Prone));
		REQUIRE(Turn.FindSlot(3)->State.Conditions.Duration(ECondition::Prone) == 1);
		REQUIRE(Result.bPayloadMoved);
		REQUIRE((Result.PayloadTo.X == 4 && Result.PayloadTo.Y == 1));
		REQUIRE((Turn.FindSlot(2)->Coord.X == 4 && Turn.FindSlot(2)->Coord.Y == 1));
		REQUIRE(Result.bPayloadProne);
		REQUIRE(Turn.FindSlot(2)->State.Conditions.Duration(ECondition::Prone) == 1);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Action) == 0);
	}

	// THR-09 — criatura arremessada de nivel 2 (9 m): queda 3 de dano + Caido 2 turnos.
	{
		const std::uint64_t SuccessMaster = FindMaster([](std::uint64_t Master)
		{
			return RollCheck(RollSeed(Master, 3), 5, 12, EAdvantage::None).Outcome == ERollOutcome::Success;
		});
		REQUIRE(SuccessMaster != 0);

		FGridMap Map(6, 4);
		Map.SetTile({ 1, 1 }, ETile::Level2);
		Map.SetTile({ 2, 1 }, ETile::Level2);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(SuccessMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 7));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 2, 1 });
		SetACAndWeight(Turn, 1, 18, 90000);
		SetACAndWeight(Turn, 2, 15, 35000);
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		const FAbilityResult Result = Runtime.ThrowCreature(1, 2, { 3, 1 });
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE(Result.RollCount == 2); // Atletismo + evento de queda
		REQUIRE(std::strcmp(Result.Rolls[0].Ability, "arremessar") == 0);
		REQUIRE(std::strcmp(Result.Rolls[1].Ability, "queda") == 0);
		REQUIRE(Result.bPayloadFell);
		REQUIRE(Result.PayloadFall.RawDamage == 3);
		REQUIRE(Result.PayloadDamage.AppliedDamage == 3);
		REQUIRE((Turn.FindSlot(2)->Coord.X == 3 && Turn.FindSlot(2)->Coord.Y == 1));
		REQUIRE(Turn.FindSlot(2)->State.Hp == 4);
		REQUIRE(Turn.FindSlot(2)->State.Conditions.Has(ECondition::Prone));
		REQUIRE(Turn.FindSlot(2)->State.Conditions.Duration(ECondition::Prone) == 2);
	}
}

TEST_CASE("HLP-01..05: help revives downed, removes prone/burning, bonus-action-only and errors", "[actions_bg3]")
{
	// HLP-01..03 — aliado Downed com death save e Queimando.
	{
		FGridMap Map(6, 4);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, WithDexterity(PregenWarriorStats(1), 20), 12));
		REQUIRE(Turn.AddCombatant(2, "Ally", true, PregenWarriorStats(1), 12));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 2, 1 });
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FCombatantState& Ally = Turn.FindSlot(2)->State;
		Ally.ApplyDamage(12, EDamageType::Slashing);
		REQUIRE(Ally.IsDowned());
		Ally.Conditions.AddDeathSave(true);
		Ally.Conditions.AddDeathSave(false);
		Ally.Conditions.Apply(ECondition::Burning, EDurationUnit::Turns, 1);
		REQUIRE(Ally.Conditions.Has(ECondition::Prone));
		REQUIRE(Ally.Conditions.Has(ECondition::Burning));
		REQUIRE(Ally.Hp == 0);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		REQUIRE(Runtime.Register(1, 0));
		REQUIRE(Runtime.Register(2, 0));

		const FAbilityResult Result = Runtime.Help(1, 2);
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE(Result.Ability == EAbilityId::Help);
		REQUIRE(Result.RollCount == 0);
		REQUIRE(Result.HpBefore == 0);
		REQUIRE(Result.HpAfter == 1);
		REQUIRE(Result.Healed == 1);
		REQUIRE(Result.bRevived);
		REQUIRE(Result.bRemovedProne);
		REQUIRE(Result.bRemovedBurning);
		REQUIRE(Result.bBonusActionOnly);

		REQUIRE(Ally.Hp == 1);
		REQUIRE_FALSE(Ally.IsDowned());
		REQUIRE_FALSE(Ally.Conditions.Has(ECondition::Prone));
		REQUIRE_FALSE(Ally.Conditions.Has(ECondition::Burning));
		REQUIRE(Ally.Conditions.DeathSuccesses() == 0);
		REQUIRE(Ally.Conditions.DeathFailures() == 0);
		REQUIRE(Ally.Conditions.Has(ECondition::Wounded));
		REQUIRE(Ally.bBonusActionOnly);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Action) == 0);
		REQUIRE(Turn.CurrentSlot()->EntityId == 1); // HLP-05: nao devolve/pula turno

		// COND-06/HLP-02 — ate o fim da rodada so usa acao bonus (nao acao nem reacao/Dash).
		REQUIRE(Turn.EndCurrentTurn(&Layer)); // turno do aliado comeca
		REQUIRE(Turn.CurrentSlot()->EntityId == 2);
		REQUIRE(Ally.bBonusActionOnly);
		REQUIRE(Ally.Economy.Available(EActionResource::Action) == 1);
		REQUIRE(Ally.Economy.Available(EActionResource::BonusAction) == 1);
		REQUIRE(Ally.SpendAction(EActionResource::Action) == ERulesError::NoResource);
		REQUIRE(Ally.Economy.Available(EActionResource::Action) == 1);
		REQUIRE(Ally.Dash() == ERulesError::NoResource);
		REQUIRE(Ally.Economy.Available(EActionResource::Action) == 1);
		REQUIRE(Ally.SpendAction(EActionResource::Reaction) == ERulesError::NoResource);
		REQUIRE(Ally.Economy.Available(EActionResource::Reaction) == 1);
		REQUIRE(Ally.SpendAction(EActionResource::BonusAction) == ERulesError::None);
		REQUIRE(Ally.Economy.Available(EActionResource::BonusAction) == 0);

		// Fim da rodada restaura a flag (COND-06).
		REQUIRE(Turn.EndCurrentTurn(&Layer));
		REQUIRE(Turn.Round() == 2);
		REQUIRE_FALSE(Ally.bBonusActionOnly);
	}

	// HLP-03 — remove Caido e Queimando de aliado que nao esta Downed; HLP-04 sem vantagem.
	{
		FGridMap Map(6, 4);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		REQUIRE(Turn.AddCombatant(2, "Ally", true, PregenRangerStats(1), 12));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 2, 1 });
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FCombatantState& Ally = Turn.FindSlot(2)->State;
		Ally.Conditions.Apply(ECondition::Prone, EDurationUnit::Turns, 2);
		Ally.Conditions.Apply(ECondition::Burning, EDurationUnit::Turns, 1);
		REQUIRE(Ally.Conditions.Has(ECondition::Prone));
		REQUIRE(Ally.Conditions.Has(ECondition::Burning));

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		REQUIRE(Runtime.Register(1, 0));
		REQUIRE(Runtime.Register(2, 0));

		const FAbilityResult Result = Runtime.Help(1, 2);
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE(Result.RollCount == 0);
		REQUIRE(Result.Healed == 0);
		REQUIRE_FALSE(Result.bRevived);
		REQUIRE(Result.bRemovedProne);
		REQUIRE(Result.bRemovedBurning);
		REQUIRE_FALSE(Result.bBonusActionOnly);
		REQUIRE_FALSE(Ally.Conditions.Has(ECondition::Prone));
		REQUIRE_FALSE(Ally.Conditions.Has(ECondition::Burning));
		REQUIRE(Ally.Hp == 12);
		REQUIRE_FALSE(Ally.bBonusActionOnly);
		REQUIRE_FALSE(Ally.Conditions.Has(ECondition::Concentrating)); // sem vantagem/condicao extra
	}

	// HLP-01 — erros: inimigo, fora de alcance, sem acao; nao mutam estado.
	{
		FGridMap Map(6, 4);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		REQUIRE(Turn.AddCombatant(2, "Enemy", false, GoblinStats(), 7));
		REQUIRE(Turn.AddCombatant(3, "FarAlly", true, PregenWarriorStats(1), 12));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 2, 1 });
		Turn.SetCombatantCoord(3, { 4, 1 });
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		REQUIRE(Runtime.Register(1, 0));
		REQUIRE(Runtime.Register(2, 1));
		REQUIRE(Runtime.Register(3, 0));

		FAbilityResult Result = Runtime.Help(1, 1); // a si mesmo nao e alvo valido
		REQUIRE(Result.Error == ERulesError::InvalidTarget);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Action) == 1);

		Result = Runtime.Help(1, 2);
		REQUIRE(Result.Error == ERulesError::InvalidTarget);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Action) == 1);

		Result = Runtime.Help(1, 3);
		REQUIRE(Result.Error == ERulesError::OutOfRange);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Action) == 1);

		REQUIRE(Turn.FindSlot(1)->State.SpendAction(EActionResource::Action) == ERulesError::None);
		Turn.SetCombatantCoord(3, { 1, 2 });
		Result = Runtime.Help(1, 3);
		REQUIRE(Result.Error == ERulesError::NoResource);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::Action) == 0);
	}
}

TEST_CASE("DIP-01..05: dip surfaces, duration, fire/poison damage, water and errors", "[actions_bg3]")
{
	// DIP-01/02 — Fogo a 2 tiles: Dipped in Fire por 3 turnos; superficie nao e alterada.
	{
		FGridMap Map(6, 4);
		FSurfaceLayer Layer(Map);
		Layer.SetSurface({ 3, 1 }, ESurface::Fire);
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		Turn.SetCombatantCoord(1, { 1, 1 });
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		const FAbilityResult Result = Runtime.DipSurface(1, { 3, 1 });
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE(Result.Ability == EAbilityId::Dip);
		REQUIRE(Result.AppliedDip == EWeaponDip::Fire);
		REQUIRE(Result.AppliedDipTurns == 3);
		REQUIRE_FALSE(Result.bDipRemoved);
		const FCombatantSlot* Actor = Turn.FindSlot(1);
		REQUIRE(Actor->State.WeaponDip == EWeaponDip::Fire);
		REQUIRE(Actor->State.WeaponDipTurns == 3);
		REQUIRE(Actor->State.IsDipped());
		REQUIRE(Actor->State.Economy.Available(EActionResource::BonusAction) == 0);
		REQUIRE(Layer.SurfaceAt({ 3, 1 }) == ESurface::Fire);
	}

	// DIP-02 — Toxina simples a 2 tiles: Dipped in Poison por 3 turnos.
	{
		FGridMap Map(6, 4);
		FSurfaceLayer Layer(Map);
		Layer.SetSurface({ 3, 1 }, ESurface::PoisonSimple);
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		Turn.SetCombatantCoord(1, { 1, 1 });
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		const FAbilityResult Result = Runtime.DipSurface(1, { 3, 1 });
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE(Result.AppliedDip == EWeaponDip::Poison);
		REQUIRE(Result.AppliedDipTurns == 3);
		REQUIRE(Turn.FindSlot(1)->State.IsDipped());
		REQUIRE(Turn.FindSlot(1)->State.WeaponDip == EWeaponDip::Poison);
	}

	// DIP-01/02 — superficie a 3 tiles: OutOfRange; gelo/graxa/veneno composto: InvalidTarget.
	{
		FGridMap Map(6, 4);
		FSurfaceLayer Layer(Map);
		Layer.SetSurface({ 4, 1 }, ESurface::Fire);
		Layer.SetSurface({ 2, 1 }, ESurface::Ice);
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		Turn.SetCombatantCoord(1, { 1, 1 });
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);

		FAbilityResult Result = Runtime.DipSurface(1, { 4, 1 });
		REQUIRE(Result.Error == ERulesError::OutOfRange);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::BonusAction) == 1);

		Result = Runtime.DipSurface(1, { 2, 1 });
		REQUIRE(Result.Error == ERulesError::InvalidTarget);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::BonusAction) == 1);

		Layer.SetSurface({ 2, 1 }, ESurface::Grease);
		Result = Runtime.DipSurface(1, { 2, 1 });
		REQUIRE(Result.Error == ERulesError::InvalidTarget);

		Layer.SetSurface({ 2, 1 }, ESurface::PoisonSerpent);
		Result = Runtime.DipSurface(1, { 2, 1 });
		REQUIRE(Result.Error == ERulesError::InvalidTarget);
		REQUIRE_FALSE(Turn.FindSlot(1)->State.IsDipped());
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::BonusAction) == 1);
	}

	// DIP-02/05 — agua (e agua eletrificada) lava o Dip gastando a acao bonus.
	{
		FGridMap Map(6, 4);
		FSurfaceLayer Layer(Map);
		Layer.SetSurface({ 2, 1 }, ESurface::Water);
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		Turn.SetCombatantCoord(1, { 1, 1 });
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FCombatantState& State = Turn.FindSlot(1)->State;
		State.ApplyWeaponDip(EWeaponDip::Fire, 3);
		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);

		FAbilityResult Result = Runtime.DipSurface(1, { 2, 1 });
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE(Result.bDipRemoved);
		REQUIRE(Result.AppliedDip == EWeaponDip::None);
		REQUIRE_FALSE(State.IsDipped());
		REQUIRE(State.Economy.Available(EActionResource::BonusAction) == 0);

		State.Economy.ResetTurn(6);
		State.ApplyWeaponDip(EWeaponDip::Poison, 3);
		Layer.SetSurface({ 2, 1 }, ESurface::ElectrifiedWater);
		Result = Runtime.DipSurface(1, { 2, 1 });
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE(Result.bDipRemoved);
		REQUIRE_FALSE(State.IsDipped());
	}

	// DIP-01/02 — criatura Queimando a 2 tiles; alvo nao Queimando e invalido.
	{
		FGridMap Map(6, 4);
		FSurfaceLayer Layer(Map);
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), 7));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 3, 1 });
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FCombatantState& Target = Turn.FindSlot(2)->State;
		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);

		FAbilityResult Result = Runtime.DipBurningTarget(1, 2);
		REQUIRE(Result.Error == ERulesError::InvalidTarget);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::BonusAction) == 1);

		Target.Conditions.Apply(ECondition::Burning, EDurationUnit::Turns, 1);
		Result = Runtime.DipBurningTarget(1, 2);
		REQUIRE(Result.Error == ERulesError::None);
		REQUIRE(Result.AppliedDip == EWeaponDip::Fire);
		REQUIRE(Result.AppliedDipTurns == 3);
		REQUIRE(Turn.FindSlot(1)->State.WeaponDip == EWeaponDip::Fire);
		REQUIRE(Turn.FindSlot(1)->State.Economy.Available(EActionResource::BonusAction) == 0);
		REQUIRE(Target.Conditions.Has(ECondition::Burning));
	}

	// DIP-02 — Dip dura 3 turnos do portador (tick em ACT-02).
	{
		FGridMap Map(6, 4);
		FSurfaceLayer Layer(Map);
		Layer.SetSurface({ 2, 1 }, ESurface::Fire);
		FCombatTurnManager Turn;
		Turn.Init(KTestMaster);
		REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
		REQUIRE(Turn.AddCombatant(2, "Dummy", false, GoblinStats(), 7));
		Turn.SetCombatantCoord(1, { 1, 1 });
		Turn.SetCombatantCoord(2, { 5, 1 });
		REQUIRE(Turn.StartEncounter(&Layer));
		AdvanceTo(Turn, Layer, 1);

		FActionsBg3Runtime Runtime;
		Runtime.Init(Turn, Map, &Layer);
		REQUIRE(Runtime.DipSurface(1, { 2, 1 }).Error == ERulesError::None);
		FCombatantState& State = Turn.FindSlot(1)->State;
		REQUIRE(State.WeaponDipTurns == 3);

		auto AdvanceToNextOwnTurn = [&]()
		{
			const std::int32_t StartRound = Turn.Round();
			for (std::int32_t Step = 0; Step < 8; ++Step)
			{
				REQUIRE(Turn.EndCurrentTurn(&Layer));
				const FCombatantSlot* Current = Turn.CurrentSlot();
				if (Turn.Round() > StartRound && Current != nullptr && Current->EntityId == 1)
				{
					return;
				}
			}
			FAIL("nao voltou ao turno do portador");
		};

		AdvanceToNextOwnTurn();
		REQUIRE(State.IsDipped());
		REQUIRE(State.WeaponDipTurns == 2);
		AdvanceToNextOwnTurn();
		REQUIRE(State.IsDipped());
		REQUIRE(State.WeaponDipTurns == 1);
		AdvanceToNextOwnTurn();
		REQUIRE_FALSE(State.IsDipped());
		REQUIRE(State.WeaponDip == EWeaponDip::None);
		REQUIRE(State.WeaponDipTurns == 0);
	}

	// DIP-03/04 — +1d4 de fogo no acerto (dobrado em critico) e afeta as duas armas.
	{
		const std::uint64_t HitMaster = FindMaster([](std::uint64_t Master)
		{
			return RollAttack(RollSeed(Master, 3), 5, 10, EAdvantage::None).Outcome == ERollOutcome::Hit;
		});
		const std::uint64_t DoubleHitMaster = FindMaster([](std::uint64_t Master)
		{
			return RollAttack(RollSeed(Master, 3), 5, 10, EAdvantage::None).Outcome == ERollOutcome::Hit
				&& RollAttack(RollSeed(Master, 6), 5, 10, EAdvantage::None).Outcome == ERollOutcome::Hit;
		});
		const std::uint64_t CritMaster = FindMaster([](std::uint64_t Master)
		{
			return RollAttack(RollSeed(Master, 3), 5, 10, EAdvantage::None).Outcome == ERollOutcome::CritHit;
		});
		REQUIRE(HitMaster != 0);
		REQUIRE(DoubleHitMaster != 0);
		REQUIRE(CritMaster != 0);

		auto SetupAttack = [](FGridMap& Map, FSurfaceLayer& Layer, FCombatTurnManager& Turn,
			FAbilityRuntime& Runtime, std::uint64_t Master, std::int32_t TargetHp)
		{
			Turn.Init(Master);
			REQUIRE(Turn.AddCombatant(1, "Warrior", true, PregenWarriorStats(1), 12));
			REQUIRE(Turn.AddCombatant(2, "Goblin", false, GoblinStats(), TargetHp));
			Turn.SetCombatantCoord(1, { 1, 1 });
			Turn.SetCombatantCoord(2, { 2, 1 });
			SetACAndWeight(Turn, 1, 18, 90000);
			SetACAndWeight(Turn, 2, 10, 35000);
			REQUIRE(Turn.StartEncounter(&Layer));
			AdvanceTo(Turn, Layer, 1);
			Runtime.Init(Turn, Map, &Layer);
			REQUIRE(Runtime.Register(1, 0, EAbilityClass::Warrior, 1, WeaponLongSword()));
			REQUIRE(Runtime.Register(2, 1, EAbilityClass::Monster, 1, WeaponUnarmed()));
			Turn.FindSlot(1)->State.ApplyWeaponDip(EWeaponDip::Fire, 3);
		};

		// Fogo normal + segunda arma (DIP-04).
		{
			FGridMap Map(6, 4);
			FSurfaceLayer Layer(Map);
			FCombatTurnManager Turn;
			FAbilityRuntime Runtime;
			SetupAttack(Map, Layer, Turn, Runtime, DoubleHitMaster, 60);

			const FAbilityResult First = Runtime.Attack(1, 2);
			REQUIRE(First.Error == ERulesError::None);
			REQUIRE(First.bHit);
			REQUIRE_FALSE(First.bCritical);
			REQUIRE(First.RollCount == 3);
			REQUIRE(First.Rolls[1].Kind == ELogKind::Damage);
			REQUIRE(std::strcmp(First.Rolls[1].DamageType, "slashing") == 0);
			REQUIRE(First.Rolls[2].Kind == ELogKind::Damage);
			REQUIRE(std::strcmp(First.Rolls[2].Ability, "dip_fogo") == 0);
			REQUIRE(std::strcmp(First.Rolls[2].DamageType, "fire") == 0);
			REQUIRE(First.Rolls[2].Roll.DieCount == 1);
			REQUIRE(std::strcmp(First.Rolls[2].Roll.Expression, "1d4") == 0);
			REQUIRE(First.Rolls[2].Ref == First.Rolls[0].Roll.Seq);
			REQUIRE(First.Damage.RawAmount == First.Rolls[1].Roll.Total + First.Rolls[2].Roll.Total);
			REQUIRE(Turn.FindSlot(2)->State.Hp == 60 - First.Damage.AppliedDamage);

			// DIP-04 — segunda arma (espada curta) continua banhada.
			FAbilityUserState* User = Runtime.FindUser(1);
			REQUIRE(User != nullptr);
			User->Weapon = WeaponShortSword();
			FCombatantState& AttackerState = Turn.FindSlot(1)->State;
			AttackerState.Economy.ResetTurn(6);
			REQUIRE(AttackerState.IsDipped());

			const FAbilityResult Second = Runtime.Attack(1, 2);
			REQUIRE(Second.Error == ERulesError::None);
			REQUIRE(Second.bHit);
			REQUIRE(Second.bCritical == false);
			REQUIRE(Second.RollCount == 3);
			REQUIRE(std::strcmp(Second.Rolls[2].Ability, "dip_fogo") == 0);
			REQUIRE(std::strcmp(Second.Rolls[2].DamageType, "fire") == 0);
			REQUIRE(Second.Damage.RawAmount == Second.Rolls[1].Roll.Total + Second.Rolls[2].Roll.Total);
		}

		// Fogo critico: 2d4.
		{
			FGridMap Map(6, 4);
			FSurfaceLayer Layer(Map);
			FCombatTurnManager Turn;
			FAbilityRuntime Runtime;
			SetupAttack(Map, Layer, Turn, Runtime, CritMaster, 60);

			const FAbilityResult Result = Runtime.Attack(1, 2);
			REQUIRE(Result.Error == ERulesError::None);
			REQUIRE(Result.bHit);
			REQUIRE(Result.bCritical);
			REQUIRE(Result.RollCount == 3);
			REQUIRE(Result.Rolls[1].Roll.DieCount == 2); // 2d8+3
			REQUIRE(std::strcmp(Result.Rolls[2].Ability, "dip_fogo") == 0);
			REQUIRE(Result.Rolls[2].Roll.DieCount == 2);
			REQUIRE(std::strcmp(Result.Rolls[2].Roll.Expression, "2d4") == 0);
			REQUIRE(Result.Damage.RawAmount == Result.Rolls[1].Roll.Total + Result.Rolls[2].Roll.Total);
		}

		// Veneno: +1d4 de veneno.
		{
			FGridMap Map(6, 4);
			FSurfaceLayer Layer(Map);
			FCombatTurnManager Turn;
			FAbilityRuntime Runtime;
			SetupAttack(Map, Layer, Turn, Runtime, HitMaster, 60);
			Turn.FindSlot(1)->State.ApplyWeaponDip(EWeaponDip::Poison, 3);

			const FAbilityResult Result = Runtime.Attack(1, 2);
			REQUIRE(Result.Error == ERulesError::None);
			REQUIRE(Result.bHit);
			REQUIRE(Result.RollCount == 3);
			REQUIRE(std::strcmp(Result.Rolls[2].Ability, "dip_veneno") == 0);
			REQUIRE(std::strcmp(Result.Rolls[2].DamageType, "poison") == 0);
			REQUIRE(Result.Rolls[2].Roll.DieCount == 1);
			REQUIRE(Result.Damage.RawAmount == Result.Rolls[1].Roll.Total + Result.Rolls[2].Roll.Total);
		}
	}
}
