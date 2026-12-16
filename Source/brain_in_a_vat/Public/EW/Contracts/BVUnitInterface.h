#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "BVUnitInterface.generated.h"

class UBVHealthComponent;
class ABVLane;
class AAIController;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAttackFinished, AAIController*, AIController);

UINTERFACE(MinimalAPI)
class UBVUnitInterface : public UInterface
{
	GENERATED_BODY()
};

class BRAIN_IN_A_VAT_API IBVUnitInterface
{
	GENERATED_BODY()

public:
	virtual bool IsUnitDead() const = 0;
	virtual float GetUnitVisionRadius() const = 0;
	virtual UBVHealthComponent* GetUnitHealthComponent() const = 0;

	virtual void IssueUnitMoveCommand(const FVector& Destination) = 0;
	virtual void IssueUnitAttackMoveCommand(const FVector& Destination) = 0;
	virtual void StopUnitCommand() = 0;
};

UINTERFACE(MinimalAPI)
class UBVUnitNavigation : public UInterface
{
	GENERATED_BODY()
};

class BRAIN_IN_A_VAT_API IBVUnitNavigation
{
	GENERATED_BODY()

public:
	virtual bool IsManualUnit() const = 0;
	virtual ABVLane* GetAssignedLane() const = 0;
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
class UBVUnitAnimation : public UInterface
{
	GENERATED_BODY()
};

class BRAIN_IN_A_VAT_API IBVUnitAnimation
{
	GENERATED_BODY()

public:
	virtual void PlayFootstepSound() = 0;
	virtual void PlayAttackSound() = 0;
	virtual void PerformAttackHit() = 0;
	virtual void StartFadeOut() = 0;
};
