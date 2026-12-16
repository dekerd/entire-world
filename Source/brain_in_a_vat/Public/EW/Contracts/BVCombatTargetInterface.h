#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "BVCombatTargetInterface.generated.h"

class UBVHealthComponent;

UINTERFACE()
class UBVCombatTargetInterface : public UInterface
{
	GENERATED_BODY()
};

class BRAIN_IN_A_VAT_API IBVCombatTargetInterface
{
	GENERATED_BODY()

public:
	virtual void HandleHealthDepleted() = 0;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Combat")
	bool IsCombatTargetDestroyed() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Combat")
	UBVHealthComponent* GetCombatTargetHealthComponent() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Combat")
	void NotifyDamageReceived(AActor* Attacker, float DamageAmount);
};
