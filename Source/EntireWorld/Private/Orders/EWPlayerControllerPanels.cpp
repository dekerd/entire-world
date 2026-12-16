#include "EW/Orders/EWPlayerController.h"
#include "EW/Hud/EWMinimapWidget.h"
#include "EW/Hud/EWMainHUDWidget.h"
#include "EW/Hud/EWSelectionSummaryWidget.h"
#include "EW/CityUI/EWCityDetailWidget.h"
#include "EW/CityUI/EWBuildingDetailWidget.h"
#include "EW/Feedback/EWPlayerAudioComponent.h"
#include "EW/Hero/EWHero.h"
#include "EW/Hero/EWItemActor.h"
#include "EW/Hud/EWHUDShortcutBarWidget.h"
#include "EW/City/EWCityData.h"
#include "EW/City/EWBuildingData.h"
#include "Components/WidgetSwitcher.h"
#include "EngineUtils.h"
#include "EW/Forces/EWUnitBase.h"
#include "EW/Contracts/EWCollision.h"
#include "EW/City/EWBuildingBase.h"
#include "EW/Forces/EWNPCBase.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/ShapeComponent.h"
#include "Components/Widget.h"
#include "Components/WidgetComponent.h"
#include "EW/Contracts/EWCombatTargetInterface.h"
#include "EW/Contracts/EWSelectableInterface.h"
#include "EW/Contracts/EWUnitInterface.h"
#include "Kismet/GameplayStatics.h"
#include "EW/City/EWCityBase.h"
#include "EW/CityUI/EWCaptureAnnouncementWidget.h"
#include "EW/CityUI/EWConstructionMenuWidget.h"
#include "EW/Hud/EWUnitDetailWidget.h"
#include "EW/Hud/EWGoldPopupWidget.h"
#include "EW/TradeUI/EWInventoryWidget.h"
#include "EW/TradeUI/EWShopWidget.h"

namespace
{
	constexpr int32 StandaloneUIZOrder = 50;
	constexpr int32 AnnouncementZOrder = 200;
}

void AEWPlayerController::ShowSelectionSummary(AActor* InActor)
{
	if (!MainHUDWidget || !MainHUDWidget->SelectionSummaryPanel)
	{
		return;
	}

	MainHUDWidget->SelectionSummaryPanel->SetFromActor(InActor);
}

void AEWPlayerController::ClearSelectionSummary(AActor* ExpectedActor)
{
	if (!MainHUDWidget || !MainHUDWidget->SelectionSummaryPanel)
	{
		return;
	}

	if (ExpectedActor && MainHUDWidget->SelectionSummaryPanel->GetBoundActor() != ExpectedActor)
	{
		return;
	}

	MainHUDWidget->SelectionSummaryPanel->Clear();
}

void AEWPlayerController::ToggleOverheadWidgets()
{
	bOverheadWidgetsVisible = !bOverheadWidgetsVisible;

	// 건물 위젯
	for (TActorIterator<AEWBuildingBase> It(GetWorld()); It; ++It)
	{
		if (It->OverheadWidgetComponent)
		{
			It->OverheadWidgetComponent->SetVisibility(bOverheadWidgetsVisible);
		}
	}

	// 유닛 위젯
	for (TActorIterator<AEWUnitBase> It(GetWorld()); It; ++It)
	{
		if (It->OverheadWidgetComponent)
		{
			It->OverheadWidgetComponent->SetVisibility(bOverheadWidgetsVisible);
		}
	}
}

void AEWPlayerController::ToggleInventoryUI()
{
	if (!InventoryWidget && InventoryWidgetClass)
	{
		InventoryWidget = CreateWidget<UUserWidget>(this, InventoryWidgetClass);
		if (InventoryWidget)
		{
			InventoryWidget->AddToViewport(StandaloneUIZOrder);
			InventoryWidget->SetVisibility(ESlateVisibility::Hidden);
		}
	}

	if (!InventoryWidget) return;

	if (InventoryWidget->GetVisibility() == ESlateVisibility::Visible)
	{
		InventoryWidget->SetVisibility(ESlateVisibility::Hidden);
		if (PlayerAudioComponent)
		{
			PlayerAudioComponent->PlayUISound(EEWUISoundEvent::InventoryClose);
		}

		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		SetInputMode(InputMode);
	}
	else
	{
		CloseCurrentUI();

		if (UEWInventoryWidget* InvWidget = Cast<UEWInventoryWidget>(InventoryWidget))
		{
			InvWidget->RefreshInventory();
		}

		InventoryWidget->SetVisibility(ESlateVisibility::Visible);
		if (PlayerAudioComponent)
		{
			PlayerAudioComponent->PlayUISound(EEWUISoundEvent::InventoryOpen);
		}

		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		SetInputMode(InputMode);
	}
}

