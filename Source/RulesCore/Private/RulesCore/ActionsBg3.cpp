#include "RulesCore/ActionsBg3.h"

#include "RulesCore/Conditions.h"
#include "RulesCore/Damage.h"

namespace rulescore
{
namespace
{

constexpr const char* KAbilityEmpurrar = "empurrar";
constexpr const char* KAbilityArremessar = "arremessar";
constexpr const char* KAbilityQueda = "queda";

std::int32_t FloorDiv(std::int32_t A, std::int32_t B) noexcept
{
	std::int32_t Q = A / B;
	const std::int32_t R = A % B;
	if (R != 0 && A < 0)
	{
		--Q;
	}
	return Q;
}

std::int32_t AbsInt(std::int32_t Value) noexcept
{
	return Value < 0 ? -Value : Value;
}

std::int32_t SignOf(std::int32_t Value) noexcept
{
	return Value > 0 ? 1 : (Value < 0 ? -1 : 0);
}

void CopyText(char* Dest, std::int32_t Capacity, const char* Source) noexcept
{
	if (Dest == nullptr || Capacity <= 0)
	{
		return;
	}
	std::int32_t Index = 0;
	if (Source != nullptr)
	{
		for (; Source[Index] != '\0' && Index + 1 < Capacity; ++Index)
		{
			Dest[Index] = Source[Index];
		}
	}
	Dest[Index] = '\0';
}

ELogOutcome LogOutcomeFromRoll(ERollOutcome Outcome) noexcept
{
	switch (Outcome)
	{
	case ERollOutcome::CritHit: return ELogOutcome::CritHit;
	case ERollOutcome::Hit: return ELogOutcome::Hit;
	case ERollOutcome::Miss: return ELogOutcome::Miss;
	case ERollOutcome::AutoMiss: return ELogOutcome::AutoMiss;
	case ERollOutcome::Success: return ELogOutcome::Success;
	case ERollOutcome::Failure: return ELogOutcome::Failure;
	default: return ELogOutcome::None;
	}
}

ELogOutcome DamageLogOutcome(const FDamageResult& Damage) noexcept
{
	if (Damage.RawAmount <= 0)
	{
		return ELogOutcome::Applied;
	}
	if (Damage.ModifiedAmount == 0)
	{
		return ELogOutcome::Immune;
	}
	if (Damage.ModifiedAmount > Damage.RawAmount)
	{
		return ELogOutcome::Vulnerable;
	}
	if (Damage.ModifiedAmount < Damage.RawAmount)
	{
		return ELogOutcome::Resisted;
	}
	return ELogOutcome::Applied;
}

FRollRecord RollOnSeq(const FCombatTurnManager& Turn, std::int32_t Seq, std::int32_t Count,
	std::int32_t Sides, std::int32_t Modifier, EAdvantage Advantage) noexcept
{
	FRollRecord Record = Roll(RollSeed(Turn.MasterSeed(), Seq), Count, Sides, Modifier, Advantage);
	Record.Seq = Seq;
	return Record;
}

FRollRecord AttackOnSeq(const FCombatTurnManager& Turn, std::int32_t Seq, std::int32_t Modifier,
	std::int32_t TargetAC, EAdvantage Advantage) noexcept
{
	FRollRecord Record = RollAttack(RollSeed(Turn.MasterSeed(), Seq), Modifier, TargetAC, Advantage);
	Record.Seq = Seq;
	return Record;
}

FRollRecord CheckOnSeq(const FCombatTurnManager& Turn, std::int32_t Seq, std::int32_t Modifier,
	std::int32_t DC, EAdvantage Advantage) noexcept
{
	FRollRecord Record = RollCheck(RollSeed(Turn.MasterSeed(), Seq), Modifier, DC, Advantage);
	Record.Seq = Seq;
	return Record;
}

bool IsOccupied(const FCombatTurnManager& Turn, FGridCoord Coord, std::int32_t ExcludeId) noexcept
{
	for (std::int32_t Index = 0; Index < Turn.Count(); ++Index)
	{
		const FCombatantSlot& Slot = Turn.SlotAt(Index);
		if (Slot.EntityId != ExcludeId && Slot.Coord.X == Coord.X && Slot.Coord.Y == Coord.Y)
		{
			return true;
		}
	}
	return false;
}

ESurface SurfaceAt(const FGridMap& Map, const FSurfaceLayer* Surfaces, FGridCoord Coord) noexcept
{
	return Surfaces != nullptr ? Surfaces->SurfaceAt(Coord) : Map.SurfaceAt(Coord);
}

FSurfaceEntryResult EnterSurfaceTracked(FCombatTurnManager& Turn, FCombatantState& State,
	ESurface Surface) noexcept
{
	std::int32_t Seq = Turn.RollSeq();
	FSurfaceEntryResult Result = State.EnterSurface(Surface, Turn.MasterSeed(), Seq);
	while (Turn.RollSeq() < Seq)
	{
		Turn.AllocateRollSeq();
	}
	return Result;
}

std::int32_t WeaponAbilityModifier(const FCombatantState& State, const FWeaponProfile& Weapon) noexcept
{
	const FAttributeSet& Attributes = State.Stats.Attributes;
	std::int32_t Modifier = Attributes.Modifier(Weapon.AttackAbility);
	if (Weapon.bFinesse)
	{
		const std::int32_t Dex = Attributes.Modifier(EAttribute::Dexterity);
		if (Dex > Modifier)
		{
			Modifier = Dex;
		}
	}
	return Modifier;
}

struct FPushOutcome
{
	FGridCoord From{};
	FGridCoord To{};
	bool bMoved = false;
	bool bFell = false;
	bool bProne = false;
	bool bBurning = false;
	bool bRemovedBurning = false;
	FFallResult Fall;
	FDamageResult Damage;
};

/**
 * SHV-05 — trajeto de empurrão/arremesso em linha reta (8 direções), passo a passo.
 * Nível igual avança; nível menor cai (DMG-10) e encerra; bloqueio/ocupado/borda/nível maior para.
 * O movimento é forçado: não dispara salvaguarda de gelo/graxa; fogo aplica Queimando, água remove.
 */
FPushOutcome PushTarget(FCombatTurnManager& Turn, const FGridMap& Map, FSurfaceLayer* Surfaces,
	FCombatantSlot& TargetSlot, FGridCoord PusherCoord, std::int32_t MaxSteps,
	FAbilityResult* Out, std::int32_t RefSeq) noexcept
{
	FPushOutcome Outcome;
	Outcome.From = TargetSlot.Coord;
	Outcome.To = TargetSlot.Coord;

	FCombatantState& TargetState = TargetSlot.State;
	Outcome.Damage.HpBefore = TargetState.Hp;
	Outcome.Damage.HpAfter = TargetState.Hp;
	if (MaxSteps <= 0)
	{
		return Outcome;
	}

	const std::int32_t DirX = SignOf(TargetSlot.Coord.X - PusherCoord.X);
	const std::int32_t DirY = SignOf(TargetSlot.Coord.Y - PusherCoord.Y);
	if (DirX == 0 && DirY == 0)
	{
		return Outcome;
	}

	FGridCoord Current = TargetSlot.Coord;
	std::int32_t CurrentHeight = Map.HeightDmAt(Current);
	const std::int32_t TargetId = TargetSlot.EntityId;

	for (std::int32_t Step = 0; Step < MaxSteps; ++Step)
	{
		const FGridCoord Next{ Current.X + DirX, Current.Y + DirY };
		if (!Map.InBounds(Next) || !Map.IsWalkable(Next) || IsOccupied(Turn, Next, TargetId))
		{
			break;
		}
		const std::int32_t NextHeight = Map.HeightDmAt(Next);
		if (NextHeight > CurrentHeight)
		{
			break;
		}
		if (NextHeight < CurrentHeight)
		{
			// SHV-05: nível menor -> cai nesse tile e o empurrão termina.
			Turn.SetCombatantCoord(TargetId, Next);
			Current = Next;
			Outcome.To = Next;
			Outcome.bMoved = true;
			Outcome.bFell = true;

			const std::int32_t FallDm = CurrentHeight - NextHeight;
			const FFallResult Fall = ResolveFall(FallDm, TargetState.MaxHp, TargetState.DamageProfile);
			FDamageResult DamageResult;
			DamageResult.HpBefore = TargetState.Hp;
			DamageResult.HpAfter = TargetState.Hp;
			if (Fall.RawDamage > 0)
			{
				DamageResult = TargetState.ApplyDamage(Fall.RawDamage, EDamageType::Bludgeoning, false);
			}
			Outcome.Fall = Fall;
			Outcome.Damage = DamageResult;

			if (Fall.RawDamage > 0)
			{
				if (Out != nullptr)
				{
					FAbilityRoll& Event = Out->AddRoll();
					Event.Kind = ELogKind::Damage;
					Event.Ability = KAbilityQueda;
					Event.Outcome = DamageLogOutcome(DamageResult);
					if (RefSeq != 0)
					{
						Event.Ref = RefSeq;
						Event.bHasRef = true;
					}
					Event.DamageType = DamageTypeName(EDamageType::Bludgeoning);
					Event.Damage = DamageResult.AppliedDamage;
					Event.bHasDamage = true;
					Event.HpBefore = DamageResult.HpBefore;
					Event.HpAfter = DamageResult.HpAfter;
					Event.bHasHp = true;
				}
			}
			if (Fall.bProne)
			{
				TargetState.Conditions.Apply(ECondition::Prone, EDurationUnit::Turns, KAbilityFallProneTurns);
				Outcome.bProne = true;
				if (Out != nullptr && Fall.RawDamage > 0)
				{
					FAbilityRoll& Event = Out->Rolls[Out->RollCount - 1];
					CopyText(Event.Conditions, static_cast<std::int32_t>(sizeof(Event.Conditions)), "[\"+prone\"]");
				}
			}
			break;
		}

		// Nível igual: o alvo avança (SHV-05). Fogo aplica Queimando; água remove Queimando/Dip.
		Turn.SetCombatantCoord(TargetId, Next);
		Current = Next;
		CurrentHeight = NextHeight;
		Outcome.To = Next;
		Outcome.bMoved = true;

		const ESurface Surface = SurfaceAt(Map, Surfaces, Next);
		const FSurfaceTurnStart Info = TurnStartForSurface(Surface);
		if (Info.bAppliesBurning && !TargetState.IsDowned())
		{
			TargetState.Conditions.Apply(ECondition::Burning, EDurationUnit::Turns,
				Info.BurningTurns > 0 ? Info.BurningTurns : 1);
			Outcome.bBurning = true;
		}
		if (Info.bRemovesBurning)
		{
			TargetState.Conditions.Remove(ECondition::Burning);
			Outcome.bRemovedBurning = true;
		}
		if (Info.bRemovesDips)
		{
			TargetState.ClearWeaponDip();
		}
	}

	if (!Outcome.bMoved)
	{
		Outcome.To = Outcome.From;
	}
	return Outcome;
}

FGridCoord FindThrowLandingCoord(const FCombatTurnManager& Turn, const FGridMap& Map,
	FGridCoord TargetCoord, std::int32_t PayloadId) noexcept
{
	auto IsFree = [&](FGridCoord Coord) noexcept
	{
		return Map.InBounds(Coord) && Map.IsWalkable(Coord)
			&& !IsOccupied(Turn, Coord, PayloadId);
	};
	if (IsFree(TargetCoord))
	{
		return TargetCoord;
	}
	static constexpr FGridCoord Offsets[8] = {
		{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 },
		{ 1, 1 }, { 1, -1 }, { -1, 1 }, { -1, -1 },
	};
	for (const FGridCoord& Offset : Offsets)
	{
		const FGridCoord Candidate{ TargetCoord.X + Offset.X, TargetCoord.Y + Offset.Y };
		if (IsFree(Candidate))
		{
			return Candidate;
		}
	}
	if (const FCombatantSlot* Payload = Turn.FindSlot(PayloadId))
	{
		return Payload->Coord;
	}
	return TargetCoord;
}

} // namespace

std::int32_t JumpRangeTiles(std::int32_t Strength) noexcept
{
	std::int32_t Modifier = FloorDiv(Strength - 10, 2);
	if (Modifier < 0)
	{
		Modifier = 0;
	}
	return (45 + 10 * Modifier) / 15;
}

std::int32_t ThrowMaxWeightGrams(std::int32_t Strength) noexcept
{
	if (Strength <= 0)
	{
		return 0;
	}
	return 2 * Strength * Strength * 100;
}

std::int32_t ThrowRangeMeters(std::int32_t Strength, std::int32_t WeightGrams) noexcept
{
	if (WeightGrams <= 0)
	{
		return KThrowMaxRangeMeters;
	}
	const std::int64_t StrengthSq = static_cast<std::int64_t>(Strength) * Strength;
	const std::int64_t Numerator = 3000LL * StrengthSq - 8LL * WeightGrams;
	const std::int64_t Denominator = 2LL * WeightGrams;
	std::int32_t Range = static_cast<std::int32_t>(Numerator / Denominator);
	if (Range < KThrowMinRangeMeters)
	{
		Range = KThrowMinRangeMeters;
	}
	if (Range > KThrowMaxRangeMeters)
	{
		Range = KThrowMaxRangeMeters;
	}
	return Range;
}

std::int32_t ThrowRangeTiles(std::int32_t Strength, std::int32_t WeightGrams) noexcept
{
	const std::int32_t Tiles = (ThrowRangeMeters(Strength, WeightGrams) * 2) / 3;
	return Tiles < 2 ? 2 : Tiles;
}

void FActionsBg3Runtime::Init(FCombatTurnManager& InTurnManager, const FGridMap& InMap,
	FSurfaceLayer* InSurfaces) noexcept
{
	Turn = &InTurnManager;
	Map = &InMap;
	Surfaces = InSurfaces;
	for (std::int32_t Index = 0; Index < KMaxCombatants; ++Index)
	{
		TeamEntityIds[Index] = 0;
		TeamIds[Index] = 0;
	}
	TeamCount = 0;
}

bool FActionsBg3Runtime::Register(std::int32_t EntityId, std::int32_t Team) noexcept
{
	if (EntityId == 0 || TeamCount >= KMaxCombatants)
	{
		return false;
	}
	for (std::int32_t Index = 0; Index < TeamCount; ++Index)
	{
		if (TeamEntityIds[Index] == EntityId)
		{
			return false;
		}
	}
	TeamEntityIds[TeamCount] = EntityId;
	TeamIds[TeamCount] = Team;
	++TeamCount;
	return true;
}

std::int32_t FActionsBg3Runtime::TeamOf(std::int32_t EntityId) const noexcept
{
	for (std::int32_t Index = 0; Index < TeamCount; ++Index)
	{
		if (TeamEntityIds[Index] == EntityId)
		{
			return TeamIds[Index];
		}
	}
	// Não registrado: cada entidade é hostil às demais (nunca aliada por acidente).
	return -(EntityId + 1);
}

bool FActionsBg3Runtime::IsAlly(std::int32_t A, std::int32_t B) const noexcept
{
	return TeamOf(A) == TeamOf(B);
}

ERulesError FActionsBg3Runtime::ValidateActor(std::int32_t ActorId, FCombatantSlot*& OutSlot) noexcept
{
	OutSlot = nullptr;
	if (Turn == nullptr || Map == nullptr)
	{
		return ERulesError::InvalidTarget;
	}
	FCombatantSlot* Slot = Turn->FindSlot(ActorId);
	if (Slot == nullptr)
	{
		return ERulesError::InvalidTarget;
	}
	if (!Turn->IsStarted() || Turn->CurrentSlot() == nullptr || Turn->CurrentSlot()->EntityId != ActorId)
	{
		return ERulesError::NotYourTurn;
	}
	if (Slot->State.IsDead() || Slot->State.Conditions.IsIncapacitated()
		|| Slot->State.Conditions.Has(ECondition::Prone))
	{
		return ERulesError::InvalidTarget;
	}
	OutSlot = Slot;
	return ERulesError::None;
}

FAbilityResult FActionsBg3Runtime::Jump(std::int32_t ActorId, FGridCoord Destination) noexcept
{
	FAbilityResult Out;
	Out.Ability = EAbilityId::Jump;
	FCombatantSlot* ActorSlot = nullptr;
	Out.Error = ValidateActor(ActorId, ActorSlot);
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}
	FCombatantState& Actor = ActorSlot->State;
	const FGridCoord Origin = ActorSlot->Coord;
	const std::int32_t DeltaX = Destination.X - Origin.X;
	const std::int32_t DeltaY = Destination.Y - Origin.Y;
	const std::int32_t AbsX = AbsInt(DeltaX);
	const std::int32_t AbsY = AbsInt(DeltaY);
	if (AbsX != 0 && AbsY != 0 && AbsX != AbsY)
	{
		Out.Error = ERulesError::InvalidTarget; // JMP-03: só 8 direções em linha reta
		return Out;
	}
	const std::int32_t Steps = AbsX > AbsY ? AbsX : AbsY;
	if (Steps <= 0)
	{
		Out.Error = ERulesError::InvalidTarget;
		return Out;
	}
	const std::int32_t Strength = Actor.Stats.Attributes.Get(EAttribute::Strength);
	const std::int32_t Range = JumpRangeTiles(Strength);
	if (Steps > Range)
	{
		Out.Error = ERulesError::OutOfRange; // JMP-02
		return Out;
	}
	if (!Map->InBounds(Destination) || !Map->IsWalkable(Destination)
		|| IsOccupied(*Turn, Destination, ActorId))
	{
		Out.Error = ERulesError::InvalidTarget; // JMP-04/JMP-07
		return Out;
	}
	const std::int32_t DirX = SignOf(DeltaX);
	const std::int32_t DirY = SignOf(DeltaY);
	for (std::int32_t Step = 1; Step < Steps; ++Step)
	{
		const FGridCoord Coord{ Origin.X + DirX * Step, Origin.Y + DirY * Step };
		const ETile Tile = Map->TileAt(Coord);
		// JMP-03: salta por cima de `=`, `~`, `i`, `o`, `*`, `s`, criaturas e vãos;
		// não pode atravessar `#`/`P` (nem outros bloqueios como arvore/movel).
		if (Tile != ETile::LowWall && !IsWalkableTile(Tile))
		{
			Out.Error = ERulesError::InvalidTarget;
			return Out;
		}
	}
	const std::int32_t ActorHeight = Map->HeightDmAt(Origin);
	const std::int32_t DestinationHeight = Map->HeightDmAt(Destination);
	if (AbsInt(DestinationHeight - ActorHeight) > Range * KDmPerTile)
	{
		Out.Error = ERulesError::InvalidTarget; // JMP-04
		return Out;
	}

