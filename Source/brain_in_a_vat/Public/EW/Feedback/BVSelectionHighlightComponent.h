#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EW/Contracts/BVTeam.h"
#include "BVSelectionHighlightComponent.generated.h"

class UMeshComponent;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class BRAIN_IN_A_VAT_API UBVSelectionHighlightComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBVSelectionHighlightComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(BlueprintCallable, Category = "Selection Highlight")
	void SetSelected(bool bInSelected, EBVTeam OwnerTeam);

	UFUNCTION(BlueprintCallable, Category = "Selection Highlight")
	void SetHovered(bool bInHovered, EBVTeam OwnerTeam);

	UFUNCTION(BlueprintCallable, Category = "Selection Highlight")
	void RefreshHighlightedComponents();

	UFUNCTION(BlueprintCallable, Category = "Selection Highlight")
	void AddHighlightedComponent(UMeshComponent* MeshComponent);

	UFUNCTION(BlueprintCallable, Category = "Selection Highlight")
	void ClearHighlightedComponents();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Selection Highlight")
	bool bAutoCollectMeshComponents = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Selection Highlight")
	bool bHighlightWhenSelected = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Selection Highlight")
	bool bHighlightWhenHovered = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Selection Highlight", meta=(ClampMin="1", ClampMax="255"))
	int32 FriendlyStencilValue = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Selection Highlight", meta=(ClampMin="1", ClampMax="255"))
	int32 HostileStencilValue = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Selection Highlight", meta=(ClampMin="1", ClampMax="255"))
	int32 NeutralStencilValue = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Selection Highlight")
	TArray<FName> IgnoredComponentNames;

	UPROPERTY(BlueprintReadOnly, Category = "Selection Highlight")
	bool bIsSelected = false;

	UPROPERTY(BlueprintReadOnly, Category = "Selection Highlight")
	bool bIsHovered = false;

protected:
	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<UMeshComponent>> HighlightedMeshComponents;

	EBVTeam CachedOwnerTeam = EBVTeam::None;

	void ApplyHighlightState();
	void ClearCustomDepth();
	bool ShouldIgnoreMeshComponent(const UMeshComponent* MeshComponent) const;
	int32 ResolveStencilValue() const;
	EBVTeam ResolveViewerTeam() const;
};
