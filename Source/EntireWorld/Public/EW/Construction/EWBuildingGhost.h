// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EWBuildingGhost.generated.h"

UCLASS()
class ENTIREWORLD_API AEWBuildingGhost : public AActor
{
	GENERATED_BODY()

public:
	AEWBuildingGhost();

	void InitGhost(UStaticMesh* InMesh, UMaterialInterface* InGhostMaterial);
	
	void SetValid(bool bIsValid);

protected:

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> SceneRootComponent;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<class UStaticMeshComponent> MeshComponent;

	UPROPERTY()
	TObjectPtr<class UMaterialInstanceDynamic> GhostMaterialInstance;
};
