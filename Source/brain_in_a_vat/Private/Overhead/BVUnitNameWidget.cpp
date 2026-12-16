// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Overhead/BVUnitNameWidget.h"
#include "Components/TextBlock.h"

void UBVUnitNameWidget::SetUnitName(FText NewName)
{
	if (UnitNameText)
	{
		UnitNameText->SetText(NewName);
	}
}
