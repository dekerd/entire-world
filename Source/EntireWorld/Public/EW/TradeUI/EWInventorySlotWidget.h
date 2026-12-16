// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EWInventorySlotWidget.generated.h"

/**
 * 
 */
UCLASS()
class ENTIREWORLD_API UEWInventorySlotWidget : public UUserWidget
{
	GENERATED_BODY()

public:

	void UpdateSlot(class UEWItemData* InItemData, bool bInIsEquipped);

protected:

	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	UPROPERTY()
	bool bIsEquippedSlot = false;

	UPROPERTY()
	TObjectPtr<class UEWItemData> ItemData;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<class UImage> ItemIconImage;
};
