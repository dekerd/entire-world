// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Overhead/EWBuildingOverheadWidget.h"

#include "Components/ProgressBar.h"
#include "EW/Combat/EWHealthComponent.h"
#include "GenericTeamAgentInterface.h"
#include "Kismet/GameplayStatics.h"

void UEWBuildingOverheadWidget::InitWithHealthComponent(UEWHealthComponent* InHealthComponent)
{
	if (!InHealthComponent || !HealthBar) return;

	InHealthComponent->OnHealthChangedUI.AddDynamic(this, &UEWBuildingOverheadWidget::HandleHealthChanged);
	HealthBar->SetPercent(InHealthComponent->GetHealthRatio());

	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	AActor* Owner = InHealthComponent->GetOwner();

	if (PC && Owner)
	{
		if (IGenericTeamAgentInterface* PlayerAgent = Cast<IGenericTeamAgentInterface>(PC))
		{
			ETeamAttitude::Type Attitude = PlayerAgent->GetTeamAttitudeTowards(*Owner);

			if (Attitude == ETeamAttitude::Friendly)
			{
				HealthBar->SetFillColorAndOpacity(FLinearColor::Green);
				this->SetVisibility(ESlateVisibility::HitTestInvisible);
			}
			else if (Attitude == ETeamAttitude::Hostile)
			{
				HealthBar->SetFillColorAndOpacity(FLinearColor::Red);
				this->SetVisibility(ESlateVisibility::HitTestInvisible);
			}
			else
			{
				this->SetVisibility(ESlateVisibility::Hidden);
			}
		}
	}
}

void UEWBuildingOverheadWidget::HandleHealthChanged(float NewRatio)
{
	if (HealthBar) HealthBar->SetPercent(NewRatio);
}
