#pragma once

#include "RulesCore/Damage.h"
#include "RulesCore/Grid.h"
#include "RulesCore/rulescore_api.h"

#include <cstdint>

namespace rulescore
{

inline constexpr std::int32_t KElectrifiedSurfaceDurationTurns = 2; // GRID-14
inline constexpr std::int32_t KBurningDurationTurns = 1;            // COND-09 / GRID-11
inline constexpr std::int32_t KSurfaceProneDurationTurns = 1;        // COND-01 / GRID-11

/** GRID-14 — motivo de uma conversao de superficie por dano elemental. */
enum class ESurfaceCombo : std::uint8_t
{
	None,
	WaterElectrified,
	BloodElectrified,
	WaterFrozen,
	BloodFrozen,
	AlcoholFrozen,
	WaterVaporized,
	IceMelted,
	FlammableIgnited,
};

struct RULESCORE_API FSurfaceComboResult
{
	bool bConverted = false;
	ESurfaceCombo Combo = ESurfaceCombo::None;
	ESurface From = ESurface::None;
	ESurface To = ESurface::None;
	std::int32_t ConvertedTiles = 0;
};

/** GRID-11 — efeitos de uma superficie sobre uma criatura que entra nela ou comeca o turno nela. */
struct RULESCORE_API FSurfaceTurnStart
{
	ESurface Surface = ESurface::None;
	bool bAppliesBurning = false;       // Fogo: aplica Queimando por 1 turno (COND-09)
	bool bRemovesBurning = false;       // Agua: remove Queimando
	bool bRemovesDips = false;          // Agua: remove Dipped in Fire/Poison (DIP-05)
	bool bGrantsBurningImmunity = false; // Agua: imune a Queimando enquanto estiver nela
	bool bNeedsDexSave = false;         // Gelo/Graxa: salvaguarda de DES CD 12 -> Caido 1 turno
	bool bDealsDamage = false;          // Eletrocutado / Toxina: dano no inicio do turno
	bool bElectrified = false;          // Eletrocutado (COND-10)
	bool bPoisonTick = false;           // Toxina de superficie (COND-11)
	bool bObscures = false;             // Vapor (nuvem; regras fora do M0)
	bool bDifficultTerrain = false;     // custo 2 por tile
	EDamageType DamageType = EDamageType::Fire;
	std::int32_t DamageDiceSides = 0;   // 1 dado: 1d4, 1d6, 1d8 ou 1d10
	std::int32_t BurningTurns = 0;      // 1 turno quando bAppliesBurning
};

RULESCORE_API const char* SurfaceName(ESurface Surface) noexcept;
RULESCORE_API bool IsWaterSurface(ESurface Surface) noexcept;
RULESCORE_API bool IsBloodSurface(ESurface Surface) noexcept;
RULESCORE_API bool IsElectrifiedSurface(ESurface Surface) noexcept;
RULESCORE_API bool IsPoisonSurface(ESurface Surface) noexcept;
RULESCORE_API bool IsFlammableSurface(ESurface Surface) noexcept;
RULESCORE_API bool IsDifficultSurface(ESurface Surface) noexcept;
RULESCORE_API bool RemovesDips(ESurface Surface) noexcept;
/** GRID-11 / DIP-02 — fogo e toxina simples sao dippable. */
RULESCORE_API bool IsDippableSurface(ESurface Surface) noexcept;

/** GRID-11 — efeito de entrar no tile / comecar o turno nele. */
RULESCORE_API FSurfaceTurnStart TurnStartForSurface(ESurface Surface) noexcept;

/** GRID-11 / COND-10 / COND-11 — rolagem do tick de dano da superficie (1d4/1d6/1d8/1d10). */
RULESCORE_API FRollRecord RollSurfaceTick(std::uint64_t Seed, ESurface Surface) noexcept;

/**
 * GRID-11 / GRID-14 — camada dinamica de superficies do encontro: tipo + duracao por tile.
 * O estado pertence ao encontro (nao ao mapa): o mapa so fornece as superficies iniciais.
 */
class RULESCORE_API FSurfaceLayer
{
public:
	FSurfaceLayer() noexcept = default;
	explicit FSurfaceLayer(const FGridMap& Map) noexcept;

	/** Copia dimensoes e superficies iniciais dos tiles do mapa (SurfaceForTile). */
	void InitFromMap(const FGridMap& Map) noexcept;
	void Clear() noexcept;

	std::int32_t Width() const noexcept { return WidthValue; }
	std::int32_t Height() const noexcept { return HeightValue; }
	bool InBounds(FGridCoord Coord) const noexcept;

	ESurface SurfaceAt(FGridCoord Coord) const noexcept;
	/** 0 = permanente (sem expiracao); >0 = turnos restantes ate reverter. */
	std::int32_t RemainingTurnsAt(FGridCoord Coord) const noexcept;

	void SetSurface(FGridCoord Coord, ESurface Surface) noexcept;
	/** DurationTurns <= 0 torna a superficie permanente (RevertTo ignorado). */
	void SetTimedSurface(FGridCoord Coord, ESurface Surface, std::int32_t DurationTurns,
		ESurface RevertTo) noexcept;
	void RemoveSurface(FGridCoord Coord) noexcept;

	/**
	 * GRID-14 — dano/efeito elemental atinge o tile. Raio em agua/sangue eletrifica toda a
	 * regiao conectada ortogonalmente; frio e fogo convertem a superficie atingida.
	 * O dano da fonte em si nao e aplicado aqui (so a conversao de superficie).
	 */
	FSurfaceComboResult ApplyElementalDamage(FGridCoord Coord, EDamageType Type) noexcept;

	/** GRID-11 — inicio de rodada: agua apaga fogo adjacente (ambos -> Vapor); fogo acende inflamaveis. */
	void AdvanceRoundStart() noexcept;
	/** GRID-14 — fim de rodada: decrementa duracoes; eletrificado que chega a 0 volta a agua/sangue. */
	void AdvanceRoundEnd() noexcept;

private:
	std::int32_t WidthValue = 0;
	std::int32_t HeightValue = 0;
	ESurface Types[KMaxGridTiles] = {};
	ESurface RevertTypes[KMaxGridTiles] = {};
	std::int32_t RemainingTurns[KMaxGridTiles] = {};
};

} // namespace rulescore
