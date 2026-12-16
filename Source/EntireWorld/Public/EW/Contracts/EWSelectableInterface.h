#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "EWSelectableInterface.generated.h"

UINTERFACE()
class UEWSelectableInterface : public UInterface
{
	GENERATED_BODY()
};

class ENTIREWORLD_API IEWSelectableInterface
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
