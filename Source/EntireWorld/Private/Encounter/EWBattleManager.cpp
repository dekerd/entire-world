#include "EW/Encounter/EWBattleManager.h"

#include "EW/Forces/EWUnitBase.h"
#include "EW/Encounter/EWEncounterData.h"
#include "EngineUtils.h"
#include "EW/Contracts/EWTeam.h"
#include "EW/Encounter/EWBattleTransitionSubsystem.h"
#include "EW/Run/EWRunStateSubsystem.h"

AEWBattleManager::AEWBattleManager()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AEWBattleManager::BeginPlay()
{
	Super::BeginPlay();

	AutoFindSpawnPoints();

	if (bAutoStartFromPendingEncounter)
	{
		const UGameInstance* GameInstance = GetGameInstance();
		UEWBattleTransitionSubsystem* Transition = GameInstance ? GameInstance->GetSubsystem<UEWBattleTransitionSubsystem>() : nullptr;
		if (Transition && Transition->GetPendingEncounterData())
		{
			StartBattle(Transition->GetPendingEncounterData());
		}
	}
}

void AEWBattleManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bBattleRunning)
	{
		return;
	}

	BattleElapsedSeconds += DeltaSeconds;
	if (!HasLivingEnemyUnits())
	{
		EndBattle(true);
	}
	else if (!HasLivingPlayerUnits())
	{
		EndBattle(false);
	}
}

bool AEWBattleManager::StartBattle(UEWEncounterData* EncounterData)
{
	if (bBattleRunning || !EncounterData)
	{
		return false;
	}

	const UGameInstance* GameInstance = GetGameInstance();
	UEWRunStateSubsystem* RunState = GameInstance ? GameInstance->GetSubsystem<UEWRunStateSubsystem>() : nullptr;
	if (!RunState)
	{
		return false;
	}

	PendingResult = RunState->BeginBattleResult();
	ActiveEncounterData = EncounterData;
	PlayerUnitRecords.Reset();
	EnemyUnits.Reset();
	BattleElapsedSeconds = 0.0f;

	SpawnArmy(RunState->GetArmyRoster(), EEWBattleSide::Player);
	SpawnArmy(EncounterData->EnemyArmy, EEWBattleSide::Enemy);
	IssueBattleCommands();

	bBattleRunning = true;
	return true;
}

// EW: DP-ENCOUNTER
void AEWBattleManager::EndBattle(bool bVictory)
{
	if (!bBattleRunning)
	{
		return;
	}

	bBattleRunning = false;

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UEWRunStateSubsystem* RunState = GameInstance->GetSubsystem<UEWRunStateSubsystem>())
		{
			FEWRunBattleResult Result = PendingResult;
			Result.EncounterId = ActiveEncounterData ? ActiveEncounterData->EncounterId : NAME_None;
			Result.bVictory = bVictory;
			Result.WaveIndex = ActiveEncounterData ? ActiveEncounterData->WaveIndex : RunState->GetCurrentWaveIndex();
			Result.BattleDurationSeconds = BattleElapsedSeconds;
			Result.bHasCasualtyReport = true;
			for (const FEWBattleSpawnedUnitRecord& Record : PlayerUnitRecords)
			{
				const AEWUnitBase* Unit = Record.Unit.Get();
				FEWArmyRoster& Destination = IsValid(Unit) && !Unit->IsUnitDead()
					? Result.SurvivingArmy : Result.Casualties;
				Destination.AddStack(Record.SourceStack);
			}
			if (bVictory && ActiveEncounterData)
			{
				Result.RewardResources = ActiveEncounterData->RewardResources;
			}

			if (RunState->SetLastBattleResult(Result))
			{
				RunState->ApplyLastBattleResultToRunState(true, bVictory);
				if (bVictory && ActiveEncounterData && ActiveEncounterData->WaveIndex > 0)
				{
					RunState->AdvanceWaveIndex();
					RunState->ResetWaveCountdown();
				}
			}
		}

		if (UEWBattleTransitionSubsystem* Transition = GameInstance->GetSubsystem<UEWBattleTransitionSubsystem>())
		{
			Transition->ClearPendingEncounter();
		}
	}

	if (bAutoReturnToWorldMap)
	{
		QueueAutoReturn();
	}
}

