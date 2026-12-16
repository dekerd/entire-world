#include "EW/Run/BVRunStateSubsystem.h"

void UBVRunStateSubsystem::SetCurrentWaveIndex(int32 NewWaveIndex)
{
	CurrentWaveIndex = FMath::Max(1, NewWaveIndex);
}

int32 UBVRunStateSubsystem::AdvanceWaveIndex()
{
	++CurrentWaveIndex;
	return CurrentWaveIndex;
}

void UBVRunStateSubsystem::SetWaveTimeRemaining(float NewTimeRemaining)
{
	WaveTimeRemaining = FMath::Max(0.0f, NewTimeRemaining);
}

void UBVRunStateSubsystem::ResetWaveCountdown()
{
	WaveTimeRemaining = FMath::Max(0.0f, DefaultWaveIntervalSeconds);
}

bool UBVRunStateSubsystem::ConsumeWaveTime(float DeltaSeconds)
{
	if (DeltaSeconds <= 0.0f)
	{
		return WaveTimeRemaining <= 0.0f;
	}

	WaveTimeRemaining = FMath::Max(0.0f, WaveTimeRemaining - DeltaSeconds);
	return WaveTimeRemaining <= 0.0f;
}
