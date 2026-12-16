#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "EW/Run/EWRunDataTypes.h"
#include "EWRunDataBlueprintLibrary.generated.h"

UCLASS()
class ENTIREWORLD_API UEWRunDataBlueprintLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "EW|Run Data|Resources")
	static int32 GetResourceAmount(const FEWResourceInventory& Inventory, EEWResourceType ResourceType);

	UFUNCTION(BlueprintCallable, Category = "EW|Run Data|Resources")
	static void SetResourceAmount(UPARAM(ref) FEWResourceInventory& Inventory, EEWResourceType ResourceType, int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "EW|Run Data|Resources")
	static void AddResource(UPARAM(ref) FEWResourceInventory& Inventory, EEWResourceType ResourceType, int32 Amount);

	UFUNCTION(BlueprintPure, Category = "EW|Run Data|Resources")
	static bool CanAffordResources(const FEWResourceInventory& Inventory, const TArray<FEWResourceCost>& Costs);

	UFUNCTION(BlueprintCallable, Category = "EW|Run Data|Resources")
	static bool TrySpendResources(UPARAM(ref) FEWResourceInventory& Inventory, const TArray<FEWResourceCost>& Costs);

	UFUNCTION(BlueprintCallable, Category = "EW|Run Data|Army")
	static int32 AddUnitStack(UPARAM(ref) FEWArmyRoster& ArmyRoster, const FEWUnitStack& UnitStack);

	UFUNCTION(BlueprintCallable, Category = "EW|Run Data|Army")
	static bool RemoveUnitStack(UPARAM(ref) FEWArmyRoster& ArmyRoster, const FEWUnitStack& UnitStack);

	UFUNCTION(BlueprintPure, Category = "EW|Run Data|Army")
	static int32 GetTotalUnitCount(const FEWArmyRoster& ArmyRoster);

	UFUNCTION(BlueprintPure, Category = "EW|Run Data|Army")
	static bool IsValidUnitStack(const FEWUnitStack& UnitStack);

	UFUNCTION(BlueprintPure, Category = "EW|Run Data|Army")
	static bool UnitStackHasAttribute(const FEWUnitStack& UnitStack, EEWUnitAttribute Attribute);

	UFUNCTION(BlueprintPure, Category = "EW|Run Data|Army")
	static int32 MakeUnitAttributeMask(const TArray<EEWUnitAttribute>& Attributes);
};
