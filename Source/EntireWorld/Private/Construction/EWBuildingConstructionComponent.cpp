#include "EW/Construction/EWBuildingConstructionComponent.h"

#include "EW/City/EWBuildingBase.h"
#include "EW/Construction/EWBuildingGhost.h"
#include "EW/Construction/EWConstructionSite.h"
#include "EW/City/EWCityBase.h"
#include "EW/Contracts/EWPlayerPorts.h"
#include "EW/Economy/EWPlayerState.h"
#include "Components/StaticMeshComponent.h"
#include "EW/City/EWBuildingData.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Materials/MaterialInterface.h"

DEFINE_LOG_CATEGORY_STATIC(LogEWConstruction, Log, All);

UEWBuildingConstructionComponent::UEWBuildingConstructionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UEWBuildingConstructionComponent::Configure(UInputMappingContext* InBuildMappingContext,
	TSubclassOf<AEWBuildingGhost> InGhostActorClass,
	UMaterialInterface* InGhostMaterialBase,
	UMaterialInterface* InConstructionGhostMaterialBase,
	TSubclassOf<AEWConstructionSite> InConstructionSiteClass)
{
	BuildMappingContext = InBuildMappingContext;
	GhostActorClass = InGhostActorClass;
	GhostMaterialBase = InGhostMaterialBase;
	ConstructionGhostMaterialBase = InConstructionGhostMaterialBase;
	ConstructionSiteClass = InConstructionSiteClass;
}

bool UEWBuildingConstructionComponent::BeginCityBuildMode(APlayerController* Controller, AEWCityBase* City, TSubclassOf<AEWBuildingBase> BuildingClass, float ConstructionTime)
{
	if (bConfirming || !Controller || !IsValid(City) || !BuildingClass)
	{
		return false;
	}

	const auto* Team = Cast<IGenericTeamAgentInterface>(Controller);
	if (!Team || !City->CanCommission(Team->GetGenericTeamId(), BuildingClass)) return false;

	return BeginPlacement(Controller, City, BuildingClass, ConstructionTime);
}

bool UEWBuildingConstructionComponent::BeginPlacement(APlayerController* Controller, AEWCityBase* City, TSubclassOf<AEWBuildingBase> BuildingClass, float ConstructionTime)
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

void UEWBuildingConstructionComponent::Cancel(APlayerController* Controller)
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

void UEWBuildingConstructionComponent::TickPreview(APlayerController* Controller)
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

// EW: DP-BUILD
bool UEWBuildingConstructionComponent::ConfirmBuild(APlayerController* Controller, AEWConstructionSite*& OutConstructionSite, AEWCityBase*& OutCityToReselect)
{
	OutConstructionSite = nullptr;
	OutCityToReselect = nullptr;
	if (bConfirming || !bIsConstructionMode || !Cast<IGenericTeamAgentInterface>(Controller)) return false;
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

	AEWCityBase* BuildCity = CurrentBuildCity.Get();
	if (!Controller || !World || !BuildCity || !CurrentBuildingClass)
	{
		MarkBuildClickConsumed(World);
		Cancel(Controller);
		return false;
	}

	const FGenericTeamId TeamId = CastChecked<IGenericTeamAgentInterface>(Controller)->GetGenericTeamId();
	const FVector BuildLocation = TargetBuildLocation;
	const TSubclassOf<AEWBuildingBase> BuildingClass = CurrentBuildingClass;
	const float ConstructionTime = PendingConstructionTime;

	AEWPlayerState* Buyer = Controller->GetPlayerState<AEWPlayerState>();
	const AEWBuildingBase* Defaults = BuildingClass->GetDefaultObject<AEWBuildingBase>();
	const UEWBuildingData* Data = Defaults ? Defaults->BuildingData.Get() : nullptr;
	if (!IsValid(Buyer) || !IsValid(Data) || !IsValid(BuildCity) ||
		!BuildCity->CanCommission(TeamId, BuildingClass))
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
		if (IEWWorldEvents* Events = Cast<IEWWorldEvents>(Controller); Events && Buyer->GetGold() < Price)
		{
			Events->PlayAnnouncerVoice(EEWAnnouncerEvent::NotEnoughGold);
		}
		MarkBuildClickConsumed(World);
		Cancel(Controller);
		return false;
	}

	OutCityToReselect = BuildCity;
	MarkBuildClickConsumed(World);
	Cancel(Controller);
	return true;
}

