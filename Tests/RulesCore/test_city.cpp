#include <RulesCore/Grid.h>

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <queue>
#include <vector>

using namespace rulescore;

TEST_CASE("ARENA-02: city map dimensions, tile counts and key tiles", "[city]")
{
	const FGridMap City = BuildCityMap();
	REQUIRE(City.Width() == 80);
	REQUIRE(City.Height() == 80);

	std::int32_t Counts[static_cast<std::int32_t>(ETile::Count)] = {};
	std::int32_t Walkable = 0;
	for (std::int32_t Y = 0; Y < City.Height(); ++Y)
	{
		for (std::int32_t X = 0; X < City.Width(); ++X)
		{
			const FGridCoord Coord{ X, Y };
			++Counts[static_cast<std::int32_t>(City.TileAt(Coord))];
			if (City.IsWalkable(Coord))
			{
				++Walkable;
			}
		}
	}

	REQUIRE(Counts[static_cast<std::int32_t>(ETile::Floor)] == 2084);
	REQUIRE(Counts[static_cast<std::int32_t>(ETile::Level1)] == 60);
	REQUIRE(Counts[static_cast<std::int32_t>(ETile::Level2)] == 36);
	REQUIRE(Counts[static_cast<std::int32_t>(ETile::Stairs)] == 18);
	REQUIRE(Counts[static_cast<std::int32_t>(ETile::Water)] == 41);
	REQUIRE(Counts[static_cast<std::int32_t>(ETile::Ice)] == 2);
	REQUIRE(Counts[static_cast<std::int32_t>(ETile::Grease)] == 2);
	REQUIRE(Counts[static_cast<std::int32_t>(ETile::Fire)] == 9);
	REQUIRE(Counts[static_cast<std::int32_t>(ETile::LowWall)] == 10);
	REQUIRE(Counts[static_cast<std::int32_t>(ETile::Pillar)] == 12);
	REQUIRE(Counts[static_cast<std::int32_t>(ETile::Wall)] == 902);
	REQUIRE(Counts[static_cast<std::int32_t>(ETile::Tree)] == 2590);
	REQUIRE(Counts[static_cast<std::int32_t>(ETile::WoodFloor)] == 436);
	REQUIRE(Counts[static_cast<std::int32_t>(ETile::Door)] == 52);
	REQUIRE(Counts[static_cast<std::int32_t>(ETile::Bed)] == 66);
	REQUIRE(Counts[static_cast<std::int32_t>(ETile::Table)] == 52);
	REQUIRE(Counts[static_cast<std::int32_t>(ETile::Chair)] == 28);

	std::int32_t Total = 0;
	for (std::int32_t Count : Counts)
	{
		Total += Count;
	}
	REQUIRE(Total == 6400);
	REQUIRE(Walkable == 2740);
	REQUIRE(6400 - Walkable == 3660);

	// Forest border, roads, gates and wall ring.
	REQUIRE(City.TileAt({ 0, 0 }) == ETile::Tree);
	REQUIRE(City.TileAt({ 79, 79 }) == ETile::Tree);
	REQUIRE(City.TileAt({ 39, 0 }) == ETile::Floor);   // south road end
	REQUIRE(City.TileAt({ 39, 79 }) == ETile::Floor);  // north road end
	REQUIRE(City.TileAt({ 0, 39 }) == ETile::Floor);   // west road end
	REQUIRE(City.TileAt({ 79, 38 }) == ETile::Floor);  // east road end
	REQUIRE(City.TileAt({ 2, 75 }) == ETile::Water);   // NW forest pond
	REQUIRE(City.TileAt({ 75, 3 }) == ETile::Water);   // SE forest pond
	REQUIRE(City.TileAt({ 36, 4 }) == ETile::Fire);    // south forest camp
	REQUIRE(City.TileAt({ 43, 76 }) == ETile::Fire);   // north hunter camp
	REQUIRE(City.TileAt({ 39, 10 }) == ETile::Floor);  // south gate
	REQUIRE(City.TileAt({ 39, 69 }) == ETile::Floor);  // north gate
	REQUIRE(City.TileAt({ 10, 39 }) == ETile::Floor);  // west gate
	REQUIRE(City.TileAt({ 69, 40 }) == ETile::Floor);  // east gate
	REQUIRE(City.TileAt({ 10, 10 }) == ETile::Pillar); // corner tower
	REQUIRE(City.TileAt({ 24, 10 }) == ETile::Pillar); // wall tower
	REQUIRE(City.TileAt({ 24, 11 }) == ETile::Floor);  // perimeter street between towers
	REQUIRE(City.TileAt({ 25, 10 }) == ETile::Wall);
	REQUIRE(City.TileAt({ 25, 11 }) == ETile::Floor);

	// Central plaza (level 1) and keep (level 2).
	REQUIRE(City.TileAt({ 39, 39 }) == ETile::Level1);
	REQUIRE(City.HeightDmAt({ 39, 39 }) == 15);
	REQUIRE(City.TileAt({ 39, 35 }) == ETile::Stairs);
	REQUIRE(City.TileAt({ 35, 39 }) == ETile::Stairs);
	REQUIRE(City.TileAt({ 37, 37 }) == ETile::Fire);
	REQUIRE(City.TileAt({ 42, 40 }) == ETile::Fire);
	REQUIRE(City.TileAt({ 15, 64 }) == ETile::Level2);
	REQUIRE(City.HeightDmAt({ 15, 64 }) == 90);
	REQUIRE(City.TileAt({ 16, 60 }) == ETile::Stairs);

	// Streets, market stalls, cistern and surfaces.
	REQUIRE(City.TileAt({ 36, 34 }) == ETile::LowWall);
	REQUIRE(City.TileAt({ 43, 43 }) == ETile::LowWall);
	REQUIRE(City.TileAt({ 56, 22 }) == ETile::LowWall);
	REQUIRE(City.TileAt({ 57, 16 }) == ETile::Grease);
	REQUIRE(City.TileAt({ 58, 16 }) == ETile::Ice);
	REQUIRE(City.TileAt({ 65, 47 }) == ETile::Water);  // NE cistern
	REQUIRE(City.TileAt({ 65, 24 }) == ETile::Fire);  // SE market square brazier
	REQUIRE(City.TileAt({ 21, 43 }) == ETile::Fire);  // SW alley brazier
	REQUIRE(City.TileAt({ 57, 60 }) == ETile::Fire);  // NE alley brazier

	// House interior tile (first house at x=13..20, y=14..19).
	REQUIRE(City.TileAt({ 16, 14 }) == ETile::Door);
	REQUIRE(City.TileAt({ 14, 15 }) == ETile::WoodFloor);
	REQUIRE(City.TileAt({ 18, 18 }) == ETile::Bed);
	REQUIRE(City.TileAt({ 14, 17 }) == ETile::Table);
	REQUIRE(City.TileAt({ 15, 16 }) == ETile::Chair);

	// Out of bounds is blocked.
	REQUIRE(City.IsBlocked({ -1, 0 }));
	REQUIRE(City.IsBlocked({ 80, 0 }));
	REQUIRE(City.IsBlocked({ 0, 80 }));
}

