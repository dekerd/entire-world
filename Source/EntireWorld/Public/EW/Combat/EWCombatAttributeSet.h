// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "EWCombatAttributeSet.generated.h"

#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

/**
 * 
 */
UCLASS()
class ENTIREWORLD_API UEWCombatAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UEWCombatAttributeSet();

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Health")
	FGameplayAttributeData Health;
	ATTRIBUTE_ACCESSORS(UEWCombatAttributeSet, Health);

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Health")
	FGameplayAttributeData MaxHealth;
	ATTRIBUTE_ACCESSORS(UEWCombatAttributeSet, MaxHealth);
		
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Health")
	FGameplayAttributeData HealthRegen;
	ATTRIBUTE_ACCESSORS(UEWCombatAttributeSet, HealthRegen)
	
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Mana")
	FGameplayAttributeData Mana;
	ATTRIBUTE_ACCESSORS(UEWCombatAttributeSet, Mana)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Mana")
	FGameplayAttributeData MaxMana;
	ATTRIBUTE_ACCESSORS(UEWCombatAttributeSet, MaxMana)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Mana")
	FGameplayAttributeData ManaRegen;
	ATTRIBUTE_ACCESSORS(UEWCombatAttributeSet, ManaRegen)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Combat")
	FGameplayAttributeData Damage;
	ATTRIBUTE_ACCESSORS(UEWCombatAttributeSet, Damage);

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Combat")
	FGameplayAttributeData Defense;
	ATTRIBUTE_ACCESSORS(UEWCombatAttributeSet, Defense);

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Combat")
	FGameplayAttributeData AttackSpeed;
	ATTRIBUTE_ACCESSORS(UEWCombatAttributeSet, AttackSpeed)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Combat")
	FGameplayAttributeData AttackRange;
	ATTRIBUTE_ACCESSORS(UEWCombatAttributeSet, AttackRange)
	
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Movement")
	FGameplayAttributeData MovementSpeed;
	ATTRIBUTE_ACCESSORS(UEWCombatAttributeSet, MovementSpeed)

	// 보급. 매 초 일정량 감소하고, 0이 되면 Health가 깎이기 시작한다 (Starvation).
	// 감소/피해량은 AEWCharacterBase의 SupplyDecayPerSecond/StarvationDamagePerSecond가 관리.
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Supply")
	FGameplayAttributeData Supply;
	ATTRIBUTE_ACCESSORS(UEWCombatAttributeSet, Supply)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Supply")
	FGameplayAttributeData MaxSupply;
	ATTRIBUTE_ACCESSORS(UEWCombatAttributeSet, MaxSupply)

	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	
};
