#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BVWorldMapReturnHandler.generated.h"

UCLASS(Blueprintable)
class BRAIN_IN_A_VAT_API ABVWorldMapReturnHandler : public AActor
{
	GENERATED_BODY()

public:
	ABVWorldMapReturnHandler();

protected:
	virtual void BeginPlay() override;

public:
	UFUNCTION(BlueprintCallable, Category = "BV|World Map")
	bool RestorePlayerToSavedReturnTransform();

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World Map")
	bool bRestoreOnBeginPlay = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World Map")
	bool bClearReturnStateAfterRestore = true;
};
