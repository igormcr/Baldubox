#include <RulesCore/Combatant.h>
#include <RulesCore/Dice.h>
#include <RulesCore/Grid.h>
#include <RulesCore/Log.h>
#include <RulesCore/Surfaces.h>
#include <RulesCore/TurnManager.h>

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <cstring>

using namespace rulescore;

namespace
{
constexpr std::uint64_t KTestMaster = 0xE220A8397B1DCDAFULL;

FCharacterStats StatsWithDex(std::int32_t Dex)
{
	FCharacterStats Stats;
	Stats.Attributes.Set(EAttribute::Dexterity, Dex);
	Stats.Attributes.Set(EAttribute::Constitution, 14);
	Stats.Level = 1;
	Stats.Species = ESpecies::Human;
	return Stats;
}

FSurfaceLayer MakeLayer()
{
	FGridMap Map(4, 4);
	FSurfaceLayer Layer;
	Layer.InitFromMap(Map);
	return Layer;
}
} // namespace

TEST_CASE("ATTR-06: initiative order by DEX mod, deterministic seeds and turn flow", "[turn_manager]")
{
	FSurfaceLayer Layer = MakeLayer();
	FCombatTurnManager Manager;
	Manager.Init(KTestMaster);
	REQUIRE(Manager.AddCombatant(1, "Goblin", false, StatsWithDex(8), 7));
	REQUIRE(Manager.AddCombatant(2, "Warrior", true, StatsWithDex(16), 12));
	REQUIRE_FALSE(Manager.AddCombatant(2, "Duplicate", true, StatsWithDex(10), 5));
	Manager.SetCombatantCoord(1, { 0, 0 });
	Manager.SetCombatantCoord(2, { 1, 0 });
	REQUIRE(Manager.Count() == 2);
	REQUIRE_FALSE(Manager.IsStarted());

	REQUIRE(Manager.StartEncounter(&Layer));
	REQUIRE(Manager.IsStarted());
	REQUIRE(Manager.Round() == 1);
	REQUIRE(Manager.TurnIndex() == 0);
	// Maior mod DES age primeiro: Guerreiro (DES 16 -> +3) antes do Goblin (DES 8 -> -1).
	REQUIRE(Manager.SlotAt(0).EntityId == 2);
	REQUIRE(Manager.SlotAt(1).EntityId == 1);
	REQUIRE(Manager.CurrentSlot()->EntityId == 2);

	// Iniciativa rolada com seq 1 e 2 e seed derivada de RollSeed.
	REQUIRE(Manager.SlotAt(0).InitiativeRoll.Seq == 2);
	REQUIRE(Manager.SlotAt(1).InitiativeRoll.Seq == 1);
	REQUIRE(Manager.SlotAt(1).InitiativeRoll.Seed == RollSeed(KTestMaster, 1));
	REQUIRE(Manager.SlotAt(0).InitiativeRoll.Modifier == 3);
	REQUIRE(Manager.SlotAt(1).InitiativeRoll.Modifier == -1);
	REQUIRE(Manager.SlotAt(0).Initiative.DexModifier == 3);
	REQUIRE(Manager.SlotAt(1).Initiative.DexModifier == -1);
	REQUIRE(Manager.RollSeq() == 2); // início de turno sem superfície não rolou dados

	// Turno do Guerreiro termina -> Goblin assume (mesma rodada, sem interação de rodada).
	REQUIRE(Manager.EndCurrentTurn(&Layer));
	REQUIRE(Manager.Round() == 1);
	REQUIRE(Manager.TurnIndex() == 1);
	REQUIRE(Manager.CurrentSlot()->EntityId == 1);
	// Fim do turno do Goblin fecha a rodada e volta ao Guerreiro na rodada 2.
	REQUIRE(Manager.EndCurrentTurn(&Layer));
	REQUIRE(Manager.Round() == 2);
	REQUIRE(Manager.TurnIndex() == 0);
	REQUIRE(Manager.CurrentSlot()->EntityId == 2);

	// AdvanceRound encerra turnos até o início da próxima rodada.
	REQUIRE(Manager.AdvanceRound(&Layer));
	REQUIRE(Manager.Round() == 3);
	REQUIRE(Manager.TurnIndex() == 0);
	REQUIRE(Manager.CurrentSlot()->EntityId == 2);
}