void AEWBattleManager::AutoFindSpawnPoints()
{
	for (TActorIterator<AEWBattleSpawnPoint> It(GetWorld()); It; ++It)
	{
		AEWBattleSpawnPoint* SpawnPoint = *It;
		if (!SpawnPoint)
		{
			continue;
		}

		if (SpawnPoint->BattleSide == EEWBattleSide::Player && !PlayerSpawnPoint)
		{
			PlayerSpawnPoint = SpawnPoint;
		}
		else if (SpawnPoint->BattleSide == EEWBattleSide::Enemy && !EnemySpawnPoint)
		{
			EnemySpawnPoint = SpawnPoint;
		}
	}
}

void AEWBattleManager::SpawnArmy(const FEWArmyRoster& ArmyRoster, EEWBattleSide Side)
{
	int32 SpawnIndex = 0;
	for (const FEWUnitStack& Stack : ArmyRoster.UnitStacks)
	{
		if (!Stack.IsValidStack())
		{
			continue;
		}

		for (int32 CountIndex = 0; CountIndex < Stack.Count; ++CountIndex)
		{
			AEWUnitBase* SpawnedUnit = SpawnUnitFromStack(Stack, Side, SpawnIndex++);
			if (!SpawnedUnit)
			{
				continue;
			}

			if (Side == EEWBattleSide::Player)
			{
				FEWBattleSpawnedUnitRecord Record;
				Record.Unit = SpawnedUnit;
				Record.SourceStack = Stack;
				Record.SourceStack.Count = 1;
				PlayerUnitRecords.Add(Record);
			}
			else
			{
				EnemyUnits.Add(SpawnedUnit);
			}
		}
	}
}

AEWUnitBase* AEWBattleManager::SpawnUnitFromStack(const FEWUnitStack& Stack, EEWBattleSide Side, int32 SpawnIndex)
{
	if (!Stack.UnitClass)
	{
		return nullptr;
	}

	AEWBattleSpawnPoint* SpawnPoint = Side == EEWBattleSide::Player ? PlayerSpawnPoint.Get() : EnemySpawnPoint.Get();
	const FVector SpawnLocation = SpawnPoint ? SpawnPoint->GetSpawnLocationForIndex(SpawnIndex) : GetActorLocation();
	const FRotator SpawnRotation = Side == EEWBattleSide::Player ? FRotator::ZeroRotator : FRotator(0.0f, 180.0f, 0.0f);

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	AEWUnitBase* Unit = GetWorld()->SpawnActor<AEWUnitBase>(Stack.UnitClass, SpawnLocation, SpawnRotation, SpawnParams);
	if (!Unit)
	{
		return nullptr;
	}

	Unit->SetGenericTeamId(FGenericTeamId(static_cast<uint8>(Side == EEWBattleSide::Player ? EEWTeam::Player : EEWTeam::Enemy)));
	if (Stack.UnitData)
	{
		Unit->UnitData = Stack.UnitData;
	}

	return Unit;
}

void AEWBattleManager::IssueBattleCommands()
{
	for (const FEWBattleSpawnedUnitRecord& Record : PlayerUnitRecords)
	{
		if (AEWUnitBase* Unit = Record.Unit.Get())
		{
			Unit->IssueAttackMoveCommand(PlayerAttackMoveTarget);
		}
	}

	for (const TWeakObjectPtr<AEWUnitBase>& WeakUnit : EnemyUnits)
	{
		if (AEWUnitBase* Unit = WeakUnit.Get())
		{
			Unit->IssueAttackMoveCommand(EnemyAttackMoveTarget);
		}
	}
}

bool AEWBattleManager::HasLivingPlayerUnits() const
{
	for (const FEWBattleSpawnedUnitRecord& Record : PlayerUnitRecords)
	{
		const AEWUnitBase* Unit = Record.Unit.Get();
		if (IsValid(Unit) && !Unit->IsUnitDead())
		{
			return true;
		}
	}

	return false;
}

bool AEWBattleManager::HasLivingEnemyUnits() const
{
	for (const TWeakObjectPtr<AEWUnitBase>& WeakUnit : EnemyUnits)
	{
		const AEWUnitBase* Unit = WeakUnit.Get();
		if (IsValid(Unit) && !Unit->IsUnitDead())
		{
			return true;
		}
	}

	return false;
}

void AEWBattleManager::QueueAutoReturn()
{
	FTimerHandle ReturnTimerHandle;
	GetWorldTimerManager().SetTimer(ReturnTimerHandle, this, &AEWBattleManager::ReturnToWorldMap, AutoReturnDelaySeconds, false);
}

void AEWBattleManager::ReturnToWorldMap()
{
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UEWBattleTransitionSubsystem* Transition = GameInstance->GetSubsystem<UEWBattleTransitionSubsystem>())
		{
			Transition->ReturnToWorldMap();
		}
	}
}
