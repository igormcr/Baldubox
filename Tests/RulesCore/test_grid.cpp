#include <RulesCore/Grid.h>

#include <catch2/catch_test_macros.hpp>

#include <cstdint>

using namespace rulescore;

TEST_CASE("CONV-01/CONV-04/CONV-05/GRID-01/GRID-02: tile size, directions and speeds", "[grid]")
{
	REQUIRE(KTileSizeUu == 150);
	REQUIRE(KHumanoidBaseSpeedTiles == 6);
	REQUIRE(KWolfBaseSpeedTiles == 8);

	REQUIRE(ChebyshevDistance({ 0, 0 }, { 0, 0 }) == 0);
	REQUIRE(ChebyshevDistance({ 0, 0 }, { 3, 4 }) == 4);
	REQUIRE(ChebyshevDistance({ 0, 0 }, { -2, -5 }) == 5);
	REQUIRE(ChebyshevDistance({ 2, 2 }, { 5, 1 }) == 3);

	REQUIRE(Step({ 5, 5 }, EDirection::North) == FGridCoord{ 5, 6 });
	REQUIRE(Step({ 5, 5 }, EDirection::NorthEast) == FGridCoord{ 6, 6 });
	REQUIRE(Step({ 5, 5 }, EDirection::East) == FGridCoord{ 6, 5 });
	REQUIRE(Step({ 5, 5 }, EDirection::SouthEast) == FGridCoord{ 6, 4 });
	REQUIRE(Step({ 5, 5 }, EDirection::South) == FGridCoord{ 5, 4 });
	REQUIRE(Step({ 5, 5 }, EDirection::SouthWest) == FGridCoord{ 4, 4 });
	REQUIRE(Step({ 5, 5 }, EDirection::West) == FGridCoord{ 4, 5 });
	REQUIRE(Step({ 5, 5 }, EDirection::NorthWest) == FGridCoord{ 4, 6 });
	REQUIRE(static_cast<std::int32_t>(EDirection::Count) == 8);
}

TEST_CASE("GRID-07/GRID-08: heights and high ground modifier", "[grid]")
{
	REQUIRE(HeightDmForTile(ETile::Floor) == 0);
	REQUIRE(HeightDmForTile(ETile::Level1) == 15);
	REQUIRE(HeightDmForTile(ETile::Level2) == 90);
	REQUIRE(HeightDmForTile(ETile::Stairs) == 0);
	REQUIRE(LevelForTile(ETile::Floor) == 0);
	REQUIRE(LevelForTile(ETile::Level1) == 1);
	REQUIRE(LevelForTile(ETile::Level2) == 2);

	REQUIRE(HighGroundModifier(90, 0) == 2);
	REQUIRE(HighGroundModifier(0, 90) == -2);
	REQUIRE(HighGroundModifier(90, 15) == 2);
	REQUIRE(HighGroundModifier(15, 90) == -2);
	REQUIRE(HighGroundModifier(15, 0) == 0);
	REQUIRE(HighGroundModifier(0, 15) == 0);
	REQUIRE(HighGroundModifier(90, 90) == 0);
	REQUIRE(HighGroundModifier(25, 0) == 2);
	REQUIRE(HighGroundModifier(0, 25) == -2);
	REQUIRE(HighGroundModifier(24, 0) == 0);
}

