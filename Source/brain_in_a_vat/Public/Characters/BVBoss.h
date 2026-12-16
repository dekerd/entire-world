#pragma once

#include "CoreMinimal.h"
#include "Characters/BVUnit.h"
#include "BVBoss.generated.h"

UCLASS()
class BRAIN_IN_A_VAT_API ABVBoss : public ABVUnit
{
	GENERATED_BODY()

public:
	ABVBoss();

protected:
	virtual void HandleDeathRewards() override;
};
