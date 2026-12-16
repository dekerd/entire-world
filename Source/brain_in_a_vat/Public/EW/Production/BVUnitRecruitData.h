#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "EW/Run/BVRunDataTypes.h"
#include "BVUnitRecruitData.generated.h"

class ABVUnitBase;
class UBVUnitData;

UCLASS(BlueprintType)
class BRAIN_IN_A_VAT_API UBVUnitRecruitData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recruit")
	FName RecruitId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recruit")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recruit")
	FName FactionId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recruit")
	TSubclassOf<ABVUnitBase> UnitClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recruit")
	TObjectPtr<UBVUnitData> UnitData;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recruit")
	EBVUnitTier Tier = EBVUnitTier::Tier1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recruit", meta = (Bitmask, BitmaskEnum = "/Script/brain_in_a_vat.EBVUnitAttribute"))
	int32 AttributeMask = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recruit", meta = (ClampMin = "1"))
	int32 UnitsPerProduction = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recruit")
	TArray<FBVResourceCost> RecruitCosts;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Production", meta = (ClampMin = "0.1"))
	float BaseProductionCooldown = 60.0f;

	UFUNCTION(BlueprintPure, Category = "BV|Recruit")
	FBVUnitStack MakeUnitStack(int32 CountOverride = -1) const;
};
