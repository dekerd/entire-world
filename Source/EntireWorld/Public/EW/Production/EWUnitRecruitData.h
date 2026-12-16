#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "EW/Run/EWRunDataTypes.h"
#include "EWUnitRecruitData.generated.h"

class AEWUnitBase;
class UEWUnitData;

UCLASS(BlueprintType)
class ENTIREWORLD_API UEWUnitRecruitData : public UPrimaryDataAsset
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
	TSubclassOf<AEWUnitBase> UnitClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recruit")
	TObjectPtr<UEWUnitData> UnitData;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recruit")
	EEWUnitTier Tier = EEWUnitTier::Tier1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recruit", meta = (Bitmask, BitmaskEnum = "/Script/EntireWorld.EEWUnitAttribute"))
	int32 AttributeMask = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recruit", meta = (ClampMin = "1"))
	int32 UnitsPerProduction = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recruit")
	TArray<FEWResourceCost> RecruitCosts;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Production", meta = (ClampMin = "0.1"))
	float BaseProductionCooldown = 60.0f;

	UFUNCTION(BlueprintPure, Category = "EW|Recruit")
	FEWUnitStack MakeUnitStack(int32 CountOverride = -1) const;
};
