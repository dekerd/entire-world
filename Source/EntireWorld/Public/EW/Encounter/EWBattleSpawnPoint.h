#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EWBattleSpawnPoint.generated.h"

UENUM(BlueprintType)
enum class EEWBattleSide : uint8
{
	Player,
	Enemy
};

UCLASS(Blueprintable)
class ENTIREWORLD_API AEWBattleSpawnPoint : public AActor
{
	GENERATED_BODY()

public:
	AEWBattleSpawnPoint();

	UFUNCTION(BlueprintPure, Category = "EW|Battle")
	FVector GetSpawnLocationForIndex(int32 Index) const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle")
	EEWBattleSide BattleSide = EEWBattleSide::Player;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle")
	FVector RowDirection = FVector::RightVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle", meta = (ClampMin = "1.0"))
	float UnitSpacing = 140.0f;
};
