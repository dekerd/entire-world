#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EW/Contracts/BVCombatTargetInterface.h"
#include "BVStructureTarget.generated.h"

UCLASS(Abstract)
class BRAIN_IN_A_VAT_API ABVStructureTarget : public AActor, public IBVCombatTargetInterface
{
	GENERATED_BODY()

public:
	virtual void HandleHealthDepleted() PURE_VIRTUAL(ABVStructureTarget::HandleHealthDepleted, );
};
