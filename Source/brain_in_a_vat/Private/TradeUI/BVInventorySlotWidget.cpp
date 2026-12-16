// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/TradeUI/BVInventorySlotWidget.h"

#include "EW/Contracts/BVPlayerPorts.h"
#include "EW/Hero/BVHero.h"
#include "Components/Image.h"
#include "EW/Hero/BVItemData.h"

void UBVInventorySlotWidget::UpdateSlot(class UBVItemData* InItemData, bool bInIsEquipped)
{
	ItemData = InItemData;
	bIsEquippedSlot = bInIsEquipped;
	
	if (ItemData && ItemIconImage)
	{
		ItemIconImage->SetBrushFromTexture(ItemData->ItemIcon);
	}
}

FReply UBVInventorySlotWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		IBVMenuActions* PC = Cast<IBVMenuActions>(GetOwningPlayer());
		if (PC && PC->GetControlledHero())
		{
			if (bIsEquippedSlot)
			{
				PC->GetControlledHero()->UnequipItem(ItemData);
			}
			else
			{
				PC->GetControlledHero()->EquipItem(ItemData);
			}
		}
		return FReply::Handled();
	}
	
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}
