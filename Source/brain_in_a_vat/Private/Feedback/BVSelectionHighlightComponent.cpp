#include "EW/Feedback/BVSelectionHighlightComponent.h"

#include "Components/MeshComponent.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/Actor.h"
#include "GenericTeamAgentInterface.h"
#include "Kismet/GameplayStatics.h"

UBVSelectionHighlightComponent::UBVSelectionHighlightComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	IgnoredComponentNames = {
		TEXT("StaticHoverRingComponent"),
		TEXT("OverheadWidget"),
		TEXT("OverheadWidgetComponent"),
		TEXT("UnitNameWidgetComponent")
	};
}

void UBVSelectionHighlightComponent::BeginPlay()
{
	Super::BeginPlay();

	if (bAutoCollectMeshComponents)
	{
		RefreshHighlightedComponents();
	}
	else
	{
		ApplyHighlightState();
	}
}

void UBVSelectionHighlightComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearCustomDepth();

	Super::EndPlay(EndPlayReason);
}

void UBVSelectionHighlightComponent::SetSelected(bool bInSelected, EBVTeam OwnerTeam)
{
	bIsSelected = bInSelected;
	CachedOwnerTeam = OwnerTeam;
	ApplyHighlightState();
}

void UBVSelectionHighlightComponent::SetHovered(bool bInHovered, EBVTeam OwnerTeam)
{
	bIsHovered = bInHovered;
	CachedOwnerTeam = OwnerTeam;
	ApplyHighlightState();
}

void UBVSelectionHighlightComponent::RefreshHighlightedComponents()
{
	ClearCustomDepth();
	HighlightedMeshComponents.Reset();

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	TArray<UMeshComponent*> MeshComponents;
	Owner->GetComponents<UMeshComponent>(MeshComponents);
	for (UMeshComponent* MeshComponent : MeshComponents)
	{
		AddHighlightedComponent(MeshComponent);
	}

	ApplyHighlightState();
}

void UBVSelectionHighlightComponent::AddHighlightedComponent(UMeshComponent* MeshComponent)
{
	if (!IsValid(MeshComponent) || ShouldIgnoreMeshComponent(MeshComponent))
	{
		return;
	}

	for (const TWeakObjectPtr<UMeshComponent>& Existing : HighlightedMeshComponents)
	{
		if (Existing.Get() == MeshComponent)
		{
			return;
		}
	}

	HighlightedMeshComponents.Add(MeshComponent);
}

void UBVSelectionHighlightComponent::ClearHighlightedComponents()
{
	ClearCustomDepth();
	HighlightedMeshComponents.Reset();
}

void UBVSelectionHighlightComponent::ApplyHighlightState()
{
	const bool bShouldHighlight =
		(bHighlightWhenSelected && bIsSelected) ||
		(bHighlightWhenHovered && bIsHovered);

	const int32 StencilValue = bShouldHighlight ? ResolveStencilValue() : 0;

	for (int32 Index = HighlightedMeshComponents.Num() - 1; Index >= 0; --Index)
	{
		UMeshComponent* MeshComponent = HighlightedMeshComponents[Index].Get();
		if (!IsValid(MeshComponent))
		{
			HighlightedMeshComponents.RemoveAtSwap(Index);
			continue;
		}

		MeshComponent->SetRenderCustomDepth(bShouldHighlight);
		MeshComponent->SetCustomDepthStencilValue(StencilValue);
	}
}

void UBVSelectionHighlightComponent::ClearCustomDepth()
{
	for (int32 Index = HighlightedMeshComponents.Num() - 1; Index >= 0; --Index)
	{
		UMeshComponent* MeshComponent = HighlightedMeshComponents[Index].Get();
		if (!IsValid(MeshComponent))
		{
			HighlightedMeshComponents.RemoveAtSwap(Index);
			continue;
		}

		MeshComponent->SetRenderCustomDepth(false);
		MeshComponent->SetCustomDepthStencilValue(0);
	}
}

bool UBVSelectionHighlightComponent::ShouldIgnoreMeshComponent(const UMeshComponent* MeshComponent) const
{
	if (!MeshComponent)
	{
		return true;
	}

	if (MeshComponent->IsA<UWidgetComponent>())
	{
		return true;
	}

	return IgnoredComponentNames.Contains(MeshComponent->GetFName());
}

int32 UBVSelectionHighlightComponent::ResolveStencilValue() const
{
	const EBVTeam ViewerTeam = ResolveViewerTeam();

	if (CachedOwnerTeam == EBVTeam::Neutral)
	{
		return NeutralStencilValue;
	}

	return CachedOwnerTeam == ViewerTeam ? FriendlyStencilValue : HostileStencilValue;
}

EBVTeam UBVSelectionHighlightComponent::ResolveViewerTeam() const
{
	EBVTeam ViewerTeam = EBVTeam::Player;

	if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
	{
		if (const IGenericTeamAgentInterface* TeamAgentPC = Cast<IGenericTeamAgentInterface>(PC))
		{
			ViewerTeam = static_cast<EBVTeam>(TeamAgentPC->GetGenericTeamId().GetId());
		}
	}

	return ViewerTeam;
}
