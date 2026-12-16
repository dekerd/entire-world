#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GenericTeamAgentInterface.h"
#include "BVBuildingConstructionComponent.generated.h"

class ABVBuildingBase;
class ABVBuildingGhost;
class ABVCityBase;
class ABVConstructionSite;
class ABVPlayerController;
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

	bool BeginCityBuildMode(ABVPlayerController* Controller, ABVCityBase* City, TSubclassOf<ABVBuildingBase> BuildingClass, float ConstructionTime);
	void Cancel(ABVPlayerController* Controller);
	void TickPreview(ABVPlayerController* Controller);
	bool ConfirmBuild(ABVPlayerController* Controller, ABVConstructionSite*& OutConstructionSite, ABVCityBase*& OutCityToReselect);

	bool IsConstructionMode() const { return bIsConstructionMode; }
	bool CanBuild() const { return bCanBuild; }
	ABVCityBase* GetCurrentBuildCity() const { return CurrentBuildCity.Get(); }
	bool ConsumeBuildClickIfRecent(UWorld* World);
	void ClearBuildClickConsumed();

private:
	bool bConfirming = false;
	bool BeginPlacement(ABVPlayerController* Controller, ABVCityBase* City, TSubclassOf<ABVBuildingBase> BuildingClass, float ConstructionTime);
	bool SpawnGhostForBuilding(UWorld* World, TSubclassOf<ABVBuildingBase> BuildingClass);
	bool ResolveBuildLocation(ABVPlayerController* Controller, FVector& OutLocation) const;
	bool IsLocationAllowed(const FVector& Location) const;
	ABVConstructionSite* SpawnConstructionSite(UWorld* World, const FVector& Location, TSubclassOf<ABVBuildingBase> BuildingClass, FGenericTeamId TeamId, float ConstructionTime) const;
	void AddBuildMappingContext(ABVPlayerController* Controller) const;
	void RemoveBuildMappingContext(ABVPlayerController* Controller) const;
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
