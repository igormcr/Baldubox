#include "RulesCore/Abilities.h"

#include "RulesCore/Conditions.h"
#include "RulesCore/Damage.h"

namespace rulescore
{
namespace
{

constexpr const char* KAbilityDerrubar = "derrubar";
constexpr const char* KAbilityEmpurrar = "empurrar";
constexpr const char* KAbilityMarca = "marca_do_cacador";
constexpr const char* KAbilityQueda = "queda";

std::int32_t FloorDiv(std::int32_t A, std::int32_t B) noexcept
{
	// B > 0; divisão inteira com piso (não trunca em direção a zero).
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

std::int32_t WeaponAttackModifier(const FCombatantState& State, const FWeaponProfile& Weapon,
	bool bDoubleProficiency) noexcept
{
	std::int32_t Modifier = WeaponAbilityModifier(State, Weapon) + Weapon.AttackBonusFlat;
	if (Weapon.bProficient)
	{
		Modifier += (bDoubleProficiency ? 2 : 1) * ProficiencyBonus(State.Stats.Level);
	}
	return Modifier;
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

FAbilityDefinition MakeAttackDefinition() noexcept
{
	FAbilityDefinition D;
	D.Id = EAbilityId::Attack;
	D.Name = "ataque";
	D.Cost = EAbilityCost::Action;
	D.Target = EAbilityTarget::Enemy;
	D.Area = EAbilityArea::Single;
	D.RangeTiles = 0; // 0 = alcance da arma
	D.bAttackRoll = true;
	D.bAddsAbilityModifierToDamage = true;
	return D;
}

FAbilityDefinition MakeSecondWindDefinition() noexcept
{
	FAbilityDefinition D;
	D.Id = EAbilityId::SecondWind;
	D.Name = "second_wind";
	D.Cost = EAbilityCost::BonusAction;
	D.Target = EAbilityTarget::Self;
	D.Area = EAbilityArea::Single;
	D.RangeTiles = 0;
	D.MinLevel = 1;
	D.HealDiceCount = 1;
	D.HealDiceSides = KAbilitySecondWindDiceSides;
	D.bHealAddsLevel = true;
	return D;
}

FAbilityDefinition MakeActionSurgeDefinition() noexcept
{
	FAbilityDefinition D;
	D.Id = EAbilityId::ActionSurge;
	D.Name = "action_surge";
	D.Cost = EAbilityCost::None;
	D.Target = EAbilityTarget::Self;
	D.Area = EAbilityArea::Single;
	D.RangeTiles = 0;
	D.MinLevel = 2;
	return D;
}

FAbilityDefinition MakeHunterMarkDefinition() noexcept
{
	FAbilityDefinition D;
	D.Id = EAbilityId::HunterMark;
	D.Name = KAbilityMarca;
	D.Cost = EAbilityCost::BonusAction;
	D.Target = EAbilityTarget::Enemy;
	D.Area = EAbilityArea::Single;
	D.RangeTiles = KAbilityHunterMarkRangeTiles;
	D.MinLevel = 1;
	D.bRequiresConcentration = true;
	return D;
}

FAbilityDefinition MakePreciseShotDefinition() noexcept
{
	FAbilityDefinition D;
	D.Id = EAbilityId::PreciseShot;
	D.Name = "tiro_certeiro";
	D.Cost = EAbilityCost::Action;
	D.Target = EAbilityTarget::Enemy;
	D.Area = EAbilityArea::Single;
	D.RangeTiles = 12;
	D.MinLevel = 1;
	D.bAttackRoll = true;
	D.bDoublesProficiency = true;
	D.bAddsAbilityModifierToDamage = false;
	D.bRangedWeaponRequired = true;
	return D;
}

FAbilityDefinition MakeShoveDefinition() noexcept
{
	FAbilityDefinition D;
	D.Id = EAbilityId::Shove;
	D.Name = KAbilityEmpurrar;
	D.Cost = EAbilityCost::BonusAction;
	D.Target = EAbilityTarget::Enemy;
	D.Area = EAbilityArea::Single;
	D.RangeTiles = 1;
	D.MinLevel = 1;
	return D;
}

FAbilityDefinition MakeTripAttackDefinition() noexcept
{
	FAbilityDefinition D;
	D.Id = EAbilityId::TripAttack;
	D.Name = KAbilityDerrubar;
	D.Cost = EAbilityCost::Action;
	D.Target = EAbilityTarget::Enemy;
	D.Area = EAbilityArea::Single;
	D.RangeTiles = 1;
	D.MinLevel = 2;
	D.SuperiorityCost = 1;
	D.bAttackRoll = true;
	D.bAddsAbilityModifierToDamage = true;
	D.bMeleeWeaponRequired = true;
	D.bHasSave = true;
	D.SaveAttribute = EAttribute::Strength;
	D.SaveDC = KAbilityManeuverSaveDC;
	D.bAppliesConditionOnSaveFailure = true;
	D.Condition = ECondition::Prone;
	D.ConditionUnit = EDurationUnit::Turns;
	D.ConditionDuration = KAbilityFallProneTurns;
	return D;
}

FAbilityDefinition MakeRiposteDefinition() noexcept
{
	FAbilityDefinition D;
	D.Id = EAbilityId::Riposte;
	D.Name = "riposte";
	D.Cost = EAbilityCost::Reaction;
	D.Target = EAbilityTarget::Enemy;
	D.Area = EAbilityArea::Single;
	D.RangeTiles = 1;
	D.MinLevel = 2;
	D.SuperiorityCost = 1;
	D.bAttackRoll = true;
	D.bAddsAbilityModifierToDamage = true;
	D.bMeleeWeaponRequired = true;
	return D;
}

FAbilityDefinition MakeJumpDefinition() noexcept
{
	FAbilityDefinition D;
	D.Id = EAbilityId::Jump;
	D.Name = "pular";
	D.Cost = EAbilityCost::BonusAction;
	D.Target = EAbilityTarget::Tile;
	D.Area = EAbilityArea::Single;
	D.RangeTiles = 0; // 0 = formula por FOR (JMP-02)
	D.MinLevel = 1;
	D.MovementCostTiles = 2;
	return D;
}

FAbilityDefinition MakeThrowDefinition() noexcept
{
	FAbilityDefinition D;
	D.Id = EAbilityId::Throw;
	D.Name = "arremessar";
	D.Cost = EAbilityCost::Action;
	D.Target = EAbilityTarget::Tile;
	D.Area = EAbilityArea::Single;
	D.RangeTiles = 0; // 0 = formula por FOR/peso (THR-03)
	D.MinLevel = 1;
	D.bAttackRoll = true;
	return D;
}

FAbilityDefinition MakeHelpDefinition() noexcept
{
	FAbilityDefinition D;
	D.Id = EAbilityId::Help;
	D.Name = "ajudar";
	D.Cost = EAbilityCost::Action;
	D.Target = EAbilityTarget::Ally;
	D.Area = EAbilityArea::Single;
	D.RangeTiles = 1;
	D.MinLevel = 1;
	return D;
}

FAbilityDefinition MakeDipDefinition() noexcept
{
	FAbilityDefinition D;
	D.Id = EAbilityId::Dip;
	D.Name = "dip";
	D.Cost = EAbilityCost::BonusAction;
	D.Target = EAbilityTarget::Tile;
	D.Area = EAbilityArea::Single;
	D.RangeTiles = 2;
	D.MinLevel = 1;
	return D;
}

} // namespace

const FAbilityDefinition& AbilityDefinition(EAbilityId Id) noexcept
{
	static const FAbilityDefinition Attack = MakeAttackDefinition();
	static const FAbilityDefinition SecondWind = MakeSecondWindDefinition();
	static const FAbilityDefinition ActionSurge = MakeActionSurgeDefinition();
	static const FAbilityDefinition HunterMark = MakeHunterMarkDefinition();
	static const FAbilityDefinition PreciseShot = MakePreciseShotDefinition();
	static const FAbilityDefinition Shove = MakeShoveDefinition();
	static const FAbilityDefinition TripAttack = MakeTripAttackDefinition();
	static const FAbilityDefinition Riposte = MakeRiposteDefinition();
	static const FAbilityDefinition Jump = MakeJumpDefinition();
	static const FAbilityDefinition Throw = MakeThrowDefinition();
	static const FAbilityDefinition Help = MakeHelpDefinition();
	static const FAbilityDefinition Dip = MakeDipDefinition();

	switch (Id)
	{
	case EAbilityId::SecondWind: return SecondWind;
	case EAbilityId::ActionSurge: return ActionSurge;
	case EAbilityId::HunterMark: return HunterMark;
	case EAbilityId::PreciseShot: return PreciseShot;
	case EAbilityId::Shove: return Shove;
	case EAbilityId::TripAttack: return TripAttack;
	case EAbilityId::Riposte: return Riposte;
	case EAbilityId::Jump: return Jump;
	case EAbilityId::Throw: return Throw;
	case EAbilityId::Help: return Help;
	case EAbilityId::Dip: return Dip;
	default: return Attack;
	}
}

const char* AbilityName(EAbilityId Id) noexcept
{
	return AbilityDefinition(Id).Name;
}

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
	default: return "bludgeoning";
	}
}

FWeaponProfile WeaponLongSword() noexcept
{
	FWeaponProfile W;
	W.Id = "espada_longa";
	W.bRanged = false;
	W.bFinesse = false;
	W.AttackAbility = EAttribute::Strength;
	W.DamageDiceCount = 1;
	W.DamageDiceSides = 8;
	W.FlatDamageBonus = 0;
	W.bAddsAbilityModifierToDamage = true;
	W.DamageType = EDamageType::Slashing;
	W.RangeTiles = 1;
	W.WeightGrams = 1350;
	return W;
}

FWeaponProfile WeaponLongBow() noexcept
{
	FWeaponProfile W;
	W.Id = "arco_longo";
	W.bRanged = true;
	W.AttackAbility = EAttribute::Dexterity;
	W.DamageDiceCount = 1;
	W.DamageDiceSides = 8;
	W.DamageType = EDamageType::Piercing;
	W.RangeTiles = 12;
	W.WeightGrams = 1100;
	return W;
}

FWeaponProfile WeaponShortSword() noexcept
{
	FWeaponProfile W;
	W.Id = "espada_curta";
	W.bFinesse = true;
	W.AttackAbility = EAttribute::Strength;
	W.DamageDiceCount = 1;
	W.DamageDiceSides = 6;
	W.DamageType = EDamageType::Piercing;
	W.RangeTiles = 1;
	W.WeightGrams = 900;
	return W;
}

FWeaponProfile WeaponJavelin() noexcept
{
	FWeaponProfile W;
	W.Id = "azagaia";
	W.bRanged = false;
	W.AttackAbility = EAttribute::Strength;
	W.DamageDiceCount = 2; // 1d6 base + Brutal (dado extra): 2d6+2 (ENM-03)
	W.DamageDiceSides = 6;
	W.FlatDamageBonus = 2;
	W.bAddsAbilityModifierToDamage = false;
	W.DamageType = EDamageType::Piercing;
	W.RangeTiles = 1;
	W.WeightGrams = 900;
	W.bThrowable = true;
	return W;
}

FWeaponProfile WeaponWolfBite() noexcept
{
	FWeaponProfile W;
	W.Id = "mordida";
	W.bRanged = false;
	W.AttackAbility = EAttribute::Strength;
	W.DamageDiceCount = 2;
	W.DamageDiceSides = 4;
	W.FlatDamageBonus = 2;
	W.bAddsAbilityModifierToDamage = false;
	W.AttackBonusFlat = 1; // CHR-W-07: +4 com FOR 12 (+1) e prof +2
	W.DamageType = EDamageType::Piercing;
	W.RangeTiles = 1;
	return W;
}

FWeaponProfile WeaponUnarmed() noexcept
{
	FWeaponProfile W;
	W.Id = "desarmado";
	W.AttackAbility = EAttribute::Strength;
	W.DamageDiceCount = 1;
	W.DamageDiceSides = 1;
	W.DamageType = EDamageType::Bludgeoning;
	W.RangeTiles = 1;
	return W;
}

FCharacterStats PregenWarriorStats(std::int32_t Level) noexcept
{
	FCharacterStats Stats;
	Stats.Level = Level < 1 ? 1 : Level;
	Stats.Species = ESpecies::Human;
	Stats.Armor = EArmorCategory::Heavy;
	Stats.bHasShield = true;
	Stats.Attributes.Set(EAttribute::Strength, 16);
	Stats.Attributes.Set(EAttribute::Dexterity, 12);
	Stats.Attributes.Set(EAttribute::Constitution, 14);
	Stats.Attributes.Set(EAttribute::Intelligence, 8);
	Stats.Attributes.Set(EAttribute::Wisdom, 12);
	Stats.Attributes.Set(EAttribute::Charisma, 10);
	Stats.SetSaveProficient(EAttribute::Strength);
	Stats.SetSaveProficient(EAttribute::Constitution);
	Stats.SetSkillProficient(ESkill::Athletics);
	Stats.SetSkillProficient(ESkill::Perception);
	return Stats;
}

FCharacterStats PregenRangerStats(std::int32_t Level) noexcept
{
	FCharacterStats Stats;
	Stats.Level = Level < 1 ? 1 : Level;
	Stats.Species = ESpecies::Human;
	Stats.Armor = EArmorCategory::Light;
	Stats.Attributes.Set(EAttribute::Strength, 10);
	Stats.Attributes.Set(EAttribute::Dexterity, 16);
	Stats.Attributes.Set(EAttribute::Constitution, 14);
	Stats.Attributes.Set(EAttribute::Intelligence, 10);
	Stats.Attributes.Set(EAttribute::Wisdom, 14);
	Stats.Attributes.Set(EAttribute::Charisma, 8);
	Stats.SetSaveProficient(EAttribute::Strength);
	Stats.SetSaveProficient(EAttribute::Dexterity);
	Stats.SetSkillProficient(ESkill::Perception);
	Stats.SetSkillProficient(ESkill::Stealth);
	Stats.SetSkillProficient(ESkill::Survival);
	return Stats;
}

std::int32_t ShoveWeightLimitGrams(std::int32_t Strength) noexcept
{
	return Strength > 0 ? Strength * 12000 : 0;
}

std::int32_t ShoveDistanceTiles(std::int32_t Strength, std::int32_t TargetWeightGrams) noexcept
{
	const std::int32_t Weight = TargetWeightGrams > 0 ? TargetWeightGrams : 0;
	const std::int32_t Steps = 1 + FloorDiv(Strength - 10, 3) - FloorDiv(Weight, 55000);
	if (Steps < 1)
	{
		return 1;
	}
	if (Steps > KAbilityShoveMaxTiles)
	{
		return KAbilityShoveMaxTiles;
	}
	return Steps;
}

void FAbilityRuntime::Init(FCombatTurnManager& InTurnManager, const FGridMap& InMap,
	FSurfaceLayer* InSurfaces) noexcept
{
	Turn = &InTurnManager;
	Map = &InMap;
	Surfaces = InSurfaces;
	for (FAbilityUserState& User : Users)
	{
		User = FAbilityUserState{};
	}
	UserCount = 0;
}

bool FAbilityRuntime::Register(std::int32_t EntityId, std::int32_t Team, EAbilityClass Class,
	std::int32_t Level, const FWeaponProfile& Weapon) noexcept
{
	if (UserCount >= KMaxCombatants || FindUser(EntityId) != nullptr)
	{
		return false;
	}
	FAbilityUserState& User = Users[UserCount++];
	User = FAbilityUserState{};
	User.EntityId = EntityId;
	User.Team = Team;
	User.Class = Class;
	User.Level = Level < 1 ? 1 : Level;
	User.Weapon = Weapon;
	switch (Class)
	{
	case EAbilityClass::Warrior:
		User.SecondWindUses = 1;
		if (User.Level >= 2)
		{
			User.ActionSurgeUses = 1;
			User.SuperiorityDice = 2;
		}
		break;
	case EAbilityClass::Ranger:
		if (User.Level >= 2)
		{
			User.SpellSlotsLevel1 = 2;
		}
		break;
	default:
		break;
	}
	return true;
}

FAbilityUserState* FAbilityRuntime::FindUser(std::int32_t EntityId) noexcept
{
	for (std::int32_t Index = 0; Index < UserCount; ++Index)
	{
		if (Users[Index].EntityId == EntityId)
		{
			return &Users[Index];
		}
	}
	return nullptr;
}

const FAbilityUserState* FAbilityRuntime::FindUser(std::int32_t EntityId) const noexcept
{
	for (std::int32_t Index = 0; Index < UserCount; ++Index)
	{
		if (Users[Index].EntityId == EntityId)
		{
			return &Users[Index];
		}
	}
	return nullptr;
}

void FAbilityRuntime::ShortRest() noexcept
{
	for (std::int32_t Index = 0; Index < UserCount; ++Index)
	{
		FAbilityUserState& User = Users[Index];
		if (User.Class == EAbilityClass::Warrior)
		{
			User.SecondWindUses = 1;
			if (User.Level >= 2)
			{
				User.ActionSurgeUses = 1;
				User.SuperiorityDice = 2;
			}
		}
		if (FCombatantSlot* Slot = Turn != nullptr ? Turn->FindSlot(User.EntityId) : nullptr)
		{
			Slot->State.Economy.ResetShortRest();
		}
	}
}

void FAbilityRuntime::LongRest() noexcept
{
	ShortRest();
	for (std::int32_t Index = 0; Index < UserCount; ++Index)
	{
		FAbilityUserState& User = Users[Index];
		if (User.Class == EAbilityClass::Ranger && User.Level >= 2)
		{
			User.SpellSlotsLevel1 = 2;
		}
	}
}

bool FAbilityRuntime::IsCurrentActor(std::int32_t EntityId) const noexcept
{
	if (Turn == nullptr || !Turn->IsStarted())
	{
		return false;
	}
	const FCombatantSlot* Current = Turn->CurrentSlot();
	return Current != nullptr && Current->EntityId == EntityId;
}

ERulesError FAbilityRuntime::ValidateTurnAndBody(std::int32_t ActorId, FCombatantSlot*& OutSlot,
	FAbilityUserState*& OutUser) noexcept
{
	OutSlot = nullptr;
	OutUser = nullptr;
	if (Turn == nullptr || Map == nullptr)
	{
		return ERulesError::InvalidTarget;
	}
	FAbilityUserState* User = FindUser(ActorId);
	FCombatantSlot* Slot = Turn->FindSlot(ActorId);
	if (User == nullptr || Slot == nullptr)
	{
		return ERulesError::InvalidTarget;
	}
	if (!IsCurrentActor(ActorId))
	{
		return ERulesError::NotYourTurn;
	}
	if (Slot->State.IsDead() || Slot->State.Conditions.IsIncapacitated()
		|| Slot->State.Conditions.Has(ECondition::Prone))
	{
		return ERulesError::InvalidTarget;
	}
	OutSlot = Slot;
	OutUser = User;
	return ERulesError::None;
}

ERulesError FAbilityRuntime::ValidateTargetAlive(std::int32_t TargetId, FCombatantSlot*& OutSlot) noexcept
{
	OutSlot = nullptr;
	if (Turn == nullptr)
	{
		return ERulesError::InvalidTarget;
	}
	FCombatantSlot* Slot = Turn->FindSlot(TargetId);
	if (Slot == nullptr || Slot->State.IsDead())
	{
		return ERulesError::InvalidTarget;
	}
	OutSlot = Slot;
	return ERulesError::None;
}

bool FAbilityRuntime::CheckWeaponReach(const FWeaponProfile& Weapon, const FCombatantSlot& Actor,
	const FCombatantSlot& Target) const noexcept
{
	if (Map == nullptr)
	{
		return false;
	}
	if (Weapon.bRanged)
	{
		const std::int32_t HeightA = Map->HeightDmAt(Actor.Coord);
		const std::int32_t HeightT = Map->HeightDmAt(Target.Coord);
		return IsWithinRangedReach(Actor.Coord, HeightA, Target.Coord, HeightT);
	}
	const std::int32_t Range = Weapon.RangeTiles > 0 ? Weapon.RangeTiles : 1;
	return ChebyshevDistance(Actor.Coord, Target.Coord) <= Range;
}

bool FAbilityRuntime::CheckWeaponLineOfSight(const FCombatantSlot& Actor,
	const FCombatantSlot& Target) const noexcept
{
	return Map != nullptr && Map->HasLineOfSight(Actor.Coord, Target.Coord);
}

FRollRecord FAbilityRuntime::RollOnSeq(std::int32_t Seq, std::int32_t Count, std::int32_t Sides,
	std::int32_t Modifier, EAdvantage Advantage) const noexcept
{
	FRollRecord RollRecord = Roll(RollSeed(Turn->MasterSeed(), Seq), Count, Sides, Modifier, Advantage);
	RollRecord.Seq = Seq;
	return RollRecord;
}

FRollRecord FAbilityRuntime::AttackOnSeq(std::int32_t Seq, std::int32_t Modifier,
	std::int32_t TargetAC, EAdvantage Advantage) const noexcept
{
	FRollRecord RollRecord = RollAttack(RollSeed(Turn->MasterSeed(), Seq), Modifier, TargetAC, Advantage);
	RollRecord.Seq = Seq;
	return RollRecord;
}

FRollRecord FAbilityRuntime::CheckOnSeq(std::int32_t Seq, std::int32_t Modifier,
	std::int32_t DC, EAdvantage Advantage) const noexcept
{
	FRollRecord RollRecord = RollCheck(RollSeed(Turn->MasterSeed(), Seq), Modifier, DC, Advantage);
	RollRecord.Seq = Seq;
	return RollRecord;
}

void FAbilityRuntime::ResolveWeaponAttack(FAbilityUserState& AttackerUser, FCombatantSlot& AttackerSlot,
	FCombatantSlot& TargetSlot, EAbilityId Ability, bool bDoubleProficiency,
	bool bAddAbilityModifier, bool bSuperiorityDie, bool bTripSave, FAbilityResult& Out) noexcept
{
	const FWeaponProfile& Weapon = AttackerUser.Weapon;
	FCombatantState& Attacker = AttackerSlot.State;
	FCombatantState& Target = TargetSlot.State;
	const char* PrimaryAbility = (Ability == EAbilityId::Attack) ? Weapon.Id : AbilityName(Ability);

	Out.Ability = Ability;
	Out.HpBefore = Target.Hp;
	Out.HpAfter = Target.Hp;

	std::int32_t AttackModifier = WeaponAttackModifier(Attacker, Weapon, bDoubleProficiency);
	AttackModifier += HighGroundModifier(Map->HeightDmAt(AttackerSlot.Coord), Map->HeightDmAt(TargetSlot.Coord));

	const EAdvantage Advantage = ResolveAdvantage(Target.Conditions.IsAdvantageousTarget(),
		Attacker.Conditions.HasDisadvantageOnAttacks());

	const std::int32_t AttackSeq = Turn->AllocateRollSeq();
	const FRollRecord AttackRoll = AttackOnSeq(AttackSeq, AttackModifier, Target.ArmorClass, Advantage);

	FAbilityRoll& AttackEvent = Out.AddRoll();
	AttackEvent.Roll = AttackRoll;
	AttackEvent.Kind = ELogKind::Attack;
	AttackEvent.Outcome = LogOutcomeFromRoll(AttackRoll.Outcome);
	AttackEvent.Ability = PrimaryAbility;
	AttackEvent.TargetValue = Target.ArmorClass;
	AttackEvent.bHasTargetValue = true;
	AttackEvent.HpBefore = Target.Hp;
	AttackEvent.HpAfter = Target.Hp;
	AttackEvent.bHasHp = true;

	Out.bHit = AttackRoll.Outcome == ERollOutcome::Hit || AttackRoll.Outcome == ERollOutcome::CritHit;
	Out.bCritical = AttackRoll.Outcome == ERollOutcome::CritHit;
	if (!Out.bHit)
	{
		return;
	}

	// Ataque acertou: monta os dados de dano antes de aplicar uma única vez.
	std::int32_t DamageEventIndices[4] = { -1, -1, -1, -1 };
	std::int32_t DamageEventCount = 0;
	std::int32_t TotalRaw = 0;
	const std::int32_t DiceMultiplier = Out.bCritical ? 2 : 1;

	auto RollDamagePart = [&](std::int32_t Count, std::int32_t Sides, std::int32_t Modifier,
		const char* AbilityOverride) noexcept
	{
		const std::int32_t Seq = Turn->AllocateRollSeq();
		const FRollRecord RollRecord = RollOnSeq(Seq, Count, Sides, Modifier, EAdvantage::None);
		FAbilityRoll& Event = Out.AddRoll();
		Event.Roll = RollRecord;
		Event.Kind = ELogKind::Damage;
		Event.Ability = AbilityOverride;
		Event.Ref = AttackSeq;
		Event.bHasRef = true;
		if (DamageEventCount < 4)
		{
			DamageEventIndices[DamageEventCount++] = Out.RollCount - 1;
		}
		return RollRecord.Total;
	};

	std::int32_t FlatModifier = Weapon.FlatDamageBonus;
	if (bAddAbilityModifier && Weapon.bAddsAbilityModifierToDamage)
	{
		FlatModifier += WeaponAbilityModifier(Attacker, Weapon);
	}
	TotalRaw += RollDamagePart(Weapon.DamageDiceCount * DiceMultiplier, Weapon.DamageDiceSides,
		FlatModifier, nullptr);

	if (bSuperiorityDie)
	{
		TotalRaw += RollDamagePart(DiceMultiplier, KAbilityManeuverDiceSides, 0, nullptr);
	}

	const bool bMarked = AttackerUser.MarkTargetId == TargetSlot.EntityId
		&& Attacker.Conditions.Has(ECondition::Concentrating);
	if (bMarked)
	{
		TotalRaw += RollDamagePart(DiceMultiplier, KAbilityHunterMarkDiceSides, 0, KAbilityMarca);
	}

	// DIP-03 — arma empunhada banhada soma +1d4 de fogo/veneno por acerto (dobrado em critico).
	EDamageType DipType = EDamageType::Fire;
	std::int32_t DipRaw = 0;
	if (Attacker.IsDipped())
	{
		DipType = Attacker.WeaponDip == EWeaponDip::Poison ? EDamageType::Poison : EDamageType::Fire;
		const char* DipAbility = Attacker.WeaponDip == EWeaponDip::Poison ? "dip_veneno" : "dip_fogo";
		DipRaw = RollDamagePart(DiceMultiplier, 4, 0, DipAbility);
	}

	FDamageResult Damage;
	if (DipRaw > 0)
	{
		const std::int32_t ModifiedWeapon = ApplyDamageModifiers(TotalRaw, Target.DamageProfile, Weapon.DamageType);
		const std::int32_t ModifiedDip = ApplyDamageModifiers(DipRaw, Target.DamageProfile, DipType);
		Damage = Target.ApplyPreparedDamage(TotalRaw + DipRaw, ModifiedWeapon + ModifiedDip, Out.bCritical);
	}
	else
	{
		Damage = Target.ApplyDamage(TotalRaw, Weapon.DamageType, Out.bCritical);
	}
	Out.Damage = Damage;
	Out.HpAfter = Target.Hp;

	const ELogOutcome DamageOutcome = DamageLogOutcome(Damage);
	const char* TypeName = DamageTypeName(Weapon.DamageType);
	for (std::int32_t Index = 0; Index < DamageEventCount; ++Index)
	{
		FAbilityRoll& Event = Out.Rolls[DamageEventIndices[Index]];
		Event.Outcome = DamageOutcome;
		const bool bDipEvent = DipRaw > 0 && Index == DamageEventCount - 1;
		Event.DamageType = bDipEvent ? DamageTypeName(DipType) : TypeName;
		Event.HpBefore = Damage.HpBefore;
		Event.HpAfter = Damage.HpAfter;
		Event.bHasHp = true;
	}
	if (DamageEventCount > 0)
	{
		FAbilityRoll& First = Out.Rolls[DamageEventIndices[0]];
		First.Damage = Damage.AppliedDamage;
		First.bHasDamage = true;
	}
	AttackEvent.HpBefore = Damage.HpBefore;
	AttackEvent.HpAfter = Damage.HpAfter;

	if (bTripSave && !Target.IsDead())
	{
		const EAdvantage SaveAdvantage = ResolveAdvantage(false, Target.Conditions.HasDisadvantageOnPhysicalSaves());
		const std::int32_t SaveSeq = Turn->AllocateRollSeq();
		const FRollRecord SaveRoll = CheckOnSeq(SaveSeq, Target.StrengthSaveBonus(), KAbilityManeuverSaveDC, SaveAdvantage);
		FAbilityRoll& Event = Out.AddRoll();
		Event.Roll = SaveRoll;
		Event.Kind = ELogKind::Save;
		Event.Ability = KAbilityDerrubar;
		Event.TargetValue = KAbilityManeuverSaveDC;
		Event.bHasTargetValue = true;
		Event.Ref = AttackSeq;
		Event.bHasRef = true;
		Event.Outcome = SaveRoll.Outcome == ERollOutcome::Success ? ELogOutcome::Success : ELogOutcome::Failure;
		Event.HpBefore = Target.Hp;
		Event.HpAfter = Target.Hp;
		Event.bHasHp = true;
		if (SaveRoll.Outcome != ERollOutcome::Success)
		{
			Target.Conditions.Apply(ECondition::Prone, EDurationUnit::Turns, KAbilityFallProneTurns);
			Out.bTargetProne = true;
			CopyText(Event.Conditions, static_cast<std::int32_t>(sizeof(Event.Conditions)), "[\"+prone\"]");
		}
		else
		{
			Out.bTargetSaved = true;
		}
	}
}

FAbilityResult FAbilityRuntime::Attack(std::int32_t ActorId, std::int32_t TargetId) noexcept
{
	FAbilityResult Out;
	Out.Ability = EAbilityId::Attack;
	FCombatantSlot* ActorSlot = nullptr;
	FAbilityUserState* User = nullptr;
	Out.Error = ValidateTurnAndBody(ActorId, ActorSlot, User);
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}
	FCombatantSlot* TargetSlot = nullptr;
	Out.Error = ValidateTargetAlive(TargetId, TargetSlot);
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}
	if (TargetSlot == ActorSlot)
	{
		Out.Error = ERulesError::InvalidTarget;
		return Out;
	}
	if (!CheckWeaponReach(User->Weapon, *ActorSlot, *TargetSlot))
	{
		Out.Error = ERulesError::OutOfRange;
		return Out;
	}
	if (User->Weapon.bRanged && !CheckWeaponLineOfSight(*ActorSlot, *TargetSlot))
	{
		Out.Error = ERulesError::NoLineOfSight;
		return Out;
	}
	const FAbilityDefinition& Definition = AbilityDefinition(EAbilityId::Attack);
	Out.Error = ActorSlot->State.SpendAction(EActionResource::Action);
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}
	ResolveWeaponAttack(*User, *ActorSlot, *TargetSlot, EAbilityId::Attack,
		Definition.bDoublesProficiency, Definition.bAddsAbilityModifierToDamage, false, false, Out);
	return Out;
}

