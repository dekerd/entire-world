#include "EW/Threat/EWWaveScheduleManager.h"

#include "EW/Encounter/EWEncounterData.h"
#include "EW/Encounter/EWBattleTransitionSubsystem.h"
#include "EW/Run/EWRunStateSubsystem.h"

AEWWaveScheduleManager::AEWWaveScheduleManager()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AEWWaveScheduleManager::BeginPlay()
{
	Super::BeginPlay();

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UEWRunStateSubsystem* RunState = GameInstance->GetSubsystem<UEWRunStateSubsystem>())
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

void AEWWaveScheduleManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bScheduleRunning)
	{
		return;
	}

	UGameInstance* GameInstance = GetGameInstance();
	UEWRunStateSubsystem* RunState = GameInstance ? GameInstance->GetSubsystem<UEWRunStateSubsystem>() : nullptr;
	if (!RunState)
	{
		return;
	}

	if (RunState->ConsumeWaveTime(DeltaSeconds))
	{
		TriggerCurrentWave();
	}
}

void AEWWaveScheduleManager::StartSchedule()
{
	bScheduleRunning = true;
}

void AEWWaveScheduleManager::StopSchedule()
{
	bScheduleRunning = false;
}

// EW: DP-SCHEDULE
bool AEWWaveScheduleManager::TriggerCurrentWave()
{
	UGameInstance* GameInstance = GetGameInstance();
	UEWRunStateSubsystem* RunState = GameInstance ? GameInstance->GetSubsystem<UEWRunStateSubsystem>() : nullptr;
	UEWBattleTransitionSubsystem* Transition = GameInstance ? GameInstance->GetSubsystem<UEWBattleTransitionSubsystem>() : nullptr;
	if (!RunState || !Transition)
	{
		return false;
	}

	UEWEncounterData* EncounterData = GetEncounterForWave(RunState->GetCurrentWaveIndex());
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

UEWEncounterData* AEWWaveScheduleManager::GetEncounterForWave(int32 WaveIndex) const
{
	for (UEWEncounterData* EncounterData : WaveEncounters)
	{
		if (EncounterData && EncounterData->WaveIndex == WaveIndex)
		{
			return EncounterData;
		}
	}

	for (UEWEncounterData* EncounterData : WaveEncounters)
	{
		if (EncounterData)
		{
			return EncounterData;
		}
	}

	return nullptr;
}
