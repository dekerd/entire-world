#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "EW/Run/BVRunDataTypes.h"
#include "BVResourceSiteData.generated.h"

class UBVEncounterData;
class UTexture2D;

UCLASS(BlueprintType)
class BRAIN_IN_A_VAT_API UBVResourceSiteData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource Site", AssetRegistrySearchable)
	FName SiteId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource Site")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource Site", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource Site")
	TObjectPtr<UTexture2D> Icon;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward")
	EBVResourceType ResourceType = EBVResourceType::Gold;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward", meta = (ClampMin = "0"))
	int32 YieldAmount = 100;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward")
	bool bOneShot = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guard")
	TObjectPtr<UBVEncounterData> GuardEncounterData;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Initial State")
	bool bInitiallyCollected = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Initial State")
	bool bInitiallyGuardCleared = false;
};