FAbilityResult FAbilityRuntime::UseSecondWind(std::int32_t ActorId) noexcept
{
	FAbilityResult Out;
	Out.Ability = EAbilityId::SecondWind;
	FCombatantSlot* ActorSlot = nullptr;
	FAbilityUserState* User = nullptr;
	Out.Error = ValidateTurnAndBody(ActorId, ActorSlot, User);
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}
	if (User->Class != EAbilityClass::Warrior || User->SecondWindUses <= 0)
	{
		Out.Error = ERulesError::NoUse;
		return Out;
	}
	FCombatantState& State = ActorSlot->State;
	Out.Error = State.SpendAction(EActionResource::BonusAction);
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}
	--User->SecondWindUses;

	const std::int32_t Seq = Turn->AllocateRollSeq();
	const FRollRecord RollRecord = RollOnSeq(Seq, 1, KAbilitySecondWindDiceSides, User->Level, EAdvantage::None);
	Out.HpBefore = State.Hp;
	Out.Healed = State.Heal(RollRecord.Total);
	Out.HpAfter = State.Hp;

	FAbilityRoll& Event = Out.AddRoll();
	Event.Roll = RollRecord;
	Event.Kind = ELogKind::Heal;
	Event.Outcome = ELogOutcome::Healed;
	Event.Damage = Out.Healed;
	Event.bHasDamage = true;
	Event.HpBefore = Out.HpBefore;
	Event.HpAfter = Out.HpAfter;
	Event.bHasHp = true;
	return Out;
}

