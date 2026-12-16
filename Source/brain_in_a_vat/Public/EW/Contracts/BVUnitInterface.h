#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "BVUnitInterface.generated.h"

class UBVHealthComponent;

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
