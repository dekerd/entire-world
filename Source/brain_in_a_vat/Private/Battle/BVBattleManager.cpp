#include "Battle/BVBattleManager.h"

#include "Characters/BVUnitBase.h"
#include "Data/BVEncounterData.h"
#include "EngineUtils.h"
#include "Headers/BVTeam.h"
#include "Systems/BVBattleTransitionSubsystem.h"
#include "Systems/BVRunStateSubsystem.h"

ABVBattleManager::ABVBattleManager()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ABVBattleManager::BeginPlay()
{
	Super::BeginPlay();

	AutoFindSpawnPoints();

	if (bAutoStartFromPendingEncounter)
	{
		const UGameInstance* GameInstance = GetGameInstance();
		UBVBattleTransitionSubsystem* Transition = GameInstance ? GameInstance->GetSubsystem<UBVBattleTransitionSubsystem>() : nullptr;
		if (Transition && Transition->GetPendingEncounterData())
		{
			StartBattle(Transition->GetPendingEncounterData());
		}
	}
}

void ABVBattleManager::Tick(float DeltaSeconds)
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

bool ABVBattleManager::StartBattle(UBVEncounterData* EncounterData)
{
	if (!EncounterData)
	{
		return false;
	}

	const UGameInstance* GameInstance = GetGameInstance();
	UBVRunStateSubsystem* RunState = GameInstance ? GameInstance->GetSubsystem<UBVRunStateSubsystem>() : nullptr;
	if (!RunState)
	{
		return false;
	}

	ActiveEncounterData = EncounterData;
	PlayerUnitRecords.Reset();
	EnemyUnits.Reset();
	BattleElapsedSeconds = 0.0f;

	SpawnArmy(RunState->GetArmyRoster(), EBVBattleSide::Player);
	SpawnArmy(EncounterData->EnemyArmy, EBVBattleSide::Enemy);
	IssueBattleCommands();

	bBattleRunning = true;
	return true;
}

void ABVBattleManager::EndBattle(bool bVictory)
{
	if (!bBattleRunning)
	{
		return;
	}

	bBattleRunning = false;

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UBVRunStateSubsystem* RunState = GameInstance->GetSubsystem<UBVRunStateSubsystem>())
		{
			FBVRunBattleResult Result;
			Result.EncounterId = ActiveEncounterData ? ActiveEncounterData->EncounterId : NAME_None;
			Result.bVictory = bVictory;
			Result.WaveIndex = ActiveEncounterData ? ActiveEncounterData->WaveIndex : RunState->GetCurrentWaveIndex();
			Result.BattleDurationSeconds = BattleElapsedSeconds;
			Result.SurvivingArmy = BuildSurvivingArmyRoster();
			if (bVictory && ActiveEncounterData)
			{
				Result.RewardResources = ActiveEncounterData->RewardResources;
			}

			RunState->SetLastBattleResult(Result);
			RunState->ApplyLastBattleResultToRunState(true, bVictory);
			if (bVictory && ActiveEncounterData && ActiveEncounterData->WaveIndex > 0)
			{
				RunState->AdvanceWaveIndex();
				RunState->ResetWaveCountdown();
			}
		}

		if (UBVBattleTransitionSubsystem* Transition = GameInstance->GetSubsystem<UBVBattleTransitionSubsystem>())
		{
			Transition->ClearPendingEncounter();
		}
	}

	if (bAutoReturnToWorldMap)
	{
		QueueAutoReturn();
	}
}

void ABVBattleManager::AutoFindSpawnPoints()
{
	for (TActorIterator<ABVBattleSpawnPoint> It(GetWorld()); It; ++It)
	{
		ABVBattleSpawnPoint* SpawnPoint = *It;
		if (!SpawnPoint)
		{
			continue;
		}

		if (SpawnPoint->BattleSide == EBVBattleSide::Player && !PlayerSpawnPoint)
		{
			PlayerSpawnPoint = SpawnPoint;
		}
		else if (SpawnPoint->BattleSide == EBVBattleSide::Enemy && !EnemySpawnPoint)
		{
			EnemySpawnPoint = SpawnPoint;
		}
	}
}

