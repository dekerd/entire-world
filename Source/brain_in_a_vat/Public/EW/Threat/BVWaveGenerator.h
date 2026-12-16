#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EW/Contracts/BVTeam.h"
#include "BVWaveGenerator.generated.h"

class ABVUnitBase;
class ABVWaveSpawnPoint;

USTRUCT(BlueprintType)
struct FBVWaveSpawnGroup
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave")
	FName DirectionId = TEXT("12");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave")
	TSubclassOf<ABVUnitBase> UnitClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave", meta = (ClampMin = "1"))
	int32 Count = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave", meta = (ClampMin = "0.0"))
	float SpawnInterval = 0.25f;
};

USTRUCT(BlueprintType)
struct FBVWaveDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave")
	int32 WaveIndex = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave")
	TArray<FBVWaveSpawnGroup> SpawnGroups;
};

UCLASS(Blueprintable)
class BRAIN_IN_A_VAT_API ABVWaveGenerator : public AActor
{
	GENERATED_BODY()

public:
	ABVWaveGenerator();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	UFUNCTION(BlueprintCallable, Category = "Waves")
	void StartWaves();

	UFUNCTION(BlueprintCallable, Category = "Waves")
	void StopWaves();

	UFUNCTION(BlueprintCallable, Category = "Waves")
	void StartNextWave();

	UFUNCTION(BlueprintPure, Category = "Waves")
	int32 GetCurrentWaveNumber() const { return CurrentWaveIndex + 1; }

	UFUNCTION(BlueprintPure, Category = "Waves")
	float GetWaveInterval() const { return WaveInterval; }

	UFUNCTION(BlueprintPure, Category = "Waves")
	FBVWaveDefinition GetNextWaveDefinition() const;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Waves")
	bool bAutoStart = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Waves", meta = (ClampMin = "1.0"))
	float WaveInterval = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Waves", meta = (ClampMin = "0.0"))
	float InitialDelay = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Waves")
	bool bLoopWaves = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Waves")
	TArray<FBVWaveDefinition> Waves;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target")
	TObjectPtr<AActor> CentralBase;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target")
	FName CentralBaseTag = TEXT("TargetBuilding");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target", meta = (ClampMin = "0.0"))
	float TargetScatterRadius = 250.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	EBVTeam SpawnTeam = EBVTeam::Enemy;

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<ABVWaveSpawnPoint>> SpawnPoints;

	FTimerHandle WaveTimerHandle;
	int32 CurrentWaveIndex = 0;

	static const FBVWaveDefinition EmptyWaveDefinition;

	void CacheSpawnPoints();
	AActor* ResolveCentralBase() const;
	ABVWaveSpawnPoint* FindSpawnPoint(FName DirectionId) const;
	void SpawnGroupUnits(const FBVWaveSpawnGroup& SpawnGroup);
	void SpawnOneUnit(FBVWaveSpawnGroup SpawnGroup);
	FVector ResolveTargetLocation(AActor* Target) const;
	void IssueInitialCommand(TWeakObjectPtr<ABVUnitBase> Unit, FVector TargetLocation);
};
