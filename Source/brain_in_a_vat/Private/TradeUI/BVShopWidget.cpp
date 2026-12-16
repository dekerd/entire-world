// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/TradeUI/BVShopWidget.h"
#include "EW/Forces/BVNPCBase.h"
#include "EW/Orders/BVPlayerController.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/WrapBox.h"
#include "EW/Hero/BVItemData.h"
#include "EW/TradeUI/BVShopSlotWidget.h"

void UBVShopWidget::InitShop(ABVNPCBase* InNPC)
{
	if (InNPC && NPC_PortraitImage)
	{
		NPC_PortraitImage->SetBrushFromTexture(InNPC->NPCPortrait);
	}

	// 2. Populate the Item Grid
	if (ItemGrid && ShopSlotClass)
	{
		ItemGrid->ClearChildren();
		
		for (UBVItemData* Item : InNPC->ShopItems)
		{
			if (!Item) continue;
			
			UBVShopSlotWidget* NewSlot = CreateWidget<UBVShopSlotWidget>(this, ShopSlotClass);
			if (NewSlot)
			{
				NewSlot->UpdateSlot(Item);
				ItemGrid->AddChildToWrapBox(NewSlot);
			}
		}
	}
}

void UBVShopWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// Bind the click event to the CloseButton
	if (CloseButton)
	{
		CloseButton->OnClicked.AddDynamic(this, &UBVShopWidget::OnCloseButtonClicked);
	}
}

void UBVShopWidget::OnCloseButtonClicked()
{
	// Get the player controller and call CloseShopUI
	if (ABVPlayerController* PC = Cast<ABVPlayerController>(GetOwningPlayer()))
	{
		PC->CloseShopUI();
	}
}
