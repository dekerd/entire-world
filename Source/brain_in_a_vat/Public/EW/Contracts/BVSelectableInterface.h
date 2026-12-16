#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "BVSelectableInterface.generated.h"

UINTERFACE()
class UBVSelectableInterface : public UInterface
{
	GENERATED_BODY()
};

class BRAIN_IN_A_VAT_API IBVSelectableInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Selection")
	bool IsSelectable() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Selection")
	void SetSelected(bool bInSelected);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Selection")
	void SetHovered(bool bInHovered);
};
