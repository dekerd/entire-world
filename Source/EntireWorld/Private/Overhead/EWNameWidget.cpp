// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Overhead/EWNameWidget.h"
#include "Components/TextBlock.h"

void UEWNameWidget::SetBuildingName(FText NewName)
{
	if (BuildingNameText)
	{
		BuildingNameText->SetText(NewName);
	}
}