TEST_CASE("ARENA-02: house tiles obey walkability, cover and LoS rules", "[city]")
{
	REQUIRE(IsWalkableTile(ETile::WoodFloor));
	REQUIRE(IsWalkableTile(ETile::Door));
	REQUIRE_FALSE(IsWalkableTile(ETile::Bed));
	REQUIRE_FALSE(IsWalkableTile(ETile::Table));
	REQUIRE_FALSE(IsWalkableTile(ETile::Chair));

	REQUIRE_FALSE(IsOpaqueTile(ETile::WoodFloor));
	REQUIRE_FALSE(IsOpaqueTile(ETile::Door));
	REQUIRE_FALSE(IsOpaqueTile(ETile::Bed));
	REQUIRE_FALSE(IsOpaqueTile(ETile::Table));
	REQUIRE_FALSE(IsOpaqueTile(ETile::Chair));

	// Furniture is half cover (same as low walls), house walls are total cover.
	REQUIRE(CoverForTile(ETile::Bed) == ECover::Half);
	REQUIRE(CoverForTile(ETile::Table) == ECover::Half);
	REQUIRE(CoverForTile(ETile::Chair) == ECover::Half);
	REQUIRE(CoverBonus(CoverForTile(ETile::Table)) == 2);
	REQUIRE(CanDirectTarget(CoverForTile(ETile::Bed)));
	REQUIRE_FALSE(CanDirectTarget(CoverForTile(ETile::Wall)));

	const FGridMap City = BuildCityMap();

	// First house at x=13..20, y=14..19: wall blocks, open door lets the line through.
	const FLineQuery Wall = City.QueryLine({ 15, 12 }, { 15, 15 });
	REQUIRE(Wall.bBlocked);
	REQUIRE(Wall.Cover == ECover::Total);
	REQUIRE(Wall.Blocker == FGridCoord{ 15, 14 });

	const FLineQuery Doorway = City.QueryLine({ 16, 12 }, { 16, 15 });
	REQUIRE_FALSE(Doorway.bBlocked);
	REQUIRE(Doorway.Cover == ECover::None);

	// Line of sight through furniture (table at x=14..15, y=17) is not blocked and gives half cover.
	const FLineQuery OverTable = City.QueryLine({ 14, 15 }, { 14, 18 });
	REQUIRE_FALSE(OverTable.bBlocked);
	REQUIRE(OverTable.Cover == ECover::Half);
}

