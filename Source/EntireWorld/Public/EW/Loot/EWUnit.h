#pragma once

#include "CoreMinimal.h"
#include "EW/Forces/EWUnitBase.h"
#include "EWUnit.generated.h"

UCLASS()
class ENTIREWORLD_API AEWUnit : public AEWUnitBase
{
	GENERATED_BODY()

public:
	AEWUnit();

protected:
	virtual void HandleDeathRewards() override;

	void SpawnItemDrops();
	FVector ResolveItemDropOrigin() const;
};
