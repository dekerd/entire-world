#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GenericTeamAgentInterface.h"
#include "BVBuildingConstructionComponent.generated.h"

class ABVBuildingBase;
class ABVBuildingGhost;
class ABVCityBase;
class ABVConstructionSite;
class APlayerController;
class UInputMappingContext;
class UMaterialInterface;

UCLASS(ClassGroup=(BV), meta=(BlueprintSpawnableComponent))
class BRAIN_IN_A_VAT_API UBVBuildingConstructionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBVBuildingConstructionComponent();

	void Configure(UInputMappingContext* InBuildMappingContext,
		TSubclassOf<ABVBuildingGhost> InGhostActorClass,
		UMaterialInterface* InGhostMaterialBase,
		UMaterialInterface* InConstructionGhostMaterialBase,
		TSubclassOf<ABVConstructionSite> InConstructionSiteClass);

	bool BeginCityBuildMode(APlayerController* Controller, ABVCityBase* City, TSubclassOf<ABVBuildingBase> BuildingClass, float ConstructionTime);
	void Cancel(APlayerController* Controller);
	void TickPreview(APlayerController* Controller);
	bool ConfirmBuild(APlayerController* Controller, ABVConstructionSite*& OutConstructionSite, ABVCityBase*& OutCityToReselect);

	bool IsConstructionMode() const { return bIsConstructionMode; }
	bool CanBuild() const { return bCanBuild; }
	ABVCityBase* GetCurrentBuildCity() const { return CurrentBuildCity.Get(); }
	bool ConsumeBuildClickIfRecent(UWorld* World);
	void ClearBuildClickConsumed();

private:
	bool bConfirming = false;
	bool BeginPlacement(APlayerController* Controller, ABVCityBase* City, TSubclassOf<ABVBuildingBase> BuildingClass, float ConstructionTime);
	bool SpawnGhostForBuilding(UWorld* World, TSubclassOf<ABVBuildingBase> BuildingClass);
	bool ResolveBuildLocation(APlayerController* Controller, FVector& OutLocation) const;
	bool IsLocationAllowed(const FVector& Location) const;
	ABVConstructionSite* SpawnConstructionSite(UWorld* World, const FVector& Location, TSubclassOf<ABVBuildingBase> BuildingClass, FGenericTeamId TeamId, float ConstructionTime) const;
	void AddBuildMappingContext(APlayerController* Controller) const;
	void RemoveBuildMappingContext(APlayerController* Controller) const;
	void MarkBuildClickConsumed(UWorld* World);
	void ResetRuntimeState();

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> BuildMappingContext;

	UPROPERTY(Transient)
	TSubclassOf<ABVBuildingGhost> GhostActorClass;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> GhostMaterialBase;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> ConstructionGhostMaterialBase;

	UPROPERTY(Transient)
	TSubclassOf<ABVConstructionSite> ConstructionSiteClass;

	UPROPERTY(Transient)
	TSubclassOf<ABVBuildingBase> CurrentBuildingClass;

	UPROPERTY(Transient)
	TObjectPtr<ABVCityBase> CurrentBuildCity;

	UPROPERTY(Transient)
	TObjectPtr<ABVBuildingGhost> CurrentGhostActor;

	FVector TargetBuildLocation = FVector::ZeroVector;
	float PendingConstructionTime = 0.f;
	float BuildModeEnterTime = -1.f;
	float LastBuildClickConsumedTime = -1.f;
	bool bIsConstructionMode = false;
	bool bCanBuild = false;
	bool bBuildClickConsumed = false;
};
