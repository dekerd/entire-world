// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Hud/EWMainHUDWidget.h"

#include "Blueprint/WidgetTree.h"
#include "EW/Hud/EWHUDShortcutBarWidget.h"
#include "EW/Hud/EWSelectionSummaryWidget.h"

// EW: DP-HUD
void UEWMainHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if ((!SelectionSummaryPanel || !ShortcutBarWidget) && WidgetTree)
	{
		WidgetTree->ForEachWidget([this](UWidget* Widget)
		{
			if (!SelectionSummaryPanel)
			{
				SelectionSummaryPanel = Cast<UEWSelectionSummaryWidget>(Widget);
			}

			if (!ShortcutBarWidget)
			{
				ShortcutBarWidget = Cast<UEWHUDShortcutBarWidget>(Widget);
			}
		});
	}
}
