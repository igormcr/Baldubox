#pragma once

#include "RulesCore/Attributes.h"
#include "RulesCore/rulescore_api.h"

#include <cstdint>

namespace rulescore
{

/** CONV-01 — 1 tile = 1,5 m = 15 dm. Todos os deslocamentos de BG3 sao multiplos de 15 dm. */
inline constexpr std::int32_t KDmPerTile = 15;

/** BG3 — deslocamento base por raca (Resources > Movement speed). */
inline constexpr std::int32_t KSlowSpeedDm = 75;   // 7,5 m (25 ft) -> 5 tiles
inline constexpr std::int32_t KNormalSpeedDm = 90; // 9,0 m (30 ft) -> 6 tiles
inline constexpr std::int32_t KFastSpeedDm = 105;  // 10,5 m (35 ft) -> 7 tiles

/** BG3 — bonus fixos de deslocamento (todos aditivos em metros, nunca multiplicam). */
inline constexpr std::int32_t KLongstriderBonusDm = 30;     // +3,0 m
inline constexpr std::int32_t KMobileFeatBonusDm = 30;      // +3,0 m
inline constexpr std::int32_t KFastMovementBonusDm = 30;    // Barbaro 5+: +3,0 m (sem armadura pesada)
inline constexpr std::int32_t KUnarmoredMovementBonusDm = 30; // Monge 2+: +3,0 m (sem armadura/escudo)
inline constexpr std::int32_t KHasteBonusDm = 90;           // +9,0 m (BG3: NAO dobra o deslocamento)

/** BG3 — faixas de velocidade base por raca. */
enum class ESpeedTier : std::uint8_t
{
	Slow,   // 7,5 m
	Normal, // 9,0 m
	Fast,   // 10,5 m
};

RULESCORE_API std::int32_t BaseSpeedDm(ESpeedTier Tier) noexcept;

/** Racas/sub-racas de BG3 (as com deslocamento proprio listadas no bg3.wiki). */
enum class ESpecies : std::uint8_t
{
	Human,
	Elf,
	Drow,
	WoodElf,
	HalfElf,
	WoodHalfElf,
	Dwarf,
	Halfling,
	Gnome,
	Tiefling,
	Githyanki,
	HalfOrc,
	Dragonborn,
	Count,
};

RULESCORE_API ESpeedTier SpeedTierForSpecies(ESpecies Species) noexcept;
RULESCORE_API std::int32_t BaseSpeedDmForSpecies(ESpecies Species) noexcept;

enum class EArmorCategory : std::uint8_t
{
	None,
	Light,
	Medium,
	Heavy,
};

/** Buffs ativos que somam deslocamento (dm). */
struct FMovementBonuses
{
	std::int32_t LongstriderDm = 0; // magia Longstrider (ritual, ate descanso longo)
	std::int32_t MobileFeatDm = 0;  // talento Mobile
	std::int32_t HasteDm = 0;       // condicao Hastened (BG3 soma +9 m; a descricao diz "dobra", o efeito real e +9 m)
};

/** BG3 — peso: >80% da capacidade = Encumbered; >93,33% (14/15) = Heavily Encumbered. */
enum class EEncumbrance : std::uint8_t
{
	None,
	Encumbered,
	HeavilyEncumbered,
};

/** BG3 — capacidade de carga = 40 + 10 x FOR kg. */
RULESCORE_API std::int32_t CarryingCapacityKg(std::int32_t StrengthScore) noexcept;
RULESCORE_API EEncumbrance EncumbranceForWeight(std::int32_t StrengthScore, float WeightKg) noexcept;

/**
 * BG3 — sobrecarga nao reduz o deslocamento: multiplica o CUSTO do movimento
 * (100% normal, 150% Encumbered, 300% Heavily Encumbered).
 */
RULESCORE_API std::int32_t MovementCostPercent(EEncumbrance Encumbrance) noexcept;

/** Perícias do M0 (ATTR-02/03): bônus = mod do atributo + proficiência. */
enum class ESkill : std::uint8_t
{
	Athletics,
	Acrobatics,
	Perception,
	Stealth,
	Survival,
	Count,
};

/**
 * Ficha de personagem (atributos + raca + equipamento + buffs) e derivados de movimento.
 *
 * Fidelidade a BG3/D&D 5e:
 *  - DES nao altera deslocamento; DES entra em iniciativa, CA, ataques com armas de acuidade/
 *    a distancia, salvaguardas e pericias (Acrobacia, Furtividade, Prestidigitacao).
 *  - BG3 nao exige FOR minima para armadura (nao existe penalidade de -3 m por armadura pesada).
 *  - Nenhum bonus de deslocamento multiplica; Haste soma +9 m.
 */
struct RULESCORE_API FCharacterStats
{
	FAttributeSet Attributes;
	std::int32_t Level = 1;
	ESpecies Species = ESpecies::Human;
	EArmorCategory Armor = EArmorCategory::None;
	bool bHasShield = false;
	float CarriedWeightKg = 0.0f;
	FMovementBonuses Movement;

	/** Barbaro nivel 5+ (Fast Movement): +3 m se nao estiver com armadura pesada. */
	bool bFastMovementFeature = false;
	/** Monge nivel 2+ (Unarmored Movement): +3 m se nao estiver com armadura nem escudo. */
	bool bUnarmoredMovementFeature = false;

	/** Proficiencias de salvaguarda e pericia do pregen (bitmask por enum). */
	std::uint32_t SaveProficientMask = 0;
	std::uint32_t SkillProficientMask = 0;

	bool IsSaveProficient(EAttribute Attribute) const noexcept;
	void SetSaveProficient(EAttribute Attribute, bool bProficient = true) noexcept;
	bool IsSkillProficient(ESkill Skill) const noexcept;
	void SetSkillProficient(ESkill Skill, bool bProficient = true) noexcept;
	std::int32_t SavingThrowBonusFor(EAttribute Attribute) const noexcept;
	std::int32_t SkillBonusFor(ESkill Skill) const noexcept;

	/** Deslocamento base da raca + bonus ativos (dm). */
	std::int32_t MovementSpeedDm() const noexcept;
	/** Deslocamento em tiles (1 tile = 15 dm). */
	std::int32_t MovementSpeedTiles() const noexcept { return MovementSpeedDm() / KDmPerTile; }

	/** Dash (Correr, acao): ganha movimento extra igual ao deslocamento atual (dm). */
	std::int32_t DashBonusDm() const noexcept { return MovementSpeedDm(); }

	/** Iniciativa = mod DES (ATTR-05). */
	std::int32_t InitiativeModifier() const noexcept { return Attributes.Modifier(EAttribute::Dexterity); }

	std::int32_t CarryingCapacityKg() const noexcept;
	EEncumbrance Encumbrance() const noexcept;
	std::int32_t MovementCostPercent() const noexcept;
};

} // namespace rulescore
