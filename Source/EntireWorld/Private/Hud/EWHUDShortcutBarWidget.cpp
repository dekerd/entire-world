// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Hud/EWHUDShortcutBarWidget.h"

#include "Components/Button.h"

void UEWHUDShortcutBarWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (InventoryButton)
	{
		InventoryButton->OnClicked.RemoveDynamic(this, &UEWHUDShortcutBarWidget::HandleInventoryClicked);
		InventoryButton->OnClicked.AddDynamic(this, &UEWHUDShortcutBarWidget::HandleInventoryClicked);
	}

	if (QuestButton)
	{
		QuestButton->OnClicked.RemoveDynamic(this, &UEWHUDShortcutBarWidget::HandleQuestClicked);
		QuestButton->OnClicked.AddDynamic(this, &UEWHUDShortcutBarWidget::HandleQuestClicked);
	}

	if (QuestPageButton)
	{
		QuestPageButton->OnClicked.RemoveDynamic(this, &UEWHUDShortcutBarWidget::HandleQuestClicked);
		QuestPageButton->OnClicked.AddDynamic(this, &UEWHUDShortcutBarWidget::HandleQuestClicked);
	}

	if (SkillTreeButton)
	{
		SkillTreeButton->OnClicked.RemoveDynamic(this, &UEWHUDShortcutBarWidget::HandleSkillTreeClicked);
		SkillTreeButton->OnClicked.AddDynamic(this, &UEWHUDShortcutBarWidget::HandleSkillTreeClicked);
	}

	if (SkillButton)
	{
		SkillButton->OnClicked.RemoveDynamic(this, &UEWHUDShortcutBarWidget::HandleSkillTreeClicked);
		SkillButton->OnClicked.AddDynamic(this, &UEWHUDShortcutBarWidget::HandleSkillTreeClicked);
	}
}

void UEWHUDShortcutBarWidget::RequestShortcut(EEWHUDShortcut Shortcut)
{
	OnShortcutRequested.Broadcast(Shortcut);
}

void UEWHUDShortcutBarWidget::HandleInventoryClicked()
{
	RequestShortcut(EEWHUDShortcut::Inventory);
}

void UEWHUDShortcutBarWidget::HandleQuestClicked()
{
	RequestShortcut(EEWHUDShortcut::QuestPage);
}

void UEWHUDShortcutBarWidget::HandleSkillTreeClicked()
{
	RequestShortcut(EEWHUDShortcut::SkillTree);
}
