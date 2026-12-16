// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/TradeUI/EWShopWidget.h"
#include "EW/Forces/EWNPCBase.h"
#include "EW/Contracts/EWPlayerPorts.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/WrapBox.h"
#include "EW/Hero/EWItemData.h"
#include "EW/TradeUI/EWShopSlotWidget.h"

void UEWShopWidget::InitShop(AEWNPCBase* InNPC)
{
	if (InNPC && NPC_PortraitImage)
	{
		NPC_PortraitImage->SetBrushFromTexture(InNPC->NPCPortrait);
	}

	// 2. Populate the Item Grid
	if (ItemGrid && ShopSlotClass)
	{
		ItemGrid->ClearChildren();
		
		for (UEWItemData* Item : InNPC->ShopItems)
		{
			if (!Item) continue;
			
			UEWShopSlotWidget* NewSlot = CreateWidget<UEWShopSlotWidget>(this, ShopSlotClass);
			if (NewSlot)
			{
				NewSlot->UpdateSlot(Item);
				ItemGrid->AddChildToWrapBox(NewSlot);
			}
		}
	}
}

void UEWShopWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// Bind the click event to the CloseButton
	if (CloseButton)
	{
		CloseButton->OnClicked.AddDynamic(this, &UEWShopWidget::OnCloseButtonClicked);
	}
}

void UEWShopWidget::OnCloseButtonClicked()
{
	// Get the player controller and call CloseShopUI
	if (IEWMenuActions* PC = Cast<IEWMenuActions>(GetOwningPlayer()))
	{
		PC->CloseShopUI();
	}
}
