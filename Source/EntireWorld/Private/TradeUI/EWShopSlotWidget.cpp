// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/TradeUI/EWShopSlotWidget.h"

#include "EW/Contracts/EWPlayerPorts.h"
#include "EW/Economy/EWPlayerState.h"
#include "EW/Hero/EWHero.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "EW/Hero/EWItemData.h"
#include "EW/TradeUI/EWShopTooltipWidget.h"

class AEWHero;
class AEWPlayerState;

void UEWShopSlotWidget::UpdateSlot(class UEWItemData* InItemData)
{
	ItemData = InItemData;

	if (ItemData && ItemIconImage)
	{
		ItemIconImage->SetBrushFromTexture(ItemData->ItemIcon);

		if (TooltipClass)
		{
			UEWShopTooltipWidget* TooltipWidget = CreateWidget<UEWShopTooltipWidget>(this, TooltipClass);
			if (TooltipWidget)
			{
				TooltipWidget->SetupTooltip(ItemData);
				ItemButton->SetToolTip(TooltipWidget);
			}
		}
	}
}

void UEWShopSlotWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (ItemButton)
	{
		// Bind the click event
		ItemButton->OnClicked.AddUniqueDynamic(this, &UEWShopSlotWidget::OnItemButtonClicked);
	}
}

// EW: DP-SHOP
void UEWShopSlotWidget::OnItemButtonClicked()
{
	if (!ItemData) return;

	IEWMenuActions* PC = Cast<IEWMenuActions>(GetOwningPlayer());
	if (!PC) return;

	AEWPlayerState* PS = GetOwningPlayer()->GetPlayerState<AEWPlayerState>();
	AEWHero* Character = PC->GetControlledHero();

	if (PS && Character && !Character->PurchaseItem(ItemData, PS))
	{
		if (IEWWorldEvents* Events = Cast<IEWWorldEvents>(GetOwningPlayer())) Events->PlayAnnouncerVoice(EEWAnnouncerEvent::NotEnoughGold);
	}
}