FAbilityResult FAbilityRuntime::UseActionSurge(std::int32_t ActorId) noexcept
{
	FAbilityResult Out;
	Out.Ability = EAbilityId::ActionSurge;
	FCombatantSlot* ActorSlot = nullptr;
	FAbilityUserState* User = nullptr;
	Out.Error = ValidateTurnAndBody(ActorId, ActorSlot, User);
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}
	if (User->Class != EAbilityClass::Warrior || User->Level < AbilityDefinition(EAbilityId::ActionSurge).MinLevel)
	{
		Out.Error = ERulesError::RequiresLevel;
		return Out;
	}
	if (User->ActionSurgeUses <= 0)
	{
		Out.Error = ERulesError::NoUse;
		return Out;
	}
	Out.Error = ActorSlot->State.Economy.GrantActionSurge();
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}
	--User->ActionSurgeUses;
	Out.bActionGranted = true;
	return Out;
}

FAbilityResult FAbilityRuntime::UseHunterMark(std::int32_t ActorId, std::int32_t TargetId) noexcept
{
	FAbilityResult Out;
	Out.Ability = EAbilityId::HunterMark;
	FCombatantSlot* ActorSlot = nullptr;
	FAbilityUserState* User = nullptr;
	Out.Error = ValidateTurnAndBody(ActorId, ActorSlot, User);
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}
	if (User->Class != EAbilityClass::Ranger)
	{
		Out.Error = ERulesError::NoUse;
		return Out;
	}
	FCombatantSlot* TargetSlot = nullptr;
	Out.Error = ValidateTargetAlive(TargetId, TargetSlot);
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}
	if (TargetSlot == ActorSlot)
	{
		Out.Error = ERulesError::InvalidTarget;
		return Out;
	}
	if (ChebyshevDistance(ActorSlot->Coord, TargetSlot->Coord) > KAbilityHunterMarkRangeTiles)
	{
		Out.Error = ERulesError::OutOfRange;
		return Out;
	}
	if (!CheckWeaponLineOfSight(*ActorSlot, *TargetSlot))
	{
		Out.Error = ERulesError::NoLineOfSight;
		return Out;
	}
	FCombatantState& State = ActorSlot->State;
	if (State.Conditions.Has(ECondition::Concentrating) && User->MarkTargetId != 0)
	{
		const FCombatantSlot* Marked = Turn->FindSlot(User->MarkTargetId);
		if (Marked != nullptr && Marked->State.IsAlive() && !Marked->State.IsDowned())
		{
			// CHR-R-04: só troca a marca depois que o alvo cai a 0 HP.
			Out.Error = ERulesError::InvalidTarget;
			return Out;
		}
	}
	Out.Error = State.SpendAction(EActionResource::BonusAction);
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}
	if (!State.Conditions.BeginConcentration())
	{
		// Define-se antes de gastar; aqui só protege contra estado inconsistente.
		Out.Error = ERulesError::InvalidTarget;
		return Out;
	}
	User->MarkTargetId = TargetId;
	Out.bMarkApplied = true;
	return Out;
}

