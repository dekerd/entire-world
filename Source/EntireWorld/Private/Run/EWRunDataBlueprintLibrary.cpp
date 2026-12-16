#include "EW/Run/EWRunDataBlueprintLibrary.h"

int32 UEWRunDataBlueprintLibrary::GetResourceAmount(const FEWResourceInventory& Inventory, EEWResourceType ResourceType)
{
	return Inventory.GetAmount(ResourceType);
}

void UEWRunDataBlueprintLibrary::SetResourceAmount(FEWResourceInventory& Inventory, EEWResourceType ResourceType, int32 Amount)
{
	Inventory.SetAmount(ResourceType, Amount);
}

void UEWRunDataBlueprintLibrary::AddResource(FEWResourceInventory& Inventory, EEWResourceType ResourceType, int32 Amount)
{
	Inventory.AddResource(ResourceType, Amount);
}

bool UEWRunDataBlueprintLibrary::CanAffordResources(const FEWResourceInventory& Inventory, const TArray<FEWResourceCost>& Costs)
{
	return Inventory.CanAfford(Costs);
}

bool UEWRunDataBlueprintLibrary::TrySpendResources(FEWResourceInventory& Inventory, const TArray<FEWResourceCost>& Costs)
{
	return Inventory.TrySpend(Costs);
}

int32 UEWRunDataBlueprintLibrary::AddUnitStack(FEWArmyRoster& ArmyRoster, const FEWUnitStack& UnitStack)
{
	return ArmyRoster.AddStack(UnitStack);
}

bool UEWRunDataBlueprintLibrary::RemoveUnitStack(FEWArmyRoster& ArmyRoster, const FEWUnitStack& UnitStack)
{
	return ArmyRoster.RemoveStack(UnitStack);
}

int32 UEWRunDataBlueprintLibrary::GetTotalUnitCount(const FEWArmyRoster& ArmyRoster)
{
	return ArmyRoster.GetTotalUnitCount();
}

bool UEWRunDataBlueprintLibrary::IsValidUnitStack(const FEWUnitStack& UnitStack)
{
	return UnitStack.IsValidStack();
}

bool UEWRunDataBlueprintLibrary::UnitStackHasAttribute(const FEWUnitStack& UnitStack, EEWUnitAttribute Attribute)
{
	return UnitStack.HasAttribute(Attribute);
}

int32 UEWRunDataBlueprintLibrary::MakeUnitAttributeMask(const TArray<EEWUnitAttribute>& Attributes)
{
	int32 AttributeMask = 0;
	for (const EEWUnitAttribute Attribute : Attributes)
	{
		AttributeMask |= static_cast<int32>(Attribute);
	}

	return AttributeMask;
}