	if (!Actor.Economy.CanSpend(EActionResource::BonusAction))
	{
		Out.Error = ERulesError::NoResource; // JMP-01
		return Out;
	}
	const std::int32_t MoveCost = MovementCostForTiles(KJumpMoveCostTiles, false,
		Actor.Stats.MovementCostPercent());
	if (!Actor.Economy.CanSpend(EActionResource::Movement, MoveCost))
	{
		Out.Error = ERulesError::NoMovement; // JMP-01
		return Out;
	}

	Out.Error = Actor.SpendAction(EActionResource::BonusAction);
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}
	Actor.Economy.SpendMovement(KJumpMoveCostTiles, false, Actor.Stats.MovementCostPercent());
	Out.bActorMoved = true;
	Out.ActorFrom = Origin;
	Out.ActorTo = Destination;
	Turn->SetCombatantCoord(ActorId, Destination);

	Out.HpBefore = Actor.Hp;
	Out.HpAfter = Actor.Hp;

	// JMP-05: ao descer, sofre queda (DMG-10) pela diferença de altura.
	const std::int32_t FallDm = ActorHeight - DestinationHeight;
	if (FallDm > 0)
	{
		const FFallResult Fall = ResolveFall(FallDm, Actor.MaxHp, Actor.DamageProfile);
		Out.ActorFall = Fall;
		Out.bActorFell = Fall.RawDamage > 0 || Fall.bProne;
		if (Fall.RawDamage > 0)
		{
			const FDamageResult Damage = Actor.ApplyDamage(Fall.RawDamage, EDamageType::Bludgeoning, false);
			Out.Damage = Damage;
			FAbilityRoll& Event = Out.AddRoll();
			Event.Kind = ELogKind::Damage;
			Event.Ability = KAbilityQueda;
			Event.Outcome = DamageLogOutcome(Damage);
			Event.DamageType = DamageTypeName(EDamageType::Bludgeoning);
			Event.Damage = Damage.AppliedDamage;
			Event.bHasDamage = true;
			Event.HpBefore = Damage.HpBefore;
			Event.HpAfter = Damage.HpAfter;
			Event.bHasHp = true;
		}
		if (Fall.bProne)
		{
			Actor.Conditions.Apply(ECondition::Prone, EDurationUnit::Turns, KAbilityFallProneTurns);
			Out.bActorProne = true;
		}
	}

	// JMP-05: pousar em `*`/`o`/`i`/`~` aplica o efeito do tile (entrar no tile).
	const ESurface LandingSurface = SurfaceAt(*Map, Surfaces, Destination);
	const FSurfaceEntryResult Entry = EnterSurfaceTracked(*Turn, Actor, LandingSurface);
	if (Entry.bProne)
	{
		Out.bActorProne = true;
	}
	Out.HpAfter = Actor.Hp;
	return Out;
}

