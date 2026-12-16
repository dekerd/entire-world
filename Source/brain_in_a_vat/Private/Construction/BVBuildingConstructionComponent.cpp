#include "EW/Construction/BVBuildingConstructionComponent.h"

#include "EW/Construction/BVBuildingBase.h"
#include "EW/Construction/BVBuildingGhost.h"
#include "EW/Construction/BVConstructionSite.h"
#include "EW/City/BVCityBase.h"
#include "EW/Orders/BVPlayerController.h"
#include "EW/Economy/BVPlayerState.h"
#include "Components/StaticMeshComponent.h"
#include "EW/Construction/BVBuildingData.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Materials/MaterialInterface.h"

DEFINE_LOG_CATEGORY_STATIC(LogBVConstruction, Log, All);

UBVBuildingConstructionComponent::UBVBuildingConstructionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UBVBuildingConstructionComponent::Configure(UInputMappingContext* InBuildMappingContext,
	TSubclassOf<ABVBuildingGhost> InGhostActorClass,
	UMaterialInterface* InGhostMaterialBase,
	UMaterialInterface* InConstructionGhostMaterialBase,
	TSubclassOf<ABVConstructionSite> InConstructionSiteClass)
{
	BuildMappingContext = InBuildMappingContext;
	GhostActorClass = InGhostActorClass;
	GhostMaterialBase = InGhostMaterialBase;
	ConstructionGhostMaterialBase = InConstructionGhostMaterialBase;
	ConstructionSiteClass = InConstructionSiteClass;
}

bool UBVBuildingConstructionComponent::BeginCityBuildMode(ABVPlayerController* Controller, ABVCityBase* City, TSubclassOf<ABVBuildingBase> BuildingClass, float ConstructionTime)
{
	if (bConfirming || !Controller || !IsValid(City) || !BuildingClass)
	{
		return false;
	}

	if (City->GetGenericTeamId() != Controller->GetGenericTeamId())
	{
		UE_LOG(LogBVConstruction, Warning, TEXT("Cannot build from non-friendly city: %s"), *GetNameSafe(City));
		return false;
	}

	if (!City->BuildableBuildings.Contains(BuildingClass))
	{
		UE_LOG(LogBVConstruction, Warning, TEXT("City %s cannot build %s"), *GetNameSafe(City), *GetNameSafe(BuildingClass));
		return false;
	}

	return BeginPlacement(Controller, City, BuildingClass, ConstructionTime);
}

bool UBVBuildingConstructionComponent::BeginPlacement(ABVPlayerController* Controller, ABVCityBase* City, TSubclassOf<ABVBuildingBase> BuildingClass, float ConstructionTime)
{
	if (!Controller || !BuildingClass)
	{
		return false;
	}

	if (bIsConstructionMode)
	{
		Cancel(Controller);
	}

	UWorld* World = Controller->GetWorld();
	if (!World)
	{
		return false;
	}

	CurrentBuildCity = City;
	CurrentBuildingClass = BuildingClass;
	PendingConstructionTime = FMath::Max(ConstructionTime, 0.f);
	bCanBuild = false;

	if (!SpawnGhostForBuilding(World, BuildingClass))
	{
		ResetRuntimeState();
		return false;
	}

	bIsConstructionMode = true;
	BuildModeEnterTime = World->GetTimeSeconds();
	TargetBuildLocation = FVector::ZeroVector;

	if (CurrentBuildCity)
	{
		CurrentBuildCity->SetBuildRadiusVisualVisible(true);
	}

	AddBuildMappingContext(Controller);
	TickPreview(Controller);
	return true;
}

void UBVBuildingConstructionComponent::Cancel(ABVPlayerController* Controller)
{
	if (CurrentBuildCity)
	{
		CurrentBuildCity->SetBuildRadiusVisualVisible(false);
	}

	RemoveBuildMappingContext(Controller);

	if (CurrentGhostActor)
	{
		CurrentGhostActor->Destroy();
	}

	ResetRuntimeState();
}

void UBVBuildingConstructionComponent::TickPreview(ABVPlayerController* Controller)
{
	if (!bIsConstructionMode || !CurrentGhostActor || !Controller)
	{
		return;
	}

	FVector BuildLocation = FVector::ZeroVector;
	const bool bHasLocation = ResolveBuildLocation(Controller, BuildLocation);
	bCanBuild = bHasLocation && IsLocationAllowed(BuildLocation);

	if (bHasLocation)
	{
		TargetBuildLocation = BuildLocation;
		CurrentGhostActor->SetActorLocation(BuildLocation);
	}

	CurrentGhostActor->SetValid(bCanBuild);
}

