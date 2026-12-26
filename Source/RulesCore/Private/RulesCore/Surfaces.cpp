#include "RulesCore/Surfaces.h"

namespace rulescore
{
namespace
{
constexpr EDirection KOrthogonal[4] = {
	EDirection::North, EDirection::East, EDirection::South, EDirection::West,
};
} // namespace

const char* SurfaceName(ESurface Surface) noexcept
{
	switch (Surface)
	{
	case ESurface::None: return "none";
	case ESurface::Water: return "water";
	case ESurface::Ice: return "ice";
	case ESurface::Grease: return "grease";
	case ESurface::Fire: return "fire";
	case ESurface::PoisonSimple: return "poison_simple";
	case ESurface::PoisonSerpent: return "poison_serpent";
	case ESurface::PoisonWyvern: return "poison_wyvern";
	case ESurface::PoisonPurpleWorm: return "poison_purple_worm";
	case ESurface::ElectrifiedWater: return "electrified_water";
	case ESurface::Blood: return "blood";
	case ESurface::ElectrifiedBlood: return "electrified_blood";
	case ESurface::Steam: return "steam";
	case ESurface::Alcohol: return "alcohol";
	case ESurface::Oil: return "oil";
	default: return "";
	}
}

bool IsWaterSurface(ESurface Surface) noexcept
{
	return Surface == ESurface::Water || Surface == ESurface::ElectrifiedWater;
}

bool IsBloodSurface(ESurface Surface) noexcept
{
	return Surface == ESurface::Blood || Surface == ESurface::ElectrifiedBlood;
}

bool IsElectrifiedSurface(ESurface Surface) noexcept
{
	return Surface == ESurface::ElectrifiedWater || Surface == ESurface::ElectrifiedBlood;
}

bool IsPoisonSurface(ESurface Surface) noexcept
{
	return Surface == ESurface::PoisonSimple || Surface == ESurface::PoisonSerpent
		|| Surface == ESurface::PoisonWyvern || Surface == ESurface::PoisonPurpleWorm;
}

bool IsFlammableSurface(ESurface Surface) noexcept
{
	return Surface == ESurface::Grease || Surface == ESurface::Oil || Surface == ESurface::Alcohol;
}

bool IsDifficultSurface(ESurface Surface) noexcept
{
	// GRID-11: agua (inclusive eletrificada), gelo e graxa sao terreno dificil (custo 2).
	return IsWaterSurface(Surface) || Surface == ESurface::Ice || Surface == ESurface::Grease;
}

bool RemovesDips(ESurface Surface) noexcept
{
	// DIP-05: entrar em agua (inclusive eletrificada) remove Dipped in Fire/Poison.
	return IsWaterSurface(Surface);
}

bool IsDippableSurface(ESurface Surface) noexcept
{
	// DIP-02: fogo e toxina simples sao dippable no M0.
	return Surface == ESurface::Fire || Surface == ESurface::PoisonSimple;
}

FSurfaceTurnStart TurnStartForSurface(ESurface Surface) noexcept
{
	FSurfaceTurnStart Result;
	Result.Surface = Surface;
	Result.bDifficultTerrain = IsDifficultSurface(Surface);

	switch (Surface)
	{
	case ESurface::Fire:
		Result.bAppliesBurning = true;
		Result.BurningTurns = KBurningDurationTurns;
		break;
	case ESurface::Water:
		Result.bRemovesBurning = true;
		Result.bRemovesDips = true;
		Result.bGrantsBurningImmunity = true;
		break;
	case ESurface::ElectrifiedWater:
		Result.bRemovesBurning = true;
		Result.bRemovesDips = true;
		Result.bGrantsBurningImmunity = true;
		Result.bDealsDamage = true;
		Result.bElectrified = true;
		Result.DamageType = EDamageType::Lightning;
		Result.DamageDiceSides = 4;
		break;
	case ESurface::ElectrifiedBlood:
		Result.bDealsDamage = true;
		Result.bElectrified = true;
		Result.DamageType = EDamageType::Lightning;
		Result.DamageDiceSides = 4;
		break;
	case ESurface::Ice:
	case ESurface::Grease:
		Result.bNeedsDexSave = true;
		break;
	case ESurface::PoisonSimple:
		Result.bDealsDamage = true;
		Result.bPoisonTick = true;
		Result.DamageType = EDamageType::Poison;
		Result.DamageDiceSides = 4;
		break;
	case ESurface::PoisonSerpent:
		Result.bDealsDamage = true;
		Result.bPoisonTick = true;
		Result.DamageType = EDamageType::Poison;
		Result.DamageDiceSides = 6;
		break;
	case ESurface::PoisonWyvern:
		Result.bDealsDamage = true;
		Result.bPoisonTick = true;
		Result.DamageType = EDamageType::Poison;
		Result.DamageDiceSides = 8;
		break;
	case ESurface::PoisonPurpleWorm:
		Result.bDealsDamage = true;
		Result.bPoisonTick = true;
		Result.DamageType = EDamageType::Poison;
		Result.DamageDiceSides = 10;
		break;
	case ESurface::Steam:
		Result.bObscures = true;
		break;
	case ESurface::Blood:
	case ESurface::Alcohol:
	case ESurface::Oil:
	case ESurface::None:
	default:
		break;
	}
	return Result;
}

FRollRecord RollSurfaceTick(std::uint64_t Seed, ESurface Surface) noexcept
{
	const FSurfaceTurnStart Info = TurnStartForSurface(Surface);
	if (!Info.bDealsDamage || Info.DamageDiceSides <= 0)
	{
		return FRollRecord{};
	}
	return Roll(Seed, 1, Info.DamageDiceSides, 0, EAdvantage::None);
}

FSurfaceLayer::FSurfaceLayer(const FGridMap& Map) noexcept
{
	InitFromMap(Map);
}

void FSurfaceLayer::InitFromMap(const FGridMap& Map) noexcept
{
	WidthValue = Map.Width();
	HeightValue = Map.Height();
	for (std::int32_t Index = 0; Index < KMaxGridTiles; ++Index)
	{
		Types[Index] = ESurface::None;
		RevertTypes[Index] = ESurface::None;
		RemainingTurns[Index] = 0;
	}
	for (std::int32_t Y = 0; Y < HeightValue; ++Y)
	{
		for (std::int32_t X = 0; X < WidthValue; ++X)
		{
			const FGridCoord Coord{ X, Y };
			Types[Y * WidthValue + X] = SurfaceForTile(Map.TileAt(Coord));
		}
	}
}

void FSurfaceLayer::Clear() noexcept
{
	for (std::int32_t Index = 0; Index < KMaxGridTiles; ++Index)
	{
		Types[Index] = ESurface::None;
		RevertTypes[Index] = ESurface::None;
		RemainingTurns[Index] = 0;
	}
}

bool FSurfaceLayer::InBounds(FGridCoord Coord) const noexcept
{
	return Coord.X >= 0 && Coord.Y >= 0 && Coord.X < WidthValue && Coord.Y < HeightValue;
}

ESurface FSurfaceLayer::SurfaceAt(FGridCoord Coord) const noexcept
{
	if (!InBounds(Coord))
	{
		return ESurface::None;
	}
	return Types[Coord.Y * WidthValue + Coord.X];
}

std::int32_t FSurfaceLayer::RemainingTurnsAt(FGridCoord Coord) const noexcept
{
	if (!InBounds(Coord))
	{
		return 0;
	}
	return RemainingTurns[Coord.Y * WidthValue + Coord.X];
}

void FSurfaceLayer::SetSurface(FGridCoord Coord, ESurface Surface) noexcept
{
	if (!InBounds(Coord))
	{
		return;
	}
	const std::int32_t Index = Coord.Y * WidthValue + Coord.X;
	Types[Index] = Surface;
	RevertTypes[Index] = ESurface::None;
	RemainingTurns[Index] = 0;
}

void FSurfaceLayer::SetTimedSurface(FGridCoord Coord, ESurface Surface, std::int32_t DurationTurns,
	ESurface RevertTo) noexcept
{
	if (!InBounds(Coord))
	{
		return;
	}
	if (DurationTurns <= 0)
	{
		SetSurface(Coord, Surface);
		return;
	}
	const std::int32_t Index = Coord.Y * WidthValue + Coord.X;
	Types[Index] = Surface;
	RevertTypes[Index] = RevertTo;
	RemainingTurns[Index] = DurationTurns;
}

void FSurfaceLayer::RemoveSurface(FGridCoord Coord) noexcept
{
	SetSurface(Coord, ESurface::None);
}

FSurfaceComboResult FSurfaceLayer::ApplyElementalDamage(FGridCoord Coord, EDamageType Type) noexcept
{
	FSurfaceComboResult Result;
	if (!InBounds(Coord))
	{
		return Result;
	}

	const std::int32_t HitIndex = Coord.Y * WidthValue + Coord.X;
	const ESurface From = Types[HitIndex];
	if (From == ESurface::None)
	{
		return Result;
	}
	Result.From = From;

	auto ConvertSingle = [this, &Result, HitIndex](ESurface To, ESurfaceCombo Combo) noexcept
	{
		Types[HitIndex] = To;
		RevertTypes[HitIndex] = ESurface::None;
		RemainingTurns[HitIndex] = 0;
		Result.bConverted = true;
		Result.Combo = Combo;
		Result.To = To;
		Result.ConvertedTiles = 1;
		return Result;
	};

	if (Type == EDamageType::Fire)
	{
		if (IsWaterSurface(From))
		{
			return ConvertSingle(ESurface::Steam, ESurfaceCombo::WaterVaporized);
		}
		if (From == ESurface::Ice)
		{
			return ConvertSingle(ESurface::Water, ESurfaceCombo::IceMelted);
		}
		if (IsFlammableSurface(From))
		{
			return ConvertSingle(ESurface::Fire, ESurfaceCombo::FlammableIgnited);
		}
		return Result;
	}

	if (Type == EDamageType::Cold)
	{
		if (IsWaterSurface(From))
		{
			return ConvertSingle(ESurface::Ice, ESurfaceCombo::WaterFrozen);
		}
		if (IsBloodSurface(From))
		{
			return ConvertSingle(ESurface::Ice, ESurfaceCombo::BloodFrozen);
		}
		if (From == ESurface::Alcohol)
		{
			return ConvertSingle(ESurface::Ice, ESurfaceCombo::AlcoholFrozen);
		}
		return Result;
	}

	if (Type == EDamageType::Lightning)
	{
		const bool bWater = IsWaterSurface(From);
		const bool bBlood = IsBloodSurface(From);
		if (!bWater && !bBlood)
		{
			return Result;
		}

		const ESurface Target = bWater ? ESurface::ElectrifiedWater : ESurface::ElectrifiedBlood;
		const ESurface Revert = bWater ? ESurface::Water : ESurface::Blood;

		// GRID-14: propaga somente pela regiao conectada ortogonalmente (4 direcoes) da
		// mesma familia (agua ou sangue); tiles secos, gelo, vapor e diagonais nao propagam.
		static thread_local bool Visited[KMaxGridTiles];
		static thread_local FGridCoord Queue[KMaxGridTiles];
		const std::int32_t TileCount = WidthValue * HeightValue;
		for (std::int32_t Index = 0; Index < TileCount; ++Index)
		{
			Visited[Index] = false;
		}

		std::int32_t Head = 0;
		std::int32_t Tail = 0;
		Visited[HitIndex] = true;
		Queue[Tail++] = Coord;
		std::int32_t Count = 0;
		while (Head < Tail)
		{
			const FGridCoord Current = Queue[Head++];
			const std::int32_t CurrentIndex = Current.Y * WidthValue + Current.X;
			Types[CurrentIndex] = Target;
			RevertTypes[CurrentIndex] = Revert;
			RemainingTurns[CurrentIndex] = KElectrifiedSurfaceDurationTurns;
			++Count;

			for (const EDirection Direction : KOrthogonal)
			{
				const FGridCoord Next = Step(Current, Direction);
				if (!InBounds(Next))
				{
					continue;
				}
				const std::int32_t NextIndex = Next.Y * WidthValue + Next.X;
				if (Visited[NextIndex])
				{
					continue;
				}
				const ESurface Neighbor = Types[NextIndex];
				if (bWater ? !IsWaterSurface(Neighbor) : !IsBloodSurface(Neighbor))
				{
					continue;
				}
				Visited[NextIndex] = true;
				Queue[Tail++] = Next;
			}
		}

		Result.bConverted = true;
		Result.Combo = bWater ? ESurfaceCombo::WaterElectrified : ESurfaceCombo::BloodElectrified;
		Result.To = Target;
		Result.ConvertedTiles = Count;
		return Result;
	}

	return Result;
}

void FSurfaceLayer::AdvanceRoundStart() noexcept
{
	if (WidthValue <= 0 || HeightValue <= 0)
	{
		return;
	}

	bool Extinguished[KMaxGridTiles] = {};
	bool WaterToSteam[KMaxGridTiles] = {};
	bool Ignite[KMaxGridTiles] = {};
	const std::int32_t TileCount = WidthValue * HeightValue;

	// Snapshot dos fogos ativos: agua adjacente apaga o fogo e ambos viram Vapor.
	for (std::int32_t Index = 0; Index < TileCount; ++Index)
	{
		if (Types[Index] != ESurface::Fire)
		{
			continue;
		}
		const FGridCoord Coord{ Index % WidthValue, Index / WidthValue };
		for (const EDirection Direction : KOrthogonal)
		{
			const FGridCoord Next = Step(Coord, Direction);
			if (!InBounds(Next))
			{
				continue;
			}
			const std::int32_t NextIndex = Next.Y * WidthValue + Next.X;
			if (IsWaterSurface(Types[NextIndex]))
			{
				Extinguished[Index] = true;
				WaterToSteam[NextIndex] = true;
			}
		}
	}
	for (std::int32_t Index = 0; Index < TileCount; ++Index)
	{
		if (Extinguished[Index] || WaterToSteam[Index])
		{
			Types[Index] = ESurface::Steam;
			RevertTypes[Index] = ESurface::None;
			RemainingTurns[Index] = 0;
		}
	}

	// Fogo sobrevivente (snapshot apos apagar) acende inflamaveis ortogonalmente adjacentes.
	// Calcular todos os acendimentos antes de aplicar evita corrente no mesmo inicio de rodada.
	for (std::int32_t Index = 0; Index < TileCount; ++Index)
	{
		if (!IsFlammableSurface(Types[Index]))
		{
			continue;
		}
		const FGridCoord Coord{ Index % WidthValue, Index / WidthValue };
		for (const EDirection Direction : KOrthogonal)
		{
			const FGridCoord Next = Step(Coord, Direction);
			if (!InBounds(Next))
			{
				continue;
			}
			if (Types[Next.Y * WidthValue + Next.X] == ESurface::Fire)
			{
				Ignite[Index] = true;
				break;
			}
		}
	}
	for (std::int32_t Index = 0; Index < TileCount; ++Index)
	{
		if (Ignite[Index])
		{
			Types[Index] = ESurface::Fire;
			RevertTypes[Index] = ESurface::None;
			RemainingTurns[Index] = 0;
		}
	}
}

void FSurfaceLayer::AdvanceRoundEnd() noexcept
{
	const std::int32_t TileCount = WidthValue * HeightValue;
	for (std::int32_t Index = 0; Index < TileCount; ++Index)
	{
		if (RemainingTurns[Index] <= 0)
		{
			continue;
		}
		RemainingTurns[Index] -= 1;
		if (RemainingTurns[Index] <= 0)
		{
			Types[Index] = RevertTypes[Index];
			RevertTypes[Index] = ESurface::None;
			RemainingTurns[Index] = 0;
		}
	}
}

} // namespace rulescore