FAbilityResult FActionsBg3Runtime::Shove(std::int32_t ActorId, std::int32_t TargetId) noexcept
{
	FAbilityResult Out;
	Out.Ability = EAbilityId::Shove;
	FCombatantSlot* ActorSlot = nullptr;
	Out.Error = ValidateActor(ActorId, ActorSlot);
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}
	FCombatantSlot* TargetSlot = Turn->FindSlot(TargetId);
	if (TargetSlot == nullptr || TargetSlot->State.IsDead())
	{
		Out.Error = ERulesError::InvalidTarget;
		return Out;
	}
	if (TargetSlot == ActorSlot)
	{
		Out.Error = ERulesError::InvalidTarget;
		return Out;
	}
	if (ChebyshevDistance(ActorSlot->Coord, TargetSlot->Coord) != KShoveRangeTiles)
	{
		Out.Error = ERulesError::OutOfRange; // SHV-01
		return Out;
	}
	const std::int32_t HeightA = Map->HeightDmAt(ActorSlot->Coord);
	const std::int32_t HeightT = Map->HeightDmAt(TargetSlot->Coord);
	if (AbsInt(HeightA - HeightT) > KShoveHeightToleranceDm)
	{
		Out.Error = ERulesError::InvalidTarget; // SHV-01
		return Out;
	}
	FCombatantState& ActorState = ActorSlot->State;
	FCombatantState& TargetState = TargetSlot->State;
	const std::int32_t Strength = ActorState.Stats.Attributes.Get(EAttribute::Strength);
	if (TargetState.WeightGrams > ShoveWeightLimitGrams(Strength))
	{
		Out.Error = ERulesError::TooHeavy; // SHV-03, sem rolagem
		return Out;
	}
	if (!ActorState.Economy.CanSpend(EActionResource::BonusAction))
	{
		Out.Error = ERulesError::NoResource; // SHV-01
		return Out;
	}

	Out.HpBefore = TargetState.Hp;
	Out.HpAfter = TargetState.Hp;
	Out.TargetFrom = TargetSlot->Coord;
	Out.TargetTo = TargetSlot->Coord;
	Out.Error = ActorState.SpendAction(EActionResource::BonusAction);
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}

	std::int32_t ShoveRollSeq = 0;
	if (!IsAlly(ActorId, TargetId))
	{
		const std::int32_t Seq = Turn->AllocateRollSeq();
		const FRollRecord Check = CheckOnSeq(*Turn, Seq, ActorState.AthleticsBonus(),
			TargetState.PassiveShoveDC(), EAdvantage::None);
		FAbilityRoll& Event = Out.AddRoll();
		Event.Roll = Check;
		Event.Kind = ELogKind::Check;
		Event.Ability = KAbilityEmpurrar;
		Event.TargetValue = TargetState.PassiveShoveDC();
		Event.bHasTargetValue = true;
		Event.Outcome = Check.Outcome == ERollOutcome::Success ? ELogOutcome::Success : ELogOutcome::Failure;
		Event.HpBefore = TargetState.Hp;
		Event.HpAfter = TargetState.Hp;
		Event.bHasHp = true;
		if (Check.Outcome != ERollOutcome::Success)
		{
			return Out; // SHV-02: falha gasta a ação bônus, alvo não se move
		}
		ShoveRollSeq = Seq;
	}
	Out.bHit = true;

	const std::int32_t Steps = ShoveDistanceTiles(Strength, TargetState.WeightGrams);
	const FPushOutcome Push = PushTarget(*Turn, *Map, Surfaces, *TargetSlot, ActorSlot->Coord,
		Steps, &Out, ShoveRollSeq);
	Out.TargetFrom = Push.From;
	Out.TargetTo = Push.To;
	Out.bTargetMoved = Push.bMoved;
	Out.bTargetFell = Push.bFell;
	Out.bTargetProne = Push.bProne;
	Out.bTargetBurning = Push.bBurning;
	Out.Fall = Push.Fall;
	Out.Damage = Push.Damage;
	Out.HpAfter = TargetState.Hp;
	return Out;
}

