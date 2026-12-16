#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "EW/Run/BVRunDataTypes.h"
#include "BVEncounterData.generated.h"

class UBVItemData;

UCLASS(BlueprintType)
class BRAIN_IN_A_VAT_API UBVEncounterData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter")
	FName EncounterId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter")
	FName BattleMapName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter")
	bool bReturnToWorldMapAfterBattle = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter|Enemy")
	FBVArmyRoster EnemyArmy;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter|Rewards")
	FBVResourceInventory RewardResources;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter|Rewards")
	TArray<TObjectPtr<UBVItemData>> RewardItems;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter|Wave")
	int32 WaveIndex = 0;
};
