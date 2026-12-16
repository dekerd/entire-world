// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EWHealthBarWidget.generated.h"

class UProgressBar;
class UEWHealthComponent;;

/**
 * 
 */
UCLASS()
class ENTIREWORLD_API UEWHealthBarWidget : public UUserWidget
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, Category = "UI")
	void InitWithHealthComponent(UEWHealthComponent* InHealthComponent);

protected:

	UPROPERTY(meta = (BindWidget))
	UProgressBar* HealthProgressBar;

	UFUNCTION()
	void HandleHealthChanged(float NewRatio);
	
	UPROPERTY()
	UEWHealthComponent* HealthComponent;
};