bool UBVBuildingConstructionComponent::ConfirmBuild(ABVPlayerController* Controller, ABVConstructionSite*& OutConstructionSite, ABVCityBase*& OutCityToReselect)
{
	OutConstructionSite = nullptr;
	OutCityToReselect = nullptr;
	if (bConfirming || !bIsConstructionMode || !IsValid(Controller)) return false;
	TGuardValue<bool> Guard(bConfirming, true);

	UWorld* World = Controller ? Controller->GetWorld() : nullptr;
	if (World && BuildModeEnterTime > 0.f && World->GetTimeSeconds() - BuildModeEnterTime < 0.10f)
	{
		MarkBuildClickConsumed(World);
		return false;
	}

	TickPreview(Controller);

	if (!bCanBuild || !CurrentGhostActor)
	{
		MarkBuildClickConsumed(World);
		return false;
	}

	ABVCityBase* BuildCity = CurrentBuildCity.Get();
	if (!Controller || !World || !BuildCity || !CurrentBuildingClass)
	{
		MarkBuildClickConsumed(World);
		Cancel(Controller);
		return false;
	}

	const FGenericTeamId TeamId = Controller->GetGenericTeamId();
	const FVector BuildLocation = TargetBuildLocation;
	const TSubclassOf<ABVBuildingBase> BuildingClass = CurrentBuildingClass;
	const float ConstructionTime = PendingConstructionTime;

	ABVPlayerState* Buyer = Controller->GetPlayerState<ABVPlayerState>();
	const ABVBuildingBase* Defaults = BuildingClass->GetDefaultObject<ABVBuildingBase>();
	const UBVBuildingData* Data = Defaults ? Defaults->BuildingData.Get() : nullptr;
	if (!IsValid(Buyer) || !IsValid(Data) || !IsValid(BuildCity) ||
		BuildCity->GetGenericTeamId() != TeamId || !BuildCity->BuildableBuildings.Contains(BuildingClass))
	{
		MarkBuildClickConsumed(World);
		Cancel(Controller);
		return false;
	}

	const int32 Price = Data->ConstructionCost;
	const bool bPurchased = Buyer->TryPurchase(Price, [&]
	{
		OutConstructionSite = SpawnConstructionSite(World, BuildLocation, BuildingClass, TeamId, ConstructionTime);
		return IsValid(OutConstructionSite);
	});
	if (!bPurchased)
	{
		if (Buyer->GetGold() < Price) Controller->PlayAnnouncerVoice(EBVAnnouncerEvent::NotEnoughGold);
		MarkBuildClickConsumed(World);
		Cancel(Controller);
		return false;
	}

	OutCityToReselect = BuildCity;
	MarkBuildClickConsumed(World);
	Cancel(Controller);
	return true;
}

bool UBVBuildingConstructionComponent::ConsumeBuildClickIfRecent(UWorld* World)
{
	if (!bBuildClickConsumed)
	{
		return false;
	}

	const bool bRecent = !World || LastBuildClickConsumedTime < 0.f || World->GetTimeSeconds() - LastBuildClickConsumedTime < 0.5f;
	ClearBuildClickConsumed();
	return bRecent;
}

void UBVBuildingConstructionComponent::ClearBuildClickConsumed()
{
	bBuildClickConsumed = false;
	LastBuildClickConsumedTime = -1.f;
}

