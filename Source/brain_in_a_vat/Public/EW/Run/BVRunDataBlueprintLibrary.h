#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "EW/Run/BVRunDataTypes.h"
#include "BVRunDataBlueprintLibrary.generated.h"

UCLASS()
class BRAIN_IN_A_VAT_API UBVRunDataBlueprintLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "BV|Run Data|Resources")
	static int32 GetResourceAmount(const FBVResourceInventory& Inventory, EBVResourceType ResourceType);

	UFUNCTION(BlueprintCallable, Category = "BV|Run Data|Resources")
	static void SetResourceAmount(UPARAM(ref) FBVResourceInventory& Inventory, EBVResourceType ResourceType, int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "BV|Run Data|Resources")
	static void AddResource(UPARAM(ref) FBVResourceInventory& Inventory, EBVResourceType ResourceType, int32 Amount);

	UFUNCTION(BlueprintPure, Category = "BV|Run Data|Resources")
	static bool CanAffordResources(const FBVResourceInventory& Inventory, const TArray<FBVResourceCost>& Costs);

	UFUNCTION(BlueprintCallable, Category = "BV|Run Data|Resources")
	static bool TrySpendResources(UPARAM(ref) FBVResourceInventory& Inventory, const TArray<FBVResourceCost>& Costs);

	UFUNCTION(BlueprintCallable, Category = "BV|Run Data|Army")
	static int32 AddUnitStack(UPARAM(ref) FBVArmyRoster& ArmyRoster, const FBVUnitStack& UnitStack);

	UFUNCTION(BlueprintCallable, Category = "BV|Run Data|Army")
	static bool RemoveUnitStack(UPARAM(ref) FBVArmyRoster& ArmyRoster, const FBVUnitStack& UnitStack);

	UFUNCTION(BlueprintPure, Category = "BV|Run Data|Army")
	static int32 GetTotalUnitCount(const FBVArmyRoster& ArmyRoster);

	UFUNCTION(BlueprintPure, Category = "BV|Run Data|Army")
	static bool IsValidUnitStack(const FBVUnitStack& UnitStack);

	UFUNCTION(BlueprintPure, Category = "BV|Run Data|Army")
	static bool UnitStackHasAttribute(const FBVUnitStack& UnitStack, EBVUnitAttribute Attribute);

	UFUNCTION(BlueprintPure, Category = "BV|Run Data|Army")
	static int32 MakeUnitAttributeMask(const TArray<EBVUnitAttribute>& Attributes);
};