TEST_CASE("GRID-03/GRID-04/GRID-09: step costs, diagonal corners and level changes", "[grid]")
{
	FGridMap Map(5, 5);
	REQUIRE(Map.Width() == 5);
	REQUIRE(Map.Height() == 5);
	REQUIRE(Map.InBounds({ 0, 0 }));
	REQUIRE(Map.InBounds({ 4, 4 }));
	REQUIRE_FALSE(Map.InBounds({ -1, 0 }));
	REQUIRE_FALSE(Map.InBounds({ 5, 0 }));
	REQUIRE_FALSE(Map.CanStep({ 0, 0 }, { -1, 0 }));
	REQUIRE_FALSE(Map.CanStep({ 0, 0 }, { 0, 0 }));
	REQUIRE(Map.StepCost({ 0, 0 }, { 0, 1 }) == 1);
	REQUIRE(Map.StepCost({ 0, 0 }, { 1, 1 }) == 1);
	REQUIRE(Map.StepCost({ 0, 0 }, { 2, 0 }) == -1);

	// GRID-03: diagonal forbidden only when both orthogonal tiles are blocked.
	FGridMap Corner(5, 5);
	Corner.SetTile({ 1, 0 }, ETile::Wall);
	Corner.SetTile({ 0, 1 }, ETile::Wall);
	REQUIRE_FALSE(Corner.CanStep({ 0, 0 }, { 1, 1 }));
	REQUIRE(Corner.StepCost({ 0, 0 }, { 1, 1 }) == -1);
	Corner.SetTile({ 0, 1 }, ETile::Floor);
	REQUIRE(Corner.CanStep({ 0, 0 }, { 1, 1 }));
	REQUIRE(Corner.StepCost({ 0, 0 }, { 1, 1 }) == 1);

	// GRID-04: difficult terrain costs 2 per tile (not cumulative).
	FGridMap Terrain(6, 4);
	Terrain.SetTile({ 1, 0 }, ETile::Water);
	Terrain.SetTile({ 2, 0 }, ETile::Grease);
	Terrain.SetTile({ 1, 1 }, ETile::Ice);
	Terrain.SetTile({ 3, 0 }, ETile::Fire);
	REQUIRE(Terrain.StepCost({ 0, 0 }, { 1, 0 }) == 2);
	REQUIRE(Terrain.StepCost({ 1, 0 }, { 2, 0 }) == 2);
	REQUIRE(Terrain.StepCost({ 0, 0 }, { 1, 1 }) == 2);
	REQUIRE(Terrain.StepCost({ 2, 0 }, { 3, 0 }) == 1);
	REQUIRE(Terrain.IsDifficult({ 1, 0 }));
	REQUIRE_FALSE(Terrain.IsDifficult({ 3, 0 }));
	REQUIRE_FALSE(Terrain.IsBlocked({ 1, 0 }));

	// Blocking tiles.
	Terrain.SetTile({ 4, 0 }, ETile::LowWall);
	Terrain.SetTile({ 4, 1 }, ETile::Pillar);
	Terrain.SetTile({ 4, 2 }, ETile::Wall);
	REQUIRE_FALSE(Terrain.CanStep({ 3, 0 }, { 4, 0 }));
	REQUIRE_FALSE(Terrain.CanStep({ 3, 1 }, { 4, 1 }));
	REQUIRE_FALSE(Terrain.CanStep({ 3, 2 }, { 4, 2 }));
	REQUIRE(Terrain.IsBlocked({ 4, 0 }));
	REQUIRE(Terrain.IsBlocked({ -1, -1 }));

	// GRID-09: level changes only through a stairs tile.
	FGridMap Levels(5, 5);
	Levels.SetTile({ 1, 0 }, ETile::Level1);
	Levels.SetTile({ 2, 0 }, ETile::Level2);
	REQUIRE_FALSE(Levels.CanStep({ 0, 0 }, { 1, 0 }));
	REQUIRE_FALSE(Levels.CanStep({ 1, 0 }, { 0, 0 }));
	REQUIRE_FALSE(Levels.CanStep({ 1, 0 }, { 2, 0 }));
	Levels.SetTile({ 0, 0 }, ETile::Stairs);
	REQUIRE(Levels.CanStep({ 0, 0 }, { 1, 0 }));
	REQUIRE(Levels.CanStep({ 1, 0 }, { 0, 0 }));
	REQUIRE(Levels.StepCost({ 0, 0 }, { 1, 0 }) == 1);
	REQUIRE(Levels.HeightDmAt({ 1, 0 }) == 15);
	REQUIRE(Levels.HeightDmAt({ 2, 0 }) == 90);
}

