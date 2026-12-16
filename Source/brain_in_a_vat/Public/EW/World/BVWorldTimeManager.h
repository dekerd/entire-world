#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BVWorldTimeManager.generated.h"

UENUM(BlueprintType)
enum class EBVDayNightPhase : uint8
{
	Day,
	Night
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FBVOnWorldTimeChanged, float, CurrentHour, EBVDayNightPhase, CurrentPhase);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FBVOnDayNightPhaseChanged, EBVDayNightPhase, NewPhase, float, CurrentHour);

UCLASS()
class BRAIN_IN_A_VAT_API ABVWorldTimeManager : public AActor
{
	GENERATED_BODY()

public:
	ABVWorldTimeManager();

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
	EBVDayNightPhase GetCurrentPhase() const { return CurrentPhase; }

	UFUNCTION(BlueprintPure, Category = "World Time")
	bool IsNight() const { return CurrentPhase == EBVDayNightPhase::Night; }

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
	static EBVDayNightPhase GetPhaseForDayAlpha(float DayAlpha);

	UPROPERTY(BlueprintAssignable, Category = "World Time|Events")
	FBVOnWorldTimeChanged OnWorldTimeChanged;

	UPROPERTY(BlueprintAssignable, Category = "World Time|Events")
	FBVOnDayNightPhaseChanged OnDayNightPhaseChanged;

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
	EBVDayNightPhase CurrentPhase = EBVDayNightPhase::Day;

private:
	void InitializeTime();
	void AdvanceTime(float DeltaTime);
	void UpdatePhase(bool bBroadcast);
	void BroadcastTimeChanged();

	static float SmoothStep(float Alpha);
};
