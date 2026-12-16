#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "EWCombatTargetInterface.generated.h"

class UEWHealthComponent;

UINTERFACE()
class UEWCombatTargetInterface : public UInterface
{
	GENERATED_BODY()
};

class ENTIREWORLD_API IEWCombatTargetInterface
{
	GENERATED_BODY()

public:
	virtual void HandleHealthDepleted() = 0;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Combat")
	bool IsCombatTargetDestroyed() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Combat")
	UEWHealthComponent* GetCombatTargetHealthComponent() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Combat")
	void NotifyDamageReceived(AActor* Attacker, float DamageAmount);
};
