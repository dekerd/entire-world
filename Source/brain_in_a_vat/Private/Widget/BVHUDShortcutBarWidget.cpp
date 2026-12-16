// Fill out your copyright notice in the Description page of Project Settings.


#include "Widget/BVHUDShortcutBarWidget.h"

#include "Components/Button.h"

void UBVHUDShortcutBarWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (InventoryButton)
	{
		InventoryButton->OnClicked.RemoveDynamic(this, &UBVHUDShortcutBarWidget::HandleInventoryClicked);
		InventoryButton->OnClicked.AddDynamic(this, &UBVHUDShortcutBarWidget::HandleInventoryClicked);
	}

	if (QuestButton)
	{
		QuestButton->OnClicked.RemoveDynamic(this, &UBVHUDShortcutBarWidget::HandleQuestClicked);
		QuestButton->OnClicked.AddDynamic(this, &UBVHUDShortcutBarWidget::HandleQuestClicked);
	}

	if (QuestPageButton)
	{
		QuestPageButton->OnClicked.RemoveDynamic(this, &UBVHUDShortcutBarWidget::HandleQuestClicked);
		QuestPageButton->OnClicked.AddDynamic(this, &UBVHUDShortcutBarWidget::HandleQuestClicked);
	}

	if (SkillTreeButton)
	{
		SkillTreeButton->OnClicked.RemoveDynamic(this, &UBVHUDShortcutBarWidget::HandleSkillTreeClicked);
		SkillTreeButton->OnClicked.AddDynamic(this, &UBVHUDShortcutBarWidget::HandleSkillTreeClicked);
	}

	if (SkillButton)
	{
		SkillButton->OnClicked.RemoveDynamic(this, &UBVHUDShortcutBarWidget::HandleSkillTreeClicked);
		SkillButton->OnClicked.AddDynamic(this, &UBVHUDShortcutBarWidget::HandleSkillTreeClicked);
	}
}

void UBVHUDShortcutBarWidget::RequestShortcut(EBVHUDShortcut Shortcut)
{
	OnShortcutRequested.Broadcast(Shortcut);
}

void UBVHUDShortcutBarWidget::HandleInventoryClicked()
{
	RequestShortcut(EBVHUDShortcut::Inventory);
}

void UBVHUDShortcutBarWidget::HandleQuestClicked()
{
	RequestShortcut(EBVHUDShortcut::QuestPage);
}

void UBVHUDShortcutBarWidget::HandleSkillTreeClicked()
{
	RequestShortcut(EBVHUDShortcut::SkillTree);
}