FAbilityResult FAbilityRuntime::UsePreciseShot(std::int32_t ActorId, std::int32_t TargetId) noexcept
{
	FAbilityResult Out;
	Out.Ability = EAbilityId::PreciseShot;
	FCombatantSlot* ActorSlot = nullptr;
	FAbilityUserState* User = nullptr;
	Out.Error = ValidateTurnAndBody(ActorId, ActorSlot, User);
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}
	if (!User->Weapon.bRanged)
	{
		Out.Error = ERulesError::WrongWeapon;
		return Out;
	}
	FCombatantSlot* TargetSlot = nullptr;
	Out.Error = ValidateTargetAlive(TargetId, TargetSlot);
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}
	if (TargetSlot == ActorSlot)
	{
		Out.Error = ERulesError::InvalidTarget;
		return Out;
	}
	if (!CheckWeaponReach(User->Weapon, *ActorSlot, *TargetSlot))
	{
		Out.Error = ERulesError::OutOfRange;
		return Out;
	}
	if (!CheckWeaponLineOfSight(*ActorSlot, *TargetSlot))
	{
		Out.Error = ERulesError::NoLineOfSight;
		return Out;
	}
	Out.Error = ActorSlot->State.SpendAction(EActionResource::Action);
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}
	const FAbilityDefinition& Definition = AbilityDefinition(EAbilityId::PreciseShot);
	ResolveWeaponAttack(*User, *ActorSlot, *TargetSlot, EAbilityId::PreciseShot,
		Definition.bDoublesProficiency, Definition.bAddsAbilityModifierToDamage, false, false, Out);
	return Out;
}

