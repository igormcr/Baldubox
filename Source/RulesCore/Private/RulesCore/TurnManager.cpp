#include "RulesCore/TurnManager.h"

#include <algorithm>

namespace rulescore
{
namespace
{
const char* DamageTypeName(EDamageType Type) noexcept
{
	switch (Type)
	{
	case EDamageType::Slashing: return "slashing";
	case EDamageType::Piercing: return "piercing";
	case EDamageType::Bludgeoning: return "bludgeoning";
	case EDamageType::Fire: return "fire";
	case EDamageType::Cold: return "cold";
	case EDamageType::Lightning: return "lightning";
	case EDamageType::Poison: return "poison";
	default: return "fire";
	}
}

const char* SurfaceSaveAbility(ESurface Surface) noexcept
{
	return Surface == ESurface::Grease ? "graxa" : "gelo";
}
} // namespace

void FCombatTurnManager::Init(std::uint64_t InMasterSeed) noexcept
{
	MasterSeedValue = InMasterSeed;
	NextRollSeq = 0;
	CombatantCount = 0;
	CurrentRound = 0;
	CurrentTurnIndex = 0;
	bStarted = false;
	m_LastTurnStartResult = FTurnStartResult{};
	for (FCombatantSlot& Slot : Slots)
	{
		Slot = FCombatantSlot{};
	}
}

bool FCombatTurnManager::AddCombatant(std::int32_t EntityId, const char* Name, bool bPlayer,
	const FCharacterStats& Stats, std::int32_t MaxHp, std::int32_t StartHp) noexcept
{
	if (bStarted || CombatantCount >= KMaxCombatants || FindSlot(EntityId) != nullptr)
	{
		return false;
	}
	FCombatantSlot& Slot = Slots[CombatantCount++];
	Slot = FCombatantSlot{};
	Slot.EntityId = EntityId;
	Slot.Name = Name != nullptr ? Name : "";
	Slot.bPlayer = bPlayer;
	Slot.State.EntityId = EntityId;
	Slot.State.Init(Stats, MaxHp, StartHp);
	return true;
}

const FCombatantSlot* FCombatTurnManager::FindSlot(std::int32_t EntityId) const noexcept
{
	for (std::int32_t Index = 0; Index < CombatantCount; ++Index)
	{
		if (Slots[Index].EntityId == EntityId)
		{
			return &Slots[Index];
		}
	}
	return nullptr;
}

FCombatantSlot* FCombatTurnManager::FindSlot(std::int32_t EntityId) noexcept
{
	for (std::int32_t Index = 0; Index < CombatantCount; ++Index)
	{
		if (Slots[Index].EntityId == EntityId)
		{
			return &Slots[Index];
		}
	}
	return nullptr;
}

const FCombatantSlot* FCombatTurnManager::CurrentSlot() const noexcept
{
	return bStarted && CurrentTurnIndex >= 0 && CurrentTurnIndex < CombatantCount
		? &Slots[CurrentTurnIndex]
		: nullptr;
}

FCombatantSlot* FCombatTurnManager::CurrentSlot() noexcept
{
	return bStarted && CurrentTurnIndex >= 0 && CurrentTurnIndex < CombatantCount
		? &Slots[CurrentTurnIndex]
		: nullptr;
}

void FCombatTurnManager::SetCombatantCoord(std::int32_t EntityId, FGridCoord Coord) noexcept
{
	if (FCombatantSlot* Slot = FindSlot(EntityId))
	{
		Slot->Coord = Coord;
	}
}

bool FCombatTurnManager::StartEncounter(FSurfaceLayer* Surfaces) noexcept
{
	if (CombatantCount <= 0)
	{
		return false;
	}
	for (std::int32_t Index = 0; Index < CombatantCount; ++Index)
	{
		FCombatantSlot& Slot = Slots[Index];
		const std::int32_t DexModifier = Slot.State.Stats.InitiativeModifier();
		const std::uint64_t Seed = RollSeed(MasterSeedValue, ++NextRollSeq);
		FRollRecord Roll = RollInitiative(Seed, DexModifier);
		Roll.Seq = NextRollSeq;
		Slot.InitiativeRoll = Roll;
		Slot.Initiative.DexModifier = DexModifier;
		Slot.Initiative.RawRoll = Roll.Kept[0];
		Slot.Initiative.bPlayer = Slot.bPlayer;
		Slot.Initiative.EntityId = Slot.EntityId;
	}
	std::sort(Slots, Slots + CombatantCount,
		[](const FCombatantSlot& A, const FCombatantSlot& B) noexcept
		{
			return InitiativeComesAfter(A.Initiative, B.Initiative);
		});
	CurrentRound = 1;
	CurrentTurnIndex = 0;
	bStarted = true;
	BeginCurrentTurn(Surfaces);
	return true;
}

FTurnStartResult FCombatTurnManager::BeginCurrentTurn(FSurfaceLayer* Surfaces) noexcept
{
	m_LastTurnStartResult = FTurnStartResult{};
	FCombatantSlot* Slot = CurrentSlot();
	if (Slot == nullptr)
	{
		return m_LastTurnStartResult;
	}
	m_LastTurnStartResult = Slot->State.StartTurn(MasterSeedValue, NextRollSeq, Surfaces, Slot->Coord);
	return m_LastTurnStartResult;
}

bool FCombatTurnManager::EndCurrentTurn(FSurfaceLayer* Surfaces) noexcept
{
	if (!bStarted || CombatantCount <= 0)
	{
		return false;
	}
	if (FCombatantSlot* Slot = CurrentSlot())
	{
		Slot->State.EndTurn();
	}

	if (CurrentTurnIndex + 1 < CombatantCount)
	{
		++CurrentTurnIndex;
		BeginCurrentTurn(Surfaces);
		return true;
	}

	// Fim de rodada: COND-06 expira "só ação bônus" de quem foi curado/ajudado nesta rodada.
	for (std::int32_t Index = 0; Index < CombatantCount; ++Index)
	{
		Slots[Index].State.bBonusActionOnly = false;
	}
	// Fim de rodada: duraÃ§Ãµes de superfÃ­cie decrementam e entÃ£o as interaÃ§Ãµes de rodada rodam.
	++CurrentRound;
	CurrentTurnIndex = 0;
	if (Surfaces != nullptr)
	{
		Surfaces->AdvanceRoundEnd();
		Surfaces->AdvanceRoundStart();
	}
	BeginCurrentTurn(Surfaces);
	return true;
}

bool FCombatTurnManager::AdvanceRound(FSurfaceLayer* Surfaces) noexcept
{
	if (!bStarted || CombatantCount <= 0)
	{
		return false;
	}
	const std::int32_t StartingRound = CurrentRound;
	for (std::int32_t Step = 0; Step < CombatantCount; ++Step)
	{
		if (!EndCurrentTurn(Surfaces))
		{
			return false;
		}
	}
	return CurrentRound > StartingRound;
}

std::int32_t FCombatTurnManager::BuildTurnStartLogEntries(const FTurnStartResult& Result,
	const char* Actor, std::int32_t Round, std::int32_t Turn, FLogEntry Out[],
	std::int32_t MaxEntries) const noexcept
{
	if (Out == nullptr || MaxEntries <= 0)
	{
		return 0;
	}
	const std::int32_t Count = Result.EventCount < MaxEntries ? Result.EventCount : MaxEntries;
	for (std::int32_t Index = 0; Index < Count; ++Index)
	{
		const FTurnRollEvent& Event = Result.Events[Index];
		FLogEntry Entry = MakeLogEntry(Event.Roll);
		Entry.Round = Round;
		Entry.Turn = Turn;
		Entry.Actor = Actor != nullptr ? Actor : "";
		Entry.Target = nullptr;
		Entry.HpBefore = Event.HpBefore;
		Entry.bHasHpBefore = true;
		Entry.HpAfter = Event.HpAfter;
		Entry.bHasHpAfter = true;

		switch (Event.Kind)
		{
		case ETurnStartRollKind::ConditionTick:
			Entry.Kind = ELogKind::Damage;
			Entry.Ability = "queimando";
			Entry.Damage = Event.Damage;
			Entry.bHasDamage = true;
			Entry.DamageType = DamageTypeName(Event.DamageType);
			Entry.Note = "COND-09";
			break;
		case ETurnStartRollKind::SurfaceSave:
			Entry.Kind = ELogKind::Save;
			Entry.Ability = SurfaceSaveAbility(Event.Surface);
			Entry.TargetValue = KSurfaceSaveDC;
			Entry.bHasTargetValue = true;
			Entry.DamageType = nullptr;
			Entry.Conditions = Event.bApplied ? "[\"+prone\"]" : "[]";
			Entry.Note = "GRID-11";
			break;
		case ETurnStartRollKind::SurfaceTick:
			Entry.Kind = ELogKind::Damage;
			Entry.Ability = Event.Surface == ESurface::ElectrifiedWater
				|| Event.Surface == ESurface::ElectrifiedBlood ? "eletrocutado" : "toxina";
			Entry.Damage = Event.Damage;
			Entry.bHasDamage = true;
			Entry.DamageType = DamageTypeName(Event.DamageType);
			Entry.Note = "COND-10/11";
			break;
		case ETurnStartRollKind::DeathSave:
			Entry.Kind = ELogKind::DeathSave;
			Entry.Ability = "death_save";
			Entry.Note = "COND-06";
			break;
		default:
			break;
		}
		Out[Index] = Entry;
	}
	return Count;
}

} // namespace rulescore

