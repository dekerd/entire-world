// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/CityUI/EWConstructionMenuSlotWidget.h"
#include "EW/Contracts/EWPlayerPorts.h"
#include "EW/City/EWBuildingBase.h"
#include "EW/City/EWCityBase.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "EW/City/EWBuildingData.h"


void UEWConstructionMenuSlotWidget::InitSlot(UEWBuildingData* InData)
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

void UEWConstructionMenuSlotWidget::InitSlotForCity(UEWBuildingData* InData, AEWCityBase* InOwningCity)
{
	// 일반 InitSlot의 시각 세팅을 그대로 재사용한 뒤 City 컨텍스트만 덮어씀.
	InitSlot(InData);
	OwningCity = InOwningCity;
}

void UEWConstructionMenuSlotWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (BuildButton)
	{
		BuildButton->OnClicked.AddUniqueDynamic(this, &UEWConstructionMenuSlotWidget::OnButtonClicked);
	}
}

// EW: DP-BUILDUI
void UEWConstructionMenuSlotWidget::OnButtonClicked()
{
	if (!BuildingClass || !SlotData) return;

	IEWMenuActions* PC = Cast<IEWMenuActions>(GetOwningPlayer());
	if (!PC) return;

	if (AEWCityBase* City = OwningCity.Get())
	{
		PC->EnterCityBuildMode(City, BuildingClass, SlotData->ConstructionTime);
	}
}