void AEWPlayerController::ToggleQuestPageUI()
{
	ToggleStandaloneUI(QuestPageWidget, QuestPageWidgetClass);
}

void AEWPlayerController::ToggleSkillTreeUI()
{
	ToggleStandaloneUI(SkillTreeWidget, SkillTreeWidgetClass);
}

void AEWPlayerController::ToggleStandaloneUI(TObjectPtr<UUserWidget>& Widget, TSubclassOf<UUserWidget> WidgetClass)
{
	const bool bIsQuestPage = (&Widget == &QuestPageWidget);
	const bool bIsSkillTree = (&Widget == &SkillTreeWidget);
	const EEWUISoundEvent OpenSoundEvent = bIsQuestPage
		? EEWUISoundEvent::QuestPageOpen
		: (bIsSkillTree ? EEWUISoundEvent::SkillTreeOpen : EEWUISoundEvent::GenericOpen);
	const EEWUISoundEvent CloseSoundEvent = bIsQuestPage
		? EEWUISoundEvent::QuestPageClose
		: (bIsSkillTree ? EEWUISoundEvent::SkillTreeClose : EEWUISoundEvent::GenericClose);

	if (!Widget && WidgetClass)
	{
		Widget = CreateWidget<UUserWidget>(this, WidgetClass);
		if (Widget)
		{
			Widget->AddToViewport(StandaloneUIZOrder);
			Widget->SetVisibility(ESlateVisibility::Hidden);
		}
	}

	if (!Widget)
	{
		return;
	}

	if (Widget->GetVisibility() == ESlateVisibility::Visible)
	{
		Widget->SetVisibility(ESlateVisibility::Hidden);
		if (PlayerAudioComponent)
		{
			PlayerAudioComponent->PlayUISound(CloseSoundEvent);
		}

		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		SetInputMode(InputMode);
	}
	else
	{
		CloseCurrentUI();

		Widget->SetVisibility(ESlateVisibility::Visible);
		if (PlayerAudioComponent)
		{
			PlayerAudioComponent->PlayUISound(OpenSoundEvent);
		}

		FInputModeGameAndUI InputMode;
		InputMode.SetWidgetToFocus(Widget->TakeWidget());
		InputMode.SetHideCursorDuringCapture(false);
		SetInputMode(InputMode);
	}
}

void AEWPlayerController::HandleHUDShortcutRequested(EEWHUDShortcut Shortcut)
{
	MarkUIClickConsumed();

	switch (Shortcut)
	{
	case EEWHUDShortcut::Inventory:
		ToggleInventoryUI();
		break;
	case EEWHUDShortcut::QuestPage:
		ToggleQuestPageUI();
		break;
	case EEWHUDShortcut::SkillTree:
		ToggleSkillTreeUI();
		break;
	default:
		break;
	}
}

void AEWPlayerController::MarkUIClickConsumed()
{
	bUIClickConsumed = true;
	bIsDragSelecting = false;
	bDragMovedBeyondThreshold = false;
}

bool AEWPlayerController::IsCursorOverBlockingUI() const
{
	auto IsVisibleAndHovered = [](const UWidget* Widget)
	{
		return Widget && Widget->IsVisible() && Widget->IsHovered();
	};

	if (MainHUDWidget &&
		(IsVisibleAndHovered(MainHUDWidget->ShortcutBarWidget) ||
		IsVisibleAndHovered(MainHUDWidget->MinimapWidget)))
	{
		return true;
	}

	return
		IsVisibleAndHovered(InventoryWidget) ||
		IsVisibleAndHovered(QuestPageWidget) ||
		IsVisibleAndHovered(SkillTreeWidget) ||
		IsVisibleAndHovered(ConstructionMenuWidget) ||
		IsVisibleAndHovered(ShopWidget);
}

