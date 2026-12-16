#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EWWaveSpawnPoint.generated.h"

UCLASS(Blueprintable)
class ENTIREWORLD_API AEWWaveSpawnPoint : public AActor
{
	GENERATED_BODY()

public:
	AEWWaveSpawnPoint();

	UFUNCTION(BlueprintPure, Category = "Wave Spawn")
	FName GetDirectionId() const { return DirectionId; }

	UFUNCTION(BlueprintPure, Category = "Wave Spawn")
	FVector GetSpawnLocation() const;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave Spawn")
	FName DirectionId = TEXT("12");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave Spawn", meta = (ClampMin = "0.0"))
	float SpawnRadius = 300.0f;
};
