#include "EW/World/BVDayNightCycle.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "EngineUtils.h"

ABVDayNightCycle::ABVDayNightCycle()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ABVDayNightCycle::BeginPlay()
{
	Super::BeginPlay();

	InitializeLighting();
}

void ABVDayNightCycle::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindFromWorldTimeManager();

	Super::EndPlay(EndPlayReason);
}

void ABVDayNightCycle::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	const UWorld* World = GetWorld();
	const bool bCanApplyInCurrentWorld = World && (World->IsGameWorld() || bPreviewLightingInEditor);
	if (bApplyLightingOnConstruction && bCanApplyInCurrentWorld)
	{
		if (bAutoFindLights)
		{
			AutoFindLights();
		}
		ApplyLighting(false);
	}
}

void ABVDayNightCycle::SetWorldTimeManager(ABVWorldTimeManager* InWorldTimeManager)
{
	if (WorldTimeManager == InWorldTimeManager)
	{
		return;
	}

	UnbindFromWorldTimeManager();
	WorldTimeManager = InWorldTimeManager;
	BindToWorldTimeManager();
	ApplyLighting(true);
}

void ABVDayNightCycle::SetTimeOfDay(float NewHour)
{
	if (!WorldTimeManager && bAutoFindWorldTimeManager)
	{
		AutoFindWorldTimeManager();
		BindToWorldTimeManager();
	}

	if (WorldTimeManager)
	{
		WorldTimeManager->SetTimeOfDay(NewHour);
		return;
	}

	PreviewHour = ABVWorldTimeManager::NormalizeHour(NewHour);
	ApplyLighting(true);
}

void ABVDayNightCycle::SetCycleRunning(bool bInRunning)
{
	if (!WorldTimeManager && bAutoFindWorldTimeManager)
	{
		AutoFindWorldTimeManager();
		BindToWorldTimeManager();
	}

	if (WorldTimeManager)
	{
		WorldTimeManager->SetTimeRunning(bInRunning);
	}
}

void ABVDayNightCycle::PreviewConfiguredLighting()
{
	if (bAutoFindWorldTimeManager)
	{
		AutoFindWorldTimeManager();
		BindToWorldTimeManager();
	}

	if (bAutoFindLights)
	{
		AutoFindLights();
	}

	ApplyLighting(true);
}

void ABVDayNightCycle::RestoreSafeDayLighting()
{
	if (bAutoFindWorldTimeManager)
	{
		AutoFindWorldTimeManager();
		BindToWorldTimeManager();
	}

	if (bAutoFindLights)
	{
		AutoFindLights();
	}

	PreviewHour = 12.0f;
	if (WorldTimeManager)
	{
		WorldTimeManager->SetTimeOfDay(12.0f);
	}

	ApplyLighting(true);
}

float ABVDayNightCycle::GetCurrentHour() const
{
	return ResolveCurrentHour();
}

float ABVDayNightCycle::GetNormalizedTimeOfDay() const
{
	return ResolveCurrentHour() / 24.0f;
}

EBVDayNightPhase ABVDayNightCycle::GetCurrentPhase() const
{
	if (WorldTimeManager)
	{
		return WorldTimeManager->GetCurrentPhase();
	}

	return ABVWorldTimeManager::GetPhaseForDayAlpha(ResolveDayAlpha());
}

void ABVDayNightCycle::InitializeLighting()
{
	if (bAutoFindWorldTimeManager)
	{
		AutoFindWorldTimeManager();
	}

	if (bAutoFindLights)
	{
		AutoFindLights();
	}

	BindToWorldTimeManager();
	SkyLightRecaptureTimer = 0.0f;
	ApplyLighting(true);
}

void ABVDayNightCycle::AutoFindWorldTimeManager()
{
	if (WorldTimeManager)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (TActorIterator<ABVWorldTimeManager> It(World); It; ++It)
	{
		WorldTimeManager = *It;
		break;
	}
}

void ABVDayNightCycle::AutoFindLights()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (!SunLightActor)
	{
		for (TActorIterator<ADirectionalLight> It(World); It; ++It)
		{
			SunLightActor = *It;
			break;
		}
	}

	if (!MoonLightActor)
	{
		for (TActorIterator<ADirectionalLight> It(World); It; ++It)
		{
			ADirectionalLight* Candidate = *It;
			if (!Candidate || Candidate == SunLightActor)
			{
				continue;
			}

			const FString LightName = Candidate->GetName();
			if (Candidate->ActorHasTag(FName(TEXT("Moon"))) ||
				Candidate->ActorHasTag(FName(TEXT("MoonLight"))) ||
				LightName.Contains(TEXT("Moon"), ESearchCase::IgnoreCase))
			{
				MoonLightActor = Candidate;
				break;
			}
		}
	}

	if (!SkyLightActor)
	{
		for (TActorIterator<ASkyLight> It(World); It; ++It)
		{
			SkyLightActor = *It;
			break;
		}
	}
}

