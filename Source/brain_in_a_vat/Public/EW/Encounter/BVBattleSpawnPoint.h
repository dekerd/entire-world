#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BVBattleSpawnPoint.generated.h"

UENUM(BlueprintType)
enum class EBVBattleSide : uint8
{
	Player,
	Enemy
};

UCLASS(Blueprintable)
class BRAIN_IN_A_VAT_API ABVBattleSpawnPoint : public AActor
{
	GENERATED_BODY()

public:
	ABVBattleSpawnPoint();

	UFUNCTION(BlueprintPure, Category = "BV|Battle")
	FVector GetSpawnLocationForIndex(int32 Index) const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle")
	EBVBattleSide BattleSide = EBVBattleSide::Player;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle")
	FVector RowDirection = FVector::RightVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle", meta = (ClampMin = "1.0"))
	float UnitSpacing = 140.0f;
};
