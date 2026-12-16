#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "EWUnitInterface.generated.h"

class UEWHealthComponent;
class AEWLane;
class AAIController;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAttackFinished, AAIController*, AIController);

UINTERFACE(MinimalAPI)
class UEWUnitInterface : public UInterface
{
	GENERATED_BODY()
};

class ENTIREWORLD_API IEWUnitInterface
{
	GENERATED_BODY()

public:
	virtual bool IsUnitDead() const = 0;
	virtual float GetUnitVisionRadius() const = 0;
	virtual UEWHealthComponent* GetUnitHealthComponent() const = 0;

	virtual void IssueUnitMoveCommand(const FVector& Destination) = 0;
	virtual void IssueUnitAttackMoveCommand(const FVector& Destination) = 0;
	virtual void StopUnitCommand() = 0;
};

UINTERFACE(MinimalAPI)
class UEWUnitNavigation : public UInterface
{
	GENERATED_BODY()
};

class ENTIREWORLD_API IEWUnitNavigation
{
	GENERATED_BODY()

public:
	virtual bool IsManualUnit() const = 0;
	virtual AEWLane* GetAssignedLane() const = 0;
	virtual void ClearAssignedLane() = 0;
	virtual bool IsMoveCommandActive() const = 0;
	virtual bool IsAttackMoveCommandActive() const = 0;
	virtual FVector GetCommandDestination() const = 0;
	virtual bool IsRangedUnit() const = 0;
	virtual float GetProjectileRange() const = 0;
	virtual FOnAttackFinished& AttackFinished() = 0;
	virtual void Attack() = 0;
};

UINTERFACE(MinimalAPI)
class UEWUnitAnimation : public UInterface
{
	GENERATED_BODY()
};

class ENTIREWORLD_API IEWUnitAnimation
{
	GENERATED_BODY()

public:
	virtual void PlayFootstepSound() = 0;
	virtual void PlayAttackSound() = 0;
	virtual void PerformAttackHit() = 0;
	virtual void StartFadeOut() = 0;
};
