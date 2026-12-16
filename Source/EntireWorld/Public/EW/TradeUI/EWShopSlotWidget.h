// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EWShopSlotWidget.generated.h"

/**
 * 
 */
UCLASS()
class ENTIREWORLD_API UEWShopSlotWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	void UpdateSlot(class UEWItemData* InItemData);

protected:
	virtual void NativeConstruct() override;

	UFUNCTION()
	void OnItemButtonClicked();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<class UImage> ItemIconImage;
	
	UPROPERTY()
	TObjectPtr<class UEWItemData> ItemData;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<class UButton> ItemButton;

	UPROPERTY(EditDefaultsOnly, Category = "Tooltip")
	TSubclassOf<class UEWShopTooltipWidget> TooltipClass;
};
