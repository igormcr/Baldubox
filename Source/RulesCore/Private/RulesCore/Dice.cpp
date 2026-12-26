#include "RulesCore/Dice.h"

namespace rulescore
{
namespace
{

void AppendUnsigned(char*& Cursor, char* End, std::uint32_t Value) noexcept
{
	char Buffer[12];
	std::int32_t Length = 0;
	do
	{
		Buffer[Length++] = static_cast<char>('0' + Value % 10);
		Value /= 10;
	} while (Value != 0 && Length < 12);

	while (Length > 0 && Cursor < End)
	{
		*Cursor++ = Buffer[--Length];
	}
}

void AppendExpression(char*& Cursor, char* End, std::int32_t Value) noexcept
{
	if (Value < 0)
	{
		if (Cursor < End)
		{
			*Cursor++ = '-';
		}
		AppendUnsigned(Cursor, End, static_cast<std::uint32_t>(-static_cast<std::int64_t>(Value)));
	}
	else
	{
		AppendUnsigned(Cursor, End, static_cast<std::uint32_t>(Value));
	}
}

/** Expression determinística, sem iostream/sprintf: "2d6+3", "1d20-1"... */
void BuildExpression(char* Out, std::int32_t Count, std::int32_t Sides, std::int32_t Modifier) noexcept
{
	char* Cursor = Out;
	char* End = Out + KMaxExpressionLength - 1;
	AppendExpression(Cursor, End, Count);
	if (Cursor < End)
	{
		*Cursor++ = 'd';
	}
	AppendExpression(Cursor, End, Sides);
	if (Modifier != 0 && Cursor < End)
	{
		*Cursor++ = Modifier > 0 ? '+' : '-';
		AppendExpression(Cursor, End, Modifier > 0 ? Modifier : -Modifier);
	}
	*Cursor = '\0';
}

} // namespace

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

EAdvantage ResolveAdvantage(bool bHasAdvantage, bool bHasDisadvantage) noexcept
{
	if (bHasAdvantage == bHasDisadvantage)
	{
		return EAdvantage::None;
	}
	return bHasAdvantage ? EAdvantage::Advantage : EAdvantage::Disadvantage;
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
		Record.Kept[0] = Advantage == EAdvantage::Advantage
			? (First > Second ? First : Second)
			: (First < Second ? First : Second);
		Record.KeptCount = 1;
		Record.KeptSum = Record.Kept[0];
	}
	else
	{
		std::int32_t Sum = 0;
		const std::int32_t DiceToRoll = Count < 1 ? 1 : (Count > KMaxDicePerRoll ? KMaxDicePerRoll : Count);
		for (std::int32_t Index = 0; Index < DiceToRoll; ++Index)
		{
			const std::int32_t Value = Stream.Die(Sides);
			Record.Dice[Index] = Value;
			Sum += Value;
		}
		Record.DieCount = DiceToRoll;
		for (std::int32_t Index = 0; Index < DiceToRoll; ++Index)
		{
			Record.Kept[Index] = Record.Dice[Index];
		}
		Record.KeptCount = DiceToRoll;
		Record.KeptSum = Sum;
	}

	BuildExpression(Record.Expression, Count < 1 ? 1 : Count, Sides, Modifier);
	Record.Total = Record.KeptSum + Modifier;
	return Record;
}

FRollRecord RollAttack(std::uint64_t Seed, std::int32_t Modifier,
	std::int32_t TargetAC, EAdvantage Advantage) noexcept
{
	FRollRecord Record = Roll(Seed, 1, 20, Modifier, Advantage);
	const std::int32_t Natural = Record.Kept[0];
	if (Natural == 1)
	{
		Record.Outcome = ERollOutcome::AutoMiss;
	}
	else if (Natural == 20)
	{
		Record.Outcome = ERollOutcome::CritHit;
	}
	else if (TargetAC > 0 && Record.Total >= TargetAC)
	{
		Record.Outcome = ERollOutcome::Hit;
	}
	else
	{
		Record.Outcome = ERollOutcome::Miss;
	}
	return Record;
}

FRollRecord RollCheck(std::uint64_t Seed, std::int32_t Modifier,
	std::int32_t DC, EAdvantage Advantage) noexcept
{
	FRollRecord Record = Roll(Seed, 1, 20, Modifier, Advantage);
	Record.Outcome = Record.Total >= DC ? ERollOutcome::Success : ERollOutcome::Failure;
	return Record;
}

FRollRecord RollDeathSave(std::uint64_t Seed) noexcept
{
	FRollRecord Record = Roll(Seed, 1, 20, 0, EAdvantage::None);
	const std::int32_t Natural = Record.Kept[0];
	// DICE-09: 1 natural conta como 1 falha (não 2); 20 é 1 sucesso (sem recuperar HP).
	Record.Outcome = Natural == 1 ? ERollOutcome::Failure
		: (Natural == 20 || Natural >= 10) ? ERollOutcome::Success
		: ERollOutcome::Failure;
	return Record;
}

} // namespace rulescore
