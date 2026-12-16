// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EWShopWidget.generated.h"

class AEWNPCBase;
class UImage;
class UButton;
/**
 * 
 */
UCLASS()
class ENTIREWORLD_API UEWShopWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Shop")
	void InitShop(AEWNPCBase* InNPC);

protected:
	
	// Called when the widget is constructed
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> CloseButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> NPC_PortraitImage;

	UFUNCTION()
	void OnCloseButtonClicked();
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<class UWrapBox> ItemGrid;
	
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<class UEWShopSlotWidget> ShopSlotClass;


};
