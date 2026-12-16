#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EW/World/BVWorldTimeManager.h"
#include "BVDayNightCycle.generated.h"

class ADirectionalLight;
class ASkyLight;

UCLASS()
class BRAIN_IN_A_VAT_API ABVDayNightCycle : public AActor
{
	GENERATED_BODY()

public:
	ABVDayNightCycle();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(BlueprintCallable, Category = "Day Night|References")
	void SetWorldTimeManager(ABVWorldTimeManager* InWorldTimeManager);

	UFUNCTION(BlueprintPure, Category = "Day Night|References")
	ABVWorldTimeManager* GetWorldTimeManager() const { return WorldTimeManager; }

	UFUNCTION(BlueprintCallable, Category = "Day Night|Time")
	void SetTimeOfDay(float NewHour);

	UFUNCTION(BlueprintCallable, Category = "Day Night|Time")
	void SetCycleRunning(bool bInRunning);

	UFUNCTION(CallInEditor, Category = "Day Night|Editor")
	void PreviewConfiguredLighting();

	UFUNCTION(CallInEditor, Category = "Day Night|Editor")
	void RestoreSafeDayLighting();

	UFUNCTION(BlueprintPure, Category = "Day Night|Time")
	float GetCurrentHour() const;

	UFUNCTION(BlueprintPure, Category = "Day Night|Time")
	float GetNormalizedTimeOfDay() const;

	UFUNCTION(BlueprintPure, Category = "Day Night|Phase")
	EBVDayNightPhase GetCurrentPhase() const;

