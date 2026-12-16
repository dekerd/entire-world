// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Combat/BVHealthComponent.h"
#include "EW/Combat/CombatAttributeSet.h"
#include "AbilitySystemComponent.h"
#include "EW/Forces/BVUnitBase.h"
#include "EW/Construction/BVBuildingBase.h"
#include "EW/Hero/BVHero.h"


// Sets default values for this component's properties
UBVHealthComponent::UBVHealthComponent()
{

}

void UBVHealthComponent::InitFromGAS(UAbilitySystemComponent* InASC, UCombatAttributeSet* InAttributeSet)
{
	ASC = InASC;
	CombatAttributes = InAttributeSet;

	if (!ASC || !CombatAttributes) return;

	ASC->GetGameplayAttributeValueChangeDelegate(
		CombatAttributes->GetHealthAttribute()
		).AddUObject(this, &UBVHealthComponent::OnHealthChanged);
	
}

float UBVHealthComponent::GetHealthRatio()
{
	const float MaxHealth = GetMaxHealth();
	return (MaxHealth > 0.0f) ? (GetCurrentHealth() / MaxHealth) : 0.0f;
}

float UBVHealthComponent::GetCurrentHealth() const
{
	return CombatAttributes ? CombatAttributes->GetHealth() : 0.f;
}

float UBVHealthComponent::GetMaxHealth() const
{
	return CombatAttributes ? CombatAttributes->GetMaxHealth() : 0.f;
}

void UBVHealthComponent::OnHealthChanged(const FOnAttributeChangeData& Data)
{
	const float HealthRatio = GetHealthRatio();
	OnHealthChangedUI.Broadcast(HealthRatio);

	if (GetCurrentHealth() <= 0.f)
	{
		if (ABVUnitBase* OwnerAutobot = Cast<ABVUnitBase>(GetOwner()))
		{
			OwnerAutobot->Dead();
		}
		else if (ABVBuildingBase* OwnerBuilding = Cast<ABVBuildingBase>(GetOwner()))
		{
			// 기본 구현은 DestroyBuilding 호출. 거점(ABVCityBase)은 팀 전환으로 오버라이드.
			OwnerBuilding->HandleHealthDepleted();
		}
		else if (ABVHero* OwnerPlayer = Cast<ABVHero>(GetOwner()))
		{
			OwnerPlayer->HandleDeath();
		}
	}

}

int32 UBVHealthComponent::GetOwnerTeamFlag() const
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

