#pragma once

#include "RulesCore/Dice.h"
#include "RulesCore/rulescore_api.h"

#include <cstdint>

namespace rulescore
{

inline constexpr std::int32_t KTileSizeUu = 150;            // CONV-01
inline constexpr std::int32_t KHumanoidBaseSpeedTiles = 6;  // GRID-02
inline constexpr std::int32_t KWolfBaseSpeedTiles = 8;      // GRID-02
inline constexpr std::int32_t KHighGroundThresholdDm = 25;  // GRID-08 (2,5 m)
inline constexpr std::int32_t KNormalRangedRangeTiles = 12; // GRID-12 (18 m)
inline constexpr std::int32_t KSurfaceSaveDC = 12;          // GRID-11
inline constexpr std::int32_t KArenaWidth = 24;             // CONV-02
inline constexpr std::int32_t KArenaHeight = 16;            // CONV-02
inline constexpr std::int32_t KCityWidth = 80;              // ARENA-02 (limite KMaxGridWidth)
inline constexpr std::int32_t KCityHeight = 80;             // ARENA-02 (limite KMaxGridHeight)
inline constexpr std::int32_t KMaxGridWidth = 80;
inline constexpr std::int32_t KMaxGridHeight = 80;
inline constexpr std::int32_t KMaxGridTiles = KMaxGridWidth * KMaxGridHeight;
inline constexpr std::int32_t KMaxPathTiles = KMaxGridTiles;

/** Simbolos da arena (§7) + superficies (GRID-11). */
enum class ETile : std::uint8_t
{
	Floor,      // .
	Level1,     // 1 (+1,5 m = 15 dm)
	Level2,     // 2 (+9,0 m = 90 dm)
	Stairs,     // s
	Water,      // ~
	Ice,        // i
	Grease,     // o
	Fire,       // *
	LowWall,    // = meia cobertura (+2)
	Pillar,     // P 3/4 (+5)
	Wall,       // # bloqueia LoS, cobertura total
	Tree,       // T arvore (floresta): bloqueia como muro, cobertura total
	WoodFloor,  // w piso de madeira (interior de casa), caminhavel
	Door,       // d vao de porta (caminhavel, nao opaco)
	Bed,        // b cama (2 tiles, bloqueada, meia cobertura)
	Table,      // t mesa (2 tiles, bloqueada, meia cobertura)
	Chair,      // c cadeira (1 tile, bloqueada, meia cobertura)
	Count,
};

enum class ESurface : std::uint8_t
{
	None,
	Water,
	Ice,
	Grease,
	Fire,
	// GRID-11/GRID-14 (v1.2) — superficies dinamicas criadas por magias, dano elemental e toxinas.
	PoisonSimple,    // 1d4 veneno
	PoisonSerpent,   // 1d6 veneno
	PoisonWyvern,    // 1d8 veneno
	PoisonPurpleWorm, // 1d10 veneno
	ElectrifiedWater, // agua eletrificada: 1d4 raio/turno, dura 2 turnos, volta a agua
	Blood,           // sangue: frio -> gelo; raio -> sangue eletrificado
	ElectrifiedBlood, // sangue eletrificado: 1d4 raio/turno, dura 2 turnos, volta a sangue
	Steam,           // vapor (Steam Cloud): sem dano; nuvem fora do M0
	Alcohol,         // alcool: frio -> gelo; fogo -> fogo
	Oil,             // oleo: inflamavel -> fogo
	Count,
};

enum class ECover : std::uint8_t
{
	None,
	Half,          // +2
	ThreeQuarters, // +5
	Total,         // nao pode ser alvo direto
};

/** CONV-04 — 8 direcoes, +x leste, +y norte. */
enum class EDirection : std::uint8_t
{
	North,
	NorthEast,
	East,
	SouthEast,
	South,
	SouthWest,
	West,
	NorthWest,
	Count,
};

enum class ESurfaceEffect : std::uint8_t
{
	None,
	Burning,       // fogo: aplica Queimando por 1 turno (COND-09)
	DexteritySave, // gelo/graxa: salvaguarda de DES CD 12 -> Caido 1 turno
	Electrocuted,  // agua/sangue eletrificado: 1d4 de raio por turno (COND-10)
	PoisonTick,    // toxina de superficie: 1d4/1d6/1d8/1d10 de veneno por turno (COND-11)
};

struct RULESCORE_API FGridCoord
{
	std::int32_t X = 0;
	std::int32_t Y = 0;