bool AEWPlayerController::ShouldBlockCameraEdgeScroll() const
{
	return IsCursorOverBlockingUI();
}

void AEWPlayerController::ToggleConstructionMenuUI(AEWCityBase* ContextCity)
{

	if (!ConstructionMenuWidget && ConstructionMenuWidgetClass)
	{
		ConstructionMenuWidget = CreateWidget<UUserWidget>(this, ConstructionMenuWidgetClass);
		if (ConstructionMenuWidget)
		{
			ConstructionMenuWidget->AddToViewport(StandaloneUIZOrder);
			ConstructionMenuWidget->SetVisibility(ESlateVisibility::Hidden);
		}
	}

	if (!ConstructionMenuWidget) return;

	if (ConstructionMenuWidget->GetVisibility() == ESlateVisibility::Visible)
	{
		ConstructionMenuWidget->SetVisibility(ESlateVisibility::Hidden);
		if (PlayerAudioComponent)
		{
			PlayerAudioComponent->PlayUISound(EEWUISoundEvent::ConstructionMenuClose);
		}

		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		SetInputMode(InputMode);
	}
	else
	{
		AEWCityBase* CityToRestore = ContextCity;
		CloseCurrentUI();

		// CloseCurrentUI는 다른 상세 패널 정리까지 수행한다. 건설 메뉴를 열 때는
		// 컨텍스트 거점 선택이 계속 살아 있어야 B로 메뉴를 닫았다가 다시 열 수 있다.
		if (CityToRestore)
		{
			SelectedActor = CityToRestore;
			OnSelectionChanged.Broadcast(SelectedActor);
			ShowBuildingDetail(CityToRestore);
			LockCameraToActor(CityToRestore);
		}

		// 도시 전환/재오픈 대비 매 토글마다 해당 도시의 BuildableBuildings로 재구성.
		if (UEWConstructionMenuWidget* MenuW = Cast<UEWConstructionMenuWidget>(ConstructionMenuWidget))
		{
			MenuW->Populate(ContextCity);
		}

		ConstructionMenuWidget->SetVisibility(ESlateVisibility::Visible);
		if (PlayerAudioComponent)
		{
			PlayerAudioComponent->PlayUISound(EEWUISoundEvent::ConstructionMenuOpen);
		}

		FInputModeGameAndUI InputMode;
		InputMode.SetWidgetToFocus(ConstructionMenuWidget->TakeWidget());
		SetInputMode(InputMode);
	}
}

// EW: DP-PANELS
void AEWPlayerController::CloseCurrentUI()
{
	const bool bWasConstructionMode = IsConstructionModeActive();

	// Close Shop
	if (ShopWidget && ShopWidget->GetVisibility() == ESlateVisibility::Visible)
	{
		CloseShopUI();
	}

	// Close Inventory
	if (InventoryWidget && InventoryWidget->GetVisibility() == ESlateVisibility::Visible)
	{
		InventoryWidget->SetVisibility(ESlateVisibility::Hidden);
		if (PlayerAudioComponent)
		{
			PlayerAudioComponent->PlayUISound(EEWUISoundEvent::InventoryClose);
		}
	}

	// Close Quest Page
	if (QuestPageWidget && QuestPageWidget->GetVisibility() == ESlateVisibility::Visible)
	{
		QuestPageWidget->SetVisibility(ESlateVisibility::Hidden);
		if (PlayerAudioComponent)
		{
			PlayerAudioComponent->PlayUISound(EEWUISoundEvent::QuestPageClose);
		}
	}

	// Close Skill Tree
	if (SkillTreeWidget && SkillTreeWidget->GetVisibility() == ESlateVisibility::Visible)
	{
		SkillTreeWidget->SetVisibility(ESlateVisibility::Hidden);
		if (PlayerAudioComponent)
		{
			PlayerAudioComponent->PlayUISound(EEWUISoundEvent::SkillTreeClose);
		}
	}

	// Close Construction Menu
	if (ConstructionMenuWidget && ConstructionMenuWidget->GetVisibility() == ESlateVisibility::Visible)
	{
		ConstructionMenuWidget->SetVisibility(ESlateVisibility::Hidden);
		if (PlayerAudioComponent)
		{
			PlayerAudioComponent->PlayUISound(EEWUISoundEvent::ConstructionMenuClose);
		}
	}

	// Close Building Detail. 건설 위치 지정 중에는 컨텍스트 거점 선택을 유지한다.
	if (!bWasConstructionMode)
	{
		HideBuildingDetail();
	}

	// Exit Ghost Building Mode if active
	if (bWasConstructionMode)
	{
		ExitConstructionMode();
	}
}

