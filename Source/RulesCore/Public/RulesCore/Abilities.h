#pragma once

#include "RulesCore/ActionEconomy.h"
#include "RulesCore/Combatant.h"
#include "RulesCore/Dice.h"
#include "RulesCore/Grid.h"
#include "RulesCore/Log.h"
#include "RulesCore/Movement.h"
#include "RulesCore/Surfaces.h"
#include "RulesCore/TurnManager.h"
#include "RulesCore/rulescore_api.h"

#include <cstdint>

namespace rulescore
{

inline constexpr std::int32_t KMaxAbilityRolls = 6;
inline constexpr std::int32_t KAbilityHunterMarkRangeTiles = 12; // CHR-R-04 / D-12
inline constexpr std::int32_t KAbilityHunterMarkDiceSides = 6;   // +1d6
inline constexpr std::int32_t KAbilityManeuverDiceSides = 8;     // dado de superioridade d8
inline constexpr std::int32_t KAbilityManeuverSaveDC = 13;       // CHR-F-06
inline constexpr std::int32_t KAbilityFallProneTurns = 2;        // D-21: queda deixa Caído 2 turnos
inline constexpr std::int32_t KAbilityShoveMaxTiles = 4;         // SHV-04
inline constexpr std::int32_t KAbilitySecondWindDiceSides = 10;  // CHR-F-04

/** Habilidades do M0 resolvidas em RulesCore (o runtime UE só pede e apresenta). */
enum class EAbilityId : std::uint8_t
{
	Attack,        // ataque de arma comum (ACT-05)
	SecondWind,    // CHR-F-04
	ActionSurge,   // CHR-F-07 / ACT-12
	HunterMark,    // CHR-R-04 / D-12
	PreciseShot,   // CHR-R-05
	Shove,         // SHV
	TripAttack,    // CHR-F-06 (Derrubar)
	Riposte,       // CHR-F-06
	Jump,          // JMP-01…08
	Throw,         // THR-01…10
	Help,          // HLP-01…05
	Dip,           // DIP-01…05
	Count,
};

enum class EAbilityCost : std::uint8_t
{
	None,
	Action,
	BonusAction,
	Reaction,
};

enum class EAbilityTarget : std::uint8_t
{
	Self,
	Enemy,
	Ally,
	Tile,
};

enum class EAbilityArea : std::uint8_t
{
	Single,
	Line,
};

/** Classe do pregen / criatura para inicializar usos de habilidade. */
enum class EAbilityClass : std::uint8_t
{
	Warrior,
	Ranger,
	Wolf,
	Monster,
};

/** Arma empunhada (dados fechados em CHR-F-03, CHR-R-02/03, CHR-W-07, D-22). */
struct RULESCORE_API FWeaponProfile
{
	const char* Id = "unarmed";
	bool bRanged = false;
	bool bFinesse = false;
	EAttribute AttackAbility = EAttribute::Strength;
	std::int32_t DamageDiceCount = 1;
	std::int32_t DamageDiceSides = 4;
	std::int32_t FlatDamageBonus = 0;
	bool bAddsAbilityModifierToDamage = true;
	std::int32_t AttackBonusFlat = 0;
	bool bProficient = true;
	EDamageType DamageType = EDamageType::Bludgeoning;
	std::int32_t RangeTiles = 1;
	std::int32_t WeightGrams = 0;
	bool bThrowable = false;
};

/** Definição data-driven da habilidade (custo, alvo, alcance, área, save, dano e condição). */
struct RULESCORE_API FAbilityDefinition
{
	EAbilityId Id = EAbilityId::Attack;
	const char* Name = "";
	EAbilityCost Cost = EAbilityCost::Action;
	EAbilityTarget Target = EAbilityTarget::Enemy;
	EAbilityArea Area = EAbilityArea::Single;
	std::int32_t RangeTiles = 1;
	std::int32_t MinLevel = 1;
	std::int32_t MovementCostTiles = 0;
	std::int32_t SuperiorityCost = 0;
	bool bRequiresConcentration = false;
	bool bAttackRoll = false;
	bool bDoublesProficiency = false;
	bool bAddsAbilityModifierToDamage = true;
	bool bRangedWeaponRequired = false;
	bool bMeleeWeaponRequired = false;
	bool bHasSave = false;
	EAttribute SaveAttribute = EAttribute::Strength;
	std::int32_t SaveDC = 0;
	bool bAppliesConditionOnSaveFailure = false;
	ECondition Condition = ECondition::Prone;
	EDurationUnit ConditionUnit = EDurationUnit::Turns;
	std::int32_t ConditionDuration = 0;
	std::int32_t HealDiceCount = 0;
	std::int32_t HealDiceSides = 0;
	bool bHealAddsLevel = false;
};

RULESCORE_API const FAbilityDefinition& AbilityDefinition(EAbilityId Id) noexcept;
RULESCORE_API const char* AbilityName(EAbilityId Id) noexcept;
RULESCORE_API const char* DamageTypeName(EDamageType Type) noexcept;

RULESCORE_API FWeaponProfile WeaponLongSword() noexcept;
RULESCORE_API FWeaponProfile WeaponLongBow() noexcept;
RULESCORE_API FWeaponProfile WeaponShortSword() noexcept;
RULESCORE_API FWeaponProfile WeaponJavelin() noexcept;
RULESCORE_API FWeaponProfile WeaponWolfBite() noexcept;
RULESCORE_API FWeaponProfile WeaponUnarmed() noexcept;

/** Fichas dos pregens (atributos, proficiências de salvaguarda/perícia — §8.1/§8.2). */
RULESCORE_API FCharacterStats PregenWarriorStats(std::int32_t Level) noexcept;
RULESCORE_API FCharacterStats PregenRangerStats(std::int32_t Level) noexcept;

/** Fórmulas de Empurrar (SHV-03/04), expostas para testes e para o futuro ActionsBg3. */
RULESCORE_API std::int32_t ShoveWeightLimitGrams(std::int32_t Strength) noexcept;
RULESCORE_API std::int32_t ShoveDistanceTiles(std::int32_t Strength,
	std::int32_t TargetWeightGrams) noexcept;

/** Estado de runtime de um combatente: usos, dados, marca ativa e arma empunhada. */
struct RULESCORE_API FAbilityUserState
{
	std::int32_t EntityId = 0;
	std::int32_t Team = 0;
	EAbilityClass Class = EAbilityClass::Monster;
	std::int32_t Level = 1;
	FWeaponProfile Weapon;
	std::int32_t SecondWindUses = 0;
	std::int32_t ActionSurgeUses = 0;
	std::int32_t SuperiorityDice = 0;
	std::int32_t SpellSlotsLevel1 = 0;
	std::int32_t MarkTargetId = 0;

