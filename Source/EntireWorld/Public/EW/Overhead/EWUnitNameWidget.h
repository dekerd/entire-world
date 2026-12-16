// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EWUnitNameWidget.generated.h"

/**
 * 
 */
UCLASS()
class ENTIREWORLD_API UEWUnitNameWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	
	UPROPERTY(meta = (BindWidget))
	class UTextBlock* UnitNameText;

	void SetUnitName(FText NewName);
};
