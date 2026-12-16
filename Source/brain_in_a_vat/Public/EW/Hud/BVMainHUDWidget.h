// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BVMainHUDWidget.generated.h"

class UBVCityDetailWidget;
class UBVBuildingDetailWidget;
class UBVHUDShortcutBarWidget;
class UBVMinimapWidget;
class UBVSelectionSummaryWidget;
class UWidgetSwitcher;

/**
 * 메인 HUD (화면 하단 프레임 + 자식 패널들).
 *
 * 하단 중앙은 단일 슬롯. 거점/건물 상세 중 하나만 보이며 UWidgetSwitcher로 전환.
 * Switcher가 없는 WBP에서도 동작하도록 모든 BindWidget이 Optional.
 *
 * UMG BindWidget 이름:
 *  - DetailSwitcher        (UWidgetSwitcher)         * 선택, 하단 중앙 스위처 (없으면 Visibility만 토글)
 *  - CityDetailPanel       (UBVCityDetailWidget)     * 선택, 거점 상세
 *  - BuildingDetailPanel   (UBVBuildingDetailWidget) * 선택, 일반 건물 상세 (임베디드)
 */
UCLASS()
class BRAIN_IN_A_VAT_API UBVMainHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;

public:
	UPROPERTY(meta = (BindWidgetOptional))
	UWidgetSwitcher* DetailSwitcher;

	UPROPERTY(meta = (BindWidgetOptional))
	UBVCityDetailWidget* CityDetailPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	UBVBuildingDetailWidget* BuildingDetailPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	UBVMinimapWidget* MinimapWidget;

	UPROPERTY(meta = (BindWidgetOptional))
	UBVSelectionSummaryWidget* SelectionSummaryPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	UBVHUDShortcutBarWidget* ShortcutBarWidget;
};
