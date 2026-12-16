#include "EW/Run/BVRunDataBlueprintLibrary.h"

int32 UBVRunDataBlueprintLibrary::GetResourceAmount(const FBVResourceInventory& Inventory, EBVResourceType ResourceType)
{
	return Inventory.GetAmount(ResourceType);
}

void UBVRunDataBlueprintLibrary::SetResourceAmount(FBVResourceInventory& Inventory, EBVResourceType ResourceType, int32 Amount)
{
	Inventory.SetAmount(ResourceType, Amount);
}

void UBVRunDataBlueprintLibrary::AddResource(FBVResourceInventory& Inventory, EBVResourceType ResourceType, int32 Amount)
{
	Inventory.AddResource(ResourceType, Amount);
}

bool UBVRunDataBlueprintLibrary::CanAffordResources(const FBVResourceInventory& Inventory, const TArray<FBVResourceCost>& Costs)
{
	return Inventory.CanAfford(Costs);
}

bool UBVRunDataBlueprintLibrary::TrySpendResources(FBVResourceInventory& Inventory, const TArray<FBVResourceCost>& Costs)
{
	return Inventory.TrySpend(Costs);
}

int32 UBVRunDataBlueprintLibrary::AddUnitStack(FBVArmyRoster& ArmyRoster, const FBVUnitStack& UnitStack)
{
	return ArmyRoster.AddStack(UnitStack);
}

bool UBVRunDataBlueprintLibrary::RemoveUnitStack(FBVArmyRoster& ArmyRoster, const FBVUnitStack& UnitStack)
{
	return ArmyRoster.RemoveStack(UnitStack);
}

int32 UBVRunDataBlueprintLibrary::GetTotalUnitCount(const FBVArmyRoster& ArmyRoster)
{
	return ArmyRoster.GetTotalUnitCount();
}

bool UBVRunDataBlueprintLibrary::IsValidUnitStack(const FBVUnitStack& UnitStack)
{
	return UnitStack.IsValidStack();
}

bool UBVRunDataBlueprintLibrary::UnitStackHasAttribute(const FBVUnitStack& UnitStack, EBVUnitAttribute Attribute)
{
	return UnitStack.HasAttribute(Attribute);
}

int32 UBVRunDataBlueprintLibrary::MakeUnitAttributeMask(const TArray<EBVUnitAttribute>& Attributes)
{
	int32 AttributeMask = 0;
	for (const EBVUnitAttribute Attribute : Attributes)
	{
		AttributeMask |= static_cast<int32>(Attribute);
	}

	return AttributeMask;
}