	constexpr bool operator==(const FGridCoord&) const noexcept = default;
};

struct RULESCORE_API FGridPath
{
	FGridCoord Tiles[KMaxPathTiles] = {};
	std::int32_t Count = 0;
	std::int32_t Cost = 0;
	bool bValid = false;
};

struct RULESCORE_API FLineQuery
{
	bool bBlocked = false;
	ECover Cover = ECover::None;
	FGridCoord Blocker = { -1, -1 };
};

struct RULESCORE_API FSurfaceSaveResult
{
	FRollRecord Roll;
	bool bValid = false;
	bool bProne = false;
};

/** GRID-11 — no maximo 1 teste de gelo/graxa por criatura por turno; movimento forcado nao dispara. */
class RULESCORE_API FSurfaceTestTracker
{
public:
	void ResetTurn() noexcept { bTestedThisTurn = false; }
	bool HasTestedThisTurn() const noexcept { return bTestedThisTurn; }
	bool ConsumeSurfaceTest(ESurface Surface, bool bForcedMovement) noexcept;

private:
	bool bTestedThisTurn = false;
};

RULESCORE_API FGridCoord Step(FGridCoord From, EDirection Direction) noexcept;

/** CONV-05 / GRID-01 — distancia Chebyshev (diagonal custa 1). */
RULESCORE_API std::int32_t ChebyshevDistance(FGridCoord A, FGridCoord B) noexcept;

/** GRID-07 — niveis 0 = 0 dm, 1 = 15 dm, 2 = 90 dm. Escada tem altura de piso (0 dm). */
RULESCORE_API std::int32_t HeightDmForTile(ETile Type) noexcept;
RULESCORE_API std::int32_t LevelForTile(ETile Type) noexcept;

RULESCORE_API bool IsWalkableTile(ETile Type) noexcept;
RULESCORE_API bool IsOpaqueTile(ETile Type) noexcept;
/** GRID-04 — agua, gelo e graxa custam 2 (nao cumulativo). */
RULESCORE_API bool IsDifficultTile(ETile Type) noexcept;
RULESCORE_API ESurface SurfaceForTile(ETile Type) noexcept;
RULESCORE_API ECover CoverForTile(ETile Type) noexcept;

/** GRID-06 — meia +2, 3/4 +5, total 0 (nao pode ser alvo direto). */
RULESCORE_API std::int32_t CoverBonus(ECover Cover) noexcept;
RULESCORE_API bool CanDirectTarget(ECover Cover) noexcept;

/** GRID-08 — |dz| >= 25 dm: atacante acima +2, abaixo -2; senao 0. */
RULESCORE_API std::int32_t HighGroundModifier(std::int32_t AttackerHeightDm, std::int32_t TargetHeightDm) noexcept;

/** GRID-12 — alcance de arcos: 12 + max(0, altura do atacante - altura do alvo em tiles de 1,5 m). */
RULESCORE_API std::int32_t RangedReachTiles(std::int32_t AttackerHeightDm, std::int32_t TargetHeightDm) noexcept;
RULESCORE_API bool IsWithinRangedReach(FGridCoord Attacker, std::int32_t AttackerHeightDm,
	FGridCoord Target, std::int32_t TargetHeightDm) noexcept;
/** GRID-12 — desvantagem "fora do alcance normal" quando dx^2 + dy^2 + dz^2 > 144. */
RULESCORE_API bool IsOutsideNormalRangedRange(FGridCoord Attacker, std::int32_t AttackerHeightDm,
	FGridCoord Target, std::int32_t TargetHeightDm) noexcept;

/** GRID-13 — criatura hostil a <= 1 tile. */
RULESCORE_API bool IsThreatened(FGridCoord Creature, FGridCoord Hostile) noexcept;
/** GRID-13 — alvo a <= 2 tiles do atacante. */
RULESCORE_API bool IsTargetTooClose(FGridCoord Attacker, FGridCoord Target) noexcept;

RULESCORE_API ESurfaceEffect SurfaceEffectFor(ESurface Surface) noexcept;
RULESCORE_API bool RemovesBurning(ESurface Surface) noexcept;

/** GRID-11 — salvaguarda de DES CD 12 sem 1/20 automatico (DICE-08). */
RULESCORE_API FSurfaceSaveResult RollSurfaceSave(std::uint64_t Seed, ESurface Surface, std::int32_t DexSaveBonus) noexcept;

/** GRID-05 — Bresenham de centros; devolve a quantidade de tiles escritos em OutTiles. */
RULESCORE_API std::int32_t TraceLine(FGridCoord Origin, FGridCoord Target, FGridCoord OutTiles[], std::int32_t MaxTiles) noexcept;

class FSurfaceLayer;

class RULESCORE_API FGridMap
{
public:
	FGridMap() noexcept = default;
	FGridMap(std::int32_t InWidth, std::int32_t InHeight) noexcept;

