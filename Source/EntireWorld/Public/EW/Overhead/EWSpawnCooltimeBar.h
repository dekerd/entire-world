// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EWSpawnCooltimeBar.generated.h"

/**
 * 
 */
UCLASS()
class ENTIREWORLD_API UEWSpawnCooltimeBar : public UUserWidget
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable)
	void SetProgress(float InPercent);

protected:

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<class UProgressBar> ProgressBar;
};