FAbilityResult FActionsBg3Runtime::ResolveThrow(std::int32_t ActorId, EThrowKind Kind,
	std::int32_t WeightGrams, const FWeaponProfile* Weapon, std::int32_t CreatureId,
	FGridCoord TargetCoord) noexcept
{
	FAbilityResult Out;
	Out.Ability = EAbilityId::Throw;
	FCombatantSlot* ActorSlot = nullptr;
	Out.Error = ValidateActor(ActorId, ActorSlot);
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}

	std::int32_t PayloadWeight = WeightGrams;
	if (Kind == EThrowKind::Weapon)
	{
		if (Weapon == nullptr)
		{
			Out.Error = ERulesError::InvalidTarget;
			return Out;
		}
		PayloadWeight = Weapon->WeightGrams;
	}
	else if (Kind == EThrowKind::Creature)
	{
		if (CreatureId == 0 || CreatureId == ActorId)
		{
			Out.Error = ERulesError::InvalidTarget;
			return Out;
		}
		FCombatantSlot* PayloadSlot = Turn->FindSlot(CreatureId);
		if (PayloadSlot == nullptr || PayloadSlot->State.IsDead())
		{
			Out.Error = ERulesError::InvalidTarget;
			return Out;
		}
		PayloadWeight = PayloadSlot->State.WeightGrams;
	}
	if (PayloadWeight <= 0)
	{
		Out.Error = ERulesError::InvalidTarget;
		return Out;
	}

	FCombatantState& ActorState = ActorSlot->State;
	const std::int32_t Strength = ActorState.Stats.Attributes.Get(EAttribute::Strength);
	const std::int32_t StrengthModifier = ActorState.Stats.Attributes.Modifier(EAttribute::Strength);

	// THR-02 — peso máximo FOR^2/5 kg.
	if (PayloadWeight > ThrowMaxWeightGrams(Strength))
	{
		Out.Error = ERulesError::TooHeavy;
		return Out;
	}
	// THR-03/04 — alcance em tiles e LoS para o tile alvo.
	if (!Map->InBounds(TargetCoord))
	{
		Out.Error = ERulesError::OutOfRange;
		return Out;
	}
	if (ChebyshevDistance(ActorSlot->Coord, TargetCoord) > ThrowRangeTiles(Strength, PayloadWeight))
	{
		Out.Error = ERulesError::OutOfRange;
		return Out;
	}
	if (!Map->HasLineOfSight(ActorSlot->Coord, TargetCoord))
	{
		Out.Error = ERulesError::NoLineOfSight;
		return Out;
	}

	FCombatantSlot* TargetSlot = nullptr;
	for (std::int32_t Index = 0; Index < Turn->Count(); ++Index)
	{
		FCombatantSlot& Candidate = Turn->SlotAt(Index);
		if (Candidate.EntityId == CreatureId || Candidate.EntityId == ActorId)
		{
			continue;
		}
		if (Candidate.Coord.X == TargetCoord.X && Candidate.Coord.Y == TargetCoord.Y
			&& !Candidate.State.IsDead())
		{
			TargetSlot = &Candidate;
			break;
		}
	}

	Out.Error = ActorState.SpendAction(EActionResource::Action); // THR-01
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}

	// THR-07 — criatura arremessada exige d20 + Atletismo vs CD passiva da criatura.
	FCombatantSlot* PayloadSlot = Kind == EThrowKind::Creature ? Turn->FindSlot(CreatureId) : nullptr;
	if (Kind == EThrowKind::Creature && PayloadSlot != nullptr)
	{
		const std::int32_t Seq = Turn->AllocateRollSeq();
		const FRollRecord Check = CheckOnSeq(*Turn, Seq, ActorState.AthleticsBonus(),
			PayloadSlot->State.PassiveShoveDC(), EAdvantage::None);
		FAbilityRoll& Event = Out.AddRoll();
		Event.Roll = Check;
		Event.Kind = ELogKind::Check;
		Event.Ability = KAbilityArremessar;
		Event.TargetValue = PayloadSlot->State.PassiveShoveDC();
		Event.bHasTargetValue = true;
		Event.Outcome = Check.Outcome == ERollOutcome::Success ? ELogOutcome::Success : ELogOutcome::Failure;
		Event.HpBefore = PayloadSlot->State.Hp;
		Event.HpAfter = PayloadSlot->State.Hp;
		Event.bHasHp = true;
		if (Check.Outcome != ERollOutcome::Success)
		{
			return Out; // falha = ação gasta
		}
	}

	// THR-05/06 — especificação do dano do projétil.
	std::int32_t DiceCount = 0;
	std::int32_t DiceSides = 0;
	std::int32_t FlatBonus = 0;
	EDamageType DamageType = EDamageType::Bludgeoning;
	if (Kind == EThrowKind::Weapon && Weapon != nullptr && Weapon->bThrowable)
	{
		DiceCount = Weapon->DamageDiceCount;
		DiceSides = Weapon->DamageDiceSides;
		FlatBonus = Weapon->FlatDamageBonus;
		if (Weapon->bAddsAbilityModifierToDamage)
		{
			FlatBonus += WeaponAbilityModifier(ActorState, *Weapon);
		}
		DamageType = Weapon->DamageType;
	}
	else
	{
		if (PayloadWeight < KThrowLightMaxGrams)
		{
			DiceCount = 0;
			FlatBonus = KThrowLightDamage;
		}
		else if (PayloadWeight <= KThrowMediumMaxGrams)
		{
			DiceCount = 1;
			DiceSides = 4;
		}
		else
		{
			DiceCount = 2;
			DiceSides = 4;
		}
		DamageType = EDamageType::Bludgeoning;
	}

	if (TargetSlot != nullptr)
	{
		FCombatantState& TargetState = TargetSlot->State;
		Out.HpBefore = TargetState.Hp;
		Out.HpAfter = TargetState.Hp;

		// THR-04 — ataque à distância d20 + FOR + prof contra a CA da criatura no tile alvo.
		const std::int32_t Proficiency = (Kind == EThrowKind::Weapon && Weapon != nullptr && !Weapon->bProficient)
			? 0 : ProficiencyBonus(ActorState.Stats.Level);
		const std::int32_t AttackModifier = StrengthModifier + Proficiency;
		const std::int32_t AttackSeq = Turn->AllocateRollSeq();
		const FRollRecord AttackRoll = AttackOnSeq(*Turn, AttackSeq, AttackModifier,
			TargetState.ArmorClass, EAdvantage::None);
		FAbilityRoll& AttackEvent = Out.AddRoll();
		AttackEvent.Roll = AttackRoll;
		AttackEvent.Kind = ELogKind::Attack;
		AttackEvent.Ability = KAbilityArremessar;
		AttackEvent.TargetValue = TargetState.ArmorClass;
		AttackEvent.bHasTargetValue = true;
		AttackEvent.Outcome = LogOutcomeFromRoll(AttackRoll.Outcome);
		AttackEvent.HpBefore = TargetState.Hp;
		AttackEvent.HpAfter = TargetState.Hp;
		AttackEvent.bHasHp = true;

		Out.bHit = AttackRoll.Outcome == ERollOutcome::Hit || AttackRoll.Outcome == ERollOutcome::CritHit;
		Out.bCritical = AttackRoll.Outcome == ERollOutcome::CritHit;
		if (Out.bHit)
		{
			// THR-05/06 — dano; crítico dobra os dados (DICE-06).
			const std::int32_t DiceMultiplier = Out.bCritical ? 2 : 1;
			std::int32_t DamageEventIndex = -1;
			std::int32_t TotalRaw = 0;
			if (DiceCount > 0)
			{
				const std::int32_t Seq = Turn->AllocateRollSeq();
				const FRollRecord DamageRoll = RollOnSeq(*Turn, Seq, DiceCount * DiceMultiplier,
					DiceSides, FlatBonus, EAdvantage::None);
				FAbilityRoll& Event = Out.AddRoll();
				Event.Roll = DamageRoll;
				Event.Kind = ELogKind::Damage;
				Event.Ability = KAbilityArremessar;
				Event.Ref = AttackSeq;
				Event.bHasRef = true;
				DamageEventIndex = Out.RollCount - 1;
				TotalRaw = DamageRoll.Total;
			}
			else
			{
				FAbilityRoll& Event = Out.AddRoll();
				Event.Kind = ELogKind::Damage;
				Event.Ability = KAbilityArremessar;
				Event.Ref = AttackSeq;
				Event.bHasRef = true;
				Event.Roll.Seq = 0;
				Event.Roll.Seed = 0;
				Event.Roll.Total = FlatBonus;
				CopyText(Event.Roll.Expression, sizeof(Event.Roll.Expression), "1");
				DamageEventIndex = Out.RollCount - 1;
				TotalRaw = FlatBonus;
			}
			const FDamageResult Damage = TargetState.ApplyDamage(TotalRaw, DamageType, Out.bCritical);
			Out.Damage = Damage;
			Out.HpAfter = TargetState.Hp;
			if (DamageEventIndex >= 0)
			{
				FAbilityRoll& Event = Out.Rolls[DamageEventIndex];
				Event.Outcome = DamageLogOutcome(Damage);
				Event.DamageType = DamageTypeName(DamageType);
				Event.Damage = Damage.AppliedDamage;
				Event.bHasDamage = true;
				Event.HpBefore = Damage.HpBefore;
				Event.HpAfter = Damage.HpAfter;
				Event.bHasHp = true;
			}
			AttackEvent.HpBefore = Damage.HpBefore;
			AttackEvent.HpAfter = Damage.HpAfter;

			if (!TargetState.IsDead())
			{
				// THR-08 — peso arremessado > peso_alvo/2 empurra 1 tile; > peso_alvo deixa Caído 1 turno.
				const bool bPush = 2LL * PayloadWeight > static_cast<std::int64_t>(TargetState.WeightGrams);
				const bool bHeavyProne = PayloadWeight > TargetState.WeightGrams;
				if (bHeavyProne)
				{
					TargetState.Conditions.Apply(ECondition::Prone, EDurationUnit::Turns, KThrowProneTurns);
					Out.bTargetProne = true;
				}
				if (bPush)
				{
					const FPushOutcome Push = PushTarget(*Turn, *Map, Surfaces, *TargetSlot,
						ActorSlot->Coord, 1, &Out, AttackSeq);
					Out.TargetFrom = Push.From;
					Out.TargetTo = Push.To;
					Out.bTargetMoved = Push.bMoved;
					if (Push.bFell)
					{
						Out.bTargetFell = true;
						Out.TargetFall = Push.Fall;
						Out.TargetFallDamage = Push.Damage;
					}
					if (Push.bProne)
					{
						Out.bTargetProne = true;
					}
					if (Push.bBurning)
					{
						Out.bTargetBurning = true;
					}
				}
				Out.HpAfter = TargetState.Hp;
			}
		}
	}

	// THR-07/09 — criatura arremessada sempre pousa Caída 1 turno (mesmo se o ataque errar o alvo)
	// e sofre queda se houver desnível.
	if (Kind == EThrowKind::Creature && PayloadSlot != nullptr && !PayloadSlot->State.IsDead())
	{
		FCombatantState& PayloadState = PayloadSlot->State;
		const FGridCoord PayloadOrigin = PayloadSlot->Coord;
		const FGridCoord Landing = FindThrowLandingCoord(*Turn, *Map, TargetCoord, CreatureId);
		Out.PayloadFrom = PayloadOrigin;
		Out.PayloadTo = Landing;
		if (Landing.X != PayloadOrigin.X || Landing.Y != PayloadOrigin.Y)
		{
			Turn->SetCombatantCoord(CreatureId, Landing);
			Out.bPayloadMoved = true;
		}
		PayloadState.Conditions.Apply(ECondition::Prone, EDurationUnit::Turns, KThrowProneTurns);
		Out.bPayloadProne = true;

		const std::int32_t FallDm = Map->HeightDmAt(PayloadOrigin) - Map->HeightDmAt(Landing);
		if (FallDm > 0)
		{
			const FFallResult Fall = ResolveFall(FallDm, PayloadState.MaxHp, PayloadState.DamageProfile);
			Out.PayloadFall = Fall;
			FDamageResult PayloadDamage;
			PayloadDamage.HpBefore = PayloadState.Hp;
			PayloadDamage.HpAfter = PayloadState.Hp;
			if (Fall.RawDamage > 0)
			{
				PayloadDamage = PayloadState.ApplyDamage(Fall.RawDamage, EDamageType::Bludgeoning, false);
				FAbilityRoll& Event = Out.AddRoll();
				Event.Kind = ELogKind::Damage;
				Event.Ability = KAbilityQueda;
				Event.Outcome = DamageLogOutcome(PayloadDamage);
				Event.DamageType = DamageTypeName(EDamageType::Bludgeoning);
				Event.Damage = PayloadDamage.AppliedDamage;
				Event.bHasDamage = true;
				Event.HpBefore = PayloadDamage.HpBefore;
				Event.HpAfter = PayloadDamage.HpAfter;
				Event.bHasHp = true;
				Out.bPayloadFell = true;
			}
			Out.PayloadDamage = PayloadDamage;
			if (Fall.bProne)
			{
				PayloadState.Conditions.Apply(ECondition::Prone, EDurationUnit::Turns, KAbilityFallProneTurns);
				Out.bPayloadProne = true;
			}
		}

		// Pouso em superfície (movimento forçado): fogo aplica Queimando; água remove Queimando/Dip.
		const ESurface Surface = SurfaceAt(*Map, Surfaces, Landing);
		const FSurfaceTurnStart Info = TurnStartForSurface(Surface);
		if (Info.bAppliesBurning && !PayloadState.IsDowned())
		{
			PayloadState.Conditions.Apply(ECondition::Burning, EDurationUnit::Turns,
				Info.BurningTurns > 0 ? Info.BurningTurns : 1);
		}
		if (Info.bRemovesBurning)
		{
			PayloadState.Conditions.Remove(ECondition::Burning);
		}
		if (Info.bRemovesDips)
		{
			PayloadState.ClearWeaponDip();
		}
	}

	if (TargetSlot == nullptr)
	{
		Out.HpAfter = Out.HpBefore;
	}
	return Out;
}

