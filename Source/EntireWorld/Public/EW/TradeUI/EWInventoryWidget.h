// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EWInventoryWidget.generated.h"

/**
 * 
 */
UCLASS()
class ENTIREWORLD_API UEWInventoryWidget : public UUserWidget
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable)
	void RefreshInventory();

	UFUNCTION()
	void HandleOnAddItem();

	void NativeConstruct() override;

protected:

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<class UWrapBox> InventoryGrid;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<class UWrapBox> EquippedGrid;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<class UEWInventorySlotWidget> SlotWidgetClass;
	
};
