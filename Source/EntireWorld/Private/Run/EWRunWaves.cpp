#include "EW/Run/EWRunStateSubsystem.h"

void UEWRunStateSubsystem::SetCurrentWaveIndex(int32 NewWaveIndex)
{
	CurrentWaveIndex = FMath::Max(1, NewWaveIndex);
}

int32 UEWRunStateSubsystem::AdvanceWaveIndex()
{
	if (CurrentWaveIndex < MAX_int32) ++CurrentWaveIndex;
	return CurrentWaveIndex;
}

void UEWRunStateSubsystem::SetWaveTimeRemaining(float NewTimeRemaining)
{
	WaveTimeRemaining = FMath::IsFinite(NewTimeRemaining) ? FMath::Max(0.0f, NewTimeRemaining) : 0.0f;
}

void UEWRunStateSubsystem::ResetWaveCountdown()
{
	WaveTimeRemaining = FMath::Max(0.0f, DefaultWaveIntervalSeconds);
}

// EW: DP-CLOCK
bool UEWRunStateSubsystem::ConsumeWaveTime(float DeltaSeconds)
{
	if (!FMath::IsFinite(DeltaSeconds) || DeltaSeconds <= 0.0f)
	{
		return WaveTimeRemaining <= 0.0f;
	}

	WaveTimeRemaining = FMath::Max(0.0f, WaveTimeRemaining - DeltaSeconds);
	return WaveTimeRemaining <= 0.0f;
}
