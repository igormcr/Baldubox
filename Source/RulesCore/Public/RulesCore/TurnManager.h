#pragma once

#include "RulesCore/Combatant.h"
#include "RulesCore/Log.h"
#include "RulesCore/Surfaces.h"

#include <cstdint>

namespace rulescore
{

inline constexpr std::int32_t KMaxCombatants = 16;

/** Entrada do turn manager para uma criatura: id, nome, posiÃ§Ã£o no grid e estado de combate. */
struct RULESCORE_API FCombatantSlot
{
	std::int32_t EntityId = 0;
	const char* Name = "";
	bool bPlayer = false;
	FGridCoord Coord{ 0, 0 };
	FCombatantState State;
	FInitiativeEntry Initiative;
	FRollRecord InitiativeRoll;
};

/**
 * Turn manager puro (Semanas 7-8): iniciativa d20 + mod DES (desempate ATTR-06),
 * contador de rodada/turno, ACT-02/ACT-04 e tick de superfÃ­cies por rodada.
 * Toda rolagem sai de RollSeed(MasterSeed, ++Seq) e pode virar FLogEntry (22 campos).
 */
class RULESCORE_API FCombatTurnManager
{
public:
	void Init(std::uint64_t InMasterSeed) noexcept;

	/** Adiciona criatura antes de StartEncounter; devolve false se o id jÃ¡ existe ou o limite encheu. */
	bool AddCombatant(std::int32_t EntityId, const char* Name, bool bPlayer,
		const FCharacterStats& Stats, std::int32_t MaxHp, std::int32_t StartHp = -1) noexcept;

	std::int32_t Count() const noexcept { return CombatantCount; }
	bool IsStarted() const noexcept { return bStarted; }
	std::int32_t Round() const noexcept { return CurrentRound; }
	std::int32_t TurnIndex() const noexcept { return CurrentTurnIndex; }

	const FCombatantSlot& SlotAt(std::int32_t Index) const noexcept { return Slots[Index]; }
	FCombatantSlot& SlotAt(std::int32_t Index) noexcept { return Slots[Index]; }
	const FCombatantSlot* FindSlot(std::int32_t EntityId) const noexcept;
	FCombatantSlot* FindSlot(std::int32_t EntityId) noexcept;
	const FCombatantSlot* CurrentSlot() const noexcept;
	FCombatantSlot* CurrentSlot() noexcept;

	void SetCombatantCoord(std::int32_t EntityId, FGridCoord Coord) noexcept;

	/** Rola iniciativa de todos, ordena por ATTR-06, entra na rodada 1 e comeÃ§a o 1Âº turno. */
	bool StartEncounter(FSurfaceLayer* Surfaces) noexcept;

	/** ACT-02 do combatente atual (chamado por StartEncounter e ao avanÃ§ar turno). */
	FTurnStartResult BeginCurrentTurn(FSurfaceLayer* Surfaces) noexcept;

	/**
	 * ACT-04 do combatente atual e passa para o prÃ³ximo. Ao fechar a rodada:
	 * AdvanceRoundEnd() (expira superfÃ­cies com duraÃ§Ã£o) e entÃ£o AdvanceRoundStart().
	 */
	bool EndCurrentTurn(FSurfaceLayer* Surfaces) noexcept;

	/** Encerra turnos atÃ© a rodada avanÃ§ar e o primeiro combatente da nova rodada comeÃ§ar. */
	bool AdvanceRound(FSurfaceLayer* Surfaces) noexcept;

	const FTurnStartResult& LastTurnStartResult() const noexcept { return m_LastTurnStartResult; }
	std::int32_t RollSeq() const noexcept { return NextRollSeq; }
	/** Aloca o próximo seq do encontro para rolagens de habilidades (DICE-03/LOG). */
	std::int32_t AllocateRollSeq() noexcept { return ++NextRollSeq; }
	std::uint64_t MasterSeed() const noexcept { return MasterSeedValue; }

	/**
	 * Converte o inÃ­cio de turno em FLogEntry (kind/ability/damage/hp/conditions).
	 * Os ponteiros de `Roll` apontam para `Result`; mantenha-o vivo enquanto usar as entradas.
	 */
	std::int32_t BuildTurnStartLogEntries(const FTurnStartResult& Result, const char* Actor,
		std::int32_t Round, std::int32_t Turn, FLogEntry Out[], std::int32_t MaxEntries) const noexcept;

private:
	std::uint64_t MasterSeedValue = 0;
	std::int32_t NextRollSeq = 0;
	std::int32_t CombatantCount = 0;
	std::int32_t CurrentRound = 0;
	std::int32_t CurrentTurnIndex = 0;
	bool bStarted = false;
	FCombatantSlot Slots[KMaxCombatants] = {};
	FTurnStartResult m_LastTurnStartResult;
};

} // namespace rulescore

