#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "BVPlayerData.generated.h"

class UAnimInstance;
class USkeletalMesh;
class UTexture2D;
class UUserWidget;

/**
 * Data asset for tuning the hero/player character.
 */
UCLASS(BlueprintType)
class BRAIN_IN_A_VAT_API UBVPlayerData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Info")
	FName PlayerName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Info")
	TObjectPtr<UTexture2D> PlayerIcon;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Info", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<USkeletalMesh> CharacterMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TSubclassOf<UAnimInstance> AnimClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	FRotator MeshRelativeRotation = FRotator(0.f, -90.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual", meta = (ClampMin = "0.01"))
	float CharacterScale = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	FVector MeshGroundOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Collision", meta = (ClampMin = "1.0"))
	float CapsuleRadius = 42.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Collision", meta = (ClampMin = "1.0"))
	float CapsuleHalfHeight = 96.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats|Health", meta = (ClampMin = "0.0"))
	float MaxHealth = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats|Health")
	float HealthRegen = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats|Mana", meta = (ClampMin = "0.0"))
	float MaxMana = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats|Mana")
	float ManaRegen = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats|Combat")
	float Damage = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats|Combat")
	float Defense = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats|Combat", meta = (ClampMin = "0.01"))
	float AttackSpeed = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats|Combat", meta = (ClampMin = "0.0"))
	float AttackRange = 1500.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats|Movement", meta = (ClampMin = "0.0"))
	float MovementSpeed = 600.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats|Movement")
	float RotationRateYaw = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats|Movement")
	float JumpZVelocity = 400.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats|Movement", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float AirControl = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats|Movement", meta = (ClampMin = "0.0"))
	float BrakingDecelerationWalking = 2000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats|Movement", meta = (ClampMin = "0.0"))
	float MinAnalogWalkSpeed = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats|Vision", meta = (ClampMin = "0.0"))
	float VisionRadius = 1500.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UUserWidget> OverheadWidgetClass;
};