FAbilityResult FAbilityRuntime::UseShove(std::int32_t ActorId, std::int32_t TargetId) noexcept
{
	FAbilityResult Out;
	Out.Ability = EAbilityId::Shove;
	FCombatantSlot* ActorSlot = nullptr;
	FAbilityUserState* ActorUser = nullptr;
	Out.Error = ValidateTurnAndBody(ActorId, ActorSlot, ActorUser);
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}
	FCombatantSlot* TargetSlot = nullptr;
	Out.Error = ValidateTargetAlive(TargetId, TargetSlot);
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}
	if (TargetSlot == ActorSlot)
	{
		Out.Error = ERulesError::InvalidTarget;
		return Out;
	}
	if (ChebyshevDistance(ActorSlot->Coord, TargetSlot->Coord) != 1)
	{
		Out.Error = ERulesError::OutOfRange;
		return Out;
	}
	const std::int32_t HeightA = Map->HeightDmAt(ActorSlot->Coord);
	const std::int32_t HeightT = Map->HeightDmAt(TargetSlot->Coord);
	if (AbsInt(HeightA - HeightT) > 15)
	{
		Out.Error = ERulesError::InvalidTarget;
		return Out;
	}
	FCombatantState& ActorState = ActorSlot->State;
	FCombatantState& TargetState = TargetSlot->State;
	Out.HpBefore = TargetState.Hp;
	Out.HpAfter = TargetState.Hp;

	const std::int32_t Strength = ActorState.Stats.Attributes.Get(EAttribute::Strength);
	if (TargetState.WeightGrams > ShoveWeightLimitGrams(Strength))
	{
		Out.Error = ERulesError::TooHeavy;
		return Out;
	}
	if (!ActorState.Economy.CanSpend(EActionResource::BonusAction))
	{
		Out.Error = ERulesError::NoResource;
		return Out;
	}

	const FAbilityUserState* TargetUser = FindUser(TargetId);
	const bool bAlly = TargetUser != nullptr && TargetUser->Team == ActorUser->Team;

	Out.TargetFrom = TargetSlot->Coord;
	Out.TargetTo = TargetSlot->Coord;
	Out.Error = ActorState.SpendAction(EActionResource::BonusAction);
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}

	std::int32_t ShoveRollSeq = 0;
	if (!bAlly)
	{
		const std::int32_t Seq = Turn->AllocateRollSeq();
		ShoveRollSeq = Seq;
		const FRollRecord Check = CheckOnSeq(Seq, ActorState.AthleticsBonus(), TargetState.PassiveShoveDC(),
			EAdvantage::None);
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
			return Out;
		}
	}
	Out.bHit = true;

	const std::int32_t DirX = (TargetSlot->Coord.X > ActorSlot->Coord.X) ? 1 : (TargetSlot->Coord.X < ActorSlot->Coord.X ? -1 : 0);
	const std::int32_t DirY = (TargetSlot->Coord.Y > ActorSlot->Coord.Y) ? 1 : (TargetSlot->Coord.Y < ActorSlot->Coord.Y ? -1 : 0);
	const std::int32_t Steps = ShoveDistanceTiles(Strength, TargetState.WeightGrams);

	FGridCoord Current = TargetSlot->Coord;
	std::int32_t CurrentHeight = HeightT;

	auto IsOccupied = [this, TargetId](FGridCoord Coord) noexcept
	{
		for (std::int32_t Index = 0; Index < Turn->Count(); ++Index)
		{
			const FCombatantSlot& Slot = Turn->SlotAt(Index);
			if (Slot.EntityId != TargetId && Slot.Coord.X == Coord.X && Slot.Coord.Y == Coord.Y)
			{
				return true;
			}
		}
		return false;
	};

	for (std::int32_t Step = 0; Step < Steps; ++Step)
	{
		const FGridCoord Next{ Current.X + DirX, Current.Y + DirY };
		if (!Map->InBounds(Next) || !Map->IsWalkable(Next) || IsOccupied(Next))
		{
			break;
		}
		const std::int32_t NextHeight = Map->HeightDmAt(Next);
		if (NextHeight > CurrentHeight)
		{
			break;
		}
		if (NextHeight < CurrentHeight)
		{
			// SHV-05: nível menor -> cai nesse tile e o empurrão termina.
			Turn->SetCombatantCoord(TargetId, Next);
			Current = Next;
			Out.TargetTo = Next;
			Out.bTargetMoved = true;

			const std::int32_t FallDm = CurrentHeight - NextHeight;
			const FFallResult Fall = ResolveFall(FallDm, TargetState.MaxHp, TargetState.DamageProfile);
			FDamageResult DamageResult;
			DamageResult.HpBefore = TargetState.Hp;
			DamageResult.HpAfter = TargetState.Hp;
			if (Fall.FinalDamage > 0)
			{
				DamageResult = TargetState.ApplyDamage(Fall.RawDamage, EDamageType::Bludgeoning, false);
				Out.Damage = DamageResult;
			}
			else
			{
				Out.Damage = DamageResult;
			}
			Out.Fall = Fall;
			Out.bTargetFell = true;

			FAbilityRoll& Event = Out.AddRoll();
			Event.Kind = ELogKind::Damage;
			Event.Ability = KAbilityQueda;
			Event.Outcome = DamageLogOutcome(DamageResult);
			if (ShoveRollSeq != 0)
			{
				Event.Ref = ShoveRollSeq;
				Event.bHasRef = true;
			}
			Event.DamageType = DamageTypeName(EDamageType::Bludgeoning);
			Event.Damage = DamageResult.AppliedDamage;
			Event.bHasDamage = true;
			Event.HpBefore = DamageResult.HpBefore;
			Event.HpAfter = DamageResult.HpAfter;
			Event.bHasHp = true;
			if (Fall.bProne)
			{
				TargetState.Conditions.Apply(ECondition::Prone, EDurationUnit::Turns, KAbilityFallProneTurns);
				Out.bTargetProne = true;
				CopyText(Event.Conditions, static_cast<std::int32_t>(sizeof(Event.Conditions)), "[\"+prone\"]");
			}
			break;
		}

		// Nível igual: alvo avança (SHV-05). Entrar em fogo aplica Queimando; água remove.
		Turn->SetCombatantCoord(TargetId, Next);
		Current = Next;
		CurrentHeight = NextHeight;
		Out.TargetTo = Next;
		Out.bTargetMoved = true;

		const ESurface Surface = Surfaces != nullptr ? Surfaces->SurfaceAt(Next) : Map->SurfaceAt(Next);
		const FSurfaceTurnStart Info = TurnStartForSurface(Surface);
		if (Info.bAppliesBurning)
		{
			TargetState.Conditions.Apply(ECondition::Burning, EDurationUnit::Turns,
				Info.BurningTurns > 0 ? Info.BurningTurns : 1);
			Out.bTargetBurning = true;
		}
		if (Info.bRemovesBurning)
		{
			TargetState.Conditions.Remove(ECondition::Burning);
		}
	}
	Out.HpAfter = TargetState.Hp;
	return Out;
}

