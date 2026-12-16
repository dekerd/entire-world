#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EW/Contracts/EWCombatTargetInterface.h"
#include "EWStructureTarget.generated.h"

UCLASS(Abstract)
class ENTIREWORLD_API AEWStructureTarget : public AActor, public IEWCombatTargetInterface
{
	GENERATED_BODY()

public:
	virtual void HandleHealthDepleted() PURE_VIRTUAL(AEWStructureTarget::HandleHealthDepleted, );
};