TEST_CASE("GRID-05: line of sight blocks on opaque tiles strictly between endpoints", "[grid]")
{
	FGridMap Map(8, 8);
	REQUIRE(Map.HasLineOfSight({ 0, 0 }, { 7, 0 }));
	REQUIRE(Map.HasLineOfSight({ 0, 0 }, { 0, 0 }));

	Map.SetTile({ 2, 0 }, ETile::LowWall);
	Map.SetTile({ 4, 1 }, ETile::Pillar);
	Map.SetTile({ 3, 2 }, ETile::Water);
	Map.SetTile({ 3, 0 }, ETile::Level2);
	REQUIRE(Map.HasLineOfSight({ 0, 0 }, { 7, 0 }));

	Map.SetTile({ 5, 0 }, ETile::Wall);
	REQUIRE_FALSE(Map.HasLineOfSight({ 0, 0 }, { 7, 0 }));
	REQUIRE_FALSE(Map.HasLineOfSight({ 7, 0 }, { 0, 0 }));
	REQUIRE(Map.QueryLine({ 0, 0 }, { 7, 0 }).Blocker == FGridCoord{ 5, 0 });

	// A wall on the destination tile is not strictly between, so it does not block the line.
	FGridMap EndWall(4, 4);
	EndWall.SetTile({ 3, 0 }, ETile::Wall);
	REQUIRE(EndWall.HasLineOfSight({ 0, 0 }, { 3, 0 }));
	REQUIRE_FALSE(EndWall.IsWalkable({ 3, 0 }));

	// A wall adjacent to the origin still blocks (GRID-05 has no adjacency exclusion).
	FGridMap NearWall(4, 4);
	NearWall.SetTile({ 1, 0 }, ETile::Wall);
	REQUIRE_FALSE(NearWall.HasLineOfSight({ 0, 0 }, { 3, 0 }));

	// Diagonal line through a wall.
	FGridMap Diagonal(5, 5);
	Diagonal.SetTile({ 2, 2 }, ETile::Wall);
	REQUIRE_FALSE(Diagonal.HasLineOfSight({ 0, 0 }, { 4, 4 }));
}

TEST_CASE("GRID-06: cover is the worst tile on the line excluding attacker-adjacent tiles", "[grid]")
{
	FGridMap Map(10, 10);
	REQUIRE(Map.QueryLine({ 0, 0 }, { 4, 0 }).Cover == ECover::None);

	Map.SetTile({ 2, 0 }, ETile::LowWall);
	const FLineQuery Half = Map.QueryLine({ 0, 0 }, { 4, 0 });
	REQUIRE_FALSE(Half.bBlocked);
	REQUIRE(Half.Cover == ECover::Half);
	REQUIRE(CoverBonus(Half.Cover) == 2);
	REQUIRE(CanDirectTarget(Half.Cover));

	Map.SetTile({ 3, 0 }, ETile::Pillar);
	const FLineQuery ThreeQuarters = Map.QueryLine({ 0, 0 }, { 5, 0 });
	REQUIRE(ThreeQuarters.Cover == ECover::ThreeQuarters);
	REQUIRE(CoverBonus(ThreeQuarters.Cover) == 5);
	REQUIRE(CanDirectTarget(ThreeQuarters.Cover));

	// Tiles adjacent to the attacker are ignored for cover.
	FGridMap Near(6, 6);
	Near.SetTile({ 1, 0 }, ETile::LowWall);
	REQUIRE(Near.QueryLine({ 0, 0 }, { 3, 0 }).Cover == ECover::None);
	REQUIRE(Near.QueryLine({ 0, 0 }, { 4, 0 }).Cover == ECover::None);
	Near.SetTile({ 1, 0 }, ETile::Floor);
	Near.SetTile({ 2, 0 }, ETile::LowWall);
	REQUIRE(Near.QueryLine({ 0, 0 }, { 4, 0 }).Cover == ECover::Half);

	// Destination tile is excluded.
	FGridMap Destination(6, 6);
	Destination.SetTile({ 3, 0 }, ETile::Pillar);
	REQUIRE(Destination.QueryLine({ 0, 0 }, { 3, 0 }).Cover == ECover::None);

	// Wall: LoS blocked and total cover, cannot be a direct target.
	FGridMap WallMap(6, 6);
	WallMap.SetTile({ 2, 0 }, ETile::Wall);
	const FLineQuery WallQuery = WallMap.QueryLine({ 0, 0 }, { 4, 0 });
	REQUIRE(WallQuery.bBlocked);
	REQUIRE(WallQuery.Cover == ECover::Total);
	REQUIRE(CoverBonus(WallQuery.Cover) == 0);
	REQUIRE_FALSE(CanDirectTarget(WallQuery.Cover));

	// Out of bounds is treated as total cover.
	REQUIRE(Map.QueryLine({ 0, 0 }, { -1, 0 }).Cover == ECover::Total);
	REQUIRE(Map.QueryLine({ 0, 0 }, { 10, 0 }).Cover == ECover::Total);
}