FAbilityResult FAbilityRuntime::UseTripAttack(std::int32_t ActorId, std::int32_t TargetId) noexcept
{
	FAbilityResult Out;
	Out.Ability = EAbilityId::TripAttack;
	FCombatantSlot* ActorSlot = nullptr;
	FAbilityUserState* User = nullptr;
	Out.Error = ValidateTurnAndBody(ActorId, ActorSlot, User);
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}
	if (User->Class != EAbilityClass::Warrior || User->Level < AbilityDefinition(EAbilityId::TripAttack).MinLevel)
	{
		Out.Error = ERulesError::RequiresLevel;
		return Out;
	}
	if (User->SuperiorityDice <= 0)
	{
		Out.Error = ERulesError::NoUse;
		return Out;
	}
	if (User->Weapon.bRanged)
	{
		Out.Error = ERulesError::WrongWeapon;
		return Out;
	}
	FCombatantSlot* TargetSlot = nullptr;
	Out.Error = ValidateTargetAlive(TargetId, TargetSlot);
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}
	if (TargetSlot == ActorSlot)
	{
		Out.Error = ERulesError::InvalidTarget;
		return Out;
	}
	if (!CheckWeaponReach(User->Weapon, *ActorSlot, *TargetSlot))
	{
		Out.Error = ERulesError::OutOfRange;
		return Out;
	}
	Out.Error = ActorSlot->State.SpendAction(EActionResource::Action);
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}
	ResolveWeaponAttack(*User, *ActorSlot, *TargetSlot, EAbilityId::TripAttack, false, true, true, true, Out);
	if (Out.bHit)
	{
		// CHR-F-06: o dado de superioridade só é gasto quando o ataque acerta.
		--User->SuperiorityDice;
		Out.bSuperioritySpent = true;
	}
	return Out;
}

