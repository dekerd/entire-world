// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/TradeUI/BVShopSlotWidget.h"

#include "EW/Contracts/BVPlayerPorts.h"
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
		ItemButton->OnClicked.AddUniqueDynamic(this, &UBVShopSlotWidget::OnItemButtonClicked);
	}
}

// EW: DP-SHOP
void UBVShopSlotWidget::OnItemButtonClicked()
{
	if (!ItemData) return;

	IBVMenuActions* PC = Cast<IBVMenuActions>(GetOwningPlayer());
	if (!PC) return;

	ABVPlayerState* PS = GetOwningPlayer()->GetPlayerState<ABVPlayerState>();
	ABVHero* Character = PC->GetControlledHero();

	if (PS && Character && !Character->PurchaseItem(ItemData, PS))
	{
		if (IBVWorldEvents* Events = Cast<IBVWorldEvents>(GetOwningPlayer())) Events->PlayAnnouncerVoice(EBVAnnouncerEvent::NotEnoughGold);
	}
}