TEST_CASE("GRID-12: ranged reach, height advantage and out-of-range disadvantage", "[grid]")
{
	REQUIRE(KNormalRangedRangeTiles == 12);
	REQUIRE(RangedReachTiles(0, 0) == 12);
	REQUIRE(RangedReachTiles(15, 0) == 13);
	REQUIRE(RangedReachTiles(90, 0) == 18);
	REQUIRE(RangedReachTiles(90, 15) == 17);
	REQUIRE(RangedReachTiles(0, 90) == 12);

	REQUIRE(IsWithinRangedReach({ 0, 0 }, 0, { 12, 0 }, 0));
	REQUIRE_FALSE(IsWithinRangedReach({ 0, 0 }, 0, { 13, 0 }, 0));
	REQUIRE(IsWithinRangedReach({ 0, 0 }, 90, { 18, 0 }, 0));
	REQUIRE_FALSE(IsWithinRangedReach({ 0, 0 }, 90, { 19, 0 }, 0));

	// Same level: 12 tiles is in normal range; diagonal 9,9 (dist 3D > 12) has disadvantage.
	REQUIRE_FALSE(IsOutsideNormalRangedRange({ 0, 0 }, 0, { 12, 0 }, 0));
	REQUIRE_FALSE(IsOutsideNormalRangedRange({ 0, 0 }, 0, { 8, 8 }, 0));
	REQUIRE(IsOutsideNormalRangedRange({ 0, 0 }, 0, { 9, 9 }, 0));

	// From level 2 (dz = 6 tiles of 1,5 m) down to level 0.
	REQUIRE(IsOutsideNormalRangedRange({ 0, 0 }, 90, { 13, 0 }, 0));
	REQUIRE(IsOutsideNormalRangedRange({ 0, 0 }, 90, { 18, 0 }, 0));
	REQUIRE_FALSE(IsOutsideNormalRangedRange({ 0, 0 }, 90, { 10, 0 }, 0));
	REQUIRE(IsOutsideNormalRangedRange({ 0, 0 }, 90, { 11, 0 }, 0));

	// From level 1 (dz = 1) horizontal 12: 144 + 1 > 144 -> disadvantage.
	REQUIRE(IsOutsideNormalRangedRange({ 0, 0 }, 15, { 12, 0 }, 0));
	REQUIRE_FALSE(IsOutsideNormalRangedRange({ 0, 0 }, 15, { 11, 0 }, 0));
}

TEST_CASE("GRID-13: threatened, target too close and advantage cancellation", "[grid]")
{
	REQUIRE(IsThreatened({ 5, 5 }, { 5, 6 }));
	REQUIRE(IsThreatened({ 5, 5 }, { 6, 6 }));
	REQUIRE(IsThreatened({ 5, 5 }, { 5, 5 }));
	REQUIRE_FALSE(IsThreatened({ 5, 5 }, { 6, 7 }));
	REQUIRE_FALSE(IsThreatened({ 5, 5 }, { 7, 5 }));

	REQUIRE(IsTargetTooClose({ 5, 5 }, { 7, 5 }));
	REQUIRE(IsTargetTooClose({ 5, 5 }, { 7, 7 }));
	REQUIRE_FALSE(IsTargetTooClose({ 5, 5 }, { 7, 8 }));

	REQUIRE(ResolveAdvantage(false, false) == EAdvantage::None);
	REQUIRE(ResolveAdvantage(true, false) == EAdvantage::Advantage);
	REQUIRE(ResolveAdvantage(false, true) == EAdvantage::Disadvantage);
	REQUIRE(ResolveAdvantage(true, true) == EAdvantage::None);

	const bool bThreatened = IsThreatened({ 5, 5 }, { 5, 6 });
	const bool bTooClose = IsTargetTooClose({ 5, 5 }, { 5, 6 });
	REQUIRE(bThreatened);
	REQUIRE(bTooClose);
	// Two disadvantage sources still yield a single disadvantage; advantage cancels.
	REQUIRE(ResolveAdvantage(false, bThreatened || bTooClose) == EAdvantage::Disadvantage);
	REQUIRE(ResolveAdvantage(true, bThreatened || bTooClose) == EAdvantage::None);
}