TEST_CASE("ARENA-02: forest tiles behave like walls for movement, cover and LoS", "[city]")
{
	REQUIRE_FALSE(IsWalkableTile(ETile::Tree));
	REQUIRE(IsOpaqueTile(ETile::Tree));
	REQUIRE(CoverForTile(ETile::Tree) == ECover::Total);
	REQUIRE_FALSE(CanDirectTarget(CoverForTile(ETile::Tree)));

	const FGridMap City = BuildCityMap();

	// Line through the forest border is blocked by the first tree.
	const FLineQuery Forest = City.QueryLine({ 0, 8 }, { 4, 8 });
	REQUIRE(Forest.bBlocked);
	REQUIRE(Forest.Cover == ECover::Total);
	REQUIRE(Forest.Blocker == FGridCoord{ 1, 8 });
	REQUIRE_FALSE(City.HasLineOfSight({ 0, 8 }, { 4, 8 }));

	// South gate road is open; the wall segment next to it blocks.
	const FLineQuery Gate = City.QueryLine({ 39, 7 }, { 39, 12 });
	REQUIRE_FALSE(Gate.bBlocked);
	const FLineQuery RingWall = City.QueryLine({ 34, 12 }, { 34, 8 });
	REQUIRE(RingWall.bBlocked);
	REQUIRE(RingWall.Cover == ECover::Total);
	REQUIRE(RingWall.Blocker == FGridCoord{ 34, 10 });

	// Market stalls give half cover.
	const FLineQuery Stall = City.QueryLine({ 54, 22 }, { 57, 22 });
	REQUIRE_FALSE(Stall.bBlocked);
	REQUIRE(Stall.Cover == ECover::Half);
	REQUIRE(CoverBonus(Stall.Cover) == 2);
}

