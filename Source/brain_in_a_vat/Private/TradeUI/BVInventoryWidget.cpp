// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/TradeUI/BVInventoryWidget.h"
#include "EW/Contracts/BVPlayerPorts.h"
#include "EW/Hero/BVHero.h"
#include "Components/WrapBox.h"
#include "EW/TradeUI/BVInventorySlotWidget.h"

void UBVInventoryWidget::RefreshInventory()
{

	if (!InventoryGrid || !EquippedGrid || !SlotWidgetClass) return;

	InventoryGrid->ClearChildren();
	EquippedGrid->ClearChildren();

	IBVMenuActions* PC = Cast<IBVMenuActions>(GetOwningPlayer());
	if (!PC || !PC->GetControlledHero()) return;

	ABVHero* Character = PC->GetControlledHero();

	for (UBVItemData* Item : Character->GetEquippedWeapons())
	{
		UBVInventorySlotWidget* NewSlot = CreateWidget<UBVInventorySlotWidget>(this, SlotWidgetClass);
		if (NewSlot)
		{
			NewSlot->UpdateSlot(Item, true);
			EquippedGrid->AddChildToWrapBox(NewSlot);
		}
	}

	for (UBVItemData* Item : Character->GetInventoryItems())
	{
		UBVInventorySlotWidget* NewSlot = CreateWidget<UBVInventorySlotWidget>(this, SlotWidgetClass);
		if (NewSlot)
		{
			NewSlot->UpdateSlot(Item, false);
			InventoryGrid->AddChildToWrapBox(NewSlot);
		}
	}
}

void UBVInventoryWidget::HandleOnAddItem()
{
	RefreshInventory();
}

void UBVInventoryWidget::NativeConstruct()
{
	Super::NativeConstruct();

	IBVMenuActions* PC = Cast<IBVMenuActions>(GetOwningPlayer());
	if (PC && PC->GetControlledHero())
	{
		PC->GetControlledHero()->OnInventoryUpdated.AddDynamic(this, &UBVInventoryWidget::HandleOnAddItem);
	}
	
}
