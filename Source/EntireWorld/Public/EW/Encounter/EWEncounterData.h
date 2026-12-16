#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "EW/Run/EWRunDataTypes.h"
#include "EWEncounterData.generated.h"

class UEWItemData;

UCLASS(BlueprintType)
class ENTIREWORLD_API UEWEncounterData : public UPrimaryDataAsset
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
	FEWArmyRoster EnemyArmy;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter|Rewards")
	FEWResourceInventory RewardResources;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter|Rewards")
	TArray<TObjectPtr<UEWItemData>> RewardItems;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter|Wave")
	int32 WaveIndex = 0;
};
