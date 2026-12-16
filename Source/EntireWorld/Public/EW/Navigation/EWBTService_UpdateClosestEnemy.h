// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "EWBTService_UpdateClosestEnemy.generated.h"

/**
 * 
 */
UCLASS()
class ENTIREWORLD_API UEWBTService_UpdateClosestEnemy : public UBTService
{
	GENERATED_BODY()

public:
	UEWBTService_UpdateClosestEnemy();

protected:
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
};
