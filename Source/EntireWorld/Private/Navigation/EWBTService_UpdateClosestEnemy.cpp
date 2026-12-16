// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Navigation/EWBTService_UpdateClosestEnemy.h"
#include "AIController.h"
#include "EW/Contracts/EWUnitInterface.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISense_Sight.h"
#include "BehaviorTree/BlackboardComponent.h"

UEWBTService_UpdateClosestEnemy::UEWBTService_UpdateClosestEnemy()
{
	NodeName = TEXT("Update Closest Enemy");
	Interval = 0.5f;
	bNotifyTick = true;
}

// EW: DP-BEHAVIOR
void UEWBTService_UpdateClosestEnemy::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	AAIController* AIController = OwnerComp.GetAIOwner();
	if (!AIController) return;

	APawn* Pawn = AIController->GetPawn();
	if (!Pawn) return;

	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	if (!Blackboard) return;

	UAIPerceptionComponent* Perception = AIController->GetPerceptionComponent();
	if (!Perception) return;

	// 플레이어 수동 이동 명령이 활성 중이면 perception 재타겟팅 억제.
	// BT의 수동 이동 분기가 MoveTo 완료 후 이 키를 해제한다.
	if (Blackboard->GetValueAsBool(TEXT("bManualMoveActive"))) return;

	if (IEWUnitNavigation* Autobot = Cast<IEWUnitNavigation>(Pawn))
	{
		if (Autobot->IsManualUnit())
		{
			if (Autobot->IsMoveCommandActive())
			{
				Blackboard->SetValueAsObject(TEXT("AttackTargetActor"), nullptr);
				Blackboard->SetValueAsVector(TEXT("TargetLocation"), Autobot->GetCommandDestination());
				return;
			}

			if (!Autobot->IsAttackMoveCommandActive())
			{
				Blackboard->SetValueAsObject(TEXT("AttackTargetActor"), nullptr);
				Blackboard->SetValueAsVector(TEXT("TargetLocation"), Pawn->GetActorLocation());
				return;
			}
		}
	}

	TArray<AActor*> Actors;
	Perception->GetCurrentlyPerceivedActors(UAISense_Sight::StaticClass(), Actors);

	float Closest = TNumericLimits<float>::Max();
	AActor* ClosestActor = nullptr;
	for (AActor* Actor : Actors)
	{
		if (!Actor || Actor == Pawn) continue;
		if (AIController->GetTeamAttitudeTowards(*Actor) != ETeamAttitude::Hostile) continue;
		if (IEWUnitInterface* TargetBot = Cast<IEWUnitInterface>(Actor))
		{
			if (TargetBot->IsUnitDead()) continue;
		}

		float Dist = FVector::DistSquared(Pawn->GetActorLocation(), Actor->GetActorLocation());
		if (Dist < Closest)
		{
			Closest = Dist;
			ClosestActor = Actor;
		}
	}

	Blackboard->SetValueAsObject(TEXT("AttackTargetActor"), ClosestActor);

	if (!ClosestActor)
	{
		if (IEWUnitNavigation* Autobot = Cast<IEWUnitNavigation>(Pawn))
		{
			if (Autobot->IsAttackMoveCommandActive())
			{
				Blackboard->SetValueAsVector(TEXT("TargetLocation"), Autobot->GetCommandDestination());
			}
		}
		return;
	}

	if (ClosestActor)
	{
		// 기본값: 적 위치로 이동 (멜리 유닛 / 원거리 폴백)
		Blackboard->SetValueAsVector(TEXT("TargetLocation"), ClosestActor->GetActorLocation());

		// 원거리 유닛: DA의 ProjectileRange 기준으로 사정거리 유지하도록 덮어쓰기
		if (IEWUnitNavigation* Autobot = Cast<IEWUnitNavigation>(Pawn))
		{
			if (Autobot->IsRangedUnit())
			{
				const float ProjRange = Autobot->GetProjectileRange();

				if (ProjRange > 0.f)
				{
					const FVector MyLoc = Pawn->GetActorLocation();
					const FVector EnemyLoc = ClosestActor->GetActorLocation();
					const float Dist = FVector::Dist(MyLoc, EnemyLoc);

					if (Dist <= ProjRange * 0.9f)
					{
						Blackboard->SetValueAsVector(TEXT("TargetLocation"), MyLoc);
					}
					else
					{
						const FVector Dir = (EnemyLoc - MyLoc).GetSafeNormal();
						Blackboard->SetValueAsVector(TEXT("TargetLocation"), EnemyLoc - Dir * ProjRange * 0.8f);
					}
				}
			}
		}
	}

}
