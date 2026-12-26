#include "RulesCore/Grid.h"
#include "RulesCore/Surfaces.h"

namespace rulescore
{
namespace
{
constexpr std::int32_t KDirDx[static_cast<std::int32_t>(EDirection::Count)] = { 0, 1, 1, 1, 0, -1, -1, -1 };
constexpr std::int32_t KDirDy[static_cast<std::int32_t>(EDirection::Count)] = { 1, 1, 0, -1, -1, -1, 0, 1 };

std::int32_t Abs32(std::int32_t Value) noexcept
{
	return Value < 0 ? -Value : Value;
}

std::int32_t FloorDiv(std::int32_t Numerator, std::int32_t Denominator) noexcept
{
	std::int32_t Quotient = Numerator / Denominator;
	if ((Numerator % Denominator != 0) && ((Numerator < 0) != (Denominator < 0)))
	{
		--Quotient;
	}
	return Quotient;
}

std::int32_t HeightTiles(std::int32_t HeightDm) noexcept
{
	return FloorDiv(HeightDm, 15);
}

struct FDijkstraNode
{
	std::int32_t Cost = 0;
	std::int32_t Index = 0;
};

struct FDijkstraHeap
{
	FDijkstraNode Nodes[KMaxGridTiles];
	std::int32_t Positions[KMaxGridTiles];
	std::int32_t Size = 0;
};

bool HeapLess(std::int32_t CostA, std::int32_t IndexA, std::int32_t CostB, std::int32_t IndexB) noexcept
{
	return CostA < CostB || (CostA == CostB && IndexA < IndexB);
}

void HeapSiftUp(FDijkstraHeap& Heap, std::int32_t Position, std::int32_t Cost, std::int32_t Index) noexcept
{
	std::int32_t Child = Position;
	while (Child > 0)
	{
		const std::int32_t Parent = (Child - 1) / 2;
		const FDijkstraNode& ParentNode = Heap.Nodes[Parent];
		if (!HeapLess(Cost, Index, ParentNode.Cost, ParentNode.Index))
		{
			break;
		}
		Heap.Nodes[Child] = ParentNode;
		Heap.Positions[ParentNode.Index] = Child;
		Child = Parent;
	}
	Heap.Nodes[Child] = FDijkstraNode{ Cost, Index };
	Heap.Positions[Index] = Child;
}

void HeapPush(FDijkstraHeap& Heap, std::int32_t Cost, std::int32_t Index) noexcept
{
	HeapSiftUp(Heap, Heap.Size++, Cost, Index);
}

FDijkstraNode HeapPop(FDijkstraHeap& Heap) noexcept
{
	const FDijkstraNode Top = Heap.Nodes[0];
	Heap.Positions[Top.Index] = -1;
	const FDijkstraNode Last = Heap.Nodes[--Heap.Size];
	if (Heap.Size > 0)
	{
		std::int32_t Parent = 0;
		for (;;)
		{
			std::int32_t Child = Parent * 2 + 1;
			if (Child >= Heap.Size)
			{
				break;
			}
			if (Child + 1 < Heap.Size
				&& HeapLess(Heap.Nodes[Child + 1].Cost, Heap.Nodes[Child + 1].Index,
					Heap.Nodes[Child].Cost, Heap.Nodes[Child].Index))
			{
				++Child;
			}
			if (!HeapLess(Heap.Nodes[Child].Cost, Heap.Nodes[Child].Index, Last.Cost, Last.Index))
			{
				break;
			}
			Heap.Nodes[Parent] = Heap.Nodes[Child];
			Heap.Positions[Heap.Nodes[Parent].Index] = Parent;
			Parent = Child;
		}
		Heap.Nodes[Parent] = Last;
		Heap.Positions[Last.Index] = Parent;
	}
	return Top;
}

void RunDijkstra(const FGridMap& Map, FGridCoord Start, std::int32_t MaxCost,
	std::int32_t OutCosts[KMaxGridTiles], std::int32_t* OutPrev, const FSurfaceLayer* Surfaces) noexcept
{
	// Heap com decrease-key: mesmo resultado do scan linear (desempate por indice),
	// mas O(E log V) para o mapa 80x80 (6400 tiles) continuar barato em tempo real.
	// (mantido: 6400 tiles = KMaxGridTiles)
	static thread_local FDijkstraHeap Heap;
	Heap.Size = 0;
	for (std::int32_t Index = 0; Index < KMaxGridTiles; ++Index)
	{
		OutCosts[Index] = -1;
		Heap.Positions[Index] = -1;
		if (OutPrev != nullptr)
		{
			OutPrev[Index] = -1;
		}
	}

	if (MaxCost < 0 || !Map.InBounds(Start) || !Map.IsWalkable(Start))
	{
		return;
	}

	const std::int32_t Width = Map.Width();
	const std::int32_t StartIndex = Start.Y * Width + Start.X;
	OutCosts[StartIndex] = 0;
	HeapPush(Heap, 0, StartIndex);

	while (Heap.Size > 0)
	{
		const FDijkstraNode Node = HeapPop(Heap);
		const FGridCoord From{ Node.Index % Width, Node.Index / Width };
		for (std::int32_t DirIndex = 0; DirIndex < static_cast<std::int32_t>(EDirection::Count); ++DirIndex)
		{
			const FGridCoord To = Step(From, static_cast<EDirection>(DirIndex));
			if (!Map.CanStep(From, To))
			{
				continue;
			}

			const std::int32_t NewCost = Node.Cost + Map.StepCost(From, To, Surfaces);
			if (NewCost > MaxCost)
			{
				continue;
			}

			const std::int32_t ToIndex = To.Y * Width + To.X;
			if (OutCosts[ToIndex] >= 0 && NewCost >= OutCosts[ToIndex])
			{
				continue;
			}
			OutCosts[ToIndex] = NewCost;
			if (OutPrev != nullptr)
			{
				OutPrev[ToIndex] = Node.Index;
			}
			const std::int32_t Position = Heap.Positions[ToIndex];
			if (Position >= 0)
			{
				HeapSiftUp(Heap, Position, NewCost, ToIndex);
			}
			else
			{
				HeapPush(Heap, NewCost, ToIndex);
			}
		}
	}
}

ETile TileFromSymbol(char Symbol) noexcept
{
	switch (Symbol)
	{
	case '.': return ETile::Floor;
	case '1': return ETile::Level1;
	case '2': return ETile::Level2;
	case 's': return ETile::Stairs;
	case '~': return ETile::Water;
	case 'i': return ETile::Ice;
	case 'o': return ETile::Grease;
	case '*': return ETile::Fire;
	case '=': return ETile::LowWall;
	case 'P': return ETile::Pillar;
	case '#': return ETile::Wall;
	case 'T': return ETile::Tree;
	case 'w': return ETile::WoodFloor;
	case 'd': return ETile::Door;
	case 'b': return ETile::Bed;
	case 't': return ETile::Table;
	case 'c': return ETile::Chair;
	default: return ETile::Wall;
	}
}

// ARENA-01 — linhas y=0 (sul) a y=15 (norte), x=0 (oeste) a x=23 (leste).
constexpr const char* KArenaRows[KArenaHeight] = {
	"...........~~...........", // y=0
	".=====.....~~...........", // y=1
	"...........~~...........", // y=2
	"...ii......~~.111111....", // y=3
	"...ii......~~.111111....", // y=4
	".....=.....~~s111111=...", // y=5
	"...........~~.111111....", // y=6
	".##.......*..*..s.......", // y=7
	"......=.................", // y=8
	"...P.......~~...........", // y=9
	"....s...oo.~~......P....", // y=10
	"..22222.oo.~~.....===...", // y=11
	"..22222....~~.......P..#", // y=12
	"#.22222....~~....##....#", // y=13
	"#.22222....~~.......P..#", // y=14
	"#.22222....~~..........#", // y=15
};

// ARENA-02 - cidade murada 80x80 (120 m x 120 m) no estilo Lower City de Baldur's Gate 3.
// Linhas y=0 (sul) a y=79 (norte). Floresta (T) nas bordas (10 tiles), muralha (P/#) em
// x=10..69 / y=10..69 com 4 portoes de 4 tiles e 4 avenidas de 4 tiles; praca elevada (1/s) no
// centro, torre de menagem (2) a noroeste, mercado e cisterna. Quarteiroes densos com casas
// habitaveis: muros `#`, piso de madeira `w`, portas `d`, camas `b` (2 tiles), mesas `t` (2 tiles)
// e cadeiras `c` (1 tile). Ver docs/m0-spec.md secao 7.1.
constexpr const char* KCityRows[KCityHeight] = {
	"TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT", // y=0
	"TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT", // y=1
	"TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT~~~~TT", // y=2
	"TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT.......TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT~~~~TT", // y=3
	"TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT.*.....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT~~~~TT", // y=4
	"TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT.......TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT~~~~TT", // y=5
	"TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT", // y=6
	"TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT", // y=7
	"TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT", // y=8
	"TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT", // y=9
	"TTTTTTTTTTP#############P#############....#############P#############PTTTTTTTTTT", // y=10
	"TTTTTTTTTT#..........................................................#TTTTTTTTTT", // y=11
	"TTTTTTTTTT#..........................................................#TTTTTTTTTT", // y=12
	"TTTTTTTTTT#............####d#####............##d#########............#TTTTTTTTTT", // y=13
	"TTTTTTTTTT#..###d####..#wwww#wbb#............#wwww#wwwww#..###d####..#TTTTTTTTTT", // y=14
	"TTTTTTTTTT#..#www#ww#..#wcwwdwww#............#cwww#wwwbb#..#www#ww#..#TTTTTTTTTT", // y=15
	"TTTTTTTTTT#..#wcwdww#..#wwww#####............#wwww###d###oi#wcwdww#..#TTTTTTTTTT", // y=16
	"TTTTTTTTTT#..#ttw#ww#..#ttwwdwww#............#wcww#wwwww#oi#ttw#ww#..#TTTTTTTTTT", // y=17
	"TTTTTTTTTT#..#www#bb#..#wwww#wbb#............#ttwwdwwwww#..#www#bb#..#TTTTTTTTTT", // y=18
	"TTTTTTTTTT#..########..##########............#wwww#wwwbb#..########..#TTTTTTTTTT", // y=19
	"TTTTTTTTTT#..................................############............#TTTTTTTTTT", // y=20
	"TTTTTTTTTT#............####d#####....................................#TTTTTTTTTT", // y=21
	"TTTTTTTTTT#..###d####..#wwww#wbb#............###d####...=..=..=......#TTTTTTTTTT", // y=22
	"TTTTTTTTTT#..#www#ww#..#wcwwdwww#............#www#ww#................#TTTTTTTTTT", // y=23
	"TTTTTTTTTTP..#wcwdww#..#wwww#####............#wcwdww#............*...PTTTTTTTTTT", // y=24
	"TTTTTTTTTT#..#ttw#ww#..#ttwwdwww#............#ttw#ww#...=..=..=......#TTTTTTTTTT", // y=25
	"TTTTTTTTTT#..#www#bb#..#wwww#wbb#............#www#bb#................#TTTTTTTTTT", // y=26
	"TTTTTTTTTT#..########..##########............########................#TTTTTTTTTT", // y=27
	"TTTTTTTTTT#..........................................................#TTTTTTTTTT", // y=28
	"TTTTTTTTTT#.........###d####.................####d#####..............#TTTTTTTTTT", // y=29
	"TTTTTTTTTT#..##d###.#www#ww#.##d###..........#wwww#wbb#.###d####.....#TTTTTTTTTT", // y=30
	"TTTTTTTTTT#..#wwwc#.#wcwdww#.#wwwc#..........#wcwwdwww#.#www#ww#.....#TTTTTTTTTT", // y=31
	"TTTTTTTTTT#..#twww#.#ttw#ww#.#twww#..........#wwww#####.#wcwdww#.....#TTTTTTTTTT", // y=32
	"TTTTTTTTTT#..#twbb#.#www#bb#.#twbb#..........#ttwwdwww#.#ttw#ww#.....#TTTTTTTTTT", // y=33
	"TTTTTTTTTT#..######.########.######.=......=.#wwww#wbb#.#www#bb#.....#TTTTTTTTTT", // y=34
	"TTTTTTTTTT#........................111ssss111##########.########.....#TTTTTTTTTT", // y=35
	"TTTTTTTTTT#........................1111111111........................#TTTTTTTTTT", // y=36
	"TTTTTTTTTT#........................11*1111*11........................#TTTTTTTTTT", // y=37
	"...................................s11111111s...................................", // y=38
	"...................................s11111111s...................................", // y=39
	"...................................s1*1111*1s...................................", // y=40
	"...................................s11111111s...................................", // y=41
	"TTTTTTTTTT#........................111ssss111........................#TTTTTTTTTT", // y=42
	"TTTTTTTTTT#..........*..............=......=.........................#TTTTTTTTTT", // y=43
	"TTTTTTTTTT#............####d#####.....................####d#####.....#TTTTTTTTTT", // y=44
	"TTTTTTTTTT#..###d####..#wwww#wbb#............###d####.#wwww#wbb#.....#TTTTTTTTTT", // y=45
	"TTTTTTTTTT#..#www#ww#..#wcwwdwww#............#www#ww#.#wcwwdwww#~~~..#TTTTTTTTTT", // y=46
	"TTTTTTTTTT#..#wcwdww#..#wwww#####............#wcwdww#.#wwww#####~~~..#TTTTTTTTTT", // y=47
	"TTTTTTTTTT#..#ttw#ww#..#ttwwdwww#............#ttw#ww#.#ttwwdwww#~~~..#TTTTTTTTTT", // y=48
	"TTTTTTTTTT#..#www#bb#..#wwww#wbb#............#www#bb#.#wwww#wbb#.....#TTTTTTTTTT", // y=49
	"TTTTTTTTTT#..########..##########............########.##########.....#TTTTTTTTTT", // y=50
	"TTTTTTTTTT#..........................................................#TTTTTTTTTT", // y=51
	"TTTTTTTTTT#..........###d####................##d#########..###d####..#TTTTTTTTTT", // y=52
	"TTTTTTTTTT#..##d###..#www#ww###d###..........#wwww#wwwww#..#www#ww#..#TTTTTTTTTT", // y=53
	"TTTTTTTTTT#..#wwwc#..#wcwdww##wwwc#..........#cwww#wwwbb#..#wcwdww#..#TTTTTTTTTT", // y=54
	"TTTTTTTTTTP..#twww#..#ttw#ww##twww#..........#wwww###d###..#ttw#ww#..PTTTTTTTTTT", // y=55
	"TTTTTTTTTT#..#twbb#..#www#bb##twbb#..........#wcww#wwwww#..#www#bb#..#TTTTTTTTTT", // y=56
	"TTTTTTTTTT#..######..##############..........#ttwwdwwwww#..########..#TTTTTTTTTT", // y=57
	"TTTTTTTTTT#..................................#wwww#wwwbb#............#TTTTTTTTTT", // y=58
	"TTTTTTTTTT#..................................############............#TTTTTTTTTT", // y=59
	"TTTTTTTTTT#.....ss.......................................*...........#TTTTTTTTTT", // y=60
	"TTTTTTTTTT#...222222.......###d####.................###d####.........#TTTTTTTTTT", // y=61
	"TTTTTTTTTT#...222222.##d####www#ww#..........##d###.#www#ww#.##d###..#TTTTTTTTTT", // y=62
	"TTTTTTTTTT#...222222.#wwwc##wcwdww#..........#wwwc#.#wcwdww#.#wwwc#..#TTTTTTTTTT", // y=63
	"TTTTTTTTTT#...222222.#twww##ttw#ww#..........#twww#.#ttw#ww#.#twww#..#TTTTTTTTTT", // y=64
	"TTTTTTTTTT#...222222.#twbb##www#bb#..........#twbb#.#www#bb#.#twbb#..#TTTTTTTTTT", // y=65
	"TTTTTTTTTT#...222222.##############..........######.########.######..#TTTTTTTTTT", // y=66
	"TTTTTTTTTT#..........................................................#TTTTTTTTTT", // y=67
	"TTTTTTTTTT#..........................................................#TTTTTTTTTT", // y=68
	"TTTTTTTTTTP#############P#############....#############P#############PTTTTTTTTTT", // y=69
	"TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT", // y=70
	"TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT", // y=71
	"TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT", // y=72
	"TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT", // y=73
	"TT~~~~TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT", // y=74
	"TT~~~~TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT.......TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT", // y=75
	"TT~~~~TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT.....*.TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT", // y=76
	"TT~~~~TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT.......TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT", // y=77
	"TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT", // y=78
	"TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT", // y=79
};

FGridMap BuildMapFromRows(const char* const* Rows, std::int32_t Width, std::int32_t Height) noexcept
{
	FGridMap Map(Width, Height);
	for (std::int32_t Y = 0; Y < Height; ++Y)
	{
		for (std::int32_t X = 0; X < Width; ++X)
		{
			Map.SetTile(FGridCoord{ X, Y }, TileFromSymbol(Rows[Y][X]));
		}
	}
	return Map;
}

} // namespace

FGridCoord Step(FGridCoord From, EDirection Direction) noexcept
{
	const std::int32_t Index = static_cast<std::int32_t>(Direction);
	if (Index < 0 || Index >= static_cast<std::int32_t>(EDirection::Count))
	{
		return From;
	}
	return FGridCoord{ From.X + KDirDx[Index], From.Y + KDirDy[Index] };
}

std::int32_t ChebyshevDistance(FGridCoord A, FGridCoord B) noexcept
{
	const std::int32_t Dx = Abs32(A.X - B.X);
	const std::int32_t Dy = Abs32(A.Y - B.Y);
	return Dx > Dy ? Dx : Dy;
}

std::int32_t LevelForTile(ETile Type) noexcept
{
	switch (Type)
	{
	case ETile::Level1: return 1;
	case ETile::Level2: return 2;
	default: return 0;
	}
}

std::int32_t HeightDmForTile(ETile Type) noexcept
{
	switch (Type)
	{
	case ETile::Level1: return 15;
	case ETile::Level2: return 90;
	default: return 0;
	}
}

bool IsWalkableTile(ETile Type) noexcept
{
	return Type != ETile::LowWall && Type != ETile::Pillar && Type != ETile::Wall
		&& Type != ETile::Tree && Type != ETile::Bed && Type != ETile::Table
		&& Type != ETile::Chair && Type != ETile::Count;
}

bool IsOpaqueTile(ETile Type) noexcept
{
	return Type == ETile::Wall || Type == ETile::Tree;
}

bool IsDifficultTile(ETile Type) noexcept
{
	return Type == ETile::Water || Type == ETile::Ice || Type == ETile::Grease;
}

ESurface SurfaceForTile(ETile Type) noexcept
{
	switch (Type)
	{
	case ETile::Water: return ESurface::Water;
	case ETile::Ice: return ESurface::Ice;
	case ETile::Grease: return ESurface::Grease;
	case ETile::Fire: return ESurface::Fire;
	default: return ESurface::None;
	}
}

ECover CoverForTile(ETile Type) noexcept
{
	switch (Type)
	{
	case ETile::LowWall: return ECover::Half;
	case ETile::Pillar: return ECover::ThreeQuarters;
	case ETile::Wall: return ECover::Total;
	case ETile::Tree: return ECover::Total;
	case ETile::Bed:
	case ETile::Table:
	case ETile::Chair: return ECover::Half;
	default: return ECover::None;
	}
}

std::int32_t CoverBonus(ECover Cover) noexcept
{
	switch (Cover)
	{
	case ECover::Half: return 2;
	case ECover::ThreeQuarters: return 5;
	default: return 0;
	}
}

bool CanDirectTarget(ECover Cover) noexcept
{
	return Cover != ECover::Total;
}

std::int32_t HighGroundModifier(std::int32_t AttackerHeightDm, std::int32_t TargetHeightDm) noexcept
{
	const std::int32_t Diff = AttackerHeightDm - TargetHeightDm;
	if (Abs32(Diff) < KHighGroundThresholdDm)
	{
		return 0;
	}
	return Diff > 0 ? 2 : -2;
}

std::int32_t RangedReachTiles(std::int32_t AttackerHeightDm, std::int32_t TargetHeightDm) noexcept
{
	const std::int32_t HeightAdvantage = HeightTiles(AttackerHeightDm) - HeightTiles(TargetHeightDm);
	return KNormalRangedRangeTiles + (HeightAdvantage > 0 ? HeightAdvantage : 0);
}

bool IsWithinRangedReach(FGridCoord Attacker, std::int32_t AttackerHeightDm,
	FGridCoord Target, std::int32_t TargetHeightDm) noexcept
{
	return ChebyshevDistance(Attacker, Target) <= RangedReachTiles(AttackerHeightDm, TargetHeightDm);
}

bool IsOutsideNormalRangedRange(FGridCoord Attacker, std::int32_t AttackerHeightDm,
	FGridCoord Target, std::int32_t TargetHeightDm) noexcept
{
	const std::int64_t Dx = Attacker.X - Target.X;
	const std::int64_t Dy = Attacker.Y - Target.Y;
	const std::int64_t Dz = HeightTiles(AttackerHeightDm) - HeightTiles(TargetHeightDm);
	const std::int64_t Squared = Dx * Dx + Dy * Dy + Dz * Dz;
	return Squared > 144;
}

bool IsThreatened(FGridCoord Creature, FGridCoord Hostile) noexcept
{
	return ChebyshevDistance(Creature, Hostile) <= 1;
}

bool IsTargetTooClose(FGridCoord Attacker, FGridCoord Target) noexcept
{
	return ChebyshevDistance(Attacker, Target) <= 2;
}

ESurfaceEffect SurfaceEffectFor(ESurface Surface) noexcept
{
	switch (Surface)
	{
	case ESurface::Fire: return ESurfaceEffect::Burning;
	case ESurface::Ice:
	case ESurface::Grease: return ESurfaceEffect::DexteritySave;
	case ESurface::ElectrifiedWater:
	case ESurface::ElectrifiedBlood: return ESurfaceEffect::Electrocuted;
	case ESurface::PoisonSimple:
	case ESurface::PoisonSerpent:
	case ESurface::PoisonWyvern:
	case ESurface::PoisonPurpleWorm: return ESurfaceEffect::PoisonTick;
	default: return ESurfaceEffect::None;
	}
}

bool RemovesBurning(ESurface Surface) noexcept
{
	// GRID-11/GRID-14: agua (inclusive eletrificada) remove Queimando e concede imunidade.
	return Surface == ESurface::Water || Surface == ESurface::ElectrifiedWater;
}

bool FSurfaceTestTracker::ConsumeSurfaceTest(ESurface Surface, bool bForcedMovement) noexcept
{
	if (bForcedMovement || bTestedThisTurn)
	{
		return false;
	}
	if (Surface != ESurface::Ice && Surface != ESurface::Grease)
	{
		return false;
	}
	bTestedThisTurn = true;
	return true;
}

FSurfaceSaveResult RollSurfaceSave(std::uint64_t Seed, ESurface Surface, std::int32_t DexSaveBonus) noexcept
{
	FSurfaceSaveResult Result;
	if (Surface != ESurface::Ice && Surface != ESurface::Grease)
	{
		return Result;
	}
	Result.Roll = RollCheck(Seed, DexSaveBonus, KSurfaceSaveDC, EAdvantage::None);
	Result.bProne = Result.Roll.Outcome == ERollOutcome::Failure;
	Result.bValid = true;
	return Result;
}

std::int32_t TraceLine(FGridCoord Origin, FGridCoord Target, FGridCoord OutTiles[], std::int32_t MaxTiles) noexcept
{
	if (OutTiles == nullptr || MaxTiles <= 0)
	{
		return 0;
	}

	std::int32_t X0 = Origin.X;
	std::int32_t Y0 = Origin.Y;
	const std::int32_t X1 = Target.X;
	const std::int32_t Y1 = Target.Y;
	const std::int32_t Dx = Abs32(X1 - X0);
	const std::int32_t Dy = Abs32(Y1 - Y0);
	const std::int32_t Sx = X0 < X1 ? 1 : -1;
	const std::int32_t Sy = Y0 < Y1 ? 1 : -1;
	std::int32_t Error = Dx - Dy;

	std::int32_t Count = 0;
	for (;;)
	{
		if (Count < MaxTiles)
		{
			OutTiles[Count] = FGridCoord{ X0, Y0 };
		}
		++Count;

		if (X0 == X1 && Y0 == Y1)
		{
			break;
		}

		const std::int32_t DoubleError = 2 * Error;
		if (DoubleError > -Dy)
		{
			Error -= Dy;
			X0 += Sx;
		}
		if (DoubleError < Dx)
		{
			Error += Dx;
			Y0 += Sy;
		}
	}

	return Count < MaxTiles ? Count : MaxTiles;
}

FGridMap::FGridMap(std::int32_t InWidth, std::int32_t InHeight) noexcept
{
	Init(InWidth, InHeight);
}

void FGridMap::Init(std::int32_t InWidth, std::int32_t InHeight) noexcept
{
	WidthValue = InWidth < 0 ? 0 : (InWidth > KMaxGridWidth ? KMaxGridWidth : InWidth);
	HeightValue = InHeight < 0 ? 0 : (InHeight > KMaxGridHeight ? KMaxGridHeight : InHeight);
	Clear();
}

void FGridMap::Clear(ETile Type) noexcept
{
	for (std::int32_t Index = 0; Index < KMaxGridTiles; ++Index)
	{
		Tiles[Index] = Type;
	}
}

bool FGridMap::InBounds(FGridCoord Coord) const noexcept
{
	return Coord.X >= 0 && Coord.Y >= 0 && Coord.X < WidthValue && Coord.Y < HeightValue;
}

ETile FGridMap::TileAt(FGridCoord Coord) const noexcept
{
	if (!InBounds(Coord))
	{
		return ETile::Wall;
	}
	return Tiles[Coord.Y * WidthValue + Coord.X];
}

void FGridMap::SetTile(FGridCoord Coord, ETile Type) noexcept
{
	if (InBounds(Coord) && Type != ETile::Count)
	{
		Tiles[Coord.Y * WidthValue + Coord.X] = Type;
	}
}

bool FGridMap::IsWalkable(FGridCoord Coord) const noexcept
{
	return InBounds(Coord) && IsWalkableTile(TileAt(Coord));
}

bool FGridMap::IsOpaque(FGridCoord Coord) const noexcept
{
	return InBounds(Coord) && IsOpaqueTile(TileAt(Coord));
}

bool FGridMap::IsDifficult(FGridCoord Coord) const noexcept
{
	return InBounds(Coord) && IsDifficultTile(TileAt(Coord));
}

ESurface FGridMap::SurfaceAt(FGridCoord Coord) const noexcept
{
	return InBounds(Coord) ? SurfaceForTile(TileAt(Coord)) : ESurface::None;
}

std::int32_t FGridMap::HeightDmAt(FGridCoord Coord) const noexcept
{
	return InBounds(Coord) ? HeightDmForTile(TileAt(Coord)) : 0;
}

bool FGridMap::CanStep(FGridCoord From, FGridCoord To) const noexcept
{
	if (!InBounds(From) || !InBounds(To) || From == To)
	{
		return false;
	}
	if (!IsWalkable(From) || !IsWalkable(To))
	{
		return false;
	}
	if (ChebyshevDistance(From, To) != 1)
	{
		return false;
	}

	const std::int32_t Dx = To.X - From.X;
	const std::int32_t Dy = To.Y - From.Y;

	// GRID-03 — diagonal proibida quando os dois ortogonais estao bloqueados.
	if (Dx != 0 && Dy != 0)
	{
		const FGridCoord OrthoA{ From.X + Dx, From.Y };
		const FGridCoord OrthoB{ From.X, From.Y + Dy };
		if (!IsWalkable(OrthoA) && !IsWalkable(OrthoB))
		{
			return false;
		}
	}

	// GRID-09 — mudanca de nivel somente entrando ou saindo de uma escada.
	if (HeightDmAt(From) != HeightDmAt(To))
	{
		if (TileAt(From) != ETile::Stairs && TileAt(To) != ETile::Stairs)
		{
			return false;
		}
	}

	return true;
}

std::int32_t FGridMap::StepCost(FGridCoord From, FGridCoord To, const FSurfaceLayer* Surfaces) const noexcept
{
	if (!CanStep(From, To))
	{
		return -1;
	}
	// GRID-04/09 — terreno dificil custa 2 (nao cumulativo). Com a camada dinamica, o estado
	// atual da superficie (inicial ou convertida) e a unica fonte do custo.
	const bool bDifficult = Surfaces != nullptr
		? IsDifficultSurface(Surfaces->SurfaceAt(To))
		: IsDifficult(To);
	return bDifficult ? 2 : 1;
}

void FGridMap::ComputeMovementCosts(FGridCoord Start, std::int32_t MaxCost,
	std::int32_t OutCosts[KMaxGridTiles], const FSurfaceLayer* Surfaces) const noexcept
{
	RunDijkstra(*this, Start, MaxCost, OutCosts, nullptr, Surfaces);
}

bool FGridMap::FindPath(FGridCoord Start, FGridCoord Goal, std::int32_t MaxCost, FGridPath& OutPath,
	const FSurfaceLayer* Surfaces) const noexcept
{
	OutPath = FGridPath{};
	if (MaxCost < 0 || !InBounds(Start) || !InBounds(Goal) || !IsWalkable(Start) || !IsWalkable(Goal))
	{
		return false;
	}
	if (Start == Goal)
	{
		OutPath.Tiles[0] = Start;
		OutPath.Count = 1;
		OutPath.Cost = 0;
		OutPath.bValid = true;
		return true;
	}

	std::int32_t Costs[KMaxGridTiles];
	std::int32_t Prev[KMaxGridTiles];
	RunDijkstra(*this, Start, MaxCost, Costs, Prev, Surfaces);

	const std::int32_t StartIndex = Start.Y * WidthValue + Start.X;
	const std::int32_t GoalIndex = Goal.Y * WidthValue + Goal.X;
	if (Costs[GoalIndex] < 0)
	{
		return false;
	}

	FGridCoord Reversed[KMaxPathTiles];
	std::int32_t ReverseCount = 0;
	std::int32_t Current = GoalIndex;
	while (Current >= 0 && ReverseCount < KMaxPathTiles)
	{
		Reversed[ReverseCount++] = FGridCoord{ Current % WidthValue, Current / WidthValue };
		if (Current == StartIndex)
		{
			break;
		}
		Current = Prev[Current];
	}
	if (Current != StartIndex)
	{
		return false;
	}

	OutPath.Count = ReverseCount;
	for (std::int32_t Index = 0; Index < ReverseCount; ++Index)
	{
		OutPath.Tiles[Index] = Reversed[ReverseCount - 1 - Index];
	}
	OutPath.Cost = Costs[GoalIndex];
	OutPath.bValid = true;
	return true;
}

bool FGridMap::HasLineOfSight(FGridCoord Origin, FGridCoord Target) const noexcept
{
	return !QueryLine(Origin, Target).bBlocked;
}

FLineQuery FGridMap::QueryLine(FGridCoord Origin, FGridCoord Target) const noexcept
{
	FLineQuery Result;
	if (!InBounds(Origin) || !InBounds(Target))
	{
		Result.bBlocked = true;
		Result.Cover = ECover::Total;
		Result.Blocker = Origin;
		return Result;
	}

	FGridCoord Line[KMaxGridTiles];
	const std::int32_t Count = TraceLine(Origin, Target, Line, KMaxGridTiles);
	if (Count <= 2)
	{
		return Result;
	}

	// GRID-05 — muro opaco estritamente entre origem e destino bloqueia a LoS.
	for (std::int32_t Index = 1; Index < Count - 1; ++Index)
	{
		if (IsOpaque(Line[Index]))
		{
			Result.bBlocked = true;
			Result.Blocker = Line[Index];
			break;
		}
	}

	// GRID-06 — pior cobertura da linha, excluindo origem, destino e adjacentes ao atacante.
	ECover Worst = ECover::None;
	for (std::int32_t Index = 1; Index < Count - 1; ++Index)
	{
		const FGridCoord Tile = Line[Index];
		if (ChebyshevDistance(Origin, Tile) <= 1)
		{
			continue;
		}
		const ECover TileCover = CoverForTile(TileAt(Tile));
		if (static_cast<std::uint8_t>(TileCover) > static_cast<std::uint8_t>(Worst))
		{
			Worst = TileCover;
		}
	}

	Result.Cover = Result.bBlocked ? ECover::Total : Worst;
	return Result;
}

void FGridMap::AdvanceRoundStartSurfaces() noexcept
{
	if (WidthValue <= 0 || HeightValue <= 0)
	{
		return;
	}

	// Snapshot: fogo apagado pela agua nesta rodada nao acende graxa.
	bool ActiveFire[KMaxGridTiles] = {};
	for (std::int32_t Y = 0; Y < HeightValue; ++Y)
	{
		for (std::int32_t X = 0; X < WidthValue; ++X)
		{
			const FGridCoord Coord{ X, Y };
			if (TileAt(Coord) != ETile::Fire)
			{
				continue;
			}
			bool bAdjacentWater = false;
			for (std::int32_t DirIndex = 0; DirIndex < static_cast<std::int32_t>(EDirection::Count); ++DirIndex)
			{
				const EDirection Dir = static_cast<EDirection>(DirIndex);
				const FGridCoord Next = Step(Coord, Dir);
				if (DirIndex % 2 == 0 && InBounds(Next) && TileAt(Next) == ETile::Water)
				{
					bAdjacentWater = true;
					break;
				}
			}
			ActiveFire[Y * WidthValue + X] = !bAdjacentWater;
			if (bAdjacentWater)
			{
				SetTile(Coord, ETile::Floor);
			}
		}
	}

	for (std::int32_t Y = 0; Y < HeightValue; ++Y)
	{
		for (std::int32_t X = 0; X < WidthValue; ++X)
		{
			const FGridCoord Coord{ X, Y };
			if (TileAt(Coord) != ETile::Grease)
			{
				continue;
			}
			for (std::int32_t DirIndex = 0; DirIndex < static_cast<std::int32_t>(EDirection::Count); ++DirIndex)
			{
				if (DirIndex % 2 != 0)
				{
					continue;
				}
				const FGridCoord Next = Step(Coord, static_cast<EDirection>(DirIndex));
				if (InBounds(Next) && ActiveFire[Next.Y * WidthValue + Next.X])
				{
					SetTile(Coord, ETile::Fire);
					break;
				}
			}
		}
	}
}

FGridMap BuildArenaMap() noexcept
{
	return BuildMapFromRows(KArenaRows, KArenaWidth, KArenaHeight);
}

FGridMap BuildCityMap() noexcept
{
	return BuildMapFromRows(KCityRows, KCityWidth, KCityHeight);
}

FArenaSpawnInfo CitySpawnInfo(EArenaSpawn Spawn) noexcept
{
	FArenaSpawnInfo Info;
	Info.Id = Spawn;
	switch (Spawn)
	{
	case EArenaSpawn::Warrior: Info.Coord = { 39, 14 }; break;
	case EArenaSpawn::Wolf: Info.Coord = { 40, 14 }; break;
	case EArenaSpawn::Ranger: Info.Coord = { 39, 16 }; break;
	case EArenaSpawn::GoblinA: Info.Coord = { 40, 65 }; break;
	case EArenaSpawn::GoblinB: Info.Coord = { 39, 64 }; break;
	case EArenaSpawn::Bugbear: Info.Coord = { 40, 63 }; break;
	default: Info.Coord = { 0, 0 }; break;
	}
	Info.HeightDm = 0;
	return Info;
}

FArenaSpawnInfo ArenaSpawnInfo(EArenaSpawn Spawn) noexcept
{
	FArenaSpawnInfo Info;
	Info.Id = Spawn;
	switch (Spawn)
	{
	case EArenaSpawn::Warrior: Info.Coord = { 6, 2 }; break;
	case EArenaSpawn::Wolf: Info.Coord = { 5, 2 }; break;
	case EArenaSpawn::Ranger: Info.Coord = { 5, 8 }; break;
	case EArenaSpawn::GoblinA: Info.Coord = { 17, 9 }; break;
	case EArenaSpawn::GoblinB: Info.Coord = { 20, 8 }; break;
	case EArenaSpawn::Bugbear: Info.Coord = { 18, 12 }; break;
	default: Info.Coord = { 0, 0 }; break;
	}
	Info.HeightDm = 0;
	return Info;
}

const char* ArenaSpawnName(EArenaSpawn Spawn) noexcept
{
	switch (Spawn)
	{
	case EArenaSpawn::Warrior: return "Warrior";
	case EArenaSpawn::Wolf: return "Wolf";
	case EArenaSpawn::Ranger: return "Ranger";
	case EArenaSpawn::GoblinA: return "GoblinA";
	case EArenaSpawn::GoblinB: return "GoblinB";
	case EArenaSpawn::Bugbear: return "Bugbear";
	default: return "";
	}
}

} // namespace rulescore