bool UBVBuildingConstructionComponent::SpawnGhostForBuilding(UWorld* World, TSubclassOf<ABVBuildingBase> BuildingClass)
{
	if (!World || !GhostActorClass || !BuildingClass)
	{
		UE_LOG(LogBVConstruction, Warning, TEXT("Missing ghost actor class or building class"));
		return false;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = GetOwner();
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	CurrentGhostActor = World->SpawnActor<ABVBuildingGhost>(GhostActorClass, FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
	if (!CurrentGhostActor)
	{
		return false;
	}

	ABVBuildingBase* BuildingDefault = BuildingClass->GetDefaultObject<ABVBuildingBase>();
	UStaticMeshComponent* BuildingMeshComponent = BuildingDefault ? BuildingDefault->FindComponentByClass<UStaticMeshComponent>() : nullptr;
	UStaticMeshComponent* GhostMeshComponent = CurrentGhostActor->FindComponentByClass<UStaticMeshComponent>();
	const UBVBuildingData* BuildingData = BuildingDefault ? BuildingDefault->BuildingData : nullptr;
	UStaticMesh* TargetMesh = BuildingData ? BuildingData->BuildingMesh.Get() : nullptr;

	if (!TargetMesh && BuildingMeshComponent)
	{
		TargetMesh = BuildingMeshComponent->GetStaticMesh();
	}

	if (!TargetMesh || !GhostMeshComponent)
	{
		UE_LOG(LogBVConstruction, Warning, TEXT("Building ghost setup failed for %s"), *GetNameSafe(BuildingClass));
		CurrentGhostActor->Destroy();
		CurrentGhostActor = nullptr;
		return false;
	}

	CurrentGhostActor->InitGhost(TargetMesh, GhostMaterialBase);

	const float BuildingScale = BuildingData ? BuildingData->BuildingScale : 1.f;
	CurrentGhostActor->SetActorScale3D(FVector(BuildingScale));

	const FBox MeshLocalBox = TargetMesh->GetBoundingBox();
	const FVector MeshCenter = MeshLocalBox.GetCenter();
	const FVector MeshPivotOffset(-MeshCenter.X, -MeshCenter.Y, -MeshLocalBox.Min.Z);
	const float YawOffset = BuildingData ? BuildingData->BuildingYaw : 0.f;
	GhostMeshComponent->SetRelativeLocation(MeshPivotOffset);
	GhostMeshComponent->SetRelativeRotation(FRotator(0.f, YawOffset, 0.f));
	return true;
}

bool UBVBuildingConstructionComponent::ResolveBuildLocation(ABVPlayerController* Controller, FVector& OutLocation) const
{
	if (!Controller)
	{
		return false;
	}

	FHitResult Hit;
	if (!Controller->GetHitResultUnderCursor(ECC_Visibility, false, Hit))
	{
		return false;
	}

	OutLocation = Hit.Location;
	return true;
}

bool UBVBuildingConstructionComponent::IsLocationAllowed(const FVector& Location) const
{
	return CurrentBuildCity && CurrentBuildCity->IsLocationWithinBuildRadius(Location);
}

ABVConstructionSite* UBVBuildingConstructionComponent::SpawnConstructionSite(UWorld* World, const FVector& Location, TSubclassOf<ABVBuildingBase> BuildingClass, FGenericTeamId TeamId, float ConstructionTime) const
{
	if (!World || !BuildingClass)
	{
		return nullptr;
	}

	TSubclassOf<ABVConstructionSite> SiteClass = ConstructionSiteClass;
	if (!SiteClass)
	{
		SiteClass = ABVConstructionSite::StaticClass();
	}

	const FTransform SpawnTransform(FRotator::ZeroRotator, Location);
	ABVConstructionSite* Site = World->SpawnActorDeferred<ABVConstructionSite>(SiteClass, SpawnTransform, GetOwner(), nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Site)
	{
		return nullptr;
	}

	if (!Site->GhostMaterialBase && ConstructionGhostMaterialBase)
	{
		Site->GhostMaterialBase = ConstructionGhostMaterialBase;
	}

	Site->InitConstruction(BuildingClass, TeamId, ConstructionTime);
	Site->FinishSpawning(SpawnTransform);
	return Site;
}

void UBVBuildingConstructionComponent::AddBuildMappingContext(ABVPlayerController* Controller) const
{
	if (!Controller || !BuildMappingContext)
	{
		return;
	}

	if (ULocalPlayer* LocalPlayer = Controller->GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			Subsystem->AddMappingContext(BuildMappingContext, 1);
		}
	}
}

void UBVBuildingConstructionComponent::RemoveBuildMappingContext(ABVPlayerController* Controller) const
{
	if (!Controller || !BuildMappingContext)
	{
		return;
	}

	if (ULocalPlayer* LocalPlayer = Controller->GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			Subsystem->RemoveMappingContext(BuildMappingContext);
		}
	}
}

void UBVBuildingConstructionComponent::MarkBuildClickConsumed(UWorld* World)
{
	bBuildClickConsumed = true;
	LastBuildClickConsumedTime = World ? World->GetTimeSeconds() : -1.f;
}

void UBVBuildingConstructionComponent::ResetRuntimeState()
{
	CurrentBuildingClass = nullptr;
	CurrentBuildCity = nullptr;
	CurrentGhostActor = nullptr;
	TargetBuildLocation = FVector::ZeroVector;
	PendingConstructionTime = 0.f;
	BuildModeEnterTime = -1.f;
	bIsConstructionMode = false;
	bCanBuild = false;
}
