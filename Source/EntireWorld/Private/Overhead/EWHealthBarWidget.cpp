// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Overhead/EWHealthBarWidget.h"
#include "Components/ProgressBar.h"
#include "EW/Combat/EWHealthComponent.h"

// EW: DP-MARKERS
void UEWHealthBarWidget::InitWithHealthComponent(UEWHealthComponent* InHealthComponent)
{
	HealthComponent = InHealthComponent;
	if (!HealthComponent || !HealthProgressBar) return;

	HealthComponent->OnHealthChangedUI.AddDynamic(this, &UEWHealthBarWidget::HandleHealthChanged);
	
	// Initialization
	const float Ratio = HealthComponent->GetHealthRatio();
	HealthProgressBar->SetPercent(Ratio);

	// Apply different colors by team info
	if (HealthComponent->GetOwnerTeamFlag() == 1)
	{
		HealthProgressBar->SetFillColorAndOpacity(FLinearColor::Green);
	}
	else if (HealthComponent->GetOwnerTeamFlag() == 2)
	{
		HealthProgressBar->SetFillColorAndOpacity(FLinearColor::Red);
	}

}

void UEWHealthBarWidget::HandleHealthChanged(float NewRatio)
{
	if (HealthProgressBar)
	{
		HealthProgressBar->SetPercent(NewRatio);
	}
}
