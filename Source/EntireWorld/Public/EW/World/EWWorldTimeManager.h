#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EWWorldTimeManager.generated.h"

UENUM(BlueprintType)
enum class EEWDayNightPhase : uint8
{
	Day,
	Night
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FEWOnWorldTimeChanged, float, CurrentHour, EEWDayNightPhase, CurrentPhase);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FEWOnDayNightPhaseChanged, EEWDayNightPhase, NewPhase, float, CurrentHour);

UCLASS()
class ENTIREWORLD_API AEWWorldTimeManager : public AActor
{
	GENERATED_BODY()

public:
	AEWWorldTimeManager();

	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "World Time")
	void SetTimeOfDay(float NewHour);

	UFUNCTION(BlueprintCallable, Category = "World Time")
	void SetTimeRunning(bool bInRunning);

	UFUNCTION(BlueprintCallable, Category = "World Time")
	void SetTimeScale(float NewTimeScale);

	UFUNCTION(BlueprintPure, Category = "World Time")
	float GetCurrentHour() const { return CurrentHour; }

	UFUNCTION(BlueprintPure, Category = "World Time")
	float GetNormalizedTimeOfDay() const;

	UFUNCTION(BlueprintPure, Category = "World Time")
	float GetDayAlpha() const;

	UFUNCTION(BlueprintPure, Category = "World Time")
	EEWDayNightPhase GetCurrentPhase() const { return CurrentPhase; }

	UFUNCTION(BlueprintPure, Category = "World Time")
	bool IsNight() const { return CurrentPhase == EEWDayNightPhase::Night; }

	UFUNCTION(BlueprintPure, Category = "World Time")
	FText GetFormattedTimeText() const;

	UFUNCTION(BlueprintPure, Category = "World Time")
	FText GetFormattedExactTimeText() const;

	UFUNCTION(BlueprintPure, Category = "World Time")
	FText GetFormattedPhaseText() const;

	UFUNCTION(BlueprintPure, Category = "World Time")
	static float NormalizeHour(float Hour);

	UFUNCTION(BlueprintPure, Category = "World Time")
	static float CalculateDayAlphaForTime(float Hour, float DayStartHour, float NightStartHour, float TransitionHours);

	UFUNCTION(BlueprintPure, Category = "World Time")
	static EEWDayNightPhase GetPhaseForDayAlpha(float DayAlpha);

	UPROPERTY(BlueprintAssignable, Category = "World Time|Events")
	FEWOnWorldTimeChanged OnWorldTimeChanged;

	UPROPERTY(BlueprintAssignable, Category = "World Time|Events")
	FEWOnDayNightPhaseChanged OnDayNightPhaseChanged;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World Time", meta = (ClampMin = "1.0"))
	float FullDayLengthSeconds = 720.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World Time", meta = (ClampMin = "0.0", ClampMax = "24.0"))
	float StartingHour = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World Time")
	float TimeScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World Time")
	bool bRunTime = true;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "World Time")
	float CurrentHour = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World Time|Phase", meta = (ClampMin = "0.0", ClampMax = "24.0"))
	float DayStartHour = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World Time|Phase", meta = (ClampMin = "0.0", ClampMax = "24.0"))
	float NightStartHour = 18.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World Time|Phase", meta = (ClampMin = "0.01", ClampMax = "12.0"))
	float DawnDuskTransitionHours = 1.0f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "World Time|Phase")
	EEWDayNightPhase CurrentPhase = EEWDayNightPhase::Day;

private:
	void InitializeTime();
	void AdvanceTime(float DeltaTime);
	void UpdatePhase(bool bBroadcast);
	void BroadcastTimeChanged();

	static float SmoothStep(float Alpha);
};
