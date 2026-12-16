// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EWGoldPopupWidget.generated.h"

/**
 * 
 */
UCLASS()
class ENTIREWORLD_API UEWGoldPopupWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	
	void InitPopup(int32 Amount, FVector WorldLocation);
	
protected:

	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	FVector TargetWorldLocation;

	UPROPERTY(meta = (BindWidget))
	class UTextBlock* GoldAmountText;
	
};
