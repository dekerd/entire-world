#include "EW/World/BVWorldTimeManager.h"

ABVWorldTimeManager::ABVWorldTimeManager()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ABVWorldTimeManager::BeginPlay()
{
	Super::BeginPlay();

	InitializeTime();
}

// EW: DP-DAY
void ABVWorldTimeManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bRunTime || FullDayLengthSeconds <= 0.0f || FMath::IsNearlyZero(TimeScale))
	{
		return;
	}

	AdvanceTime(DeltaTime);
	UpdatePhase(true);
	BroadcastTimeChanged();
}

void ABVWorldTimeManager::SetTimeOfDay(float NewHour)
{
	CurrentHour = NormalizeHour(NewHour);
	UpdatePhase(true);
	BroadcastTimeChanged();
}

void ABVWorldTimeManager::SetTimeRunning(bool bInRunning)
{
	bRunTime = bInRunning;
}

void ABVWorldTimeManager::SetTimeScale(float NewTimeScale)
{
	TimeScale = NewTimeScale;
}

float ABVWorldTimeManager::GetNormalizedTimeOfDay() const
{
	return CurrentHour / 24.0f;
}

float ABVWorldTimeManager::GetDayAlpha() const
{
	return CalculateDayAlphaForTime(CurrentHour, DayStartHour, NightStartHour, DawnDuskTransitionHours);
}

FText ABVWorldTimeManager::GetFormattedTimeText() const
{
	const int32 Hour24 = FMath::FloorToInt(NormalizeHour(CurrentHour)) % 24;
	const bool bIsPM = Hour24 >= 12;
	const int32 Hour12 = Hour24 % 12 == 0 ? 12 : Hour24 % 12;
	if (bIsPM)
	{
		return FText::FromString(FString::Printf(TEXT("\uC624\uD6C4 %d\uC2DC"), Hour12));
	}

	return FText::FromString(FString::Printf(TEXT("\uC624\uC804 %d\uC2DC"), Hour12));
}

FText ABVWorldTimeManager::GetFormattedExactTimeText() const
{
	const int32 TotalMinutes = FMath::RoundToInt(NormalizeHour(CurrentHour) * 60.0f) % (24 * 60);
	const int32 Hour24 = TotalMinutes / 60;
	const int32 Minutes = TotalMinutes % 60;
	const bool bIsPM = Hour24 >= 12;
	const int32 Hour12 = Hour24 % 12 == 0 ? 12 : Hour24 % 12;
	if (bIsPM)
	{
		return FText::FromString(FString::Printf(TEXT("\uC624\uD6C4 %d\uC2DC %02d\uBD84"), Hour12, Minutes));
	}

	return FText::FromString(FString::Printf(TEXT("\uC624\uC804 %d\uC2DC %02d\uBD84"), Hour12, Minutes));
}

FText ABVWorldTimeManager::GetFormattedPhaseText() const
{
	return CurrentPhase == EBVDayNightPhase::Day
		? NSLOCTEXT("BVWorldTime", "DayPhase", "DAY")
		: NSLOCTEXT("BVWorldTime", "NightPhase", "NIGHT");
}

float ABVWorldTimeManager::NormalizeHour(float Hour)
{
	float Result = FMath::Fmod(Hour, 24.0f);
	if (Result < 0.0f)
	{
		Result += 24.0f;
	}
	return Result;
}

float ABVWorldTimeManager::CalculateDayAlphaForTime(float Hour, float DayStartHour, float NightStartHour, float TransitionHours)
{
	const float H = NormalizeHour(Hour);
	const float DayStart = NormalizeHour(DayStartHour);
	const float NightStart = NormalizeHour(NightStartHour);
	const float Transition = FMath::Clamp(TransitionHours, 0.01f, 12.0f);

	if (DayStart < NightStart)
	{
		if (H < DayStart || H >= NightStart)
		{
			return 0.0f;
		}

		if (H < DayStart + Transition)
		{
			return SmoothStep((H - DayStart) / Transition);
		}

		if (H > NightStart - Transition)
		{
			return 1.0f - SmoothStep((H - (NightStart - Transition)) / Transition);
		}

		return 1.0f;
	}

	if (H >= NightStart && H < DayStart)
	{
		return 0.0f;
	}

	const float WrappedHour = H < NightStart ? H + 24.0f : H;
	const float WrappedDayStart = DayStart;
	const float WrappedNightStart = NightStart + 24.0f;

	if (WrappedHour < WrappedDayStart + Transition)
	{
		return SmoothStep((WrappedHour - WrappedDayStart) / Transition);
	}

	if (WrappedHour > WrappedNightStart - Transition)
	{
		return 1.0f - SmoothStep((WrappedHour - (WrappedNightStart - Transition)) / Transition);
	}

	return 1.0f;
}

EBVDayNightPhase ABVWorldTimeManager::GetPhaseForDayAlpha(float DayAlpha)
{
	return DayAlpha >= 0.5f ? EBVDayNightPhase::Day : EBVDayNightPhase::Night;
}

void ABVWorldTimeManager::InitializeTime()
{
	CurrentHour = NormalizeHour(StartingHour);
	CurrentPhase = GetPhaseForDayAlpha(GetDayAlpha());
	BroadcastTimeChanged();
}

void ABVWorldTimeManager::AdvanceTime(float DeltaTime)
{
	const float HoursPerSecond = 24.0f / FMath::Max(FullDayLengthSeconds, 1.0f);
	CurrentHour = NormalizeHour(CurrentHour + DeltaTime * HoursPerSecond * TimeScale);
}

void ABVWorldTimeManager::UpdatePhase(bool bBroadcast)
{
	const EBVDayNightPhase NewPhase = GetPhaseForDayAlpha(GetDayAlpha());
	if (NewPhase == CurrentPhase)
	{
		return;
	}

	CurrentPhase = NewPhase;
	if (bBroadcast)
	{
		OnDayNightPhaseChanged.Broadcast(CurrentPhase, CurrentHour);
	}
}

void ABVWorldTimeManager::BroadcastTimeChanged()
{
	OnWorldTimeChanged.Broadcast(CurrentHour, CurrentPhase);
}

float ABVWorldTimeManager::SmoothStep(float Alpha)
{
	const float Clamped = FMath::Clamp(Alpha, 0.0f, 1.0f);
	return Clamped * Clamped * (3.0f - 2.0f * Clamped);
}