void ABVDayNightCycle::BindToWorldTimeManager()
{
	if (!WorldTimeManager)
	{
		return;
	}

	WorldTimeManager->OnWorldTimeChanged.RemoveDynamic(this, &ABVDayNightCycle::HandleWorldTimeChanged);
	WorldTimeManager->OnWorldTimeChanged.AddDynamic(this, &ABVDayNightCycle::HandleWorldTimeChanged);
}

void ABVDayNightCycle::UnbindFromWorldTimeManager()
{
	if (!WorldTimeManager)
	{
		return;
	}

	WorldTimeManager->OnWorldTimeChanged.RemoveDynamic(this, &ABVDayNightCycle::HandleWorldTimeChanged);
}

void ABVDayNightCycle::ApplyLighting(bool bForceSkyRecapture)
{
	const float CurrentHour = ResolveCurrentHour();
	const float LightingAlpha = ResolveLightingAlpha(CurrentHour);
	const float MoonAlpha = ResolveMoonAlpha(LightingAlpha);
	const FLinearColor SunColor = FMath::Lerp(NightSunColor, ResolveDaySunColor(CurrentHour), LightingAlpha);
	const FLinearColor SkyLightColor = FMath::Lerp(NightSkyLightColor, ResolveDaySkyLightColor(CurrentHour), LightingAlpha);
	const bool bHasSeparateMoonLight = MoonLightActor && MoonLightActor != SunLightActor;

	if (SunLightActor)
	{
		const bool bUseSunAsMoon = !bHasSeparateMoonLight && bUseSunLightAsMoonFallback && MoonAlpha > KINDA_SMALL_NUMBER;
		const float SunToMoonBlend = bUseSunAsMoon
			? 1.0f - SmoothStep(LightingAlpha / FMath::Max(MoonFallbackBlendThreshold, 0.01f))
			: 0.0f;
		const float SunPitch = ResolveSunPitch(CurrentHour) + SunPitchAdjustment;
		const float SunYawForHour = ResolveSunYaw(CurrentHour) + SunYawAdjustment;
		const float EffectiveSunPitch = FMath::Lerp(SunPitch, MoonPitch, SunToMoonBlend);
		const float EffectiveSunYaw = FMath::Lerp(SunYawForHour, MoonYaw, SunToMoonBlend);
		SunLightActor->SetActorRotation(FRotator(EffectiveSunPitch, EffectiveSunYaw, 0.0f));

		if (UDirectionalLightComponent* SunComponent = Cast<UDirectionalLightComponent>(SunLightActor->GetLightComponent()))
		{
			if (bManageForwardShadingPriority)
			{
				const int32 SunPriority = LightingAlpha >= MoonAlpha ? ActiveDirectionalLightPriority : InactiveDirectionalLightPriority;
				SunComponent->SetForwardShadingPriority(SunPriority);
			}

			const float SunIntensity = bUseSunAsMoon
				? (DaySunIntensity * LightingAlpha) + (MoonLightIntensity * MoonAlpha * SunToMoonBlend)
				: FMath::Lerp(NightSunIntensity, DaySunIntensity, LightingAlpha);
			const FLinearColor EffectiveSunColor = FMath::Lerp(SunColor, MoonLightColor, SunToMoonBlend);
			SunComponent->SetIntensity(SunIntensity);
			SunComponent->SetLightColor(EffectiveSunColor);
		}
	}

	if (bHasSeparateMoonLight)
	{
		MoonLightActor->SetActorRotation(FRotator(MoonPitch, MoonYaw, 0.0f));
		if (UDirectionalLightComponent* MoonComponent = Cast<UDirectionalLightComponent>(MoonLightActor->GetLightComponent()))
		{
			if (bManageForwardShadingPriority)
			{
				const int32 MoonPriority = MoonAlpha > LightingAlpha ? ActiveDirectionalLightPriority : InactiveDirectionalLightPriority;
				MoonComponent->SetForwardShadingPriority(MoonPriority);
			}

			MoonComponent->SetIntensity(MoonLightIntensity * MoonAlpha);
			MoonComponent->SetLightColor(MoonLightColor);
		}
	}

	if (SkyLightActor)
	{
		if (USkyLightComponent* SkyComponent = SkyLightActor->GetLightComponent())
		{
			SkyComponent->SetIntensity(FMath::Lerp(NightSkyLightIntensity, DaySkyLightIntensity, LightingAlpha));
			SkyComponent->SetLightColor(SkyLightColor);
		}
	}

	if (bForceSkyRecapture)
	{
		RecaptureSkyLight();
		return;
	}

	if (bRecaptureSkyLight && SkyLightActor)
	{
		SkyLightRecaptureTimer += GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.0f;
		if (SkyLightRecaptureTimer >= SkyLightRecaptureInterval)
		{
			SkyLightRecaptureTimer = 0.0f;
			RecaptureSkyLight();
		}
	}
}

