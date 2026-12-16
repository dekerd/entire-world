// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/TradeUI/EWInventoryWidget.h"
#include "EW/Contracts/EWPlayerPorts.h"
#include "EW/Hero/EWHero.h"
#include "Components/WrapBox.h"
#include "EW/TradeUI/EWInventorySlotWidget.h"

void UEWInventoryWidget::RefreshInventory()
{

	if (!InventoryGrid || !EquippedGrid || !SlotWidgetClass) return;

	InventoryGrid->ClearChildren();
	EquippedGrid->ClearChildren();

	IEWMenuActions* PC = Cast<IEWMenuActions>(GetOwningPlayer());
	if (!PC || !PC->GetControlledHero()) return;

	AEWHero* Character = PC->GetControlledHero();

	for (UEWItemData* Item : Character->GetEquippedWeapons())
	{
		UEWInventorySlotWidget* NewSlot = CreateWidget<UEWInventorySlotWidget>(this, SlotWidgetClass);
		if (NewSlot)
		{
			NewSlot->UpdateSlot(Item, true);
			EquippedGrid->AddChildToWrapBox(NewSlot);
		}
	}

	for (UEWItemData* Item : Character->GetInventoryItems())
	{
		UEWInventorySlotWidget* NewSlot = CreateWidget<UEWInventorySlotWidget>(this, SlotWidgetClass);
		if (NewSlot)
		{
			NewSlot->UpdateSlot(Item, false);
			InventoryGrid->AddChildToWrapBox(NewSlot);
		}
	}
}

void UEWInventoryWidget::HandleOnAddItem()
{
	RefreshInventory();
}

void UEWInventoryWidget::NativeConstruct()
{
	Super::NativeConstruct();

	IEWMenuActions* PC = Cast<IEWMenuActions>(GetOwningPlayer());
	if (PC && PC->GetControlledHero())
	{
		PC->GetControlledHero()->OnInventoryUpdated.AddDynamic(this, &UEWInventoryWidget::HandleOnAddItem);
	}
	
}
