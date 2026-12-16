#include "EW/Run/EWRunDataTypes.h"
#include "EW/Forces/EWUnitBase.h"

bool FEWUnitStack::IsValidStack() const
{
	return (UnitClass != nullptr || UnitData != nullptr) && Count > 0;
}

bool FEWUnitStack::HasSameIdentity(const FEWUnitStack& Other) const
{
	return UnitClass == Other.UnitClass
		&& UnitData == Other.UnitData
		&& Tier == Other.Tier
		&& AttributeMask == Other.AttributeMask;
}

bool FEWUnitStack::HasAttribute(EEWUnitAttribute Attribute) const
{
	const int32 AttributeValue = static_cast<int32>(Attribute);
	return AttributeValue != 0 && (AttributeMask & AttributeValue) == AttributeValue;
}

void FEWUnitStack::AddCount(int32 DeltaCount)
{
	Count = static_cast<int32>(FMath::Clamp<int64>(static_cast<int64>(Count) + DeltaCount, 0, MAX_int32));
}

bool FEWUnitStack::RemoveCount(int32 DeltaCount)
{
	if (DeltaCount <= 0)
	{
		return true;
	}

	if (Count < DeltaCount)
	{
		return false;
	}

	Count -= DeltaCount;
	return true;
}

int32 FEWArmyRoster::FindStackIndex(const FEWUnitStack& Stack) const
{
	for (int32 Index = 0; Index < UnitStacks.Num(); ++Index)
	{
		if (UnitStacks[Index].HasSameIdentity(Stack))
		{
			return Index;
		}
	}

	return INDEX_NONE;
}

// EW: DP-ROSTER
int32 FEWArmyRoster::AddStack(const FEWUnitStack& Stack)
{
	if (!Stack.IsValidStack())
	{
		return INDEX_NONE;
	}

	const int32 ExistingIndex = FindStackIndex(Stack);
	if (ExistingIndex != INDEX_NONE)
	{
		if (UnitStacks[ExistingIndex].Count > MAX_int32 - Stack.Count) return INDEX_NONE;
		UnitStacks[ExistingIndex].AddCount(Stack.Count);
		return ExistingIndex;
	}

	return UnitStacks.Add(Stack);
}

bool FEWArmyRoster::RemoveStack(const FEWUnitStack& Stack)
{
	if (!Stack.IsValidStack())
	{
		return false;
	}

	const int32 ExistingIndex = FindStackIndex(Stack);
	if (ExistingIndex == INDEX_NONE)
	{
		return false;
	}

	if (!UnitStacks[ExistingIndex].RemoveCount(Stack.Count))
	{
		return false;
	}

	Compact();
	return true;
}

int32 FEWArmyRoster::GetTotalUnitCount() const
{
	int32 TotalCount = 0;
	for (const FEWUnitStack& Stack : UnitStacks)
	{
		if (Stack.IsValidStack())
		{
			TotalCount += FMath::Min(MAX_int32 - TotalCount, Stack.Count);
		}
	}

	return TotalCount;
}

void FEWArmyRoster::Compact()
{
	for (int32 Index = UnitStacks.Num() - 1; Index >= 0; --Index)
	{
		if (!UnitStacks[Index].IsValidStack())
		{
			UnitStacks.RemoveAtSwap(Index, 1, EAllowShrinking::No);
		}
	}
}

void FEWArmyRoster::Clear()
{
	UnitStacks.Reset();
}

void FEWArmyRoster::ApplyLosses(const FEWArmyRoster& Losses)
{
	for (const FEWUnitStack& Loss : Losses.UnitStacks)
	{
		if (!Loss.IsValidStack()) continue;
		int32 Remaining = Loss.Count;
		for (FEWUnitStack& Stack : UnitStacks)
		{
			if (!Stack.HasSameIdentity(Loss)) continue;
			const int32 Removed = FMath::Min(Remaining, Stack.Count);
			Stack.RemoveCount(Removed);
			Remaining -= Removed;
			if (!Remaining) break;
		}
	}
	Compact();
}
