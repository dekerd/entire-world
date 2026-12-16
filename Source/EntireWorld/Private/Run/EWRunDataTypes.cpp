#include "EW/Run/EWRunDataTypes.h"

bool FEWResourceAmount::IsPositive() const
{
	return Amount > 0;
}

bool FEWResourceCost::IsValidCost() const
{
	return Amount > 0;
}

int32 FEWResourceInventory::FindResourceIndex(EEWResourceType ResourceType) const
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

int32 FEWResourceInventory::GetAmount(EEWResourceType ResourceType) const
{
	const int32 Index = FindResourceIndex(ResourceType);
	return Index != INDEX_NONE ? Resources[Index].Amount : 0;
}

void FEWResourceInventory::SetAmount(EEWResourceType ResourceType, int32 Amount)
{
	const int32 ClampedAmount = FMath::Max(0, Amount);
	const int32 Index = FindResourceIndex(ResourceType);
	if (Index != INDEX_NONE)
	{
		Resources[Index].Amount = ClampedAmount;
	}
	else if (ClampedAmount > 0)
	{
		FEWResourceAmount NewAmount;
		NewAmount.ResourceType = ResourceType;
		NewAmount.Amount = ClampedAmount;
		Resources.Add(NewAmount);
	}

	Compact();
}

void FEWResourceInventory::AddResource(EEWResourceType ResourceType, int32 Amount)
{
	if (Amount == 0)
	{
		return;
	}

	const int64 Sum = static_cast<int64>(GetAmount(ResourceType)) + Amount;
	SetAmount(ResourceType, static_cast<int32>(FMath::Clamp<int64>(Sum, 0, MAX_int32)));
}

void FEWResourceInventory::AddResources(const TArray<FEWResourceAmount>& Amounts)
{
	for (const FEWResourceAmount& ResourceAmount : Amounts)
	{
		AddResource(ResourceAmount.ResourceType, ResourceAmount.Amount);
	}
}

bool FEWResourceInventory::HasResource(EEWResourceType ResourceType, int32 Amount) const
{
	return GetAmount(ResourceType) >= FMath::Max(0, Amount);
}

namespace
{
	bool BuildPayment(const FEWResourceInventory& Inventory, const TArray<FEWResourceCost>& Costs,
		TMap<EEWResourceType, int32>& Totals)
	{
		for (const FEWResourceCost& Cost : Costs)
		{
			if (Cost.Amount < 0) return false;
			if (Cost.Amount == 0) continue;
			int32& Total = Totals.FindOrAdd(Cost.ResourceType);
			if (Inventory.GetAmount(Cost.ResourceType) - Total < Cost.Amount) return false;
			Total += Cost.Amount;
		}
		return true;
	}
}

bool FEWResourceInventory::CanAfford(const TArray<FEWResourceCost>& Costs) const
{
	TMap<EEWResourceType, int32> Totals;
	return BuildPayment(*this, Costs, Totals);
}

// EW: DP-PAY
bool FEWResourceInventory::TrySpend(const TArray<FEWResourceCost>& Costs)
{
	TMap<EEWResourceType, int32> Totals;
	if (!BuildPayment(*this, Costs, Totals)) return false;
	for (const auto& Cost : Totals)
	{
		AddResource(Cost.Key, -Cost.Value);
	}
	return true;
}

void FEWResourceInventory::Compact()
{
	TMap<EEWResourceType, int32> Seen;
	for (int32 Index = 0; Index < Resources.Num();)
	{
		const FEWResourceAmount Row = Resources[Index];
		if (Row.IsPositive())
		{
			if (const int32* First = Seen.Find(Row.ResourceType))
			{
				int32& Balance = Resources[*First].Amount;
				Balance += FMath::Min(MAX_int32 - Balance, Row.Amount);
			}
			else
			{
				Seen.Add(Row.ResourceType, Index++);
				continue;
			}
		}
		Resources.RemoveAtSwap(Index, 1, EAllowShrinking::No);
	}
}
