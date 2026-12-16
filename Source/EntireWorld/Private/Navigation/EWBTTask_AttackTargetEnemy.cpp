// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Navigation/EWBTTask_AttackTargetEnemy.h"
#include "EW/Contracts/EWUnitInterface.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"

UEWBTTask_AttackTargetEnemy::UEWBTTask_AttackTargetEnemy()
{

}

EBTNodeResult::Type UEWBTTask_AttackTargetEnemy::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	if (!AIController) return EBTNodeResult::Failed;

	APawn* Pawn = AIController->GetPawn();
	if (!Pawn) return EBTNodeResult::Failed;

	IEWUnitNavigation* Autobot = Cast<IEWUnitNavigation>(Pawn);
	if (!Autobot) return EBTNodeResult::Failed;

	UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
	AActor* TargetActor = Cast<AActor>(BB->GetValueAsObject(TEXT("AttackTargetActor")));
	if (TargetActor)
	{
		AIController->SetFocus(TargetActor);
	}

	// 원거리 유닛: 멜리 몽타주(Attack)를 재생하지 않는다.
	// 또한 BT가 곧장 MoveTo로 다시 접근하지 않도록 즉시 정지시키고, Succeed로 빠져나간다.
	if (Autobot->IsRangedUnit())
	{
		AIController->StopMovement();
		return EBTNodeResult::Succeeded;
	}

	Autobot->AttackFinished().AddUniqueDynamic(this, &UEWBTTask_AttackTargetEnemy::HandleAttackFinished);
	Autobot->Attack();

	return EBTNodeResult::InProgress;
}

void UEWBTTask_AttackTargetEnemy::HandleAttackFinished(AAIController* AIController)
{
	if (!AIController) return;

	AIController->ClearFocus(EAIFocusPriority::Gameplay);

	UBrainComponent* BrainComp = AIController->GetBrainComponent();
	UBehaviorTreeComponent* BTComp = Cast<UBehaviorTreeComponent>(BrainComp);
	if (!BTComp) return;

	FinishLatentTask(*BTComp, EBTNodeResult::Succeeded);
}
