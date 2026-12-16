// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EWUnitOverheadWidget.generated.h"

/**
 * 
 */
UCLASS()
class ENTIREWORLD_API UEWUnitOverheadWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(meta = (BindWidget))
	class UProgressBar* HealthBar;

	// 체력바의 월드 두께(월드유닛). WBP에서 바로 수정 가능.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Overhead", meta = (ClampMin = "1.0"))
	float WorldThickness = 12.f;

	void InitWithHealthComponent(class UEWHealthComponent* InHealthComponent);

protected:

	UFUNCTION()
	void HandleHealthChanged(float NewRatio);
};
