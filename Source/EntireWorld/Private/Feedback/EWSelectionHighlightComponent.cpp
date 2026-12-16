#include "EW/Feedback/EWSelectionHighlightComponent.h"

#include "Components/MeshComponent.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/Actor.h"
#include "GenericTeamAgentInterface.h"
#include "Kismet/GameplayStatics.h"

UEWSelectionHighlightComponent::UEWSelectionHighlightComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	IgnoredComponentNames = {
		TEXT("StaticHoverRingComponent"),
		TEXT("OverheadWidget"),
		TEXT("OverheadWidgetComponent"),
		TEXT("UnitNameWidgetComponent")
	};
}

void UEWSelectionHighlightComponent::BeginPlay()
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

void UEWSelectionHighlightComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearCustomDepth();

	Super::EndPlay(EndPlayReason);
}

void UEWSelectionHighlightComponent::SetSelected(bool bInSelected, EEWTeam OwnerTeam)
{
	bIsSelected = bInSelected;
	CachedOwnerTeam = OwnerTeam;
	ApplyHighlightState();
}

void UEWSelectionHighlightComponent::SetHovered(bool bInHovered, EEWTeam OwnerTeam)
{
	bIsHovered = bInHovered;
	CachedOwnerTeam = OwnerTeam;
	ApplyHighlightState();
}

void UEWSelectionHighlightComponent::RefreshHighlightedComponents()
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

void UEWSelectionHighlightComponent::AddHighlightedComponent(UMeshComponent* MeshComponent)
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

void UEWSelectionHighlightComponent::ClearHighlightedComponents()
{
	ClearCustomDepth();
	HighlightedMeshComponents.Reset();
}

void UEWSelectionHighlightComponent::ApplyHighlightState()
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

void UEWSelectionHighlightComponent::ClearCustomDepth()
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

bool UEWSelectionHighlightComponent::ShouldIgnoreMeshComponent(const UMeshComponent* MeshComponent) const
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

int32 UEWSelectionHighlightComponent::ResolveStencilValue() const
{
	const EEWTeam ViewerTeam = ResolveViewerTeam();

	if (CachedOwnerTeam == EEWTeam::Neutral)
	{
		return NeutralStencilValue;
	}

	return CachedOwnerTeam == ViewerTeam ? FriendlyStencilValue : HostileStencilValue;
}

EEWTeam UEWSelectionHighlightComponent::ResolveViewerTeam() const
{
	EEWTeam ViewerTeam = EEWTeam::Player;

	if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
	{
		if (const IGenericTeamAgentInterface* TeamAgentPC = Cast<IGenericTeamAgentInterface>(PC))
		{
			ViewerTeam = static_cast<EEWTeam>(TeamAgentPC->GetGenericTeamId().GetId());
		}
	}

	return ViewerTeam;
}
