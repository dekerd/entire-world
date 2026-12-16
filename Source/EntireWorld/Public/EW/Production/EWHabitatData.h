#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "EW/Run/EWRunDataTypes.h"
#include "EWHabitatData.generated.h"

class UEWUnitRecruitData;
class UTexture2D;

UCLASS(BlueprintType)
class ENTIREWORLD_API UEWHabitatData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Habitat", AssetRegistrySearchable)
	FName HabitatId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Habitat")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Habitat", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Habitat")
	TObjectPtr<UTexture2D> Icon;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ownership", AssetRegistrySearchable)
	FName RegionId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ownership", AssetRegistrySearchable)
	FName FactionId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recruit")
	TObjectPtr<UEWUnitRecruitData> RecruitData;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Population", meta = (ClampMin = "1"))
	int32 InitialPopulation = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Population", meta = (ClampMin = "1"))
	int32 MaxPopulation = 10;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Population")
	TArray<FEWResourceCost> PopulationGrowthCosts;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Production")
	bool bProductionEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Production", meta = (ClampMin = "0.0"))
	float PopulationCooldownReductionPerPerson = 0.05f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Production", meta = (ClampMin = "0"))
	int32 InitialStoredUnitCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Production", meta = (ClampMin = "0.0"))
	float InitialProductionProgress = 0.0f;
};
