// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "EWBTTask_AttackTargetEnemy.generated.h"

/**
 * 
 */
UCLASS()
class ENTIREWORLD_API UEWBTTask_AttackTargetEnemy : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UEWBTTask_AttackTargetEnemy();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	UFUNCTION()
	void HandleAttackFinished(AAIController* AIController);
};
