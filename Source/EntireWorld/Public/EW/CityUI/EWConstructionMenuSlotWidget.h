// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EW/Construction/EWBuildingMenuData.h"
#include "EWConstructionMenuSlotWidget.generated.h"

class AEWBuildingBase;
class AEWCityBase;
class UButton;
class UImage;
class UTextBlock;

/**
 * 
 */
UCLASS()
class ENTIREWORLD_API UEWConstructionMenuSlotWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Build")
	void InitSlot(class UEWBuildingData* InData);

	// City 패널에서 호출하는 초기화. 슬롯 클릭 시 AEWPlayerController::EnterCityBuildMode 경로로 라우팅.
	// InOwningCity가 nullptr이면 일반 InitSlot과 동치(Hero 빌드 모드).
	UFUNCTION(BlueprintCallable, Category = "Build")
	void InitSlotForCity(class UEWBuildingData* InData, AEWCityBase* InOwningCity);

protected:
	virtual void NativeConstruct() override;

	UFUNCTION()
	void OnButtonClicked();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> BuildButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> BuildingIcon;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> BuildingNameText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> CostText;

	UPROPERTY()
	TSubclassOf<AEWBuildingBase> BuildingClass;

	UPROPERTY()
	TObjectPtr<class UEWBuildingData> SlotData;

	// 이 슬롯이 속한 도시(있으면 city build 경로). 일반 빌드 메뉴에선 비어있음.
	TWeakObjectPtr<AEWCityBase> OwningCity;
};