	bool IsMarkActive() const noexcept { return MarkTargetId != 0; }
};

/** Uma rolagem gerada por habilidade, já com os campos do log (LOG §12). */
struct RULESCORE_API FAbilityRoll
{
	FRollRecord Roll;
	ELogKind Kind = ELogKind::Attack;
	ELogOutcome Outcome = ELogOutcome::None;
	const char* Ability = nullptr; // nullptr = nome da habilidade do resultado
	std::int32_t TargetValue = 0;
	bool bHasTargetValue = false;
	std::int32_t Ref = 0;
	bool bHasRef = false;
	std::int32_t Damage = 0;
	bool bHasDamage = false;
	const char* DamageType = nullptr;
	std::int32_t HpBefore = 0;
	std::int32_t HpAfter = 0;
	bool bHasHp = false;
	char Conditions[64] = "[]";
	char Note[96] = "";
};

/** Resultado completo de uma habilidade: erro, rolagens, dano/cura, condições e movimento forçado. */
struct RULESCORE_API FAbilityResult
{
	ERulesError Error = ERulesError::None;
	EAbilityId Ability = EAbilityId::Attack;
	std::int32_t RollCount = 0;
	FAbilityRoll Rolls[KMaxAbilityRolls] = {};
	FDamageResult Damage;
	std::int32_t Healed = 0;
	std::int32_t HpBefore = 0;
	std::int32_t HpAfter = 0;
	bool bHit = false;
	bool bCritical = false;
	bool bTargetFell = false;
	bool bTargetBurning = false;
	bool bTargetProne = false;
	bool bTargetSaved = false;
	bool bMarkApplied = false;
	bool bActionGranted = false;
	bool bSuperioritySpent = false;
	bool bTargetMoved = false;
	FGridCoord TargetFrom{};
	FGridCoord TargetTo{};
	FFallResult Fall;

	// ActionsBg3 (JMP / THR / HLP / DIP): campos aditivos, sem alterar o contrato existente.
	bool bActorMoved = false;
	FGridCoord ActorFrom{};
	FGridCoord ActorTo{};
	bool bActorFell = false;
	FFallResult ActorFall;
	bool bActorProne = false;
	bool bRevived = false;
	bool bRemovedProne = false;
	bool bRemovedBurning = false;
	bool bBonusActionOnly = false;
	EWeaponDip AppliedDip = EWeaponDip::None;
	std::int32_t AppliedDipTurns = 0;
	bool bDipRemoved = false;
	bool bPayloadMoved = false;
	bool bPayloadProne = false;
	bool bPayloadFell = false;
	FGridCoord PayloadFrom{};
	FGridCoord PayloadTo{};
	FFallResult PayloadFall;
	FDamageResult PayloadDamage;
	FFallResult TargetFall;
	FDamageResult TargetFallDamage;

