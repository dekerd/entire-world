#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "EW/Run/BVRunDataTypes.h"
#include "BVHabitatData.generated.h"

class UBVUnitRecruitData;
class UTexture2D;

UCLASS(BlueprintType)
class BRAIN_IN_A_VAT_API UBVHabitatData : public UPrimaryDataAsset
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
	TObjectPtr<UBVUnitRecruitData> RecruitData;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Population", meta = (ClampMin = "1"))
	int32 InitialPopulation = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Population", meta = (ClampMin = "1"))
	int32 MaxPopulation = 10;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Population")
	TArray<FBVResourceCost> PopulationGrowthCosts;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Production")
	bool bProductionEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Production", meta = (ClampMin = "0.0"))
	float PopulationCooldownReductionPerPerson = 0.05f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Production", meta = (ClampMin = "0"))
	int32 InitialStoredUnitCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Production", meta = (ClampMin = "0.0"))
	float InitialProductionProgress = 0.0f;
};