FAbilityResult FAbilityRuntime::UseRiposte(std::int32_t ActorId, std::int32_t TargetId) noexcept
{
	FAbilityResult Out;
	Out.Ability = EAbilityId::Riposte;
	if (Turn == nullptr || Map == nullptr)
	{
		Out.Error = ERulesError::InvalidTarget;
		return Out;
	}
	FAbilityUserState* User = FindUser(ActorId);
	FCombatantSlot* ActorSlot = Turn->FindSlot(ActorId);
	FCombatantSlot* TargetSlot = Turn->FindSlot(TargetId);
	if (User == nullptr || ActorSlot == nullptr || TargetSlot == nullptr || ActorSlot == TargetSlot)
	{
		Out.Error = ERulesError::InvalidTarget;
		return Out;
	}
	if (User->Class != EAbilityClass::Warrior || User->Level < AbilityDefinition(EAbilityId::Riposte).MinLevel)
	{
		Out.Error = ERulesError::RequiresLevel;
		return Out;
	}
	if (User->SuperiorityDice <= 0)
	{
		Out.Error = ERulesError::NoUse;
		return Out;
	}
	FCombatantState& State = ActorSlot->State;
	if (State.IsDead() || State.Conditions.IsIncapacitated() || State.Conditions.Has(ECondition::Prone))
	{
		Out.Error = ERulesError::InvalidTarget;
		return Out;
	}
	if (TargetSlot->State.IsDead())
	{
		Out.Error = ERulesError::InvalidTarget;
		return Out;
	}
	const FAbilityUserState* TargetUser = FindUser(TargetId);
	if (TargetUser != nullptr && TargetUser->Team == User->Team)
	{
		Out.Error = ERulesError::InvalidTarget;
		return Out;
	}
	if (User->Weapon.bRanged)
	{
		Out.Error = ERulesError::WrongWeapon;
		return Out;
	}
	if (ChebyshevDistance(ActorSlot->Coord, TargetSlot->Coord) > AbilityDefinition(EAbilityId::Riposte).RangeTiles)
	{
		Out.Error = ERulesError::OutOfRange;
		return Out;
	}
	if (!State.Economy.CanSpend(EActionResource::Reaction))
	{
		Out.Error = ERulesError::NoResource;
		return Out;
	}
	Out.Error = State.SpendAction(EActionResource::Reaction);
	if (Out.Error != ERulesError::None)
	{
		return Out;
	}
	// CHR-F-06: gasta 1 dado e 1 reação ao usar a Riposte, acerte ou não.
	--User->SuperiorityDice;
	Out.bSuperioritySpent = true;
	ResolveWeaponAttack(*User, *ActorSlot, *TargetSlot, EAbilityId::Riposte, false, true, true, false, Out);
	return Out;
}

