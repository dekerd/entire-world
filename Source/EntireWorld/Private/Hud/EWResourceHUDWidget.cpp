// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Hud/EWResourceHUDWidget.h"

#include "EW/Economy/EWPlayerState.h"
#include "Components/TextBlock.h"

void UEWResourceHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (APlayerController* PC = GetOwningPlayer())
	{
		if (AEWPlayerState* PS = PC->GetPlayerState<AEWPlayerState>())
		{
			PS->OnGoldChange.AddUniqueDynamic(this, &UEWResourceHUDWidget::UpdateGoldText);
			UpdateGoldText(PS->GetGold());
		}
	}
}

void UEWResourceHUDWidget::UpdateGoldText(int32 NewGold)
{
	if (GoldTotalText)
	{
		GoldTotalText->SetText(FText::AsNumber(NewGold));
	}
}