TEST_CASE("ARENA-02: every house has room for a bed (2), a table (2), a chair and a person", "[city]")
{
	const FGridMap City = BuildCityMap();

	// Exterior doors: a Door tile orthogonally touching a street Floor.
	std::vector<FGridCoord> ExteriorDoors;
	for (std::int32_t Y = 0; Y < City.Height(); ++Y)
	{
		for (std::int32_t X = 0; X < City.Width(); ++X)
		{
			const FGridCoord Coord{ X, Y };
			if (City.TileAt(Coord) != ETile::Door)
			{
				continue;
			}
			const FGridCoord Neighbors[4] = { { X + 1, Y }, { X - 1, Y }, { X, Y + 1 }, { X, Y - 1 } };
			for (const FGridCoord& Neighbor : Neighbors)
			{
				if (City.InBounds(Neighbor) && City.TileAt(Neighbor) == ETile::Floor)
				{
					ExteriorDoors.push_back(Coord);
					break;
				}
			}
		}
	}
	REQUIRE(ExteriorDoors.size() == 26);

	for (const FGridCoord& Door : ExteriorDoors)
	{
		// Collect the building interior through its doors and wood floors.
		std::queue<FGridCoord> Pending;
		Pending.push(Door);
		std::vector<FGridCoord> Interior;
		FGridCoord Min{ 80, 80 };
		FGridCoord Max{ -1, -1 };
		std::int32_t Visited[6400] = {};
		Visited[Door.Y * City.Width() + Door.X] = 1;
		while (!Pending.empty())
		{
			const FGridCoord Coord = Pending.front();
			Pending.pop();
			Interior.push_back(Coord);
			Min.X = Coord.X < Min.X ? Coord.X : Min.X;
			Min.Y = Coord.Y < Min.Y ? Coord.Y : Min.Y;
			Max.X = Coord.X > Max.X ? Coord.X : Max.X;
			Max.Y = Coord.Y > Max.Y ? Coord.Y : Max.Y;
			const FGridCoord Neighbors[4] = { { Coord.X + 1, Coord.Y }, { Coord.X - 1, Coord.Y },
				{ Coord.X, Coord.Y + 1 }, { Coord.X, Coord.Y - 1 } };
			for (const FGridCoord& Neighbor : Neighbors)
			{
				if (!City.InBounds(Neighbor))
				{
					continue;
				}
				const ETile Type = City.TileAt(Neighbor);
				if (Type != ETile::WoodFloor && Type != ETile::Door)
				{
					continue;
				}
				const std::int32_t Index = Neighbor.Y * City.Width() + Neighbor.X;
				if (Visited[Index] == 0)
				{
					Visited[Index] = 1;
					Pending.push(Neighbor);
				}
			}
		}

		// Count furniture inside the interior bounding box and check 2-tile footprints.
		const auto HasPair = [&City](std::int32_t X0, std::int32_t Y0, std::int32_t X1, std::int32_t Y1, ETile Type)
		{
			for (std::int32_t Y = Y0; Y <= Y1; ++Y)
			{
				for (std::int32_t X = X0; X <= X1; ++X)
				{
					if (City.TileAt({ X, Y }) == Type
						&& (City.TileAt({ X + 1, Y }) == Type || City.TileAt({ X, Y + 1 }) == Type))
					{
						return true;
					}
				}
			}
			return false;
		};
		const auto CountInBox = [&City](std::int32_t X0, std::int32_t Y0, std::int32_t X1, std::int32_t Y1, ETile Type)
		{
			std::int32_t Count = 0;
			for (std::int32_t Y = Y0; Y <= Y1; ++Y)
			{
				for (std::int32_t X = X0; X <= X1; ++X)
				{
					if (City.TileAt({ X, Y }) == Type)
					{
						++Count;
					}
				}
			}
			return Count;
		};

		// Wall-to-wall interior: at least 4x3 walkable room tiles (person fits with furniture).
		REQUIRE(Interior.size() >= 8);
		REQUIRE(CountInBox(Min.X, Min.Y, Max.X, Max.Y, ETile::Bed) >= 2);
		REQUIRE(HasPair(Min.X, Min.Y, Max.X, Max.Y, ETile::Bed));
		REQUIRE(CountInBox(Min.X, Min.Y, Max.X, Max.Y, ETile::Table) >= 2);
		REQUIRE(HasPair(Min.X, Min.Y, Max.X, Max.Y, ETile::Table));
		REQUIRE(CountInBox(Min.X, Min.Y, Max.X, Max.Y, ETile::Chair) >= 1);
	}
}

TEST_CASE("ARENA-02: keep stairs, plaza access and high ground", "[city]")
{
	const FGridMap City = BuildCityMap();

	// Keep (level 2, x=14..19 y=61..66) reached by stairs at (16..17,60).
	REQUIRE(City.TileAt({ 16, 61 }) == ETile::Level2);
	REQUIRE(City.CanStep({ 16, 59 }, { 16, 60 }));
	REQUIRE(City.CanStep({ 16, 60 }, { 16, 61 }));
	REQUIRE_FALSE(City.CanStep({ 15, 60 }, { 15, 61 }));  // cliff floor -> level 2
	REQUIRE_FALSE(City.CanStep({ 15, 60 }, { 16, 61 }));  // diagonal onto level 2 is not via stairs

	// Plaza (level 1) is entered through stairs, never over the edge.
	REQUIRE(City.CanStep({ 39, 34 }, { 39, 35 }));
	REQUIRE(City.CanStep({ 39, 35 }, { 39, 36 }));
	REQUIRE(City.CanStep({ 34, 39 }, { 35, 39 }));
	REQUIRE(City.CanStep({ 35, 39 }, { 36, 39 }));
	REQUIRE_FALSE(City.CanStep({ 37, 34 }, { 37, 35 }));  // cliff floor -> level 1
	REQUIRE_FALSE(City.CanStep({ 34, 35 }, { 35, 36 }));  // diagonal onto plaza edge

	// High ground: keep archer (+2) against plaza or street targets.
	REQUIRE(HighGroundModifier(City.HeightDmAt({ 15, 64 }), City.HeightDmAt({ 39, 39 })) == 2);
	REQUIRE(HighGroundModifier(City.HeightDmAt({ 39, 39 }), City.HeightDmAt({ 15, 64 })) == -2);
	REQUIRE(HighGroundModifier(City.HeightDmAt({ 39, 39 }), City.HeightDmAt({ 39, 30 })) == 0);
}

