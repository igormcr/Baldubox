#include "RulesCore/Dice.h"

namespace rulescore
{

std::uint64_t Mix64(std::uint64_t Value) noexcept
{
	std::uint64_t Z = Value;
	Z = (Z ^ (Z >> 30)) * 0xBF58476D1CE4E5B9ULL;
	Z = (Z ^ (Z >> 27)) * 0x94D049BB133111EBULL;
	return Z ^ (Z >> 31);
}

std::uint64_t RollSeed(std::uint64_t MasterSeed, std::int32_t Seq) noexcept
{
	return Mix64(MasterSeed + static_cast<std::uint64_t>(Seq) * KGamma);
}

std::int32_t FDiceStream::Die(std::int32_t Sides) noexcept
{
	if (Sides <= 1)
	{
		return 1;
	}

	const std::uint64_t N = static_cast<std::uint64_t>(Sides);
	const std::uint64_t UniverseMax = ~std::uint64_t{0};
	const std::uint64_t Reject = (UniverseMax % N + 1) % N;
	const std::uint64_t Limit = UniverseMax - Reject;

	for (;;)
	{
		const std::uint64_t Z = Next();
		if (Z <= Limit)
		{
			return static_cast<std::int32_t>(Z % N) + 1;
		}
	}
}

FRollRecord Roll(std::uint64_t Seed, std::int32_t Count, std::int32_t Sides,
	std::int32_t Modifier, EAdvantage Advantage) noexcept
{
	FRollRecord Record;
	Record.Seed = Seed;
	Record.Modifier = Modifier;

	FDiceStream Stream(Seed);
	if (Advantage != EAdvantage::None)
	{
		// DICE-05: vantagem/desvantagem é definida para um d20.
		const std::int32_t First = Stream.Die(20);
		const std::int32_t Second = Stream.Die(20);
		Record.Dice[0] = First;
		Record.Dice[1] = Second;
		Record.DieCount = 2;
		Record.Kept = Advantage == EAdvantage::Advantage
			? (First > Second ? First : Second)
			: (First < Second ? First : Second);
	}
	else
	{
		std::int32_t Total = 0;
		const std::int32_t DiceToRoll = Count < 1 ? 1 : (Count > KMaxDicePerRoll ? KMaxDicePerRoll : Count);
		for (std::int32_t Index = 0; Index < DiceToRoll; ++Index)
		{
			const std::int32_t Value = Stream.Die(Sides);
			Record.Dice[Index] = Value;
			Total += Value;
		}
		Record.DieCount = DiceToRoll;
		Record.Kept = Total;
	}

	Record.Total = Record.Kept + Modifier;
	return Record;
}

} // namespace rulescore