TEST_CASE("GRID-11: surfaces, save DC 12 and round-start interactions", "[grid]")
{
	REQUIRE(IsDifficultTile(ETile::Water));
	REQUIRE(IsDifficultTile(ETile::Ice));
	REQUIRE(IsDifficultTile(ETile::Grease));
	REQUIRE_FALSE(IsDifficultTile(ETile::Fire));
	REQUIRE_FALSE(IsDifficultTile(ETile::Floor));

	REQUIRE(SurfaceForTile(ETile::Fire) == ESurface::Fire);
	REQUIRE(SurfaceForTile(ETile::Water) == ESurface::Water);
	REQUIRE(SurfaceForTile(ETile::Floor) == ESurface::None);
	REQUIRE(SurfaceEffectFor(ESurface::Fire) == ESurfaceEffect::Burning);
	REQUIRE(SurfaceEffectFor(ESurface::Ice) == ESurfaceEffect::DexteritySave);
	REQUIRE(SurfaceEffectFor(ESurface::Grease) == ESurfaceEffect::DexteritySave);
	REQUIRE(SurfaceEffectFor(ESurface::Water) == ESurfaceEffect::None);
	REQUIRE(RemovesBurning(ESurface::Water));
	REQUIRE_FALSE(RemovesBurning(ESurface::Fire));

	// r = 1 (master_seed 0) -> d20 = 16. 16 + 0 >= 12 passes; 16 - 5 = 11 fails.
	const std::uint64_t Seed = RollSeed(0, 1);
	const FSurfaceSaveResult Passed = RollSurfaceSave(Seed, ESurface::Ice, 0);
	REQUIRE(Passed.bValid);
	REQUIRE(Passed.Roll.Total == 16);
	REQUIRE(Passed.Roll.Outcome == ERollOutcome::Success);
	REQUIRE_FALSE(Passed.bProne);
	REQUIRE(Passed.Roll.Modifier == 0);

	const FSurfaceSaveResult Failed = RollSurfaceSave(Seed, ESurface::Grease, -5);
	REQUIRE(Failed.bValid);
	REQUIRE(Failed.Roll.Total == 11);
	REQUIRE(Failed.Roll.Outcome == ERollOutcome::Failure);
	REQUIRE(Failed.bProne);

	REQUIRE_FALSE(RollSurfaceSave(Seed, ESurface::Fire, 0).bValid);
	REQUIRE_FALSE(RollSurfaceSave(Seed, ESurface::Water, 0).bValid);

	// At most one ice/grease test per turn; forced movement does not trigger it.
	FSurfaceTestTracker Tracker;
	REQUIRE_FALSE(Tracker.ConsumeSurfaceTest(ESurface::Fire, false));
	REQUIRE_FALSE(Tracker.ConsumeSurfaceTest(ESurface::Ice, true));
	REQUIRE_FALSE(Tracker.HasTestedThisTurn());
	REQUIRE(Tracker.ConsumeSurfaceTest(ESurface::Grease, false));
	REQUIRE(Tracker.HasTestedThisTurn());
	REQUIRE_FALSE(Tracker.ConsumeSurfaceTest(ESurface::Ice, false));
	Tracker.ResetTurn();
	REQUIRE_FALSE(Tracker.HasTestedThisTurn());
	REQUIRE(Tracker.ConsumeSurfaceTest(ESurface::Ice, false));

	// Round start: water extinguishes orthogonal fire; fire ignites orthogonal grease.
	FGridMap Map(5, 5);
	Map.SetTile({ 1, 1 }, ETile::Water);
	Map.SetTile({ 1, 2 }, ETile::Fire);   // extinguished by water -> floor
	Map.SetTile({ 3, 2 }, ETile::Fire);   // survives
	Map.SetTile({ 4, 2 }, ETile::Grease); // orthogonal to fire -> ignites
	Map.SetTile({ 2, 3 }, ETile::Grease); // diagonal to fire -> stays grease
	Map.AdvanceRoundStartSurfaces();
	REQUIRE(Map.TileAt({ 1, 2 }) == ETile::Floor);
	REQUIRE(Map.TileAt({ 3, 2 }) == ETile::Fire);
	REQUIRE(Map.TileAt({ 4, 2 }) == ETile::Fire);
	REQUIRE(Map.TileAt({ 2, 3 }) == ETile::Grease);

	// An extinguished fire must not ignite adjacent grease in the same round.
	FGridMap Snapshot(5, 3);
	Snapshot.SetTile({ 1, 1 }, ETile::Water);
	Snapshot.SetTile({ 1, 2 }, ETile::Fire);
	Snapshot.SetTile({ 2, 2 }, ETile::Grease);
	Snapshot.AdvanceRoundStartSurfaces();
	REQUIRE(Snapshot.TileAt({ 1, 2 }) == ETile::Floor);
	REQUIRE(Snapshot.TileAt({ 2, 2 }) == ETile::Grease);
}