TEST_CASE("ACT-02/GRID-14: surface tick on turn start, duration expires at round end", "[turn_manager]")
{
	FSurfaceLayer Layer = MakeLayer();
	Layer.SetTimedSurface({ 1, 1 }, ESurface::ElectrifiedWater, 2, ESurface::Water);

	FCombatTurnManager Manager;
	Manager.Init(KTestMaster);
	REQUIRE(Manager.AddCombatant(1, "Warrior", true, StatsWithDex(14), 12));
	REQUIRE(Manager.AddCombatant(2, "Ranger", false, StatsWithDex(12), 12));
	Manager.SetCombatantCoord(1, { 1, 1 }); // em água eletrificada
	Manager.SetCombatantCoord(2, { 0, 0 }); // piso seco
	REQUIRE(Manager.StartEncounter(&Layer));
	REQUIRE(Manager.CurrentSlot()->EntityId == 1); // DES 14 (+2) > DES 12 (+1)

	const FTurnStartResult& First = Manager.LastTurnStartResult();
	REQUIRE(First.Surface == ESurface::ElectrifiedWater);
	REQUIRE(First.EventCount == 1);
	REQUIRE(First.Events[0].Kind == ETurnStartRollKind::SurfaceTick);
	REQUIRE(First.Events[0].Roll.Seq == 3); // 2 iniciativas + 1º tick
	REQUIRE(First.Events[0].Damage >= 1);
	REQUIRE(First.Events[0].Damage <= 4);
	const FCombatantSlot* Warrior = Manager.FindSlot(1);
	REQUIRE(Warrior != nullptr);
	const std::int32_t HpAfterFirst = 12 - First.Events[0].Damage;
	REQUIRE(Warrior->State.Hp == HpAfterFirst);
	REQUIRE(Layer.RemainingTurnsAt({ 1, 1 }) == 2);

	// Nova rodada: duração 2 -> 1 e o Guerreiro sofre outro tick.
	REQUIRE(Manager.AdvanceRound(&Layer));
	REQUIRE(Manager.Round() == 2);
	REQUIRE(Manager.LastTurnStartResult().Events[0].Kind == ETurnStartRollKind::SurfaceTick);
	REQUIRE(Layer.RemainingTurnsAt({ 1, 1 }) == 1);
	REQUIRE(Layer.SurfaceAt({ 1, 1 }) == ESurface::ElectrifiedWater);

	// Terceira rodada: duração 1 -> 0 reverte para água antes do início do turno;
	// o tick elétrico não ocorre mais (só o custo de terreno difícil permanece).
	REQUIRE(Manager.AdvanceRound(&Layer));
	REQUIRE(Manager.Round() == 3);
	REQUIRE(Layer.SurfaceAt({ 1, 1 }) == ESurface::Water);
	REQUIRE(Layer.RemainingTurnsAt({ 1, 1 }) == 0);
	REQUIRE(Manager.LastTurnStartResult().EventCount == 0);
}

TEST_CASE("LOG: turn start rolls become 22-field FLogEntry with damage and hp", "[turn_manager]")
{
	FSurfaceLayer Layer = MakeLayer();
	Layer.SetSurface({ 2, 2 }, ESurface::ElectrifiedWater);

	FCombatTurnManager Manager;
	Manager.Init(KTestMaster);
	REQUIRE(Manager.AddCombatant(1, "Warrior", true, StatsWithDex(14), 12));
	Manager.SetCombatantCoord(1, { 2, 2 });
	REQUIRE(Manager.StartEncounter(&Layer));

	const FTurnStartResult& Start = Manager.LastTurnStartResult();
	REQUIRE(Start.EventCount == 1);
	FLogEntry Entries[4] = {};
	const std::int32_t EntryCount = Manager.BuildTurnStartLogEntries(Start, "Warrior",
		Manager.Round(), Manager.TurnIndex(), Entries, 4);
	REQUIRE(EntryCount == 1);
	const FLogEntry& Entry = Entries[0];
	REQUIRE(std::strcmp(Entry.Actor, "Warrior") == 0);
	REQUIRE(Entry.Round == 1);
	REQUIRE(Entry.Turn == 0);
	REQUIRE(Entry.Kind == ELogKind::Damage);
	REQUIRE(Entry.Ability != nullptr);
	REQUIRE(std::strcmp(Entry.Ability, "eletrocutado") == 0);
	REQUIRE(Entry.DamageType != nullptr);
	REQUIRE(std::strcmp(Entry.DamageType, "lightning") == 0);
	REQUIRE(Entry.bHasDamage);
	REQUIRE(Entry.Damage == Start.Events[0].Damage);
	REQUIRE(Entry.bHasHpBefore);
	REQUIRE(Entry.HpBefore == 12);
	REQUIRE(Entry.bHasHpAfter);
	REQUIRE(Entry.HpAfter == 12 - Start.Events[0].Damage);
	REQUIRE(Entry.Roll != nullptr);
	REQUIRE(Entry.Roll->Seq == Start.Events[0].Roll.Seq);

	char Json[1024] = {};
	WriteJsonLine(Entry, Json, static_cast<std::int32_t>(sizeof(Json)));
	REQUIRE(std::strstr(Json, "\"kind\":\"damage\"") != nullptr);
	REQUIRE(std::strstr(Json, "\"ability\":\"eletrocutado\"") != nullptr);
	REQUIRE(std::strstr(Json, "\"damage_type\":\"lightning\"") != nullptr);
	REQUIRE(std::strstr(Json, "\"actor\":\"Warrior\"") != nullptr);
	REQUIRE(std::strstr(Json, "\"hp_before\":12") != nullptr);
}

