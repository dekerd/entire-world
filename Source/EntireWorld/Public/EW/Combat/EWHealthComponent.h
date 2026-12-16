// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AbilitySystemComponent.h"
#include "EWHealthComponent.generated.h"


class UAbilitySystemComponent;
class UEWCombatAttributeSet;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHealthChangedUI, float, NewHealthRatio);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class ENTIREWORLD_API UEWHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UEWHealthComponent();

	UPROPERTY(BlueprintAssignable, Category="Health")
	FOnHealthChangedUI OnHealthChangedUI;

	UFUNCTION(BlueprintCallable, Category="Health")
	void InitFromGAS(
		UAbilitySystemComponent* InASC,
		UEWCombatAttributeSet* InAttributeSet
		);
	
	UFUNCTION(BlueprintCallable, Category="Health")
	float GetHealthRatio();

	UFUNCTION(BlueprintCallable, Category="Health")
	float GetCurrentHealth() const;

	UFUNCTION(BlueprintCallable, Category="Health")
	float GetMaxHealth() const;

	int32 GetOwnerTeamFlag() const;
	
protected:

	UPROPERTY()
	TObjectPtr<class UAbilitySystemComponent> ASC;

	UPROPERTY()
	TObjectPtr<class UEWCombatAttributeSet> CombatAttributes;

	void OnHealthChanged(const FOnAttributeChangeData& Data);
	
};
