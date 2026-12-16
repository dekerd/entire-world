// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Overhead/EWUnitNameWidget.h"
#include "Components/TextBlock.h"

void UEWUnitNameWidget::SetUnitName(FText NewName)
{
	if (UnitNameText)
	{
		UnitNameText->SetText(NewName);
	}
}
