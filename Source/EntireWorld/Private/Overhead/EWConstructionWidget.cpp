// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Overhead/EWConstructionWidget.h"

#include "Components/ProgressBar.h"

void UEWConstructionWidget::SetProgress(float InPercent)
{
	if (ConstructionProgressBar)
	{
		ConstructionProgressBar->SetPercent(InPercent);
	}
}

void UEWConstructionWidget::SetHealth(float InPercent)
{
	if (HealthBar)
	{
		HealthBar->SetPercent(InPercent);
	}
}