	void Init(std::int32_t InWidth, std::int32_t InHeight) noexcept;
	void Clear(ETile Type = ETile::Floor) noexcept;

	std::int32_t Width() const noexcept { return WidthValue; }
	std::int32_t Height() const noexcept { return HeightValue; }
	bool InBounds(FGridCoord Coord) const noexcept;

	/** Fora dos limites devolve ETile::Wall (bloqueado e opaco). */
	ETile TileAt(FGridCoord Coord) const noexcept;
	void SetTile(FGridCoord Coord, ETile Type) noexcept;

	bool IsWalkable(FGridCoord Coord) const noexcept;
	bool IsBlocked(FGridCoord Coord) const noexcept { return !IsWalkable(Coord); }
	bool IsOpaque(FGridCoord Coord) const noexcept;
	bool IsDifficult(FGridCoord Coord) const noexcept;
	ESurface SurfaceAt(FGridCoord Coord) const noexcept;
	std::int32_t HeightDmAt(FGridCoord Coord) const noexcept;

	/** GRID-03/09 — adjacencia de 8 direcoes, sem cortar canto, nivel so via escada. */
	bool CanStep(FGridCoord From, FGridCoord To) const noexcept;
	/**
	 * GRID-04/09 — 1 (2 em terreno dificil); -1 quando o passo e invalido.
	 * Com Surfaces, o terreno dificil vem da camada dinamica (inicializada do mapa): um tile
	 * de agua que virou Vapor deixa de custar 2, e gelo/agua eletrificada criados custam 2.
	 */
	std::int32_t StepCost(FGridCoord From, FGridCoord To, const FSurfaceLayer* Surfaces = nullptr) const noexcept;

	/** Dijkstra limitado a MaxCost; OutCosts[Y * Width + X] = custo minimo ou -1. */
	void ComputeMovementCosts(FGridCoord Start, std::int32_t MaxCost,
		std::int32_t OutCosts[KMaxGridTiles], const FSurfaceLayer* Surfaces = nullptr) const noexcept;

	/** Caminho de menor custo com custo total <= MaxCost; inclui origem e destino. */
	bool FindPath(FGridCoord Start, FGridCoord Goal, std::int32_t MaxCost, FGridPath& OutPath,
		const FSurfaceLayer* Surfaces = nullptr) const noexcept;

	/** GRID-05 — LoS bloqueada por tile opaco estritamente entre origem e destino. */
	bool HasLineOfSight(FGridCoord Origin, FGridCoord Target) const noexcept;
	/** GRID-05/06 — bloqueio de LoS + pior cobertura qualificada. */
	FLineQuery QueryLine(FGridCoord Origin, FGridCoord Target) const noexcept;

	/** GRID-11 — inicio de rodada: agua apaga fogo adjacente; fogo acende graxa adjacente. */
	void AdvanceRoundStartSurfaces() noexcept;

private:
	std::int32_t WidthValue = 0;
	std::int32_t HeightValue = 0;
	ETile Tiles[KMaxGridTiles] = {};
};

/** ARENA-01 — grade 24x16 da spec (§7). */
RULESCORE_API FGridMap BuildArenaMap() noexcept;

enum class EArenaSpawn : std::uint8_t
{
	Warrior,
	Wolf,
	Ranger,
	GoblinA,
	GoblinB,
	Bugbear,
	Count,
};

struct RULESCORE_API FArenaSpawnInfo
{
	EArenaSpawn Id = EArenaSpawn::Warrior;
	FGridCoord Coord;
	std::int32_t HeightDm = 0;
};

RULESCORE_API FArenaSpawnInfo ArenaSpawnInfo(EArenaSpawn Spawn) noexcept;
RULESCORE_API const char* ArenaSpawnName(EArenaSpawn Spawn) noexcept;

/**
 * ARENA-02 — primeiro mapa do jogo: cidade murada 80x80 (120 m x 120 m) cercada de floresta
 * (10 tiles de margem de cada lado). Quarteiroes densos com casas habitaveis (muros `#`,
 * piso de madeira `w`, portas `d`, moveis `b`/`t`/`c`), praca elevada, torre de menagem,
 * mercado e cisterna. Ver docs/m0-spec.md §7.1.
 */
RULESCORE_API FGridMap BuildCityMap() noexcept;

/** ARENA-02 — spawns da cidade, mesmos ids da arena (Guerreiro ao sul, goblinoides ao norte). */
RULESCORE_API FArenaSpawnInfo CitySpawnInfo(EArenaSpawn Spawn) noexcept;

} // namespace rulescore
