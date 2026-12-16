// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "EWBTTask_GetCubeLocation.generated.h"

/**
 * 
 */
UCLASS()
class ENTIREWORLD_API UEWBTTask_GetCubeLocation : public UBTTaskNode
{
	GENERATED_BODY()

public:

	UEWBTTask_GetCubeLocation();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};