	UFUNCTION(BlueprintPure, Category = "Day Night|Phase")
	bool IsNight() const { return GetCurrentPhase() == EBVDayNightPhase::Night; }

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|References")
	TObjectPtr<ABVWorldTimeManager> WorldTimeManager;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|References")
	bool bAutoFindWorldTimeManager = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|References")
	TObjectPtr<ADirectionalLight> SunLightActor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|References")
	TObjectPtr<ADirectionalLight> MoonLightActor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|References")
	TObjectPtr<ASkyLight> SkyLightActor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|References")
	bool bAutoFindLights = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun")
	float SunYaw = -45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun")
	float SunYawAdjustment = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun")
	float SunPitchAdjustment = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun|Arc", meta = (ClampMin = "0.0", ClampMax = "24.0"))
	float VisualSunriseHour = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun|Arc", meta = (ClampMin = "0.0", ClampMax = "24.0"))
	float VisualDawnEndHour = 7.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun|Arc", meta = (ClampMin = "0.0", ClampMax = "24.0"))
	float VisualNoonHour = 13.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun|Arc", meta = (ClampMin = "0.0", ClampMax = "24.0"))
	float VisualAfternoonHoldHour = 17.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun|Arc", meta = (ClampMin = "0.0", ClampMax = "24.0"))
	float VisualDuskStartHour = 19.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun|Arc", meta = (ClampMin = "0.0", ClampMax = "24.0"))
	float VisualSunsetHour = 21.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun|Arc")
	float SunriseSunPitch = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun|Arc")
	float NoonSunPitch = -75.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun|Arc")
	float AfternoonSunPitch = -110.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun|Arc")
	float DuskStartSunPitch = -145.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun|Arc")
	float SunsetSunPitch = -180.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun|Arc")
	bool bUseSunYawArc = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun|Arc")
	float SunriseSunYaw = 90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun|Arc")
	float NoonSunYaw = 180.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun|Arc")
	float SunsetSunYaw = 270.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun", meta = (ClampMin = "0.0"))
	float DaySunIntensity = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun", meta = (ClampMin = "0.0"))
	float NightSunIntensity = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun|Color", meta = (ClampMin = "0.0", ClampMax = "24.0"))
	float MorningColorHour = 7.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun|Color", meta = (ClampMin = "0.0", ClampMax = "24.0"))
	float NoonColorHour = 13.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun|Color", meta = (ClampMin = "0.0", ClampMax = "24.0"))
	float AfternoonColorHour = 17.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun|Color", meta = (ClampMin = "0.0", ClampMax = "24.0"))
	float EveningColorHour = 19.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun|Color")
	FLinearColor MorningSunColor = FLinearColor(0.56f, 0.70f, 1.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun|Color")
	FLinearColor NoonSunColor = FLinearColor(1.0f, 0.98f, 0.92f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun|Color")
	FLinearColor AfternoonSunColor = FLinearColor(1.0f, 0.98f, 0.90f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun|Color")
	FLinearColor EveningSunColor = FLinearColor(1.0f, 0.72f, 0.40f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sun|Color")
	FLinearColor NightSunColor = FLinearColor(0.16f, 0.22f, 0.55f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Moon")
	bool bUseSunLightAsMoonFallback = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Moon")
	float MoonYaw = 135.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Moon")
	float MoonPitch = -55.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Moon", meta = (ClampMin = "0.0"))
	float MoonLightIntensity = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Moon|Color")
	FLinearColor MoonLightColor = FLinearColor(0.28f, 0.42f, 1.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Moon")
	bool bManageForwardShadingPriority = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Moon", meta = (ClampMin = "0"))
	int32 ActiveDirectionalLightPriority = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Moon", meta = (ClampMin = "0"))
	int32 InactiveDirectionalLightPriority = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Moon", meta = (ClampMin = "0.01", ClampMax = "1.0"))
	float MoonFallbackBlendThreshold = 0.20f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sky", meta = (ClampMin = "0.0"))
	float DaySkyLightIntensity = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sky", meta = (ClampMin = "0.0"))
	float NightSkyLightIntensity = 0.14f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sky|Color")
	FLinearColor MorningSkyLightColor = FLinearColor(0.50f, 0.66f, 1.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sky|Color")
	FLinearColor NoonSkyLightColor = FLinearColor(1.0f, 1.0f, 1.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sky|Color")
	FLinearColor AfternoonSkyLightColor = FLinearColor(0.96f, 0.98f, 1.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sky|Color")
	FLinearColor EveningSkyLightColor = FLinearColor(1.0f, 0.78f, 0.48f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sky|Color")
	FLinearColor NightSkyLightColor = FLinearColor(0.08f, 0.12f, 0.28f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sky")
	bool bRecaptureSkyLight = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Sky", meta = (ClampMin = "0.1"))
	float SkyLightRecaptureInterval = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Editor", meta = (ClampMin = "0.0", ClampMax = "24.0"))
	float PreviewHour = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Editor")
	bool bApplyLightingOnConstruction = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Day Night|Editor")
	bool bPreviewLightingInEditor = false;

private:
	float SkyLightRecaptureTimer = 0.0f;

	void InitializeLighting();
	void AutoFindWorldTimeManager();
	void AutoFindLights();
	void BindToWorldTimeManager();
	void UnbindFromWorldTimeManager();
	void ApplyLighting(bool bForceSkyRecapture);
	void RecaptureSkyLight();

	float ResolveCurrentHour() const;
	float ResolveDayAlpha() const;
	float ResolveLightingAlpha(float Hour) const;
	float ResolveSunPitch(float Hour) const;
	float ResolveSunYaw(float Hour) const;
	float ResolveMoonAlpha(float LightingAlpha) const;
	FLinearColor ResolveDaySunColor(float Hour) const;
	FLinearColor ResolveDaySkyLightColor(float Hour) const;
	FLinearColor ResolveTimeOfDayColor(float Hour, const FLinearColor& MorningColor, const FLinearColor& NoonColor, const FLinearColor& AfternoonColor, const FLinearColor& EveningColor) const;

	static float SmoothStep(float Alpha);

	UFUNCTION()
	void HandleWorldTimeChanged(float CurrentHour, EBVDayNightPhase CurrentPhase);
};
