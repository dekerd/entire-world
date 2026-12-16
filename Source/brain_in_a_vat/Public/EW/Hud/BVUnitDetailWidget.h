// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BVUnitDetailWidget.generated.h"

class ABVUnitBase;
class UImage;
class UTextBlock;
class UProgressBar;
class UBVHealthComponent;

/**
 * ?좊떅 ?곸꽭 ?⑤꼸.
 * ?대┃???좊떅???꾩씠肄?/ ?대쫫 / 泥대젰 / 泥대젰諛?/ 怨듦꺽??/ 諛⑹뼱??/ 怨듦꺽?띾룄 /
 * 怨듦꺽?ш굅由?/ ?쒖빞嫄곕━瑜??쒖떆?쒕떎.
 *
 * UMG 諛붿씤???대쫫 (BindWidget):
 *  - UnitIconImage        (UImage)
 *  - UnitNameText         (UTextBlock)
 *  - HealthText           (UTextBlock)
 *  - HealthBar            (UProgressBar)
 *  - DamageText           (UTextBlock)
 *  - DefenseText          (UTextBlock)
 *  - AttackSpeedText      (UTextBlock)
 *  - AttackRangeText      (UTextBlock)
 *  - VisionRangeText      (UTextBlock)
 */
UCLASS()
class BRAIN_IN_A_VAT_API UBVUnitDetailWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(meta = (BindWidget))
	UImage* UnitIconImage;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* UnitNameText;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* HealthText;

	UPROPERTY(meta = (BindWidget))
	UProgressBar* HealthBar;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* DamageText;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* DefenseText;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* AttackSpeedText;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* AttackRangeText;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* VisionRangeText;

public:
	// 유닛 데이터로 UI 초기화 + HealthComponent에 바인딩
	void SetFromUnit(ABVUnitBase* InUnit);

	// 유닛 데이터로 UI 초기화 + HealthComponent에 바인딩
	UFUNCTION(BlueprintCallable, Category = "Unit Detail")
	void RefreshLiveStats();

protected:
	UFUNCTION()
	void HandleHealthChanged(float NewRatio);

	void UpdateHealthTextFromComponent();

	TWeakObjectPtr<ABVUnitBase> BoundUnit;
	TWeakObjectPtr<UBVHealthComponent> BoundHealth;
};
