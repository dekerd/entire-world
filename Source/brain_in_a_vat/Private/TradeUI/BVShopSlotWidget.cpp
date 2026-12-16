// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/TradeUI/BVShopSlotWidget.h"

#include "EW/Orders/BVPlayerController.h"
#include "EW/Economy/BVPlayerState.h"
#include "EW/Hero/BVHero.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "EW/Hero/BVItemData.h"
#include "EW/TradeUI/BVShopTooltipWidget.h"

class ABVHero;
class ABVPlayerState;

void UBVShopSlotWidget::UpdateSlot(class UBVItemData* InItemData)
{
	ItemData = InItemData;

	if (ItemData && ItemIconImage)
	{
		ItemIconImage->SetBrushFromTexture(ItemData->ItemIcon);

		if (TooltipClass)
		{
			UBVShopTooltipWidget* TooltipWidget = CreateWidget<UBVShopTooltipWidget>(this, TooltipClass);
			if (TooltipWidget)
			{
				TooltipWidget->SetupTooltip(ItemData);
				ItemButton->SetToolTip(TooltipWidget); 
			}
		}
	}
}

void UBVShopSlotWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (ItemButton)
	{
		// Bind the click event
		ItemButton->OnClicked.AddDynamic(this, &UBVShopSlotWidget::OnItemButtonClicked);
	}
}

void UBVShopSlotWidget::OnItemButtonClicked()
{
	if (!ItemData) return;

	ABVPlayerController* PC = Cast<ABVPlayerController>(GetOwningPlayer());
	if (!PC) return;

	ABVPlayerState* PS = PC->GetPlayerState<ABVPlayerState>();
	ABVHero* Character = PC->HeroCharacter;

	if (PS && Character)
	{
		if (PS->TrySpendGold(ItemData->ItemPrice))
		{
			Character->AddItemToInventory(ItemData);
		}
		else
		{
			if (ABVPlayerController* BVPC = Cast<ABVPlayerController>(GetOwningPlayer()))
			{
				BVPC->PlayAnnouncerVoice(EBVAnnouncerEvent::NotEnoughGold);
			}
		}
	}
}
