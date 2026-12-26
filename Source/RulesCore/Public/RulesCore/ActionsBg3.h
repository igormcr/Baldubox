#pragma once

#include "RulesCore/Abilities.h"
#include "RulesCore/ActionEconomy.h"
#include "RulesCore/Combatant.h"
#include "RulesCore/Dice.h"
#include "RulesCore/Grid.h"
#include "RulesCore/Log.h"
#include "RulesCore/Surfaces.h"
#include "RulesCore/TurnManager.h"
#include "RulesCore/rulescore_api.h"

#include <cstdint>

namespace rulescore
{

// §4A — constantes fechadas em docs/m0-spec.md.
inline constexpr std::int32_t KJumpMoveCostTiles = 2;          // JMP-01 / JMP-02 (3 m)
inline constexpr std::int32_t KShoveRangeTiles = 1;            // SHV-01
inline constexpr std::int32_t KShoveHeightToleranceDm = 15;    // SHV-01 (1,5 m)
inline constexpr std::int32_t KThrowMinRangeMeters = 3;        // THR-03
inline constexpr std::int32_t KThrowMaxRangeMeters = 18;       // THR-03
inline constexpr std::int32_t KThrowLightMaxGrams = 10000;     // THR-05: < 10 kg -> 1
inline constexpr std::int32_t KThrowMediumMaxGrams = 50000;    // THR-05: 10..50 kg -> 1d4; >50 -> 2d4
inline constexpr std::int32_t KThrowLightDamage = 1;           // THR-05
inline constexpr std::int32_t KThrowProneTurns = 1;            // THR-07 / THR-08 (Caído 1 turno)
inline constexpr std::int32_t KHelpRangeTiles = 1;             // HLP-01
inline constexpr std::int32_t KHelpReviveHp = 1;               // HLP-02
inline constexpr std::int32_t KDipRangeTiles = 2;              // DIP-01
inline constexpr std::int32_t KWeaponDipDurationTurns = 3;     // DIP-02
inline constexpr std::int32_t KWeaponDipDamageDiceSides = 4;   // DIP-03 (+1d4)

/** JMP-02/08 — alcance do salto em tiles pela FOR. */
RULESCORE_API std::int32_t JumpRangeTiles(std::int32_t Strength) noexcept;

/** THR-02 — peso máximo arremessável em gramas (2 x FOR^2 x 100). */
RULESCORE_API std::int32_t ThrowMaxWeightGrams(std::int32_t Strength) noexcept;

/** THR-03 — alcance em metros: clamp(3, 18, (3000*FOR^2 - 8*peso_g) div (2*peso_g)). */
RULESCORE_API std::int32_t ThrowRangeMeters(std::int32_t Strength, std::int32_t WeightGrams) noexcept;

/** THR-03 — alcance em tiles: max(2, range_m x 2 div 3). */
RULESCORE_API std::int32_t ThrowRangeTiles(std::int32_t Strength, std::int32_t WeightGrams) noexcept;

/**
 * §4A — runtime puro de Pular, Empurrar, Arremessar, Ajudar e Dip.
 * Usa o mesmo FCombatTurnManager/FGridMap/FSurfaceLayer do encontro e a mesma
 * sequência de rolagens (RollSeed(MasterSeed, ++seq)); erros nunca mutam estado (ACT-13).
 */
class RULESCORE_API FActionsBg3Runtime
{
public:
	void Init(FCombatTurnManager& InTurnManager, const FGridMap& InMap,
		FSurfaceLayer* InSurfaces = nullptr) noexcept;

	/** Registra o lado (time) de um combatente; necessário para aliado em SHV/HLP. */
	bool Register(std::int32_t EntityId, std::int32_t Team) noexcept;
	std::int32_t TeamOf(std::int32_t EntityId) const noexcept;
	bool IsAlly(std::int32_t A, std::int32_t B) const noexcept;

	/** JMP-01…08 — salto em linha reta (8 direções) para Destination. */
	FAbilityResult Jump(std::int32_t ActorId, FGridCoord Destination) noexcept;

	/** SHV-01…09 — empurrão corpo a corpo a 1 tile. */
	FAbilityResult Shove(std::int32_t ActorId, std::int32_t TargetId) noexcept;

	/** THR-01…10 — arremessa um objeto (peso em gramas) para o tile alvo. */
	FAbilityResult ThrowObject(std::int32_t ActorId, std::int32_t WeightGrams,
		FGridCoord TargetCoord) noexcept;
	/** THR-01…10 — arremessa uma arma (THR-06 se bThrowable; senão objeto, THR-05). */
	FAbilityResult ThrowWeapon(std::int32_t ActorId, const FWeaponProfile& Weapon,
		FGridCoord TargetCoord) noexcept;
	/** THR-01…10 — arremessa uma criatura (THR-07/08/09) para o tile alvo. */
	FAbilityResult ThrowCreature(std::int32_t ActorId, std::int32_t CreatureId,
		FGridCoord TargetCoord) noexcept;

	/** HLP-01…05 — ajuda um aliado a 1 tile. */
	FAbilityResult Help(std::int32_t ActorId, std::int32_t TargetId) noexcept;

	/** DIP-01…05 — mergulha a arma numa superfície dippable/água a 2 tiles. */
	FAbilityResult DipSurface(std::int32_t ActorId, FGridCoord SourceCoord) noexcept;
	/** DIP-01/02 — mergulha a arma numa criatura Queimando a 2 tiles. */
	FAbilityResult DipBurningTarget(std::int32_t ActorId, std::int32_t TargetId) noexcept;

private:
	enum class EThrowKind : std::uint8_t
	{
		Object,
		Weapon,
		Creature,
	};

	FAbilityResult ResolveThrow(std::int32_t ActorId, EThrowKind Kind, std::int32_t WeightGrams,
		const FWeaponProfile* Weapon, std::int32_t CreatureId, FGridCoord TargetCoord) noexcept;

	ERulesError ValidateActor(std::int32_t ActorId, FCombatantSlot*& OutSlot) noexcept;

	FCombatTurnManager* Turn = nullptr;
	const FGridMap* Map = nullptr;
	FSurfaceLayer* Surfaces = nullptr;
	std::int32_t TeamEntityIds[KMaxCombatants] = {};
	std::int32_t TeamIds[KMaxCombatants] = {};
	std::int32_t TeamCount = 0;
};

} // namespace rulescore
