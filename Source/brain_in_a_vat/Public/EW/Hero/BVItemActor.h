// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EW/Contracts/BVSelectableInterface.h"
#include "BVItemActor.generated.h"

UCLASS()
class BRAIN_IN_A_VAT_API ABVItemActor : public AActor, public IBVSelectableInterface
{
	GENERATED_BODY()

// Constructor and Functions
public:
	ABVItemActor();

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaTime) override;

// Components
public:
	
protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<class USphereComponent> SphereComponent;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> MeshComponent;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<class URotatingMovementComponent> RotatingComponent;

// Item Data
public:
	
	UFUNCTION(BlueprintPure, Category = "Item")
	class UBVItemData* GetItemData() const { return ItemData; }

	UFUNCTION(BlueprintCallable, Category = "Item")
	void SetItemData(class UBVItemData* NewItemData);

	UFUNCTION(BlueprintCallable, Category = "Item|Drop")
	void PlayDropPop(const FVector& DropOrigin, float ScatterRadiusOverride = -1.f);

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	TObjectPtr<class UBVItemData> ItemData;


// Item Mesh Property and Interaction
public:

protected:
	UPROPERTY(EditAnywhere, Category = "Movement")
	float BobbingAmplitude = 10.f;

	UPROPERTY(EditAnywhere, Category = "Movement")
	float BobbingFrequency = 2.0f;

	UPROPERTY(EditAnywhere, Category = "Movement")
	float RotationRate = 45.f;

	float RunningTime = 0.0f;
	FVector InitialRelativeLocation;

	UPROPERTY(EditAnywhere, Category = "Drop", meta = (ClampMin = "0.0"))
	float DropPopHeight = 160.f;

	UPROPERTY(EditAnywhere, Category = "Drop", meta = (ClampMin = "0.01"))
	float DropPopDuration = 0.45f;

	UPROPERTY(EditAnywhere, Category = "Drop", meta = (ClampMin = "0.0"))
	float DropScatterRadius = 120.f;

	UPROPERTY(EditAnywhere, Category = "Drop", meta = (ClampMin = "0.0"))
	float DropPickupDelay = 0.35f;

	bool bIsDropPopping = false;
	float DropPopElapsed = 0.f;
	float DropPickupDelayRemaining = 0.f;
	FVector DropPopStartLocation = FVector::ZeroVector;
	FVector DropPopEndLocation = FVector::ZeroVector;

	virtual bool IsSelectable_Implementation() const override { return !IsActorBeingDestroyed(); }
	virtual void SetSelected_Implementation(bool bInSelected) override;
	virtual void SetHovered_Implementation(bool bInHovered) override;

	void ApplySelectionVisual();
	void ApplyItemData();

	bool bIsSelected = false;
	bool bIsHovered = false;
	
	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* OverlappedComponent,
						AActor* OtherActor,
						UPrimitiveComponent* OtherComp,
						int32 OtherBodyIndex,
						bool bFromSweep,
						const FHitResult& SweepResult);


};