bool UEWBuildingConstructionComponent::ConsumeBuildClickIfRecent(UWorld* World)
{
	if (!bBuildClickConsumed)
	{
		return false;
	}

	const bool bRecent = !World || LastBuildClickConsumedTime < 0.f || World->GetTimeSeconds() - LastBuildClickConsumedTime < 0.5f;
	ClearBuildClickConsumed();
	return bRecent;
}

void UEWBuildingConstructionComponent::ClearBuildClickConsumed()
{
	bBuildClickConsumed = false;
	LastBuildClickConsumedTime = -1.f;
}

bool UEWBuildingConstructionComponent::SpawnGhostForBuilding(UWorld* World, TSubclassOf<AEWBuildingBase> BuildingClass)
{
	if (!World || !GhostActorClass || !BuildingClass)
	{
		UE_LOG(LogEWConstruction, Warning, TEXT("Missing ghost actor class or building class"));
		return false;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = GetOwner();
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	CurrentGhostActor = World->SpawnActor<AEWBuildingGhost>(GhostActorClass, FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
	if (!CurrentGhostActor)
	{
		return false;
	}

	AEWBuildingBase* BuildingDefault = BuildingClass->GetDefaultObject<AEWBuildingBase>();
	UStaticMeshComponent* BuildingMeshComponent = BuildingDefault ? BuildingDefault->FindComponentByClass<UStaticMeshComponent>() : nullptr;
	UStaticMeshComponent* GhostMeshComponent = CurrentGhostActor->FindComponentByClass<UStaticMeshComponent>();
	const UEWBuildingData* BuildingData = BuildingDefault ? BuildingDefault->BuildingData : nullptr;
	UStaticMesh* TargetMesh = BuildingData ? BuildingData->BuildingMesh.Get() : nullptr;

	if (!TargetMesh && BuildingMeshComponent)
	{
		TargetMesh = BuildingMeshComponent->GetStaticMesh();
	}

	if (!TargetMesh || !GhostMeshComponent)
	{
		UE_LOG(LogEWConstruction, Warning, TEXT("Building ghost setup failed for %s"), *GetNameSafe(BuildingClass));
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

bool UEWBuildingConstructionComponent::ResolveBuildLocation(APlayerController* Controller, FVector& OutLocation) const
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

bool UEWBuildingConstructionComponent::IsLocationAllowed(const FVector& Location) const
{
	return CurrentBuildCity && CurrentBuildCity->IsLocationWithinBuildRadius(Location);
}

AEWConstructionSite* UEWBuildingConstructionComponent::SpawnConstructionSite(UWorld* World, const FVector& Location, TSubclassOf<AEWBuildingBase> BuildingClass, FGenericTeamId TeamId, float ConstructionTime) const
{
	if (!World || !BuildingClass)
	{
		return nullptr;
	}

	TSubclassOf<AEWConstructionSite> SiteClass = ConstructionSiteClass;
	if (!SiteClass)
	{
		SiteClass = AEWConstructionSite::StaticClass();
	}

	const FTransform SpawnTransform(FRotator::ZeroRotator, Location);
	AEWConstructionSite* Site = World->SpawnActorDeferred<AEWConstructionSite>(SiteClass, SpawnTransform, GetOwner(), nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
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

void UEWBuildingConstructionComponent::AddBuildMappingContext(APlayerController* Controller) const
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

void UEWBuildingConstructionComponent::RemoveBuildMappingContext(APlayerController* Controller) const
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

void UEWBuildingConstructionComponent::MarkBuildClickConsumed(UWorld* World)
{
	bBuildClickConsumed = true;
	LastBuildClickConsumedTime = World ? World->GetTimeSeconds() : -1.f;
}

void UEWBuildingConstructionComponent::ResetRuntimeState()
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
