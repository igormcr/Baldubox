#include <RulesCore/Grid.h>

#include <catch2/catch_test_macros.hpp>

#include <cstdint>

using namespace rulescore;

TEST_CASE("ARENA-01: dimensions, tile counts and walkability", "[arena]")
{
	const FGridMap Arena = BuildArenaMap();
	REQUIRE(Arena.Width() == 24);
	REQUIRE(Arena.Height() == 16);

	std::int32_t Counts[static_cast<std::int32_t>(ETile::Count)] = {};
	std::int32_t Walkable = 0;
	for (std::int32_t Y = 0; Y < Arena.Height(); ++Y)
	{
		for (std::int32_t X = 0; X < Arena.Width(); ++X)
		{
			const FGridCoord Coord{ X, Y };
			++Counts[static_cast<std::int32_t>(Arena.TileAt(Coord))];
			if (Arena.IsWalkable(Coord))
			{
				++Walkable;
			}
		}
	}

	REQUIRE(Counts[static_cast<std::int32_t>(ETile::Floor)] == 268);
	REQUIRE(Counts[static_cast<std::int32_t>(ETile::Level1)] == 24);
	REQUIRE(Counts[static_cast<std::int32_t>(ETile::Level2)] == 25);
	REQUIRE(Counts[static_cast<std::int32_t>(ETile::Stairs)] == 3);
	REQUIRE(Counts[static_cast<std::int32_t>(ETile::Water)] == 28);
	REQUIRE(Counts[static_cast<std::int32_t>(ETile::Ice)] == 4);
	REQUIRE(Counts[static_cast<std::int32_t>(ETile::Grease)] == 4);
	REQUIRE(Counts[static_cast<std::int32_t>(ETile::Fire)] == 2);
	REQUIRE(Counts[static_cast<std::int32_t>(ETile::LowWall)] == 11);
	REQUIRE(Counts[static_cast<std::int32_t>(ETile::Pillar)] == 4);
	REQUIRE(Counts[static_cast<std::int32_t>(ETile::Wall)] == 11);

	std::int32_t Total = 0;
	for (std::int32_t Count : Counts)
	{
		Total += Count;
	}
	REQUIRE(Total == 384);
	REQUIRE(Walkable == 358);
	REQUIRE(384 - Walkable == 26);

	// Key tiles of the tactical layout (§7).
	REQUIRE(Arena.TileAt({ 4, 10 }) == ETile::Stairs);
	REQUIRE(Arena.TileAt({ 16, 7 }) == ETile::Stairs);
	REQUIRE(Arena.TileAt({ 13, 5 }) == ETile::Stairs);
	REQUIRE(Arena.TileAt({ 10, 7 }) == ETile::Fire);
	REQUIRE(Arena.TileAt({ 13, 7 }) == ETile::Fire);
	REQUIRE(Arena.TileAt({ 8, 10 }) == ETile::Grease);
	REQUIRE(Arena.TileAt({ 9, 11 }) == ETile::Grease);
	REQUIRE(Arena.TileAt({ 3, 3 }) == ETile::Ice);
	REQUIRE(Arena.TileAt({ 4, 4 }) == ETile::Ice);
	REQUIRE(Arena.TileAt({ 5, 11 }) == ETile::Level2);
	REQUIRE(Arena.HeightDmAt({ 5, 11 }) == 90);
	REQUIRE(Arena.TileAt({ 15, 4 }) == ETile::Level1);
	REQUIRE(Arena.HeightDmAt({ 15, 4 }) == 15);
	REQUIRE(Arena.TileAt({ 5, 5 }) == ETile::LowWall);
	REQUIRE(Arena.TileAt({ 19, 10 }) == ETile::Pillar);
	REQUIRE(Arena.TileAt({ 17, 13 }) == ETile::Wall);

	// Stream is 2 tiles wide; the bridge spans it at x=11-12, y=7-8.
	REQUIRE(Arena.TileAt({ 11, 0 }) == ETile::Water);
	REQUIRE(Arena.TileAt({ 12, 0 }) == ETile::Water);
	REQUIRE(Arena.TileAt({ 10, 0 }) == ETile::Floor);
	REQUIRE(Arena.TileAt({ 11, 7 }) == ETile::Floor);
	REQUIRE(Arena.TileAt({ 12, 7 }) == ETile::Floor);
	REQUIRE(Arena.TileAt({ 11, 8 }) == ETile::Floor);
	REQUIRE(Arena.TileAt({ 12, 8 }) == ETile::Floor);
	REQUIRE(Arena.TileAt({ 11, 6 }) == ETile::Water);
	REQUIRE(Arena.TileAt({ 12, 6 }) == ETile::Water);

	// Out of bounds is blocked.
	REQUIRE(Arena.IsBlocked({ -1, 0 }));
	REQUIRE(Arena.IsBlocked({ 24, 0 }));
	REQUIRE(Arena.IsBlocked({ 0, 16 }));
}