void ABVDayNightCycle::RecaptureSkyLight()
{
	if (!SkyLightActor)
	{
		return;
	}

	if (USkyLightComponent* SkyComponent = SkyLightActor->GetLightComponent())
	{
		SkyComponent->RecaptureSky();
	}
}

float ABVDayNightCycle::ResolveCurrentHour() const
{
	if (WorldTimeManager)
	{
		return WorldTimeManager->GetCurrentHour();
	}

	return ABVWorldTimeManager::NormalizeHour(PreviewHour);
}

float ABVDayNightCycle::ResolveDayAlpha() const
{
	if (WorldTimeManager)
	{
		return WorldTimeManager->GetDayAlpha();
	}

	return ABVWorldTimeManager::CalculateDayAlphaForTime(PreviewHour, 6.0f, 18.0f, 1.0f);
}

float ABVDayNightCycle::ResolveLightingAlpha(float Hour) const
{
	const float H = ABVWorldTimeManager::NormalizeHour(Hour);
	const float DawnStart = ABVWorldTimeManager::NormalizeHour(VisualSunriseHour);
	const float DawnEnd = FMath::Max(ABVWorldTimeManager::NormalizeHour(VisualDawnEndHour), DawnStart + 0.01f);
	const float DuskStart = FMath::Max(ABVWorldTimeManager::NormalizeHour(VisualDuskStartHour), DawnEnd + 0.01f);
	const float DuskEnd = FMath::Max(ABVWorldTimeManager::NormalizeHour(VisualSunsetHour), DuskStart + 0.01f);

	if (H < DawnStart || H >= DuskEnd)
	{
		return 0.0f;
	}

	if (H < DawnEnd)
	{
		return SmoothStep((H - DawnStart) / FMath::Max(DawnEnd - DawnStart, 0.01f));
	}

	if (H < DuskStart)
	{
		return 1.0f;
	}

	return 1.0f - SmoothStep((H - DuskStart) / FMath::Max(DuskEnd - DuskStart, 0.01f));
}

float ABVDayNightCycle::ResolveMoonAlpha(float LightingAlpha) const
{
	return 1.0f - FMath::Clamp(LightingAlpha, 0.0f, 1.0f);
}

float ABVDayNightCycle::ResolveSunPitch(float Hour) const
{
	const float H = ABVWorldTimeManager::NormalizeHour(Hour);
	const float Sunrise = ABVWorldTimeManager::NormalizeHour(VisualSunriseHour);
	const float DawnEnd = FMath::Max(ABVWorldTimeManager::NormalizeHour(VisualDawnEndHour), Sunrise + 0.01f);
	const float Noon = FMath::Max(ABVWorldTimeManager::NormalizeHour(VisualNoonHour), DawnEnd + 0.01f);
	const float AfternoonHold = FMath::Max(ABVWorldTimeManager::NormalizeHour(VisualAfternoonHoldHour), Noon + 0.01f);
	const float DuskStart = FMath::Max(ABVWorldTimeManager::NormalizeHour(VisualDuskStartHour), AfternoonHold + 0.01f);
	const float Sunset = FMath::Max(ABVWorldTimeManager::NormalizeHour(VisualSunsetHour), DuskStart + 0.01f);

	if (H <= Sunrise)
	{
		return SunriseSunPitch;
	}

	if (H <= DawnEnd)
	{
		const float Alpha = FMath::Clamp((H - Sunrise) / FMath::Max(DawnEnd - Sunrise, 0.01f), 0.0f, 1.0f);
		return FMath::Lerp(SunriseSunPitch, (SunriseSunPitch + NoonSunPitch) * 0.5f, Alpha);
	}

	if (H <= Noon)
	{
		const float Alpha = FMath::Clamp((H - DawnEnd) / FMath::Max(Noon - DawnEnd, 0.01f), 0.0f, 1.0f);
		return FMath::Lerp((SunriseSunPitch + NoonSunPitch) * 0.5f, NoonSunPitch, Alpha);
	}

	if (H <= AfternoonHold)
	{
		const float Alpha = FMath::Clamp((H - Noon) / FMath::Max(AfternoonHold - Noon, 0.01f), 0.0f, 1.0f);
		return FMath::Lerp(NoonSunPitch, AfternoonSunPitch, Alpha);
	}

	if (H <= DuskStart)
	{
		const float Alpha = FMath::Clamp((H - AfternoonHold) / FMath::Max(DuskStart - AfternoonHold, 0.01f), 0.0f, 1.0f);
		return FMath::Lerp(AfternoonSunPitch, DuskStartSunPitch, Alpha);
	}

	if (H <= Sunset)
	{
		const float Alpha = FMath::Clamp((H - DuskStart) / FMath::Max(Sunset - DuskStart, 0.01f), 0.0f, 1.0f);
		return FMath::Lerp(DuskStartSunPitch, SunsetSunPitch, Alpha);
	}

	return SunsetSunPitch;
}

