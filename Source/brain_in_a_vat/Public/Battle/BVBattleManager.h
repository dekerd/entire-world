#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Battle/BVBattleSpawnPoint.h"
#include "Data/BVRunDataTypes.h"
#include "BVBattleManager.generated.h"

class ABVUnitBase;
class UBVEncounterData;

USTRUCT()
struct FBVBattleSpawnedUnitRecord
{
	GENERATED_BODY()

	UPROPERTY()
	TWeakObjectPtr<ABVUnitBase> Unit;

	UPROPERTY()
	FBVUnitStack SourceStack;
};

UCLASS(Blueprintable)
class BRAIN_IN_A_VAT_API ABVBattleManager : public AActor
{
	GENERATED_BODY()

public:
	ABVBattleManager();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

public:
	UFUNCTION(BlueprintCallable, Category = "BV|Battle")
	bool StartBattle(UBVEncounterData* EncounterData);

	UFUNCTION(BlueprintCallable, Category = "BV|Battle")
	void EndBattle(bool bVictory);

	UFUNCTION(BlueprintPure, Category = "BV|Battle")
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
	TObjectPtr<ABVBattleSpawnPoint> PlayerSpawnPoint;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle")
	TObjectPtr<ABVBattleSpawnPoint> EnemySpawnPoint;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Battle")
	bool bBattleRunning = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Battle")
	float BattleElapsedSeconds = 0.0f;

	UPROPERTY(Transient)
	TObjectPtr<UBVEncounterData> ActiveEncounterData;

	UPROPERTY(Transient)
	TArray<FBVBattleSpawnedUnitRecord> PlayerUnitRecords;

	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<ABVUnitBase>> EnemyUnits;

	void AutoFindSpawnPoints();
	void SpawnArmy(const FBVArmyRoster& ArmyRoster, EBVBattleSide Side);
	ABVUnitBase* SpawnUnitFromStack(const FBVUnitStack& Stack, EBVBattleSide Side, int32 SpawnIndex);
	void IssueBattleCommands();
	bool HasLivingPlayerUnits() const;
	bool HasLivingEnemyUnits() const;
	FBVArmyRoster BuildSurvivingArmyRoster() const;
	void QueueAutoReturn();
	void ReturnToWorldMap();
};