void ABVBattleManager::SpawnArmy(const FBVArmyRoster& ArmyRoster, EBVBattleSide Side)
{
	int32 SpawnIndex = 0;
	for (const FBVUnitStack& Stack : ArmyRoster.UnitStacks)
	{
		if (!Stack.IsValidStack())
		{
			continue;
		}

		for (int32 CountIndex = 0; CountIndex < Stack.Count; ++CountIndex)
		{
			ABVUnitBase* SpawnedUnit = SpawnUnitFromStack(Stack, Side, SpawnIndex++);
			if (!SpawnedUnit)
			{
				continue;
			}

			if (Side == EBVBattleSide::Player)
			{
				FBVBattleSpawnedUnitRecord Record;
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

ABVUnitBase* ABVBattleManager::SpawnUnitFromStack(const FBVUnitStack& Stack, EBVBattleSide Side, int32 SpawnIndex)
{
	if (!Stack.UnitClass)
	{
		return nullptr;
	}

	ABVBattleSpawnPoint* SpawnPoint = Side == EBVBattleSide::Player ? PlayerSpawnPoint.Get() : EnemySpawnPoint.Get();
	const FVector SpawnLocation = SpawnPoint ? SpawnPoint->GetSpawnLocationForIndex(SpawnIndex) : GetActorLocation();
	const FRotator SpawnRotation = Side == EBVBattleSide::Player ? FRotator::ZeroRotator : FRotator(0.0f, 180.0f, 0.0f);

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	ABVUnitBase* Unit = GetWorld()->SpawnActor<ABVUnitBase>(Stack.UnitClass, SpawnLocation, SpawnRotation, SpawnParams);
	if (!Unit)
	{
		return nullptr;
	}

	Unit->TeamType = Side == EBVBattleSide::Player ? EBVTeam::Player : EBVTeam::Enemy;
	if (Stack.UnitData)
	{
		Unit->UnitData = Stack.UnitData;
	}

	return Unit;
}

void ABVBattleManager::IssueBattleCommands()
{
	for (const FBVBattleSpawnedUnitRecord& Record : PlayerUnitRecords)
	{
		if (ABVUnitBase* Unit = Record.Unit.Get())
		{
			Unit->IssueAttackMoveCommand(PlayerAttackMoveTarget);
		}
	}

	for (const TWeakObjectPtr<ABVUnitBase>& WeakUnit : EnemyUnits)
	{
		if (ABVUnitBase* Unit = WeakUnit.Get())
		{
			Unit->IssueAttackMoveCommand(EnemyAttackMoveTarget);
		}
	}
}

bool ABVBattleManager::HasLivingPlayerUnits() const
{
	for (const FBVBattleSpawnedUnitRecord& Record : PlayerUnitRecords)
	{
		const ABVUnitBase* Unit = Record.Unit.Get();
		if (IsValid(Unit) && !Unit->bIsDead)
		{
			return true;
		}
	}

	return false;
}

bool ABVBattleManager::HasLivingEnemyUnits() const
{
	for (const TWeakObjectPtr<ABVUnitBase>& WeakUnit : EnemyUnits)
	{
		const ABVUnitBase* Unit = WeakUnit.Get();
		if (IsValid(Unit) && !Unit->bIsDead)
		{
			return true;
		}
	}

	return false;
}

FBVArmyRoster ABVBattleManager::BuildSurvivingArmyRoster() const
{
	FBVArmyRoster SurvivingArmy;
	for (const FBVBattleSpawnedUnitRecord& Record : PlayerUnitRecords)
	{
		const ABVUnitBase* Unit = Record.Unit.Get();
		if (IsValid(Unit) && !Unit->bIsDead)
		{
			SurvivingArmy.AddStack(Record.SourceStack);
		}
	}

	return SurvivingArmy;
}

void ABVBattleManager::QueueAutoReturn()
{
	FTimerHandle ReturnTimerHandle;
	GetWorldTimerManager().SetTimer(ReturnTimerHandle, this, &ABVBattleManager::ReturnToWorldMap, AutoReturnDelaySeconds, false);
}

void ABVBattleManager::ReturnToWorldMap()
{
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UBVBattleTransitionSubsystem* Transition = GameInstance->GetSubsystem<UBVBattleTransitionSubsystem>())
		{
			Transition->ReturnToWorldMap();
		}
	}
}
