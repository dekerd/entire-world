// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EW/Combat/EWProjectileBase.h"
#include "EWLaserBeamBase.generated.h"

UCLASS()
class ENTIREWORLD_API AEWLaserBeamBase : public AEWProjectileBase
{
	GENERATED_BODY()

public:

	AEWLaserBeamBase();

	void InitBeamEnd(const FVector& StartLocation, const FVector& EndLocation);

protected:
	
	UPROPERTY(VisibleAnywhere, Category = "Projectile")
	TObjectPtr<class UNiagaraComponent> NiagaraComponent;
};