std::int32_t BuildAbilityLogEntries(const FAbilityResult& Result, const char* Actor,
	const char* Target, std::int32_t Round, std::int32_t Turn, FLogEntry Out[],
	std::int32_t MaxEntries) noexcept
{
	if (Out == nullptr || MaxEntries <= 0)
	{
		return 0;
	}
	const std::int32_t Count = Result.RollCount < MaxEntries ? Result.RollCount : MaxEntries;
	for (std::int32_t Index = 0; Index < Count; ++Index)
	{
		const FAbilityRoll& Event = Result.Rolls[Index];
		FLogEntry Entry = MakeLogEntry(Event.Roll);
		Entry.Round = Round;
		Entry.Turn = Turn;
		Entry.Actor = Actor != nullptr ? Actor : "";
		Entry.Target = Target;
		Entry.Kind = Event.Kind;
		Entry.Ability = Event.Ability != nullptr ? Event.Ability : AbilityName(Result.Ability);
		Entry.Outcome = Event.Outcome;
		Entry.TargetValue = Event.TargetValue;
		Entry.bHasTargetValue = Event.bHasTargetValue;
		Entry.Ref = Event.Ref;
		Entry.bHasRef = Event.bHasRef;
		Entry.Damage = Event.Damage;
		Entry.bHasDamage = Event.bHasDamage;
		Entry.DamageType = Event.DamageType;
		Entry.HpBefore = Event.HpBefore;
		Entry.bHasHpBefore = Event.bHasHp;
		Entry.HpAfter = Event.HpAfter;
		Entry.bHasHpAfter = Event.bHasHp;
		Entry.Conditions = Event.Conditions;
		Entry.Note = Event.Note;
		Out[Index] = Entry;
	}
	return Count;
}

} // namespace rulescore
