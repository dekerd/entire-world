// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "EWBTTask_MoveToCube.generated.h"

/**
 * 
 */
UCLASS()
class ENTIREWORLD_API UEWBTTask_MoveToCube : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UEWBTTask_MoveToCube();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};