void AEWPlayerController::ShowBuildingDetail(AEWBuildingBase* InBuilding)
{
	if (!InBuilding) return;
	ClearItemSelection();

	// 이전 선택 건물이 있고 새 선택과 다르다면, 링 해제
	if (AEWBuildingBase* Previous = DetailBuilding.Get())
	{
		if (Previous != InBuilding && Previous->Implements<UEWSelectableInterface>())
		{
			IEWSelectableInterface::Execute_SetSelected(Previous, false);
		}
	}

	// Legacy detail panels are no longer used; the bottom HUD summary is the single detail surface.
	if (MainHUDWidget && MainHUDWidget->CityDetailPanel)
	{
		MainHUDWidget->CityDetailPanel->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (MainHUDWidget && MainHUDWidget->BuildingDetailPanel)
	{
		MainHUDWidget->BuildingDetailPanel->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (BuildingDetailWidget)
	{
		BuildingDetailWidget->SetVisibility(ESlateVisibility::Hidden);
	}

	DetailBuilding = InBuilding;
	ActiveDetailWidget = nullptr;
	ShowSelectionSummary(InBuilding);

	// 선택된 건물에 링 ON.
	if (InBuilding->Implements<UEWSelectableInterface>())
	{
		IEWSelectableInterface::Execute_SetSelected(InBuilding, true);
	}
}

void AEWPlayerController::HideBuildingDetail()
{
	AEWBuildingBase* Previous = DetailBuilding.Get();

	// 선택 해제 시 링 OFF.
	if (Previous)
	{
		if (Previous->Implements<UEWSelectableInterface>())
		{
			IEWSelectableInterface::Execute_SetSelected(Previous, false);
		}
	}

	DetailBuilding = nullptr;
	ActiveDetailWidget = nullptr;
	if (Previous)
	{
		ClearSelectionSummary(Previous);
	}

	if (BuildingDetailWidget && BuildingDetailWidget->GetVisibility() == ESlateVisibility::Visible)
	{
		BuildingDetailWidget->SetVisibility(ESlateVisibility::Hidden);
	}
	if (MainHUDWidget && MainHUDWidget->CityDetailPanel &&
		MainHUDWidget->CityDetailPanel->GetVisibility() == ESlateVisibility::Visible)
	{
		MainHUDWidget->CityDetailPanel->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (MainHUDWidget && MainHUDWidget->BuildingDetailPanel &&
		MainHUDWidget->BuildingDetailPanel->GetVisibility() == ESlateVisibility::Visible)
	{
		MainHUDWidget->BuildingDetailPanel->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void AEWPlayerController::ShowCaptureAnnouncement(const FText& Message)
{
	if (!CaptureAnnouncementWidgetClass)
	{
		return;
	}

	// Lazy-init.
	if (!CaptureAnnouncementWidget)
	{
		CaptureAnnouncementWidget = CreateWidget<UUserWidget>(this, CaptureAnnouncementWidgetClass);
		if (CaptureAnnouncementWidget)
		{
			// ZOrder 높게 해서 다른 UI 위에 표시.
			CaptureAnnouncementWidget->AddToViewport(AnnouncementZOrder);
		}
	}

	if (!CaptureAnnouncementWidget) return;

	// 메시지 설정 + 표시.
	if (UEWCaptureAnnouncementWidget* AnnounceW = Cast<UEWCaptureAnnouncementWidget>(CaptureAnnouncementWidget))
	{
		AnnounceW->SetMessage(Message);
	}
	CaptureAnnouncementWidget->SetVisibility(ESlateVisibility::HitTestInvisible);

	// 이미 띄워진 경우 타이머 리셋(최신 메시지 기준으로 3초 유지).
	GetWorldTimerManager().ClearTimer(CaptureAnnouncementHideTimerHandle);
	GetWorldTimerManager().SetTimer(
		CaptureAnnouncementHideTimerHandle,
		FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (!CaptureAnnouncementWidget) return;

			// 페이드 아웃 애니메이션 재생. 애니메이션 종료 시점에 위젯이 자동으로 Hidden 처리.
			// (애니메이션 없으면 PlayFadeOut이 즉시 Hidden 처리)
			if (UEWCaptureAnnouncementWidget* AnnounceW = Cast<UEWCaptureAnnouncementWidget>(CaptureAnnouncementWidget))
			{
				AnnounceW->PlayFadeOut();
			}
			else
			{
				CaptureAnnouncementWidget->SetVisibility(ESlateVisibility::Hidden);
			}
		}),
		CaptureAnnouncementDuration,
		false);
}

void AEWPlayerController::ShowUnitDetail(AEWUnitBase* InUnit)
{
	if (!InUnit) return;
	ClearItemSelection();

	// Legacy floating unit detail is no longer used; keep it hidden if an old instance exists.
	if (UnitDetailWidget)
	{
		if (UEWUnitDetailWidget* DetailW = Cast<UEWUnitDetailWidget>(UnitDetailWidget))
		{
			DetailW->SetFromUnit(nullptr);
		}
		UnitDetailWidget->SetVisibility(ESlateVisibility::Hidden);
	}

	DetailUnit = InUnit;
	ShowSelectionSummary(InUnit);

	// 선택된 유닛에 링 ON.
	if (InUnit->Implements<UEWSelectableInterface>())
	{
		IEWSelectableInterface::Execute_SetSelected(InUnit, true);
	}
}

void AEWPlayerController::HideUnitDetail()
{
	AEWUnitBase* Previous = DetailUnit.Get();
	if (Previous)
	{
		if (Previous->Implements<UEWSelectableInterface>())
		{
			IEWSelectableInterface::Execute_SetSelected(Previous, false);
		}
	}

	DetailUnit = nullptr;
	if (Previous)
	{
		ClearSelectionSummary(Previous);
	}

	if (UnitDetailWidget && UnitDetailWidget->GetVisibility() == ESlateVisibility::Visible)
	{
		if (UEWUnitDetailWidget* DetailW = Cast<UEWUnitDetailWidget>(UnitDetailWidget))
		{
			DetailW->SetFromUnit(nullptr);
		}
		UnitDetailWidget->SetVisibility(ESlateVisibility::Hidden);
	}
}

void AEWPlayerController::OpenShopUI(AEWNPCBase* TargetNPC)
{
	if (!ShopWidget && ShopWidgetClass)
	{
			ShopWidget = CreateWidget<UUserWidget>(this, ShopWidgetClass);
			if (ShopWidget)
			{
				ShopWidget->AddToViewport(StandaloneUIZOrder);
				ShopWidget->SetVisibility(ESlateVisibility::Hidden);
			}
	}

	if (ShopWidget)
	{
		if (ShopWidget->GetVisibility() == ESlateVisibility::Visible) return;

		CloseCurrentUI();
		UEWShopWidget* MyShopWidget = Cast<UEWShopWidget>(ShopWidget);
		if (MyShopWidget)
		{
			MyShopWidget->InitShop(TargetNPC);
		}

		ShopWidget->SetVisibility(ESlateVisibility::Visible);

		FInputModeGameAndUI InputMode;
		InputMode.SetWidgetToFocus(ShopWidget->TakeWidget());
		SetInputMode(InputMode);
		bShowMouseCursor = true;
	}
}

void AEWPlayerController::CloseShopUI()
{
	if (ShopWidget && ShopWidget->GetVisibility() == ESlateVisibility::Visible)
	{
		ShopWidget->SetVisibility(ESlateVisibility::Hidden);

		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		SetInputMode(InputMode);
	}
}

// ======================= Box Selection =======================

void AEWPlayerController::ShowGoldReward(int32 Amount, FVector WorldLocation)
{
	if (!GoldPopupWidgetClass) return;

	// Widget
	UUserWidget* NewWidget = CreateWidget<UUserWidget>(this, GoldPopupWidgetClass);
	if (NewWidget)
	{
		if (UEWGoldPopupWidget* GoldWidget = Cast<UEWGoldPopupWidget>(NewWidget))
		{
			GoldWidget->InitPopup(Amount, WorldLocation);
		}

		NewWidget->AddToViewport();

	}

	if (PlayerAudioComponent)
	{
		PlayerAudioComponent->PlayGoldPickupSound();
	}
}
