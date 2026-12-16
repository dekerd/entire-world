#pragma once

#include "CoreMinimal.h"
#include "BVRunDataTypes.generated.h"

class UBVUnitData;
class ABVUnitBase;

UENUM(BlueprintType)
enum class EBVResourceType : uint8
{
	Gold UMETA(DisplayName = "Gold"),
	Food UMETA(DisplayName = "Food"),
	Wood UMETA(DisplayName = "Wood"),
	Stone UMETA(DisplayName = "Stone"),
	ManaStone UMETA(DisplayName = "Mana Stone"),
	FlightStone UMETA(DisplayName = "Flight Stone"),
	HolyWater UMETA(DisplayName = "Holy Water"),
	SoulStone UMETA(DisplayName = "Soul Stone")
};

UENUM(BlueprintType)
enum class EBVUnitTier : uint8
{
	None = 0 UMETA(Hidden),
	Tier1 = 1 UMETA(DisplayName = "Tier 1"),
	Tier2 = 2 UMETA(DisplayName = "Tier 2"),
	Tier3 = 3 UMETA(DisplayName = "Tier 3")
};

UENUM(BlueprintType, meta = (Bitflags, UseEnumValuesAsMaskValuesInEditor = "true"))
enum class EBVUnitAttribute : uint8
{
	None = 0 UMETA(Hidden),
	Faith = 1 UMETA(DisplayName = "Faith"),
	Magic = 2 UMETA(DisplayName = "Magic"),
	Shamanism = 4 UMETA(DisplayName = "Shamanism"),
	Ancient = 8 UMETA(DisplayName = "Ancient")
};

ENUM_CLASS_FLAGS(EBVUnitAttribute);

USTRUCT(BlueprintType)
struct BRAIN_IN_A_VAT_API FBVResourceAmount
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource")
	EBVResourceType ResourceType = EBVResourceType::Gold;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource", meta = (ClampMin = "0"))
	int32 Amount = 0;

	bool IsPositive() const;
};

USTRUCT(BlueprintType)
struct BRAIN_IN_A_VAT_API FBVResourceCost
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cost")
	EBVResourceType ResourceType = EBVResourceType::Gold;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cost", meta = (ClampMin = "0"))
	int32 Amount = 0;

	bool IsValidCost() const;
};

USTRUCT(BlueprintType)
struct BRAIN_IN_A_VAT_API FBVResourceInventory
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resources")
	TArray<FBVResourceAmount> Resources;

	int32 GetAmount(EBVResourceType ResourceType) const;
	void SetAmount(EBVResourceType ResourceType, int32 Amount);
	void AddResource(EBVResourceType ResourceType, int32 Amount);
	void AddResources(const TArray<FBVResourceAmount>& Amounts);
	bool HasResource(EBVResourceType ResourceType, int32 Amount) const;
	bool CanAfford(const TArray<FBVResourceCost>& Costs) const;
	bool TrySpend(const TArray<FBVResourceCost>& Costs);
	void Compact();

private:
	int32 FindResourceIndex(EBVResourceType ResourceType) const;
};

USTRUCT(BlueprintType)
struct BRAIN_IN_A_VAT_API FBVUnitStack
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unit")
	TSubclassOf<ABVUnitBase> UnitClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unit")
	TObjectPtr<UBVUnitData> UnitData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unit", meta = (ClampMin = "0"))
	int32 Count = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unit")
	EBVUnitTier Tier = EBVUnitTier::Tier1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unit", meta = (Bitmask, BitmaskEnum = "/Script/brain_in_a_vat.EBVUnitAttribute"))
	int32 AttributeMask = 0;

	bool IsValidStack() const;
	bool HasSameIdentity(const FBVUnitStack& Other) const;
	bool HasAttribute(EBVUnitAttribute Attribute) const;
	void AddCount(int32 DeltaCount);
	bool RemoveCount(int32 DeltaCount);
};

USTRUCT(BlueprintType)
struct BRAIN_IN_A_VAT_API FBVArmyRoster
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Army")
	TArray<FBVUnitStack> UnitStacks;

	int32 AddStack(const FBVUnitStack& Stack);
	bool RemoveStack(const FBVUnitStack& Stack);
	int32 GetTotalUnitCount() const;
	int32 FindStackIndex(const FBVUnitStack& Stack) const;
	void Compact();
	void ApplyLosses(const FBVArmyRoster& Losses);
	void Clear();
};
