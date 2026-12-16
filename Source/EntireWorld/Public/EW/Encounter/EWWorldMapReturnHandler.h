#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EWWorldMapReturnHandler.generated.h"

UCLASS(Blueprintable)
class ENTIREWORLD_API AEWWorldMapReturnHandler : public AActor
{
	GENERATED_BODY()

public:
	AEWWorldMapReturnHandler();

protected:
	virtual void BeginPlay() override;

public:
	UFUNCTION(BlueprintCallable, Category = "EW|World Map")
	bool RestorePlayerToSavedReturnTransform();

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World Map")
	bool bRestoreOnBeginPlay = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World Map")
	bool bClearReturnStateAfterRestore = true;
};
