// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/TradeUI/EWInventorySlotWidget.h"

#include "EW/Contracts/EWPlayerPorts.h"
#include "EW/Hero/EWHero.h"
#include "Components/Image.h"
#include "EW/Hero/EWItemData.h"

void UEWInventorySlotWidget::UpdateSlot(class UEWItemData* InItemData, bool bInIsEquipped)
{
	ItemData = InItemData;
	bIsEquippedSlot = bInIsEquipped;
	
	if (ItemData && ItemIconImage)
	{
		ItemIconImage->SetBrushFromTexture(ItemData->ItemIcon);
	}
}

FReply UEWInventorySlotWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		IEWMenuActions* PC = Cast<IEWMenuActions>(GetOwningPlayer());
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
