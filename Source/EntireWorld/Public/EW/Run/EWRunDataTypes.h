#pragma once

#include "CoreMinimal.h"
#include "EWRunDataTypes.generated.h"

class UEWUnitData;
class AEWUnitBase;

UENUM(BlueprintType)
enum class EEWResourceType : uint8
{
	Gold UMETA(DisplayName = "Gold"),
	Food UMETA(DisplayName = "Food"),
	Wood UMETA(DisplayName = "Wood"),
	Stone UMETA(DisplayName = "Stone"),
	ManaStone UMETA(DisplayName = "Mana Stone"),
	FlightStone UMETA(DisplayName = "Flight Stone"),
	HolyWater UMETA(DisplayName = "Holy Water"),
	SoulStone UMETA(DisplayName = "Soul Stone"),
	Research, Miracle, Talisman, Relic
};

UENUM(BlueprintType)
enum class EEWUnitTier : uint8
{
	None = 0 UMETA(Hidden),
	Tier1 = 1 UMETA(DisplayName = "Tier 1"),
	Tier2 = 2 UMETA(DisplayName = "Tier 2"),
	Tier3 = 3 UMETA(DisplayName = "Tier 3")
};

UENUM(BlueprintType, meta = (Bitflags, UseEnumValuesAsMaskValuesInEditor = "true"))
enum class EEWUnitAttribute : uint8
{
	None = 0 UMETA(Hidden),
	Faith = 1 UMETA(DisplayName = "Faith"),
	Magic = 2 UMETA(DisplayName = "Magic"),
	Shamanism = 4 UMETA(DisplayName = "Shamanism"),
	Ancient = 8 UMETA(DisplayName = "Ancient")
};

ENUM_CLASS_FLAGS(EEWUnitAttribute);

USTRUCT(BlueprintType)
struct ENTIREWORLD_API FEWResourceAmount
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource")
	EEWResourceType ResourceType = EEWResourceType::Gold;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource", meta = (ClampMin = "0"))
	int32 Amount = 0;

	bool IsPositive() const;
};

USTRUCT(BlueprintType)
struct ENTIREWORLD_API FEWResourceCost
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cost")
	EEWResourceType ResourceType = EEWResourceType::Gold;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cost", meta = (ClampMin = "0"))
	int32 Amount = 0;

	bool IsValidCost() const;
};

USTRUCT(BlueprintType)
struct ENTIREWORLD_API FEWResourceInventory
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resources")
	TArray<FEWResourceAmount> Resources;

	int32 GetAmount(EEWResourceType ResourceType) const;
	void SetAmount(EEWResourceType ResourceType, int32 Amount);
	void AddResource(EEWResourceType ResourceType, int32 Amount);
	void AddResources(const TArray<FEWResourceAmount>& Amounts);
	bool HasResource(EEWResourceType ResourceType, int32 Amount) const;
	bool CanAfford(const TArray<FEWResourceCost>& Costs) const;
	bool TrySpend(const TArray<FEWResourceCost>& Costs);
	void Compact();

private:
	int32 FindResourceIndex(EEWResourceType ResourceType) const;
};

USTRUCT(BlueprintType)
struct ENTIREWORLD_API FEWUnitStack
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unit")
	TSubclassOf<AEWUnitBase> UnitClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unit")
	TObjectPtr<UEWUnitData> UnitData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unit", meta = (ClampMin = "0"))
	int32 Count = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unit")
	EEWUnitTier Tier = EEWUnitTier::Tier1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unit", meta = (Bitmask, BitmaskEnum = "/Script/EntireWorld.EEWUnitAttribute"))
	int32 AttributeMask = 0;

	bool IsValidStack() const;
	bool HasSameIdentity(const FEWUnitStack& Other) const;
	bool HasAttribute(EEWUnitAttribute Attribute) const;
	void AddCount(int32 DeltaCount);
	bool RemoveCount(int32 DeltaCount);
};

USTRUCT(BlueprintType)
struct ENTIREWORLD_API FEWArmyRoster
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Army")
	TArray<FEWUnitStack> UnitStacks;

	int32 AddStack(const FEWUnitStack& Stack);
	bool RemoveStack(const FEWUnitStack& Stack);
	int32 GetTotalUnitCount() const;
	int32 FindStackIndex(const FEWUnitStack& Stack) const;
	void Compact();
	void ApplyLosses(const FEWArmyRoster& Losses);
	void Clear();
};
