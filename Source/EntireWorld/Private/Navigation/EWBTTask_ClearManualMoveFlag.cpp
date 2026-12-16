// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Navigation/EWBTTask_ClearManualMoveFlag.h"
#include "BehaviorTree/BlackboardComponent.h"

UEWBTTask_ClearManualMoveFlag::UEWBTTask_ClearManualMoveFlag()
{
	NodeName = TEXT("Clear Manual Move Flag");
}

EBTNodeResult::Type UEWBTTask_ClearManualMoveFlag::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
	if (!BB) return EBTNodeResult::Failed;

	BB->SetValueAsBool(TEXT("bManualMoveActive"), false);
	return EBTNodeResult::Succeeded;
}
