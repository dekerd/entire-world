// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EW/Contracts/BVTeam.h"
#include "BVSelectionSummaryWidget.generated.h"

class UImage;
class UProgressBar;
class UTextBlock;
class UBVHealthComponent;

/**
 * Compact bottom-HUD summary for the currently selected hero, unit, building, or city.
 *
 * Optional UMG BindWidget names:
 *  - IconImage        (UImage)
 *  - HealthBar        (UProgressBar)
 *  - HealthText       (UTextBlock)
 *  - NameText         (UTextBlock)
 *  - TypeText         (UTextBlock)
 *  - DescriptionText  (UTextBlock)
 *  - TeamText         (UTextBlock)
 */
UCLASS()
class BRAIN_IN_A_VAT_API UBVSelectionSummaryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidgetOptional))
	UImage* IconImage;

	UPROPERTY(meta = (BindWidgetOptional))
	UProgressBar* HealthBar;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* HealthText;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* NameText;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TypeText;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* DescriptionText;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TeamText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Selection Summary|Color")
	FLinearColor FriendlyColor = FLinearColor(0.1f, 0.9f, 0.25f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Selection Summary|Color")
	FLinearColor HostileColor = FLinearColor(0.95f, 0.18f, 0.12f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Selection Summary|Color")
	FLinearColor NeutralColor = FLinearColor(1.f, 0.82f, 0.18f, 1.f);

	UFUNCTION(BlueprintCallable, Category = "Selection Summary")
	void SetFromActor(AActor* InActor);

	UFUNCTION(BlueprintCallable, Category = "Selection Summary")
	void Clear();

	UFUNCTION(BlueprintCallable, Category = "Selection Summary")
	void RefreshLiveStats();

	UFUNCTION(BlueprintPure, Category = "Selection Summary")
	AActor* GetBoundActor() const { return BoundActor.Get(); }

protected:
	UFUNCTION()
	void HandleHealthChanged(float NewRatio);

private:
	void BindOptionalWidgetsByName();
	void UnbindHealth();
	void BindHealth(UBVHealthComponent* InHealthComponent);
	void UpdateHealthTextFromComponent();
	void UpdateRelationVisuals();

	EBVTeam ResolveActorTeam(AActor* InActor) const;
	EBVTeam ResolveViewerTeam() const;
	FText ResolveRelationLabel(AActor* InActor) const;
	FLinearColor ResolveRelationColor(AActor* InActor) const;

	TWeakObjectPtr<AActor> BoundActor;
	TWeakObjectPtr<UBVHealthComponent> BoundHealth;
};
