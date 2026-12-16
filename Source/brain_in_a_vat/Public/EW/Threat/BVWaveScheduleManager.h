#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BVWaveScheduleManager.generated.h"

class UBVEncounterData;

UCLASS(Blueprintable)
class BRAIN_IN_A_VAT_API ABVWaveScheduleManager : public AActor
{
	GENERATED_BODY()

public:
	ABVWaveScheduleManager();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

public:
	UFUNCTION(BlueprintCallable, Category = "BV|Wave Schedule")
	void StartSchedule();

	UFUNCTION(BlueprintCallable, Category = "BV|Wave Schedule")
	void StopSchedule();

	UFUNCTION(BlueprintCallable, Category = "BV|Wave Schedule")
	bool TriggerCurrentWave();

	UFUNCTION(BlueprintPure, Category = "BV|Wave Schedule")
	UBVEncounterData* GetEncounterForWave(int32 WaveIndex) const;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave Schedule")
	bool bAutoStart = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave Schedule")
	bool bResetCountdownOnBeginPlay = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave Schedule")
	TArray<TObjectPtr<UBVEncounterData>> WaveEncounters;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wave Schedule")
	bool bScheduleRunning = false;
};