FAbilityResult FActionsBg3Runtime::ThrowObject(std::int32_t ActorId, std::int32_t WeightGrams,
	FGridCoord TargetCoord) noexcept
{
	return ResolveThrow(ActorId, EThrowKind::Object, WeightGrams, nullptr, 0, TargetCoord);
}

FAbilityResult FActionsBg3Runtime::ThrowWeapon(std::int32_t ActorId, const FWeaponProfile& Weapon,
	FGridCoord TargetCoord) noexcept
{
	return ResolveThrow(ActorId, EThrowKind::Weapon, Weapon.WeightGrams, &Weapon, 0, TargetCoord);
}

FAbilityResult FActionsBg3Runtime::ThrowCreature(std::int32_t ActorId, std::int32_t CreatureId,
	FGridCoord TargetCoord) noexcept
{
	return ResolveThrow(ActorId, EThrowKind::Creature, 0, nullptr, CreatureId, TargetCoord);
}

FAbilityResult FActionsBg3Runtime::Help(std::int32_t ActorId, std::int32_t TargetId) noexcept
{
	FAbilityResult Out;
	Out.Ability = EAbilityId::Help;
	FCombatantSlot* ActorSlot = nullptr;
	Out.Error = ValidateActor(ActorId, ActorSlot);
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}
	FCombatantSlot* TargetSlot = Turn->FindSlot(TargetId);
	if (TargetSlot == nullptr || TargetSlot->State.IsDead() || TargetSlot == ActorSlot)
	{
		Out.Error = ERulesError::InvalidTarget;
		return Out;
	}
	if (!IsAlly(ActorId, TargetId))
	{
		Out.Error = ERulesError::InvalidTarget; // HLP-01: só aliado
		return Out;
	}
	if (ChebyshevDistance(ActorSlot->Coord, TargetSlot->Coord) > KHelpRangeTiles)
	{
		Out.Error = ERulesError::OutOfRange; // HLP-01
		return Out;
	}
	if (!ActorSlot->State.Economy.CanSpend(EActionResource::Action))
	{
		Out.Error = ERulesError::NoResource;
		return Out;
	}
	Out.Error = ActorSlot->State.SpendAction(EActionResource::Action); // HLP-01
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}

	FCombatantState& TargetState = TargetSlot->State;
	Out.HpBefore = TargetState.Hp;
	Out.HpAfter = TargetState.Hp;
	const bool bHadProne = TargetState.Conditions.Has(ECondition::Prone);
	const bool bHadBurning = TargetState.Conditions.Has(ECondition::Burning);
	const bool bWasDowned = TargetState.IsDowned();
	if (bWasDowned)
	{
		// HLP-02/COND-06: volta a 1 HP, consciente, zera death saves e só ação bônus até o fim da rodada.
		Out.Healed = TargetState.Heal(KHelpReviveHp);
		Out.bRevived = !TargetState.IsDowned() && TargetState.Hp > 0;
		Out.bBonusActionOnly = TargetState.bBonusActionOnly;
	}
	// HLP-03: remove Caído e Queimando.
	if (bHadProne)
	{
		TargetState.Conditions.Remove(ECondition::Prone);
		Out.bRemovedProne = true;
	}
	if (bHadBurning)
	{
		TargetState.Conditions.Remove(ECondition::Burning);
		Out.bRemovedBurning = true;
	}
	Out.HpAfter = TargetState.Hp;
	return Out;
}

