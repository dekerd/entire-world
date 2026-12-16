// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BVHUDShortcutBarWidget.generated.h"

class UButton;

UENUM(BlueprintType)
enum class EBVHUDShortcut : uint8
{
	Inventory,
	QuestPage,
	SkillTree
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBVHUDShortcutRequested, EBVHUDShortcut, Shortcut);

/**
 * Sub-widget for the main HUD shortcut buttons.
 *
 * Optional UMG BindWidget names:
 *  - InventoryButton
 *  - QuestButton or QuestPageButton
 *  - SkillTreeButton or SkillButton
 */
UCLASS()
class BRAIN_IN_A_VAT_API UBVHUDShortcutBarWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;

	UPROPERTY(BlueprintAssignable, Category = "HUD|Shortcut")
	FBVHUDShortcutRequested OnShortcutRequested;

	UFUNCTION(BlueprintCallable, Category = "HUD|Shortcut")
	void RequestShortcut(EBVHUDShortcut Shortcut);

protected:
	UPROPERTY(BlueprintReadOnly, Category = "HUD|Shortcut", meta = (BindWidgetOptional))
	TObjectPtr<UButton> InventoryButton;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Shortcut", meta = (BindWidgetOptional))
	TObjectPtr<UButton> QuestButton;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Shortcut", meta = (BindWidgetOptional))
	TObjectPtr<UButton> QuestPageButton;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Shortcut", meta = (BindWidgetOptional))
	TObjectPtr<UButton> SkillTreeButton;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Shortcut", meta = (BindWidgetOptional))
	TObjectPtr<UButton> SkillButton;

private:
	UFUNCTION()
	void HandleInventoryClicked();

	UFUNCTION()
	void HandleQuestClicked();

	UFUNCTION()
	void HandleSkillTreeClicked();
};
