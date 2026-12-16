#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "EWBattleTransitionSubsystem.generated.h"

class UEWEncounterData;

UCLASS(BlueprintType)
class ENTIREWORLD_API UEWBattleTransitionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "EW|Battle Transition")
	bool StartBattleFromActor(AActor* SourceActor, UEWEncounterData* EncounterData);

	UFUNCTION(BlueprintCallable, Category = "EW|Battle Transition")
	bool StartBattle(UEWEncounterData* EncounterData, FName ReturnMapName, const FTransform& ReturnTransform);

	UFUNCTION(BlueprintCallable, Category = "EW|Battle Transition")
	bool ReturnToWorldMap();

	UFUNCTION(BlueprintCallable, Category = "EW|Battle Transition")
	void ClearPendingEncounter();

	UFUNCTION(BlueprintPure, Category = "EW|Battle Transition")
	UEWEncounterData* GetPendingEncounterData() const { return PendingEncounterData.Get(); }

	UFUNCTION(BlueprintPure, Category = "EW|Battle Transition")
	bool HasPendingEncounter() const { return PendingEncounterData.IsValid(); }

private:
	UPROPERTY(Transient)
	TWeakObjectPtr<UEWEncounterData> PendingEncounterData;

	FName ResolveCurrentMapName() const;
};
