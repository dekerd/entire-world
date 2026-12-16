#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EW/Contracts/BVTeam.h"
#include "BVEnemyWaveSpawner.generated.h"

class ABVUnitBase;

UCLASS(Blueprintable)
class BRAIN_IN_A_VAT_API ABVEnemyWaveSpawner : public AActor
{
	GENERATED_BODY()

public:
	ABVEnemyWaveSpawner();

protected:
	virtual void BeginPlay() override;

public:
	UFUNCTION(BlueprintCallable, Category = "Enemy Waves")
	void StartSpawning();

	UFUNCTION(BlueprintCallable, Category = "Enemy Waves")
	void StopSpawning();

	UFUNCTION(BlueprintCallable, Category = "Enemy Waves")
	void SpawnWave();

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Waves|Spawn")
	bool bAutoStart = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Waves|Spawn", meta = (ClampMin = "0.0"))
	float InitialDelay = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Waves|Spawn", meta = (ClampMin = "0.1"))
	float SpawnInterval = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Waves|Spawn", meta = (ClampMin = "1"))
	int32 UnitsPerWave = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Waves|Spawn", meta = (ClampMin = "0"))
	int32 MaxAliveSpawnedUnits = 40;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Waves|Spawn")
	TArray<TSubclassOf<ABVUnitBase>> UnitClasses;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Waves|Spawn")
	EBVTeam SpawnTeam = EBVTeam::Enemy;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Waves|Target")
	TObjectPtr<AActor> TargetActor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Waves|Target")
	FName TargetActorTag = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Waves|Target")
	bool bFallbackToPlayerOwnedCity = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Waves|Target")
	bool bFallbackToHero = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Waves|Target", meta = (ClampMin = "0.0"))
	float TargetScatterRadius = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Waves|Ring")
	bool bUsePlayerControllerMapCenter = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Waves|Ring")
	bool bUsePlayerControllerMapSizeAsOuterRadius = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Waves|Ring")
	bool bUseActorLocationAsFallbackCenter = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Waves|Ring")
	FVector2D SpawnCenter = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Waves|Ring", meta = (ClampMin = "1.0"))
	float SpawnOuterRadius = 5000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Waves|Ring", meta = (ClampMin = "1.0"))
	float SpawnRingThickness = 1000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Waves|Placement", meta = (ClampMin = "1"))
	int32 SpawnAttemptsPerUnit = 12;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Waves|Placement", meta = (ClampMin = "0.0"))
	float SpawnZOffset = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Waves|Placement", meta = (ClampMin = "0.0"))
	float GroundTraceStartHeight = 5000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Waves|Placement", meta = (ClampMin = "0.0"))
	float GroundTraceDepth = 12000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Waves|Placement")
	FVector NavProjectionExtent = FVector(600.f, 600.f, 2500.f);

private:
	FTimerHandle SpawnTimerHandle;

	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<ABVUnitBase>> SpawnedUnits;

	void PruneSpawnedUnits();
	AActor* ResolveTargetActor() const;
	FVector ResolveTargetLocation(AActor* Target) const;
	FVector2D ResolveSpawnCenter() const;
	float ResolveOuterRadius() const;
	float ResolveInnerRadius(float OuterRadius) const;
	TSubclassOf<ABVUnitBase> PickUnitClass() const;
	bool FindSpawnLocation(FVector& OutLocation) const;
	bool ProjectSpawnCandidateToWorld(const FVector2D& CandidateXY, FVector& OutLocation) const;
	void IssueInitialCommand(TWeakObjectPtr<ABVUnitBase> Unit, FVector TargetLocation);
};
