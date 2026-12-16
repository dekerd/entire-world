#pragma once

#include "CoreMinimal.h"
#include "EW/Loot/EWUnit.h"
#include "EWBoss.generated.h"

UCLASS()
class ENTIREWORLD_API AEWBoss : public AEWUnit
{
	GENERATED_BODY()

public:
	AEWBoss();

protected:
	virtual void HandleDeathRewards() override;
};
