// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GenericTeamAgentInterface.h"
#include "GameFramework/Actor.h"
#include "EW/Contracts/EWCombatTargetInterface.h"
#include "EWConstructionSite.generated.h"

class UWidgetComponent;
class UBoxComponent;
class AEWBuildingBase;
class UAIPerceptionStimuliSourceComponent;

UCLASS()
class ENTIREWORLD_API AEWConstructionSite : public AActor,
											   public IGenericTeamAgentInterface,
											   public IAbilitySystemInterface,
											   public IEWCombatTargetInterface
{
	GENERATED_BODY()

// Initialization
public:
	// Sets default values for this actor's properties
	AEWConstructionSite();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

// Components
public:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRootComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> BoxComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* MeshComponent;

	UPROPERTY()
	TArray<UMaterialInstanceDynamic*> RealMeshDMI;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> GhostMeshComponent;

	UPROPERTY(EditDefaultsOnly, Category = "Components")
	TObjectPtr<UMaterialInterface> GhostMaterialBase;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> GhostMaterialDMI;


	TSubclassOf<AEWBuildingBase> TargetBuildingClass;

	float ConstructionTime = 20.f;

	FGenericTeamId TeamId;

	void InitConstruction(TSubclassOf<AEWBuildingBase> InBuildingClass, FGenericTeamId InTeamId, float InConstructionTime);
	
	virtual void SetGenericTeamId(const FGenericTeamId& NewTeamId) override { TeamId = NewTeamId; }
	virtual FGenericTeamId GetGenericTeamId() const override { return TeamId; }

private:
	float CurrentProgress = 0.0f;
	bool bIsBuilding = false;
	
	void SpawnRealBuilding();

// GAS
public:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	TObjectPtr<UAIPerceptionStimuliSourceComponent> StimuliSourceComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS")
	TObjectPtr<UAbilitySystemComponent> ASC;

	UPROPERTY()
	TObjectPtr<class UEWCombatAttributeSet> CombatAttributes;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<class UEWHealthComponent> HealthComponent;

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override {return ASC;}
	virtual void HandleHealthDepleted() override { bIsDestroyed = true; Destroy(); }
	virtual bool IsCombatTargetDestroyed_Implementation() const override { return bIsDestroyed; }
	virtual UEWHealthComponent* GetCombatTargetHealthComponent_Implementation() const override { return HealthComponent; }
	virtual void NotifyDamageReceived_Implementation(AActor* Attacker, float DamageAmount) override {}

private:
	bool bIsDestroyed = false;
	float MaxHealth = 100.f;

// Construction Progress Widget
protected:
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI")
	TObjectPtr<UWidgetComponent> ProgressWidgetComponent;
	
};