TEST_CASE("GRID-03/GRID-04/GRID-09: movement range and pathfinding respect terrain and budget", "[grid]")
{
	// 1D corridor: floor, water, floor, floor.
	FGridMap Corridor(4, 1);
	Corridor.SetTile({ 1, 0 }, ETile::Water);
	FGridPath Path;
	REQUIRE_FALSE(Corridor.FindPath({ 0, 0 }, { 3, 0 }, 3, Path));
	REQUIRE(Path.bValid == false);
	REQUIRE(Path.Count == 0);

	REQUIRE(Corridor.FindPath({ 0, 0 }, { 3, 0 }, 4, Path));
	REQUIRE(Path.bValid);
	REQUIRE(Path.Cost == 4);
	REQUIRE(Path.Count == 4);
	REQUIRE(Path.Tiles[0] == FGridCoord{ 0, 0 });
	REQUIRE(Path.Tiles[3] == FGridCoord{ 3, 0 });
	for (std::int32_t Index = 1; Index < Path.Count; ++Index)
	{
		REQUIRE(Corridor.CanStep(Path.Tiles[Index - 1], Path.Tiles[Index]));
	}
	std::int32_t Sum = 0;
	for (std::int32_t Index = 1; Index < Path.Count; ++Index)
	{
		Sum += Corridor.StepCost(Path.Tiles[Index - 1], Path.Tiles[Index]);
	}
	REQUIRE(Sum == Path.Cost);

	std::int32_t Costs[KMaxGridTiles];
	Corridor.ComputeMovementCosts({ 0, 0 }, 3, Costs);
	REQUIRE(Costs[0] == 0);
	REQUIRE(Costs[1] == 2);
	REQUIRE(Costs[2] == 3);
	REQUIRE(Costs[3] == -1);

	// Blocked goal is unreachable.
	Corridor.SetTile({ 3, 0 }, ETile::Wall);
	REQUIRE_FALSE(Corridor.FindPath({ 0, 0 }, { 3, 0 }, 100, Path));
	REQUIRE(Corridor.FindPath({ 0, 0 }, { 0, 0 }, 0, Path));
	REQUIRE(Path.bValid);
	REQUIRE(Path.Count == 1);
	REQUIRE(Path.Cost == 0);

	// Level change requires the stairs tile in the path.
	FGridMap Levels(4, 1);
	Levels.SetTile({ 2, 0 }, ETile::Level1);
	Levels.SetTile({ 3, 0 }, ETile::Level2);
	REQUIRE_FALSE(Levels.FindPath({ 0, 0 }, { 2, 0 }, 10, Path));
	Levels.SetTile({ 1, 0 }, ETile::Stairs);
	REQUIRE(Levels.FindPath({ 0, 0 }, { 2, 0 }, 10, Path));
	REQUIRE(Path.Cost == 2);
	REQUIRE(Path.Count == 3);
	REQUIRE(Path.Tiles[1] == FGridCoord{ 1, 0 });
}