	FAbilityRoll& AddRoll() noexcept
	{
		if (RollCount >= KMaxAbilityRolls)
		{
			return Rolls[KMaxAbilityRolls - 1];
		}
		return Rolls[RollCount++];
	}
};

/**
 * Runtime puro de habilidades do M0: valida custo/turno/alvo, gasta a economia de ações,
 * rola pela seed do encontro (mesmo seq do turn manager) e muta FCombatantState.
 * A UE só chama estes métodos e converte FAbilityResult em log/UI.
 */
class RULESCORE_API FAbilityRuntime
{
public:
	void Init(FCombatTurnManager& InTurnManager, const FGridMap& InMap,
		FSurfaceLayer* InSurfaces = nullptr) noexcept;

	/** Registra o combatente (depois de AddCombatant e antes de usar habilidades). */
	bool Register(std::int32_t EntityId, std::int32_t Team, EAbilityClass Class, std::int32_t Level,
		const FWeaponProfile& Weapon) noexcept;

	FAbilityUserState* FindUser(std::int32_t EntityId) noexcept;
	const FAbilityUserState* FindUser(std::int32_t EntityId) const noexcept;

	FAbilityResult Attack(std::int32_t ActorId, std::int32_t TargetId) noexcept;
	FAbilityResult UseSecondWind(std::int32_t ActorId) noexcept;
	FAbilityResult UseActionSurge(std::int32_t ActorId) noexcept;
	FAbilityResult UseHunterMark(std::int32_t ActorId, std::int32_t TargetId) noexcept;
	FAbilityResult UsePreciseShot(std::int32_t ActorId, std::int32_t TargetId) noexcept;
	FAbilityResult UseShove(std::int32_t ActorId, std::int32_t TargetId) noexcept;
	FAbilityResult UseTripAttack(std::int32_t ActorId, std::int32_t TargetId) noexcept;
	FAbilityResult UseRiposte(std::int32_t ActorId, std::int32_t TargetId) noexcept;

	/** TIME-08: restaura Second Wind, Action Surge e dados de superioridade. */
	void ShortRest() noexcept;
	/** TIME-09: descanso longo também restaura espaços de magia do Ranger. */
	void LongRest() noexcept;

private:
	bool IsCurrentActor(std::int32_t EntityId) const noexcept;
	/** Existe, está no turno atual e pode agir (vivo, consciente, não Caído). */
	ERulesError ValidateTurnAndBody(std::int32_t ActorId, FCombatantSlot*& OutSlot,
		FAbilityUserState*& OutUser) noexcept;
	/** Alvo existe e está vivo. */
	ERulesError ValidateTargetAlive(std::int32_t TargetId, FCombatantSlot*& OutSlot) noexcept;
	bool CheckWeaponReach(const FWeaponProfile& Weapon, const FCombatantSlot& Actor,
		const FCombatantSlot& Target) const noexcept;
	bool CheckWeaponLineOfSight(const FCombatantSlot& Actor, const FCombatantSlot& Target) const noexcept;
	FRollRecord RollOnSeq(std::int32_t Seq, std::int32_t Count, std::int32_t Sides,
		std::int32_t Modifier, EAdvantage Advantage) const noexcept;
	FRollRecord AttackOnSeq(std::int32_t Seq, std::int32_t Modifier, std::int32_t TargetAC,
		EAdvantage Advantage) const noexcept;
	FRollRecord CheckOnSeq(std::int32_t Seq, std::int32_t Modifier, std::int32_t DC,
		EAdvantage Advantage) const noexcept;

	void ResolveWeaponAttack(FAbilityUserState& AttackerUser, FCombatantSlot& AttackerSlot,
		FCombatantSlot& TargetSlot, EAbilityId Ability, bool bDoubleProficiency,
		bool bAddAbilityModifier, bool bSuperiorityDie, bool bTripSave,
		FAbilityResult& Out) noexcept;

	FCombatTurnManager* Turn = nullptr;
	const FGridMap* Map = nullptr;
	FSurfaceLayer* Surfaces = nullptr;
	FAbilityUserState Users[KMaxCombatants] = {};
	std::int32_t UserCount = 0;
};

/** Converte as rolagens do resultado em FLogEntry (22 campos, ordem fixa de LOG §12). */
RULESCORE_API std::int32_t BuildAbilityLogEntries(const FAbilityResult& Result, const char* Actor,
	const char* Target, std::int32_t Round, std::int32_t Turn, FLogEntry Out[],
	std::int32_t MaxEntries) noexcept;

} // namespace rulescore