TEST_CASE("ARENA-01: spawn tiles are walkable at ground level", "[arena]")
{
	const FGridMap Arena = BuildArenaMap();

	struct FExpectedSpawn
	{
		EArenaSpawn Id;
		FGridCoord Coord;
	};
	const FExpectedSpawn Expected[] = {
		{ EArenaSpawn::Warrior, { 6, 2 } },
		{ EArenaSpawn::Wolf, { 5, 2 } },
		{ EArenaSpawn::Ranger, { 5, 8 } },
		{ EArenaSpawn::GoblinA, { 17, 9 } },
		{ EArenaSpawn::GoblinB, { 20, 8 } },
		{ EArenaSpawn::Bugbear, { 18, 12 } },
	};
	REQUIRE(static_cast<std::int32_t>(EArenaSpawn::Count) == 6);

	for (const FExpectedSpawn& Entry : Expected)
	{
		const FArenaSpawnInfo Info = ArenaSpawnInfo(Entry.Id);
		REQUIRE(Info.Coord == Entry.Coord);
		REQUIRE(Info.HeightDm == 0);
		REQUIRE(Arena.IsWalkable(Info.Coord));
		REQUIRE(Arena.HeightDmAt(Info.Coord) == 0);
	}
}

TEST_CASE("ARENA-01/GRID-05/GRID-06: key LoS and cover vectors", "[arena]")
{
	const FGridMap Arena = BuildArenaMap();

	const FLineQuery Half = Arena.QueryLine({ 5, 2 }, { 5, 9 });
	REQUIRE_FALSE(Half.bBlocked);
	REQUIRE(Half.Cover == ECover::Half);
	REQUIRE(CoverBonus(Half.Cover) == 2);

	const FLineQuery ThreeQuarters = Arena.QueryLine({ 16, 12 }, { 21, 8 });
	REQUIRE_FALSE(ThreeQuarters.bBlocked);
	REQUIRE(ThreeQuarters.Cover == ECover::ThreeQuarters);
	REQUIRE(CoverBonus(ThreeQuarters.Cover) == 5);

	const FLineQuery Blocked = Arena.QueryLine({ 16, 13 }, { 20, 14 });
	REQUIRE(Blocked.bBlocked);
	REQUIRE(Blocked.Cover == ECover::Total);
	REQUIRE(Blocked.Blocker == FGridCoord{ 17, 13 });
	REQUIRE_FALSE(CanDirectTarget(Blocked.Cover));
	REQUIRE_FALSE(Arena.HasLineOfSight({ 16, 13 }, { 20, 14 }));
}

TEST_CASE("ARENA-01/GRID-09/GRID-11: stairs, cliffs, bridge and initial surfaces", "[arena]")
{
	FGridMap Arena = BuildArenaMap();

	// NW platform (level 2) is reachable through the stairs at (4,10).
	REQUIRE(Arena.CanStep({ 4, 9 }, { 4, 10 }));
	REQUIRE(Arena.CanStep({ 4, 10 }, { 4, 11 }));
	REQUIRE(Arena.StepCost({ 4, 10 }, { 4, 11 }) == 1);
	REQUIRE_FALSE(Arena.CanStep({ 3, 10 }, { 3, 11 })); // cliff from floor to level 2

	// SE platform (level 1) through the stairs at (13,5) and (16,7).
	REQUIRE(Arena.CanStep({ 13, 5 }, { 14, 5 }));
	REQUIRE(Arena.CanStep({ 16, 7 }, { 16, 6 }));
	REQUIRE_FALSE(Arena.CanStep({ 13, 6 }, { 14, 6 })); // cliff from floor to level 1

	// Bridge is normal floor; entering the stream costs 2.
	REQUIRE(Arena.StepCost({ 10, 7 }, { 11, 7 }) == 1);
	REQUIRE(Arena.StepCost({ 11, 7 }, { 11, 6 }) == 2);
	REQUIRE(Arena.StepCost({ 12, 8 }, { 12, 7 }) == 1);
	REQUIRE(Arena.StepCost({ 12, 8 }, { 12, 9 }) == 2); // south off the bridge into water

	// Initial layout: no fire adjacent to water and no grease adjacent to fire.
	Arena.AdvanceRoundStartSurfaces();
	REQUIRE(Arena.TileAt({ 10, 7 }) == ETile::Fire);
	REQUIRE(Arena.TileAt({ 13, 7 }) == ETile::Fire);
	REQUIRE(Arena.TileAt({ 8, 10 }) == ETile::Grease);
	REQUIRE(Arena.TileAt({ 9, 11 }) == ETile::Grease);
}
