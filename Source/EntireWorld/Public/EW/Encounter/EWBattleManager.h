#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EW/Encounter/EWBattleSpawnPoint.h"
#include "EW/Run/EWRunStateSubsystem.h"
#include "EWBattleManager.generated.h"

class AEWUnitBase;
class UEWEncounterData;

USTRUCT()
struct FEWBattleSpawnedUnitRecord
{
	GENERATED_BODY()

	UPROPERTY()
	TWeakObjectPtr<AEWUnitBase> Unit;

	UPROPERTY()
	FEWUnitStack SourceStack;
};

UCLASS(Blueprintable)
class ENTIREWORLD_API AEWBattleManager : public AActor
{
	GENERATED_BODY()

public:
	AEWBattleManager();

private:
	UPROPERTY(Transient)
	FEWRunBattleResult PendingResult;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

public:
	UFUNCTION(BlueprintCallable, Category = "EW|Battle")
	bool StartBattle(UEWEncounterData* EncounterData);

	UFUNCTION(BlueprintCallable, Category = "EW|Battle")
	void EndBattle(bool bVictory);

	UFUNCTION(BlueprintPure, Category = "EW|Battle")
	bool IsBattleRunning() const { return bBattleRunning; }

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle")
	bool bAutoStartFromPendingEncounter = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle")
	bool bAutoReturnToWorldMap = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle", meta = (ClampMin = "0.1"))
	float AutoReturnDelaySeconds = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle")
	FVector PlayerAttackMoveTarget = FVector(5000.0f, 0.0f, 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle")
	FVector EnemyAttackMoveTarget = FVector(-5000.0f, 0.0f, 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle")
	TObjectPtr<AEWBattleSpawnPoint> PlayerSpawnPoint;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle")
	TObjectPtr<AEWBattleSpawnPoint> EnemySpawnPoint;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Battle")
	bool bBattleRunning = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Battle")
	float BattleElapsedSeconds = 0.0f;

	UPROPERTY(Transient)
	TObjectPtr<UEWEncounterData> ActiveEncounterData;

	UPROPERTY(Transient)
	TArray<FEWBattleSpawnedUnitRecord> PlayerUnitRecords;

	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<AEWUnitBase>> EnemyUnits;

	void AutoFindSpawnPoints();
	void SpawnArmy(const FEWArmyRoster& ArmyRoster, EEWBattleSide Side);
	AEWUnitBase* SpawnUnitFromStack(const FEWUnitStack& Stack, EEWBattleSide Side, int32 SpawnIndex);
	void IssueBattleCommands();
	bool HasLivingPlayerUnits() const;
	bool HasLivingEnemyUnits() const;
	void QueueAutoReturn();
	void ReturnToWorldMap();
};
