#include "Data/BVRunDataTypes.h"

#include "Characters/BVUnitBase.h"

bool FBVResourceAmount::IsPositive() const
{
	return Amount > 0;
}

bool FBVResourceCost::IsValidCost() const
{
	return Amount > 0;
}

int32 FBVResourceInventory::FindResourceIndex(EBVResourceType ResourceType) const
{
	for (int32 Index = 0; Index < Resources.Num(); ++Index)
	{
		if (Resources[Index].ResourceType == ResourceType)
		{
			return Index;
		}
	}

	return INDEX_NONE;
}

int32 FBVResourceInventory::GetAmount(EBVResourceType ResourceType) const
{
	const int32 Index = FindResourceIndex(ResourceType);
	return Index != INDEX_NONE ? Resources[Index].Amount : 0;
}

void FBVResourceInventory::SetAmount(EBVResourceType ResourceType, int32 Amount)
{
	const int32 ClampedAmount = FMath::Max(0, Amount);
	const int32 Index = FindResourceIndex(ResourceType);
	if (Index != INDEX_NONE)
	{
		Resources[Index].Amount = ClampedAmount;
	}
	else if (ClampedAmount > 0)
	{
		FBVResourceAmount NewAmount;
		NewAmount.ResourceType = ResourceType;
		NewAmount.Amount = ClampedAmount;
		Resources.Add(NewAmount);
	}

	Compact();
}

void FBVResourceInventory::AddResource(EBVResourceType ResourceType, int32 Amount)
{
	if (Amount == 0)
	{
		return;
	}

	SetAmount(ResourceType, GetAmount(ResourceType) + Amount);
}

void FBVResourceInventory::AddResources(const TArray<FBVResourceAmount>& Amounts)
{
	for (const FBVResourceAmount& ResourceAmount : Amounts)
	{
		AddResource(ResourceAmount.ResourceType, ResourceAmount.Amount);
	}
}

bool FBVResourceInventory::HasResource(EBVResourceType ResourceType, int32 Amount) const
{
	return GetAmount(ResourceType) >= FMath::Max(0, Amount);
}

bool FBVResourceInventory::CanAfford(const TArray<FBVResourceCost>& Costs) const
{
	for (const FBVResourceCost& Cost : Costs)
	{
		if (!Cost.IsValidCost())
		{
			continue;
		}

		if (!HasResource(Cost.ResourceType, Cost.Amount))
		{
			return false;
		}
	}

	return true;
}

bool FBVResourceInventory::TrySpend(const TArray<FBVResourceCost>& Costs)
{
	if (!CanAfford(Costs))
	{
		return false;
	}

	for (const FBVResourceCost& Cost : Costs)
	{
		if (Cost.IsValidCost())
		{
			AddResource(Cost.ResourceType, -Cost.Amount);
		}
	}

	Compact();
	return true;
}

void FBVResourceInventory::Compact()
{
	for (int32 Index = Resources.Num() - 1; Index >= 0; --Index)
	{
		if (Resources[Index].Amount <= 0)
		{
			Resources.RemoveAtSwap(Index, 1, EAllowShrinking::No);
		}
	}
}

bool FBVUnitStack::IsValidStack() const
{
	return (UnitClass != nullptr || UnitData != nullptr) && Count > 0;
}

bool FBVUnitStack::HasSameIdentity(const FBVUnitStack& Other) const
{
	return UnitClass == Other.UnitClass
		&& UnitData == Other.UnitData
		&& Tier == Other.Tier
		&& AttributeMask == Other.AttributeMask;
}

bool FBVUnitStack::HasAttribute(EBVUnitAttribute Attribute) const
{
	const int32 AttributeValue = static_cast<int32>(Attribute);
	return AttributeValue != 0 && (AttributeMask & AttributeValue) == AttributeValue;
}

void FBVUnitStack::AddCount(int32 DeltaCount)
{
	Count = FMath::Max(0, Count + DeltaCount);
}

bool FBVUnitStack::RemoveCount(int32 DeltaCount)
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

int32 FBVArmyRoster::FindStackIndex(const FBVUnitStack& Stack) const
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

int32 FBVArmyRoster::AddStack(const FBVUnitStack& Stack)
{
	if (!Stack.IsValidStack())
	{
		return INDEX_NONE;
	}

	const int32 ExistingIndex = FindStackIndex(Stack);
	if (ExistingIndex != INDEX_NONE)
	{
		UnitStacks[ExistingIndex].AddCount(Stack.Count);
		return ExistingIndex;
	}

	return UnitStacks.Add(Stack);
}

bool FBVArmyRoster::RemoveStack(const FBVUnitStack& Stack)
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

int32 FBVArmyRoster::GetTotalUnitCount() const
{
	int32 TotalCount = 0;
	for (const FBVUnitStack& Stack : UnitStacks)
	{
		if (Stack.IsValidStack())
		{
			TotalCount += Stack.Count;
		}
	}

	return TotalCount;
}

void FBVArmyRoster::Compact()
{
	for (int32 Index = UnitStacks.Num() - 1; Index >= 0; --Index)
	{
		if (!UnitStacks[Index].IsValidStack())
		{
			UnitStacks.RemoveAtSwap(Index, 1, EAllowShrinking::No);
		}
	}
}

void FBVArmyRoster::Clear()
{
	UnitStacks.Reset();
}
