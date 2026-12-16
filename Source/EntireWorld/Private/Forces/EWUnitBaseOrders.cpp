#include "EW/Forces/EWUnitBase.h"
#include "EW/Navigation/EWAIController.h"
#include "Navigation/PathFollowingComponent.h" // FPathFollowingRequestResult 완전 정의 (MoveTo 반환형)
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "AbilitySystemInterface.h"
#include "EW/Combat/EWGASTags.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BrainComponent.h"
#include "EW/Contracts/EWCollision.h"
#include "Components/WidgetComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "EW/Contracts/EWCombatTargetInterface.h"
#include "EngineUtils.h"

void AEWUnitBase::IssueUnitMoveCommand(const FVector& Destination)
{
	IssueMoveCommand(Destination);
}

void AEWUnitBase::IssueUnitAttackMoveCommand(const FVector& Destination)
{
	IssueAttackMoveCommand(Destination);
}

void AEWUnitBase::StopUnitCommand()
{
	StopCommand();
}

void AEWUnitBase::IssueMoveCommand(const FVector& Destination)
{
	CurrentCommandMode = EEWUnitCommandMode::Move;
	bHasCommandDestination = true;
	CommandDestination = Destination;

	AEWAIController* AICon = Cast<AEWAIController>(GetController());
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

void AEWUnitBase::IssueAttackMoveCommand(const FVector& Destination)
{
	CurrentCommandMode = EEWUnitCommandMode::AttackMove;
	bHasCommandDestination = true;
	CommandDestination = Destination;

	AEWAIController* AICon = Cast<AEWAIController>(GetController());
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

void AEWUnitBase::StopCommand()
{
	CurrentCommandMode = EEWUnitCommandMode::HoldPosition;
	bHasCommandDestination = false;

	if (AEWAIController* AICon = Cast<AEWAIController>(GetController()))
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
void AEWUnitBase::TickCommandArrival()
{
	if (!bHasCommandDestination)
	{
		return;
	}

	if (CurrentCommandMode != EEWUnitCommandMode::Move &&
		CurrentCommandMode != EEWUnitCommandMode::AttackMove)
	{
		return;
	}

	if (FVector::Dist2D(GetActorLocation(), CommandDestination) > CommandArrivalRadius)
	{
		return;
	}

	CurrentCommandMode = EEWUnitCommandMode::HoldPosition;
	bHasCommandDestination = false;

	if (AEWAIController* AICon = Cast<AEWAIController>(GetController()))
	{
		if (UBlackboardComponent* BB = AICon->GetBlackboardComponent())
		{
			BB->SetValueAsBool(TEXT("bManualMoveActive"), false);
			BB->SetValueAsVector(TEXT("TargetLocation"), GetActorLocation());
		}
	}
}
