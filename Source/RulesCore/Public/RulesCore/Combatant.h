#pragma once

#include "RulesCore/ActionEconomy.h"
#include "RulesCore/Attributes.h"
#include "RulesCore/Conditions.h"
#include "RulesCore/Damage.h"
#include "RulesCore/Grid.h"
#include "RulesCore/Movement.h"
#include "RulesCore/rulescore_api.h"

#include <cstdint>

namespace rulescore
{

class FSurfaceLayer;

struct RULESCORE_API FDamageResult
{
	std::int32_t RawAmount = 0;
	std::int32_t ModifiedAmount = 0;
	std::int32_t AppliedDamage = 0;
	std::int32_t HpBefore = 0;
	std::int32_t HpAfter = 0;
	bool bDroppedToZero = false;
	bool bDeathFailureAdded = false;
	bool bDead = false;
};

/** Tipo de evento de início de turno que gera um FRollRecord (ACT-02). */
enum class ETurnStartRollKind : std::uint8_t
{
	ConditionTick,
	SurfaceSave,
	SurfaceTick,
	DeathSave,
};

struct RULESCORE_API FTurnRollEvent
{
	ETurnStartRollKind Kind = ETurnStartRollKind::ConditionTick;
	FRollRecord Roll;
	EDamageType DamageType = EDamageType::Fire;
	ESurface Surface = ESurface::None;
	std::int32_t Damage = 0;
	std::int32_t HpBefore = 0;
	std::int32_t HpAfter = 0;
	bool bApplied = false;
	bool bSuccess = false;
};

/**
 * ACT-02 — resultado completo do início de turno: todas as rolagens na ordem em que
 * ocorreram (tick de condição, superfície, death save) e o efeito em HP/condições.
 */
struct RULESCORE_API FTurnStartResult
{
	static constexpr std::int32_t KMaxEvents = 4;
	FTurnRollEvent Events[KMaxEvents] = {};
	std::int32_t EventCount = 0;
	std::int32_t HpBefore = 0;
	std::int32_t HpAfter = 0;
	ESurface Surface = ESurface::None;
	bool bDowned = false;
	bool bDead = false;
	bool bTurnConsumed = false;

	void AddEvent(const FTurnRollEvent& Event) noexcept
	{
		if (EventCount < KMaxEvents)
		{
			Events[EventCount++] = Event;
		}
	}
};

/** Resultado de entrar num tile de superfície (sem tick de dano — dano só no início do turno). */
struct RULESCORE_API FSurfaceEntryResult
{
	ESurface Surface = ESurface::None;
	FSurfaceSaveResult Save;
	bool bSaveTested = false;
	bool bProne = false;
	bool bTurnEndedByProne = false;
	bool bBurningApplied = false;
	bool bRemovedBurning = false;
	bool bRemovesDips = false;
};

/**
 * Estado de combate de uma criatura no RulesCore: HP + perfil de dano + condições +
 * economia de ações + traços de superfície por turno. A UE só espelha este estado.
 */
struct RULESCORE_API FCombatantState
{
	std::int32_t EntityId = 0;
	FCharacterStats Stats;
	FDamageProfile DamageProfile;
	std::int32_t MaxHp = 0;
	std::int32_t Hp = 0;
	FConditions Conditions;
	FActionEconomy Economy;
	FSurfaceTestTracker SurfaceTests;

	void Init(const FCharacterStats& InStats, std::int32_t InMaxHp, std::int32_t StartHp = -1) noexcept;

	/** COND-07 — Ferido reduz o HP máximo a metade (floor). */
	std::int32_t CurrentMaxHp() const noexcept;
	bool IsDead() const noexcept;
	bool IsDowned() const noexcept;
	bool IsAlive() const noexcept;

	std::int32_t DexSaveBonus() const noexcept;
	std::int32_t ConstitutionSaveBonus() const noexcept;

	/**
	 * DMG-04/06 — imunidade/resistência/vulnerabilidade -> HP; 0 HP aplica Downed (COND-06).
	 * Já Downed: dano não reduz HP e adiciona 1 falha (2 em crítico).
	 */
	FDamageResult ApplyDamage(std::int32_t Amount, EDamageType Type, bool bCritical = false) noexcept;

	/** DMG-09/COND-06 — cura limitada ao máximo atual; sair de Downed remove Caído, zera death saves e aplica Ferido. */
	std::int32_t Heal(std::int32_t Amount) noexcept;

	/** COND-04 — salvaguarda de CON CD max(10, floor(dano/2)); falha quebra concentração. */
	FRollRecord RollConcentrationCheck(std::uint64_t Seed, std::int32_t DamageTaken) noexcept;

	/**
	 * ACT-02 — início de turno completo:
	 * 1) reseta economia; 2) tick de Burning (1d4) e das condições em turnos;
	 * 3) efeito da superfície atual (save gelo/graxa, tick de dano, fogo/água);
	 * 4) se Downed e não estável, rola 1 death save e consome o turno.
	 * Cada rolagem usa RollSeed(MasterSeed, ++InOutRollSeq).
	 */
	FTurnStartResult StartTurn(std::uint64_t MasterSeed, std::int32_t& InOutRollSeq,
		const FSurfaceLayer* Surfaces, FGridCoord Coord) noexcept;

	/**
	 * GRID-11 — entrar num tile: save único de gelo/graxa por turno (pode derrubar e encerrar
	 * o turno), fogo aplica Queimando, água remove Queimando/Dip. Não causa tick de dano.
	 */
	FSurfaceEntryResult EnterSurface(ESurface Surface, std::uint64_t MasterSeed,
		std::int32_t& InOutRollSeq) noexcept;

	/** ACT-01/13 — gastar ação/bônus/reação; bloqueado por incapacitado/Caído, sem mutar estado. */
	ERulesError SpendAction(EActionResource Resource, std::int32_t Amount = 1) noexcept;
	/** Movimento por tile com terreno difícil e percentual de sobrecarga; bloqueado por Caído/deslocamento 0. */
	ERulesError SpendStep(std::int32_t Tiles, bool bDifficultTerrain = false) noexcept;
	/** ACT-06b — Dash: gasta ação e ganha movimento igual ao deslocamento máximo. */
	ERulesError Dash() noexcept;
	/** ACT-11 — levantar de Caído gasta metade do deslocamento e remove Caído; Downed não levanta. */
	ERulesError TryStandUp() noexcept;
	/** ACT-04 — fim de turno: tick de condições em rodadas e descarte dos recursos não usados. */
	void EndTurn() noexcept;
};

} // namespace rulescore
