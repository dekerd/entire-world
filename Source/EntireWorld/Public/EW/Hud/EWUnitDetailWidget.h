// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EWUnitDetailWidget.generated.h"

class AEWUnitBase;
class UImage;
class UTextBlock;
class UProgressBar;
class UEWHealthComponent;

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
class ENTIREWORLD_API UEWUnitDetailWidget : public UUserWidget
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
	void SetFromUnit(AEWUnitBase* InUnit);

	// 유닛 데이터로 UI 초기화 + HealthComponent에 바인딩
	UFUNCTION(BlueprintCallable, Category = "Unit Detail")
	void RefreshLiveStats();

protected:
	UFUNCTION()
	void HandleHealthChanged(float NewRatio);

	void UpdateHealthTextFromComponent();

	TWeakObjectPtr<AEWUnitBase> BoundUnit;
	TWeakObjectPtr<UEWHealthComponent> BoundHealth;
};
