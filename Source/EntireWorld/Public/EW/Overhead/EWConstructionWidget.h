// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EWConstructionWidget.generated.h"

class UProgressBar;
/**
 * 
 */
UCLASS()
class ENTIREWORLD_API UEWConstructionWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetProgress(float InPercent);
	void SetHealth(float InPercent);

protected:

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> ConstructionProgressBar;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> HealthBar;
};
