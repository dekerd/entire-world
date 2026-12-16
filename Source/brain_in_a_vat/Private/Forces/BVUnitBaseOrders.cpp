#include "EW/Forces/BVUnitBase.h"
#include "EW/Navigation/BVAIController.h"
#include "Navigation/PathFollowingComponent.h" // FPathFollowingRequestResult 완전 정의 (MoveTo 반환형)
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "AbilitySystemInterface.h"
#include "EW/Combat/GASTags.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BrainComponent.h"
#include "EW/Contracts/BVCollision.h"
#include "Components/WidgetComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "EW/Contracts/BVCombatTargetInterface.h"
#include "EngineUtils.h"

void ABVUnitBase::IssueUnitMoveCommand(const FVector& Destination)
{
	IssueMoveCommand(Destination);
}

void ABVUnitBase::IssueUnitAttackMoveCommand(const FVector& Destination)
{
	IssueAttackMoveCommand(Destination);
}

void ABVUnitBase::StopUnitCommand()
{
	StopCommand();
}

void ABVUnitBase::IssueMoveCommand(const FVector& Destination)
{
	CurrentCommandMode = EBVUnitCommandMode::Move;
	bHasCommandDestination = true;
	CommandDestination = Destination;

	ABVAIController* AICon = Cast<ABVAIController>(GetController());
	if (!AICon) return;

	if (UBlackboardComponent* BB = AICon->GetBlackboardComponent())
	{
		BB->SetValueAsObject(TEXT("AttackTargetActor"), nullptr);
		BB->SetValueAsBool(TEXT("bIsAttacking"), false);
		BB->SetValueAsBool(TEXT("bManualMoveActive"), true);
		BB->SetValueAsVector(TEXT("TargetLocation"), Destination);
	}

	FAIMoveRequest Req;
	Req.SetGoalLocation(Destination);
	Req.SetAcceptanceRadius(CommandArrivalRadius);
	Req.SetUsePathfinding(true);
	Req.SetAllowPartialPath(true);
	AICon->MoveTo(Req);
}

void ABVUnitBase::IssueAttackMoveCommand(const FVector& Destination)
{
	CurrentCommandMode = EBVUnitCommandMode::AttackMove;
	bHasCommandDestination = true;
	CommandDestination = Destination;

	ABVAIController* AICon = Cast<ABVAIController>(GetController());
	if (!AICon) return;

	AICon->ClearFocus(EAIFocusPriority::Gameplay);
	if (UBlackboardComponent* BB = AICon->GetBlackboardComponent())
	{
		BB->SetValueAsObject(TEXT("AttackTargetActor"), nullptr);
		BB->SetValueAsBool(TEXT("bIsAttacking"), false);
		BB->SetValueAsBool(TEXT("bManualMoveActive"), false);
		BB->SetValueAsVector(TEXT("TargetLocation"), Destination);
	}

	FAIMoveRequest Req;
	Req.SetGoalLocation(Destination);
	Req.SetAcceptanceRadius(CommandArrivalRadius);
	Req.SetUsePathfinding(true);
	Req.SetAllowPartialPath(true);
	AICon->MoveTo(Req);
}

void ABVUnitBase::StopCommand()
{
	CurrentCommandMode = EBVUnitCommandMode::HoldPosition;
	bHasCommandDestination = false;

	if (ABVAIController* AICon = Cast<ABVAIController>(GetController()))
	{
		AICon->StopMovement();
		AICon->ClearFocus(EAIFocusPriority::Gameplay);
		if (UBlackboardComponent* BB = AICon->GetBlackboardComponent())
		{
			BB->SetValueAsObject(TEXT("AttackTargetActor"), nullptr);
			BB->SetValueAsBool(TEXT("bIsAttacking"), false);
			BB->SetValueAsBool(TEXT("bManualMoveActive"), false);
			BB->SetValueAsVector(TEXT("TargetLocation"), GetActorLocation());
		}
	}

	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->StopMovementImmediately();
		Move->Velocity = FVector::ZeroVector;
	}
}

// EW: DP-ORDERS
void ABVUnitBase::TickCommandArrival()
{
	if (!bHasCommandDestination)
	{
		return;
	}

	if (CurrentCommandMode != EBVUnitCommandMode::Move &&
		CurrentCommandMode != EBVUnitCommandMode::AttackMove)
	{
		return;
	}

	if (FVector::Dist2D(GetActorLocation(), CommandDestination) > CommandArrivalRadius)
	{
		return;
	}

	CurrentCommandMode = EBVUnitCommandMode::HoldPosition;
	bHasCommandDestination = false;

	if (ABVAIController* AICon = Cast<ABVAIController>(GetController()))
	{
		if (UBlackboardComponent* BB = AICon->GetBlackboardComponent())
		{
			BB->SetValueAsBool(TEXT("bManualMoveActive"), false);
			BB->SetValueAsVector(TEXT("TargetLocation"), GetActorLocation());
		}
	}
}
