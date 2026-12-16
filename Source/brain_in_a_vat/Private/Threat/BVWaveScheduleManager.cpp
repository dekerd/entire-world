#include "EW/Threat/BVWaveScheduleManager.h"

#include "EW/Encounter/BVEncounterData.h"
#include "EW/Encounter/BVBattleTransitionSubsystem.h"
#include "EW/Run/BVRunStateSubsystem.h"

ABVWaveScheduleManager::ABVWaveScheduleManager()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ABVWaveScheduleManager::BeginPlay()
{
	Super::BeginPlay();

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UBVRunStateSubsystem* RunState = GameInstance->GetSubsystem<UBVRunStateSubsystem>())
		{
			if (bResetCountdownOnBeginPlay)
			{
				RunState->ResetWaveCountdown();
			}
		}
	}

	if (bAutoStart)
	{
		StartSchedule();
	}
}

void ABVWaveScheduleManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bScheduleRunning)
	{
		return;
	}

	UGameInstance* GameInstance = GetGameInstance();
	UBVRunStateSubsystem* RunState = GameInstance ? GameInstance->GetSubsystem<UBVRunStateSubsystem>() : nullptr;
	if (!RunState)
	{
		return;
	}

	if (RunState->ConsumeWaveTime(DeltaSeconds))
	{
		TriggerCurrentWave();
	}
}

void ABVWaveScheduleManager::StartSchedule()
{
	bScheduleRunning = true;
}

void ABVWaveScheduleManager::StopSchedule()
{
	bScheduleRunning = false;
}

// EW: DP-SCHEDULE
bool ABVWaveScheduleManager::TriggerCurrentWave()
{
	UGameInstance* GameInstance = GetGameInstance();
	UBVRunStateSubsystem* RunState = GameInstance ? GameInstance->GetSubsystem<UBVRunStateSubsystem>() : nullptr;
	UBVBattleTransitionSubsystem* Transition = GameInstance ? GameInstance->GetSubsystem<UBVBattleTransitionSubsystem>() : nullptr;
	if (!RunState || !Transition)
	{
		return false;
	}

	UBVEncounterData* EncounterData = GetEncounterForWave(RunState->GetCurrentWaveIndex());
	if (!EncounterData)
	{
		RunState->ResetWaveCountdown();
		return false;
	}

	if (!Transition->StartBattleFromActor(this, EncounterData))
	{
		RunState->ResetWaveCountdown();
		return false;
	}
	StopSchedule();
	return true;
}

UBVEncounterData* ABVWaveScheduleManager::GetEncounterForWave(int32 WaveIndex) const
{
	for (UBVEncounterData* EncounterData : WaveEncounters)
	{
		if (EncounterData && EncounterData->WaveIndex == WaveIndex)
		{
			return EncounterData;
		}
	}

	for (UBVEncounterData* EncounterData : WaveEncounters)
	{
		if (EncounterData)
		{
			return EncounterData;
		}
	}

	return nullptr;
}
