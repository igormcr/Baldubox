#include "RulesCore/Log.h"

#include "RulesCore/Dice.h"

#include <cstring>

namespace rulescore
{
namespace
{

// Escrita limitada, sem iostream/sprintf (C++ puro, determinístico).
void Copy(char*& Cursor, char* End, const char* Text) noexcept
{
	while (*Text != '\0' && Cursor < End)
	{
		*Cursor++ = *Text++;
	}
}

void CopyInt(char*& Cursor, char* End, std::int64_t Value) noexcept
{
	char Buffer[24];
	std::int32_t Length = 0;
	const bool bNegative = Value < 0;
	std::uint64_t Unsigned = bNegative ? static_cast<std::uint64_t>(-Value) : static_cast<std::uint64_t>(Value);
	do
	{
		Buffer[Length++] = static_cast<char>('0' + Unsigned % 10);
		Unsigned /= 10;
	} while (Unsigned != 0);
	if (bNegative && Cursor < End)
	{
		*Cursor++ = '-';
	}
	while (Length > 0 && Cursor < End)
	{
		*Cursor++ = Buffer[--Length];
	}
}

void CopyHexSeed(char*& Cursor, char* End, std::uint64_t Seed) noexcept
{
	Copy(Cursor, End, "0x");
	const char Digits[] = "0123456789ABCDEF";
	for (std::int32_t Shift = 60; Shift >= 0; Shift -= 4)
	{
		if (Cursor < End)
		{
			*Cursor++ = Digits[(Seed >> Shift) & 0xFULL];
		}
	}
}

void CopyString(char*& Cursor, char* End, const char* Text) noexcept
{
	if (Text == nullptr)
	{
		Copy(Cursor, End, "null");
		return;
	}
	*Cursor++ = '"';
	while (*Text != '\0' && Cursor < End)
	{
		if (*Text == '"' || *Text == '\\')
		{
			if (Cursor < End)
			{
				*Cursor++ = '\\';
			}
		}
		if (Cursor < End)
		{
			*Cursor++ = *Text;
		}
		++Text;
	}
	if (Cursor < End)
	{
		*Cursor++ = '"';
	}
}

void CopyField(char*& Cursor, char* End, const char* Name, const char* Value) noexcept
{
	*Cursor++ = '"';
	Copy(Cursor, End, Name);
	Copy(Cursor, End, "\":");
	CopyString(Cursor, End, Value);
	*Cursor++ = ',';
}

void CopyNullableInt(char*& Cursor, char* End, const char* Name, std::int32_t Value, bool bPresent) noexcept
{
	*Cursor++ = '"';
	Copy(Cursor, End, Name);
	Copy(Cursor, End, "\":");
	if (bPresent)
	{
		CopyInt(Cursor, End, Value);
	}
	else
	{
		Copy(Cursor, End, "null");
	}
	*Cursor++ = ',';
}

void CopyIntField(char*& Cursor, char* End, const char* Name, std::int32_t Value) noexcept
{
	CopyNullableInt(Cursor, End, Name, Value, true);
}

void CopyOutcome(char*& Cursor, char* End, ELogOutcome Outcome) noexcept
{
	Copy(Cursor, End, "\"outcome\":\"");
	Copy(Cursor, End, ToString(Outcome));
	Copy(Cursor, End, "\",");
}

} // namespace

const char* ToString(ELogKind Kind) noexcept
{
	switch (Kind)
	{
	case ELogKind::Initiative: return "initiative";
	case ELogKind::Attack: return "attack";
	case ELogKind::Damage: return "damage";
	case ELogKind::Save: return "save";
	case ELogKind::Check: return "check";
	case ELogKind::Heal: return "heal";
	case ELogKind::DeathSave: return "death_save";
	case ELogKind::Condition: return "condition";
	default: return "check";
	}
}

const char* ToString(ELogOutcome Outcome) noexcept
{
	switch (Outcome)
	{
	case ELogOutcome::CritHit: return "crit_hit";
	case ELogOutcome::Hit: return "hit";
	case ELogOutcome::Miss: return "miss";
	case ELogOutcome::AutoMiss: return "auto_miss";
	case ELogOutcome::Success: return "success";
	case ELogOutcome::Failure: return "failure";
	case ELogOutcome::Applied: return "applied";
	case ELogOutcome::Resisted: return "resisted";
	case ELogOutcome::Vulnerable: return "vulnerable";
	case ELogOutcome::Immune: return "immune";
	case ELogOutcome::Healed: return "healed";
	default: return "";
	}
}

FLogEntry MakeLogEntry(const FRollRecord& Roll) noexcept
{
	FLogEntry Entry;
	Entry.Seq = Roll.Seq;
	Entry.Seed = Roll.Seed;
	Entry.Expression = Roll.Expression;
	Entry.Roll = &Roll;
	switch (Roll.Outcome)
	{
	case ERollOutcome::CritHit: Entry.Outcome = ELogOutcome::CritHit; break;
	case ERollOutcome::Hit: Entry.Outcome = ELogOutcome::Hit; break;
	case ERollOutcome::Miss: Entry.Outcome = ELogOutcome::Miss; break;
	case ERollOutcome::AutoMiss: Entry.Outcome = ELogOutcome::AutoMiss; break;
	case ERollOutcome::Success: Entry.Outcome = ELogOutcome::Success; break;
	case ERollOutcome::Failure: Entry.Outcome = ELogOutcome::Failure; break;
	default: break;
	}
	return Entry;
}

void WriteJsonLine(const FLogEntry& Entry, char* Out, std::int32_t Capacity) noexcept
{
	if (Capacity <= 1)
	{
		return;
	}
	char* Cursor = Out;
	char* End = Out + Capacity - 1;

	Copy(Cursor, End, "{");
	CopyIntField(Cursor, End, "seq", Entry.Seq);
	CopyIntField(Cursor, End, "round", Entry.Round);
	CopyIntField(Cursor, End, "turn", Entry.Turn);
	CopyField(Cursor, End, "actor", Entry.Actor);
	CopyField(Cursor, End, "target", Entry.Target);
	CopyField(Cursor, End, "kind", ToString(Entry.Kind));
	CopyField(Cursor, End, "ability", Entry.Ability);
	Copy(Cursor, End, "\"seed\":\"");
	CopyHexSeed(Cursor, End, Entry.Seed);
	Copy(Cursor, End, "\",");
	CopyField(Cursor, End, "expression", Entry.Expression);

	// dice / kept: o RollRecord guarda os valores; o array é escrito em ordem.
	Copy(Cursor, End, "\"dice\":[");
	const FRollRecord* Roll = Entry.Roll;
	if (Roll != nullptr)
	{
		for (std::int32_t I = 0; I < Roll->DieCount; ++I)
		{
			if (I > 0)
			{
				Copy(Cursor, End, ",");
			}
			CopyInt(Cursor, End, Roll->Dice[I]);
		}
	}
	Copy(Cursor, End, "],\"kept\":[");
	if (Roll != nullptr)
	{
		for (std::int32_t I = 0; I < Roll->KeptCount; ++I)
		{
			if (I > 0)
			{
				Copy(Cursor, End, ",");
			}
			CopyInt(Cursor, End, Roll->Kept[I]);
		}
	}
	Copy(Cursor, End, "],");

	CopyIntField(Cursor, End, "modifier", Roll != nullptr ? Roll->Modifier : 0);
	CopyIntField(Cursor, End, "total", Roll != nullptr ? Roll->Total : 0);
	CopyNullableInt(Cursor, End, "target_value", Entry.TargetValue, Entry.bHasTargetValue);
	CopyOutcome(Cursor, End, Entry.Outcome);
	CopyNullableInt(Cursor, End, "ref", Entry.Ref, Entry.bHasRef);
	CopyNullableInt(Cursor, End, "damage", Entry.Damage, Entry.bHasDamage);
	CopyField(Cursor, End, "damage_type", Entry.DamageType);
	CopyNullableInt(Cursor, End, "hp_before", Entry.HpBefore, Entry.bHasHpBefore);
	CopyNullableInt(Cursor, End, "hp_after", Entry.HpAfter, Entry.bHasHpAfter);

	// conditions é um array JSON já serializado pelo chamador.
	Copy(Cursor, End, "\"conditions\":");
	Copy(Cursor, End, Entry.Conditions != nullptr && Entry.Conditions[0] != '\0' ? Entry.Conditions : "[]");
	Copy(Cursor, End, ",");
	CopyField(Cursor, End, "note", Entry.Note);

	// Substitui a última vírgula por '}' e fecha a linha.
	if (Cursor > Out && Cursor[-1] == ',')
	{
		--Cursor;
	}
	Copy(Cursor, End, "}\n");
	*Cursor = '\0';
}

void WriteTextLine(const FLogEntry& Entry, char* Out, std::int32_t Capacity) noexcept
{
	if (Capacity <= 1)
	{
		return;
	}
	char* Cursor = Out;
	char* End = Out + Capacity - 1;

	Copy(Cursor, End, "[seq ");
	CopyInt(Cursor, End, Entry.Seq);
	Copy(Cursor, End, " · R");
	CopyInt(Cursor, End, Entry.Round);
	Copy(Cursor, End, " T");
	CopyInt(Cursor, End, Entry.Turn);
	Copy(Cursor, End, "] ");
	Copy(Cursor, End, Entry.Actor);
	if (Entry.Target != nullptr)
	{
		Copy(Cursor, End, " -> ");
		Copy(Cursor, End, Entry.Target);
	}
	Copy(Cursor, End, " ");
	Copy(Cursor, End, ToString(Entry.Kind));
	if (Entry.Ability != nullptr)
	{
		Copy(Cursor, End, " (");
		Copy(Cursor, End, Entry.Ability);
		Copy(Cursor, End, ")");
	}
	Copy(Cursor, End, " ");
	Copy(Cursor, End, Entry.Expression);
	Copy(Cursor, End, " = ");
	if (Entry.Roll != nullptr)
	{
		CopyInt(Cursor, End, Entry.Roll->Kept[0]);
		Copy(Cursor, End, "+");
		CopyInt(Cursor, End, Entry.Roll->Modifier);
	}
	Copy(Cursor, End, " = ");
	if (Entry.Roll != nullptr)
	{
		CopyInt(Cursor, End, Entry.Roll->Total);
	}
	if (Entry.bHasTargetValue)
	{
		Copy(Cursor, End, " vs CA ");
		CopyInt(Cursor, End, Entry.TargetValue);
	}
	Copy(Cursor, End, " -> ");
	Copy(Cursor, End, ToString(Entry.Outcome));
	Copy(Cursor, End, "\n");
	*Cursor = '\0';
}

} // namespace rulescore
