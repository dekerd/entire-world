// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Combat/EWHealthComponent.h"
#include "EW/Combat/EWCombatAttributeSet.h"
#include "AbilitySystemComponent.h"
#include "EW/Contracts/EWCombatTargetInterface.h"
#include "GenericTeamAgentInterface.h"
#include "GameFramework/Pawn.h"


// Sets default values for this component's properties
UEWHealthComponent::UEWHealthComponent()
{

}

void UEWHealthComponent::InitFromGAS(UAbilitySystemComponent* InASC, UEWCombatAttributeSet* InAttributeSet)
{
	ASC = InASC;
	CombatAttributes = InAttributeSet;

	if (!ASC || !CombatAttributes) return;

	ASC->GetGameplayAttributeValueChangeDelegate(
		CombatAttributes->GetHealthAttribute()
		).AddUObject(this, &UEWHealthComponent::OnHealthChanged);
	
}

float UEWHealthComponent::GetHealthRatio()
{
	const float MaxHealth = GetMaxHealth();
	return (MaxHealth > 0.0f) ? (GetCurrentHealth() / MaxHealth) : 0.0f;
}

float UEWHealthComponent::GetCurrentHealth() const
{
	return CombatAttributes ? CombatAttributes->GetHealth() : 0.f;
}

float UEWHealthComponent::GetMaxHealth() const
{
	return CombatAttributes ? CombatAttributes->GetMaxHealth() : 0.f;
}

void UEWHealthComponent::OnHealthChanged(const FOnAttributeChangeData& Data)
{
	const float HealthRatio = GetHealthRatio();
	OnHealthChangedUI.Broadcast(HealthRatio);

	if (GetCurrentHealth() <= 0.f)
	{
		if (IEWCombatTargetInterface* Target = Cast<IEWCombatTargetInterface>(GetOwner()))
		{
			Target->HandleHealthDepleted();
		}
	}

}

int32 UEWHealthComponent::GetOwnerTeamFlag() const
{
	AActor* Owner = GetOwner();
	if (!Owner) return 0;

	// If the owner has the team information
	if (const IGenericTeamAgentInterface* TeamAgent = Cast<IGenericTeamAgentInterface>(Owner))
	{
		FGenericTeamId TeamId = TeamAgent->GetGenericTeamId();
		return (int32)TeamId.GetId();
	}

	// If the controller has the team information
	if (const APawn* Pawn = Cast<APawn>(Owner))
	{
		if (const AController* Controller = Pawn->GetController())
		{
			if (const IGenericTeamAgentInterface* TeamAgent = Cast<IGenericTeamAgentInterface>(Controller))
			{
				FGenericTeamId TeamId = TeamAgent->GetGenericTeamId();
				return (int32)TeamId.GetId();
			}
		}
	}

	// Return neutral if not found any
	return 0;
}

