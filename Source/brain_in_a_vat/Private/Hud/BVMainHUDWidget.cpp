// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Hud/BVMainHUDWidget.h"

#include "Blueprint/WidgetTree.h"
#include "EW/Hud/BVHUDShortcutBarWidget.h"
#include "EW/Hud/BVSelectionSummaryWidget.h"

// EW: DP-HUD
void UBVMainHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if ((!SelectionSummaryPanel || !ShortcutBarWidget) && WidgetTree)
	{
		WidgetTree->ForEachWidget([this](UWidget* Widget)
		{
			if (!SelectionSummaryPanel)
			{
				SelectionSummaryPanel = Cast<UBVSelectionSummaryWidget>(Widget);
			}

			if (!ShortcutBarWidget)
			{
				ShortcutBarWidget = Cast<UBVHUDShortcutBarWidget>(Widget);
			}
		});
	}
}