FAbilityResult FActionsBg3Runtime::DipSurface(std::int32_t ActorId, FGridCoord SourceCoord) noexcept
{
	FAbilityResult Out;
	Out.Ability = EAbilityId::Dip;
	FCombatantSlot* ActorSlot = nullptr;
	Out.Error = ValidateActor(ActorId, ActorSlot);
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}
	if (!Map->InBounds(SourceCoord))
	{
		Out.Error = ERulesError::InvalidTarget;
		return Out;
	}
	if (ChebyshevDistance(ActorSlot->Coord, SourceCoord) > KDipRangeTiles)
	{
		Out.Error = ERulesError::OutOfRange; // DIP-01
		return Out;
	}
	const ESurface Surface = SurfaceAt(*Map, Surfaces, SourceCoord);
	EWeaponDip NewDip = EWeaponDip::None;
	bool bWashes = false;
	if (Surface == ESurface::Fire)
	{
		NewDip = EWeaponDip::Fire;
	}
	else if (Surface == ESurface::PoisonSimple)
	{
		NewDip = EWeaponDip::Poison;
	}
	else if (IsWaterSurface(Surface))
	{
		bWashes = true; // DIP-02/05: água lava o Dip, sem novo efeito
	}
	else
	{
		Out.Error = ERulesError::InvalidTarget; // gelo/graxa/venenos compostos não são dippable
		return Out;
	}
	FCombatantState& ActorState = ActorSlot->State;
	if (!ActorState.Economy.CanSpend(EActionResource::BonusAction))
	{
		Out.Error = ERulesError::NoResource;
		return Out;
	}
	Out.Error = ActorState.SpendAction(EActionResource::BonusAction); // DIP-01
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}
	if (bWashes)
	{
		Out.bDipRemoved = ActorState.IsDipped();
		ActorState.ClearWeaponDip();
	}
	else
	{
		ActorState.ApplyWeaponDip(NewDip, KWeaponDipDurationTurns);
		Out.AppliedDip = NewDip;
		Out.AppliedDipTurns = KWeaponDipDurationTurns;
	}
	return Out;
}

