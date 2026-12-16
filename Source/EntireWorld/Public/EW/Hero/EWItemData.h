// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "EWItemData.generated.h"

class AEWItemActor;

/**
 * 
 */

UENUM(BlueprintType)
enum class EEWItemType : uint8 {Weapon, Armor, Consumable};


UCLASS()
class ENTIREWORLD_API UEWItemData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText ItemName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	TObjectPtr<UTexture2D> ItemIcon;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	TObjectPtr<UTexture2D> ItemFullImage;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (MultiLine = "true"))
	FText ItemDescription;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	int32 ItemPrice = 100;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	TObjectPtr<UStaticMesh> PickupMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	TSubclassOf<AEWItemActor> PickupActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	FVector PickupMeshRelativeLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	FRotator PickupMeshRelativeRotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	FVector PickupMeshScale = FVector::OneVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup", meta = (ClampMin = "0.0"))
	float PickupCollisionRadiusOverride = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup", meta = (ClampMin = "0.0"))
	float PickupCollisionPadding = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup|Motion")
	float BobbingAmplitude = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup|Motion", meta = (ClampMin = "0.0"))
	float BobbingFrequency = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup|Motion")
	float RotationRate = 45.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup|Drop", meta = (ClampMin = "0.0"))
	float DropPopHeight = 160.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup|Drop", meta = (ClampMin = "0.01"))
	float DropPopDuration = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup|Drop", meta = (ClampMin = "0.0"))
	float DropScatterRadius = 120.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup|Drop", meta = (ClampMin = "0.0"))
	float DropPickupDelay = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	EEWItemType ItemType;
	
	// 무기용 투사체 DA. 스폰 시 EWProjectileBase 기본 클래스에 이 데이터를 주입해 구성한다.
	// 사거리/데미지/발사간격 등 무기 스펙은 모두 이 DA 안에서 설정.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<class UEWProjectileData> WeaponData;

};
