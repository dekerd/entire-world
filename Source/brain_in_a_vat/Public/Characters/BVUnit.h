#pragma once

#include "CoreMinimal.h"
#include "Characters/BVUnitBase.h"
#include "BVUnit.generated.h"

UCLASS()
class BRAIN_IN_A_VAT_API ABVUnit : public ABVUnitBase
{
	GENERATED_BODY()

public:
	ABVUnit();

protected:
	virtual void HandleDeathRewards() override;

	void SpawnItemDrops();
	FVector ResolveItemDropOrigin() const;
};