float ABVDayNightCycle::ResolveSunYaw(float Hour) const
{
	if (!bUseSunYawArc)
	{
		return SunYaw;
	}

	const float H = ABVWorldTimeManager::NormalizeHour(Hour);
	const float Sunrise = ABVWorldTimeManager::NormalizeHour(VisualSunriseHour);
	const float Noon = FMath::Max(ABVWorldTimeManager::NormalizeHour(VisualNoonHour), Sunrise + 0.01f);
	const float Sunset = FMath::Max(ABVWorldTimeManager::NormalizeHour(VisualSunsetHour), Noon + 0.01f);

	if (H <= Sunrise)
	{
		return SunriseSunYaw;
	}

	if (H <= Noon)
	{
		const float Alpha = FMath::Clamp((H - Sunrise) / FMath::Max(Noon - Sunrise, 0.01f), 0.0f, 1.0f);
		return FMath::Lerp(SunriseSunYaw, NoonSunYaw, Alpha);
	}

	if (H <= Sunset)
	{
		const float Alpha = FMath::Clamp((H - Noon) / FMath::Max(Sunset - Noon, 0.01f), 0.0f, 1.0f);
		return FMath::Lerp(NoonSunYaw, SunsetSunYaw, Alpha);
	}

	return SunsetSunYaw;
}

FLinearColor ABVDayNightCycle::ResolveDaySunColor(float Hour) const
{
	return ResolveTimeOfDayColor(Hour, MorningSunColor, NoonSunColor, AfternoonSunColor, EveningSunColor);
}

FLinearColor ABVDayNightCycle::ResolveDaySkyLightColor(float Hour) const
{
	return ResolveTimeOfDayColor(Hour, MorningSkyLightColor, NoonSkyLightColor, AfternoonSkyLightColor, EveningSkyLightColor);
}

FLinearColor ABVDayNightCycle::ResolveTimeOfDayColor(float Hour, const FLinearColor& MorningColor, const FLinearColor& NoonColor, const FLinearColor& AfternoonColor, const FLinearColor& EveningColor) const
{
	const float H = ABVWorldTimeManager::NormalizeHour(Hour);
	const float Morning = ABVWorldTimeManager::NormalizeHour(MorningColorHour);
	const float Noon = FMath::Max(ABVWorldTimeManager::NormalizeHour(NoonColorHour), Morning + 0.01f);
	const float Afternoon = FMath::Max(ABVWorldTimeManager::NormalizeHour(AfternoonColorHour), Noon + 0.01f);
	const float Evening = FMath::Max(ABVWorldTimeManager::NormalizeHour(EveningColorHour), Afternoon + 0.01f);

	if (H <= Morning)
	{
		return MorningColor;
	}

	if (H <= Noon)
	{
		const float Alpha = SmoothStep((H - Morning) / FMath::Max(Noon - Morning, 0.01f));
		return FMath::Lerp(MorningColor, NoonColor, Alpha);
	}

	if (H <= Afternoon)
	{
		const float Alpha = SmoothStep((H - Noon) / FMath::Max(Afternoon - Noon, 0.01f));
		return FMath::Lerp(NoonColor, AfternoonColor, Alpha);
	}

	if (H <= Evening)
	{
		const float Alpha = SmoothStep((H - Afternoon) / FMath::Max(Evening - Afternoon, 0.01f));
		return FMath::Lerp(AfternoonColor, EveningColor, Alpha);
	}

	return EveningColor;
}

float ABVDayNightCycle::SmoothStep(float Alpha)
{
	const float Clamped = FMath::Clamp(Alpha, 0.0f, 1.0f);
	return Clamped * Clamped * (3.0f - 2.0f * Clamped);
}

void ABVDayNightCycle::HandleWorldTimeChanged(float CurrentHour, EBVDayNightPhase CurrentPhase)
{
	ApplyLighting(false);
}
