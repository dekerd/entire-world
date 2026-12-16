#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BVWaveSpawnPoint.generated.h"

UCLASS(Blueprintable)
class BRAIN_IN_A_VAT_API ABVWaveSpawnPoint : public AActor
{
	GENERATED_BODY()

public:
	ABVWaveSpawnPoint();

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