TEST_CASE("ARENA-02: spawn tiles, gates, houses and tactical points are connected", "[city]")
{
	const FGridMap City = BuildCityMap();

	struct FExpectedSpawn
	{
		EArenaSpawn Id;
		FGridCoord Coord;
	};
	const FExpectedSpawn Expected[] = {
		{ EArenaSpawn::Warrior, { 39, 14 } },
		{ EArenaSpawn::Wolf, { 40, 14 } },
		{ EArenaSpawn::Ranger, { 39, 16 } },
		{ EArenaSpawn::GoblinA, { 40, 65 } },
		{ EArenaSpawn::GoblinB, { 39, 64 } },
		{ EArenaSpawn::Bugbear, { 40, 63 } },
	};
	for (const FExpectedSpawn& Entry : Expected)
	{
		const FArenaSpawnInfo Info = CitySpawnInfo(Entry.Id);
		REQUIRE(Info.Coord == Entry.Coord);
		REQUIRE(Info.HeightDm == 0);
		REQUIRE(City.IsWalkable(Info.Coord));
		REQUIRE(City.HeightDmAt(Info.Coord) == 0);
	}

	// From the Warrior spawn: both sides of the city, all four gates' roads, the keep top,
	// the plaza, the cistern, the market square, forest camps and every house interior.
	std::int32_t Costs[KMaxGridTiles];
	City.ComputeMovementCosts(CitySpawnInfo(EArenaSpawn::Warrior).Coord, 200, Costs);
	const auto CostAt = [&Costs](FGridCoord Coord) { return Costs[Coord.Y * KCityWidth + Coord.X]; };
	REQUIRE(CostAt({ 39, 0 }) >= 0);   // south road end
	REQUIRE(CostAt({ 39, 79 }) >= 0);  // north road end
	REQUIRE(CostAt({ 0, 39 }) >= 0);   // west road end
	REQUIRE(CostAt({ 79, 38 }) >= 0);  // east road end
	REQUIRE(CostAt({ 15, 64 }) >= 0);  // keep top (level 2)
	REQUIRE(CostAt({ 39, 39 }) >= 0);  // plaza centre
	REQUIRE(CostAt({ 65, 45 }) >= 0);  // floor beside the cistern
	REQUIRE(CostAt({ 56, 24 }) >= 0);  // market square
	REQUIRE(CostAt({ 57, 16 }) >= 0);  // grease alley
	REQUIRE(CostAt({ 58, 16 }) >= 0);  // ice alley
	REQUIRE(CostAt({ 36, 4 }) >= 0);   // south forest camp
	REQUIRE(CostAt({ 43, 76 }) >= 0);  // north forest camp

	// Every door, wood floor and tile next to furniture is reachable.
	for (std::int32_t Y = 0; Y < City.Height(); ++Y)
	{
		for (std::int32_t X = 0; X < City.Width(); ++X)
		{
			const ETile Type = City.TileAt({ X, Y });
			if (Type == ETile::Door || Type == ETile::WoodFloor)
			{
				REQUIRE(CostAt({ X, Y }) >= 0);
			}
			if (Type == ETile::Bed || Type == ETile::Table || Type == ETile::Chair)
			{
				const bool bTouchable = CostAt({ X + 1, Y }) >= 0 || CostAt({ X - 1, Y }) >= 0
					|| CostAt({ X, Y + 1 }) >= 0 || CostAt({ X, Y - 1 }) >= 0;
				REQUIRE(bTouchable);
			}
		}
	}

	// First turn: no brazier touches water, no grease touches fire (layout is stable).
	FGridMap Round = BuildCityMap();
	Round.AdvanceRoundStartSurfaces();
	for (const FGridCoord Brazier : { FGridCoord{ 37, 37 }, FGridCoord{ 42, 40 }, FGridCoord{ 65, 24 },
		FGridCoord{ 21, 43 }, FGridCoord{ 57, 60 }, FGridCoord{ 36, 4 }, FGridCoord{ 43, 76 } })
	{
		REQUIRE(Round.TileAt(Brazier) == ETile::Fire);
	}
	REQUIRE(Round.TileAt({ 57, 16 }) == ETile::Grease);
	REQUIRE(Round.TileAt({ 57, 17 }) == ETile::Grease);
	REQUIRE(Round.TileAt({ 65, 47 }) == ETile::Water);
}
