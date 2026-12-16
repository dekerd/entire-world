// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/CityUI/BVConstructionMenuSlotWidget.h"
#include "EW/Orders/BVPlayerController.h"
#include "EW/Construction/BVBuildingBase.h"
#include "EW/City/BVCityBase.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "EW/Construction/BVBuildingData.h"


void UBVConstructionMenuSlotWidget::InitSlot(UBVBuildingData* InData)
{
	OwningCity.Reset(); // 일반 빌드 모드 = 도시 없음.

	SlotData = InData;
	if (!SlotData) return;

	BuildingClass = SlotData->BuildingClass;

	if (BuildingIcon && SlotData->BuildingIcon)
		BuildingIcon->SetBrushFromTexture(SlotData->BuildingIcon);

	if (BuildingNameText)
		BuildingNameText->SetText(SlotData->BuildingName);

	if (CostText)
		CostText->SetText(FText::AsNumber(SlotData->ConstructionCost));
}

void UBVConstructionMenuSlotWidget::InitSlotForCity(UBVBuildingData* InData, ABVCityBase* InOwningCity)
{
	// 일반 InitSlot의 시각 세팅을 그대로 재사용한 뒤 City 컨텍스트만 덮어씀.
	InitSlot(InData);
	OwningCity = InOwningCity;
}

void UBVConstructionMenuSlotWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (BuildButton)
	{
		BuildButton->OnClicked.AddUniqueDynamic(this, &UBVConstructionMenuSlotWidget::OnButtonClicked);
	}
}

void UBVConstructionMenuSlotWidget::OnButtonClicked()
{
	if (!BuildingClass || !SlotData) return;

	ABVPlayerController* PC = Cast<ABVPlayerController>(GetOwningPlayer());
	if (!PC) return;

	if (ABVCityBase* City = OwningCity.Get())
	{
		PC->EnterCityBuildMode(City, BuildingClass, SlotData->ConstructionTime);
	}
}
