#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EWWaveScheduleManager.generated.h"

class UEWEncounterData;

UCLASS(Blueprintable)
class ENTIREWORLD_API AEWWaveScheduleManager : public AActor
{
	GENERATED_BODY()

public:
	AEWWaveScheduleManager();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

public:
	UFUNCTION(BlueprintCallable, Category = "EW|Wave Schedule")
	void StartSchedule();

	UFUNCTION(BlueprintCallable, Category = "EW|Wave Schedule")
	void StopSchedule();

	UFUNCTION(BlueprintCallable, Category = "EW|Wave Schedule")
	bool TriggerCurrentWave();

	UFUNCTION(BlueprintPure, Category = "EW|Wave Schedule")
	UEWEncounterData* GetEncounterForWave(int32 WaveIndex) const;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave Schedule")
	bool bAutoStart = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave Schedule")
	bool bResetCountdownOnBeginPlay = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave Schedule")
	TArray<TObjectPtr<UEWEncounterData>> WaveEncounters;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wave Schedule")
	bool bScheduleRunning = false;
};