TEST_CASE("GRID-11: ice save on turn start emits save log entry", "[turn_manager]")
{
	// Encontra um Master em que a iniciativa do Warrior (DES 14, +2) e o save de gelo seguem
	// a sequência seq 1 (iniciativa) e seq 2 (save do turno); procura um que falhe no save.
	std::uint64_t FailingMaster = 0;
	for (std::uint64_t Master = 1; Master < 100000; ++Master)
	{
		const FSurfaceSaveResult Save = RollSurfaceSave(RollSeed(Master, 2), ESurface::Ice, 2);
		if (Save.bProne)
		{
			FailingMaster = Master;
			break;
		}
	}
	REQUIRE(FailingMaster != 0);

	FSurfaceLayer Layer = MakeLayer();
	Layer.SetSurface({ 0, 0 }, ESurface::Ice);
	FCombatTurnManager Manager;
	Manager.Init(FailingMaster);
	REQUIRE(Manager.AddCombatant(1, "Warrior", true, StatsWithDex(14), 12));
	Manager.SetCombatantCoord(1, { 0, 0 });
	REQUIRE(Manager.StartEncounter(&Layer));

	const FTurnStartResult& Start = Manager.LastTurnStartResult();
	REQUIRE(Start.EventCount == 1);
	REQUIRE(Start.Events[0].Kind == ETurnStartRollKind::SurfaceSave);
	REQUIRE(Manager.FindSlot(1)->State.Conditions.Has(ECondition::Prone));

	FLogEntry Entries[4] = {};
	REQUIRE(Manager.BuildTurnStartLogEntries(Start, "Warrior", 1, 0, Entries, 4) == 1);
	REQUIRE(Entries[0].Kind == ELogKind::Save);
	REQUIRE(Entries[0].Ability != nullptr);
	REQUIRE(std::strcmp(Entries[0].Ability, "gelo") == 0);
	REQUIRE(Entries[0].bHasTargetValue);
	REQUIRE(Entries[0].TargetValue == KSurfaceSaveDC);
	REQUIRE(Entries[0].Outcome == ELogOutcome::Failure);
}

TEST_CASE("COND-06: downed combatant start turn logs death save", "[turn_manager]")
{
	FSurfaceLayer Layer = MakeLayer();
	FCombatTurnManager Manager;
	Manager.Init(KTestMaster);
	REQUIRE(Manager.AddCombatant(1, "Warrior", true, StatsWithDex(14), 12, 0));
	Manager.SetCombatantCoord(1, { 0, 0 });
	REQUIRE(Manager.StartEncounter(&Layer));

	const FTurnStartResult& Start = Manager.LastTurnStartResult();
	REQUIRE(Start.bDowned);
	REQUIRE(Start.bTurnConsumed);
	REQUIRE(Start.EventCount == 1);
	REQUIRE(Start.Events[0].Kind == ETurnStartRollKind::DeathSave);

	FLogEntry Entries[4] = {};
	REQUIRE(Manager.BuildTurnStartLogEntries(Start, "Warrior", 1, 0, Entries, 4) == 1);
	REQUIRE(Entries[0].Kind == ELogKind::DeathSave);
	const bool _pass = (Entries[0].Outcome == ELogOutcome::Success) || (Entries[0].Outcome == ELogOutcome::Failure); REQUIRE(_pass);
}
