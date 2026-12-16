// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EW/Combat/EWProjectileBase.h"
#include "EWDefaultMissile.generated.h"

UCLASS(Blueprintable, BlueprintType)
class ENTIREWORLD_API AEWDefaultMissile : public AEWProjectileBase
{
	GENERATED_BODY()

public:

	AEWDefaultMissile();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;
};