FAbilityResult FActionsBg3Runtime::DipBurningTarget(std::int32_t ActorId, std::int32_t TargetId) noexcept
{
	FAbilityResult Out;
	Out.Ability = EAbilityId::Dip;
	FCombatantSlot* ActorSlot = nullptr;
	Out.Error = ValidateActor(ActorId, ActorSlot);
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}
	FCombatantSlot* TargetSlot = Turn->FindSlot(TargetId);
	if (TargetSlot == nullptr || TargetSlot->State.IsDead()
		|| !TargetSlot->State.Conditions.Has(ECondition::Burning))
	{
		Out.Error = ERulesError::InvalidTarget;
		return Out;
	}
	if (ChebyshevDistance(ActorSlot->Coord, TargetSlot->Coord) > KDipRangeTiles)
	{
		Out.Error = ERulesError::OutOfRange;
		return Out;
	}
	FCombatantState& ActorState = ActorSlot->State;
	if (!ActorState.Economy.CanSpend(EActionResource::BonusAction))
	{
		Out.Error = ERulesError::NoResource;
		return Out;
	}
	Out.Error = ActorState.SpendAction(EActionResource::BonusAction);
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}
	ActorState.ApplyWeaponDip(EWeaponDip::Fire, KWeaponDipDurationTurns);
	Out.AppliedDip = EWeaponDip::Fire;
	Out.AppliedDipTurns = KWeaponDipDurationTurns;
	return Out;
}

} // namespace rulescore
