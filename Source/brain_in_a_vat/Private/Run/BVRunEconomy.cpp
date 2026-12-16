#include "EW/Run/BVRunStateSubsystem.h"

void UBVRunStateSubsystem::InitializeGold(int32 InitialAmount)
{
	if (!bGoldInitialized)
	{
		SetResourceAmount(EBVResourceType::Gold, InitialAmount);
	}
}

void UBVRunStateSubsystem::PublishGold(int32 Previous)
{
	const int32 Gold = GetResourceAmount(EBVResourceType::Gold);
	if (Previous != Gold) GoldChanged.Broadcast(Gold);
}

void UBVRunStateSubsystem::SetResourceInventory(const FBVResourceInventory& NewResourceInventory)
{
	const int32 OldGold = GetResourceAmount(EBVResourceType::Gold);
	ResourceInventory = NewResourceInventory;
	ResourceInventory.Compact();
	bGoldInitialized = true;
	PublishGold(OldGold);
}

int32 UBVRunStateSubsystem::GetResourceAmount(EBVResourceType ResourceType) const
{
	return ResourceInventory.GetAmount(ResourceType);
}

void UBVRunStateSubsystem::SetResourceAmount(EBVResourceType ResourceType, int32 Amount)
{
	const int32 OldGold = GetResourceAmount(EBVResourceType::Gold);
	ResourceInventory.SetAmount(ResourceType, Amount);
	bGoldInitialized |= ResourceType == EBVResourceType::Gold;
	PublishGold(OldGold);
}

void UBVRunStateSubsystem::AddResource(EBVResourceType ResourceType, int32 Amount)
{
	const int32 OldGold = GetResourceAmount(EBVResourceType::Gold);
	ResourceInventory.AddResource(ResourceType, Amount);
	bGoldInitialized |= ResourceType == EBVResourceType::Gold;
	PublishGold(OldGold);
}

bool UBVRunStateSubsystem::CanAffordResources(const TArray<FBVResourceCost>& Costs) const
{
	return ResourceInventory.CanAfford(Costs);
}

bool UBVRunStateSubsystem::TrySpendResources(const TArray<FBVResourceCost>& Costs)
{
	const int32 OldGold = GetResourceAmount(EBVResourceType::Gold);
	if (!ResourceInventory.TrySpend(Costs)) return false;
	PublishGold(OldGold);
	return true;
}

bool UBVRunStateSubsystem::TryPurchase(int32 GoldCost, TFunctionRef<bool()> Deliver)
{
	if (bPurchaseActive) return false;
	TGuardValue<bool> Guard(bPurchaseActive, true);
	FBVResourceCost Cost;
	Cost.ResourceType = EBVResourceType::Gold;
	Cost.Amount = GoldCost;
	const int32 Previous = GetResourceAmount(Cost.ResourceType);
	if (!ResourceInventory.TrySpend({Cost})) return false;
	if (!Deliver())
	{
		ResourceInventory.AddResource(Cost.ResourceType, GoldCost);
		return false;
	}
	PublishGold(Previous);
	return true;
}
