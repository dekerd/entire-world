// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EWNameWidget.generated.h"

class UTextBlock;
/**
 * 
 */
UCLASS()
class ENTIREWORLD_API UEWNameWidget : public UUserWidget
{
	GENERATED_BODY()

public:

	UPROPERTY(meta = (BindWidget))
	UTextBlock* BuildingNameText;

	void SetBuildingName(FText NewName);
};
