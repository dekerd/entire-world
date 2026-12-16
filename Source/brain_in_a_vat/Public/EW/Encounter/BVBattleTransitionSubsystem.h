#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BVBattleTransitionSubsystem.generated.h"

class UBVEncounterData;

UCLASS(BlueprintType)
class BRAIN_IN_A_VAT_API UBVBattleTransitionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "BV|Battle Transition")
	bool StartBattleFromActor(AActor* SourceActor, UBVEncounterData* EncounterData);

	UFUNCTION(BlueprintCallable, Category = "BV|Battle Transition")
	bool StartBattle(UBVEncounterData* EncounterData, FName ReturnMapName, const FTransform& ReturnTransform);

	UFUNCTION(BlueprintCallable, Category = "BV|Battle Transition")
	bool ReturnToWorldMap();

	UFUNCTION(BlueprintCallable, Category = "BV|Battle Transition")
	void ClearPendingEncounter();

	UFUNCTION(BlueprintPure, Category = "BV|Battle Transition")
	UBVEncounterData* GetPendingEncounterData() const { return PendingEncounterData.Get(); }

	UFUNCTION(BlueprintPure, Category = "BV|Battle Transition")
	bool HasPendingEncounter() const { return PendingEncounterData.IsValid(); }

private:
	UPROPERTY(Transient)
	TWeakObjectPtr<UBVEncounterData> PendingEncounterData;

	FName ResolveCurrentMapName() const;
};
