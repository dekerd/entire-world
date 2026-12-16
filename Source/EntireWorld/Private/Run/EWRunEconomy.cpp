#include "EW/Run/EWRunStateSubsystem.h"

void UEWRunStateSubsystem::InitializeGold(int32 InitialAmount)
{
	if (!bGoldInitialized)
	{
		SetResourceAmount(EEWResourceType::Gold, InitialAmount);
	}
}

void UEWRunStateSubsystem::PublishGold(int32 Previous)
{
	const int32 Gold = GetResourceAmount(EEWResourceType::Gold);
	if (Previous != Gold) GoldChanged.Broadcast(Gold);
}

void UEWRunStateSubsystem::SetResourceInventory(const FEWResourceInventory& NewResourceInventory)
{
	const int32 OldGold = GetResourceAmount(EEWResourceType::Gold);
	ResourceInventory = NewResourceInventory;
	ResourceInventory.Compact();
	bGoldInitialized = true;
	PublishGold(OldGold);
}

int32 UEWRunStateSubsystem::GetResourceAmount(EEWResourceType ResourceType) const
{
	return ResourceInventory.GetAmount(ResourceType);
}

void UEWRunStateSubsystem::SetResourceAmount(EEWResourceType ResourceType, int32 Amount)
{
	const int32 OldGold = GetResourceAmount(EEWResourceType::Gold);
	ResourceInventory.SetAmount(ResourceType, Amount);
	bGoldInitialized |= ResourceType == EEWResourceType::Gold;
	PublishGold(OldGold);
}

void UEWRunStateSubsystem::AddResource(EEWResourceType ResourceType, int32 Amount)
{
	const int32 OldGold = GetResourceAmount(EEWResourceType::Gold);
	ResourceInventory.AddResource(ResourceType, Amount);
	bGoldInitialized |= ResourceType == EEWResourceType::Gold;
	PublishGold(OldGold);
}

bool UEWRunStateSubsystem::CanAffordResources(const TArray<FEWResourceCost>& Costs) const
{
	return ResourceInventory.CanAfford(Costs);
}

// EW: DP-PAY
bool UEWRunStateSubsystem::TrySpendResources(const TArray<FEWResourceCost>& Costs)
{
	const int32 OldGold = GetResourceAmount(EEWResourceType::Gold);
	if (!ResourceInventory.TrySpend(Costs)) return false;
	PublishGold(OldGold);
	return true;
}

// EW: DP-PAY
bool UEWRunStateSubsystem::TryPurchase(int32 GoldCost, TFunctionRef<bool()> Deliver)
{
	FEWResourceCost Cost;
	Cost.ResourceType = EEWResourceType::Gold;
	Cost.Amount = GoldCost;
	const int32 Previous = GetResourceAmount(Cost.ResourceType);
	return Purchase.Commit(
		[&] { return ResourceInventory.TrySpend({Cost}); },
		Deliver,
		[&] { ResourceInventory.AddResource(Cost.ResourceType, GoldCost); },
		[&] { PublishGold(Previous); });
}
