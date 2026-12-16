#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GenericTeamAgentInterface.h"
#include "EWBuildingConstructionComponent.generated.h"

class AEWBuildingBase;
class AEWBuildingGhost;
class AEWCityBase;
class AEWConstructionSite;
class APlayerController;
class UInputMappingContext;
class UMaterialInterface;

UCLASS(ClassGroup=(EW), meta=(BlueprintSpawnableComponent))
class ENTIREWORLD_API UEWBuildingConstructionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEWBuildingConstructionComponent();

	void Configure(UInputMappingContext* InBuildMappingContext,
		TSubclassOf<AEWBuildingGhost> InGhostActorClass,
		UMaterialInterface* InGhostMaterialBase,
		UMaterialInterface* InConstructionGhostMaterialBase,
		TSubclassOf<AEWConstructionSite> InConstructionSiteClass);

	bool BeginCityBuildMode(APlayerController* Controller, AEWCityBase* City, TSubclassOf<AEWBuildingBase> BuildingClass, float ConstructionTime);
	void Cancel(APlayerController* Controller);
	void TickPreview(APlayerController* Controller);
	bool ConfirmBuild(APlayerController* Controller, AEWConstructionSite*& OutConstructionSite, AEWCityBase*& OutCityToReselect);

	bool IsConstructionMode() const { return bIsConstructionMode; }
	bool CanBuild() const { return bCanBuild; }
	AEWCityBase* GetCurrentBuildCity() const { return CurrentBuildCity.Get(); }
	bool ConsumeBuildClickIfRecent(UWorld* World);
	void ClearBuildClickConsumed();

private:
	bool bConfirming = false;
	bool BeginPlacement(APlayerController* Controller, AEWCityBase* City, TSubclassOf<AEWBuildingBase> BuildingClass, float ConstructionTime);
	bool SpawnGhostForBuilding(UWorld* World, TSubclassOf<AEWBuildingBase> BuildingClass);
	bool ResolveBuildLocation(APlayerController* Controller, FVector& OutLocation) const;
	bool IsLocationAllowed(const FVector& Location) const;
	AEWConstructionSite* SpawnConstructionSite(UWorld* World, const FVector& Location, TSubclassOf<AEWBuildingBase> BuildingClass, FGenericTeamId TeamId, float ConstructionTime) const;
	void AddBuildMappingContext(APlayerController* Controller) const;
	void RemoveBuildMappingContext(APlayerController* Controller) const;
	void MarkBuildClickConsumed(UWorld* World);
	void ResetRuntimeState();

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> BuildMappingContext;

	UPROPERTY(Transient)
	TSubclassOf<AEWBuildingGhost> GhostActorClass;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> GhostMaterialBase;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> ConstructionGhostMaterialBase;

	UPROPERTY(Transient)
	TSubclassOf<AEWConstructionSite> ConstructionSiteClass;

	UPROPERTY(Transient)
	TSubclassOf<AEWBuildingBase> CurrentBuildingClass;

	UPROPERTY(Transient)
	TObjectPtr<AEWCityBase> CurrentBuildCity;

	UPROPERTY(Transient)
	TObjectPtr<AEWBuildingGhost> CurrentGhostActor;

	FVector TargetBuildLocation = FVector::ZeroVector;
	float PendingConstructionTime = 0.f;
	float BuildModeEnterTime = -1.f;
	float LastBuildClickConsumedTime = -1.f;
	bool bIsConstructionMode = false;
	bool bCanBuild = false;
	bool bBuildClickConsumed = false;
};
