#include "EW/Orders/BVPlayerController.h"
#include "EW/Hud/BVMinimapWidget.h"
#include "EW/Hud/BVMainHUDWidget.h"
#include "EW/Hud/BVSelectionSummaryWidget.h"
#include "EW/CityUI/BVCityDetailWidget.h"
#include "EW/CityUI/BVBuildingDetailWidget.h"
#include "EW/Feedback/BVPlayerAudioComponent.h"
#include "EW/Hero/BVHero.h"
#include "EW/Hero/BVItemActor.h"
#include "EW/Hud/BVHUDShortcutBarWidget.h"
#include "EW/City/BVCityData.h"
#include "EW/City/BVBuildingData.h"
#include "Components/WidgetSwitcher.h"
#include "EngineUtils.h"
#include "EW/Forces/BVUnitBase.h"
#include "EW/Contracts/BVCollision.h"
#include "EW/City/BVBuildingBase.h"
#include "EW/Forces/BVNPCBase.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/ShapeComponent.h"
#include "Components/Widget.h"
#include "Components/WidgetComponent.h"
#include "EW/Contracts/BVCombatTargetInterface.h"
#include "EW/Contracts/BVSelectableInterface.h"
#include "EW/Contracts/BVUnitInterface.h"
#include "Kismet/GameplayStatics.h"
#include "EW/City/BVCityBase.h"
#include "EW/CityUI/BVCaptureAnnouncementWidget.h"
#include "EW/CityUI/BVConstructionMenuWidget.h"
#include "EW/Hud/BVUnitDetailWidget.h"
#include "EW/Hud/BVGoldPopupWidget.h"
#include "EW/TradeUI/BVInventoryWidget.h"
#include "EW/TradeUI/BVShopWidget.h"

namespace
{
	constexpr int32 StandaloneUIZOrder = 50;
	constexpr int32 AnnouncementZOrder = 200;
}

void ABVPlayerController::ShowSelectionSummary(AActor* InActor)
{
	if (!MainHUDWidget || !MainHUDWidget->SelectionSummaryPanel)
	{
		return;
	}

	MainHUDWidget->SelectionSummaryPanel->SetFromActor(InActor);
}

void ABVPlayerController::ClearSelectionSummary(AActor* ExpectedActor)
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

void ABVPlayerController::ToggleOverheadWidgets()
{
	bOverheadWidgetsVisible = !bOverheadWidgetsVisible;

	// 건물 위젯
	for (TActorIterator<ABVBuildingBase> It(GetWorld()); It; ++It)
	{
		if (It->OverheadWidgetComponent)
		{
			It->OverheadWidgetComponent->SetVisibility(bOverheadWidgetsVisible);
		}
	}

	// 유닛 위젯
	for (TActorIterator<ABVUnitBase> It(GetWorld()); It; ++It)
	{
		if (It->OverheadWidgetComponent)
		{
			It->OverheadWidgetComponent->SetVisibility(bOverheadWidgetsVisible);
		}
	}
}

void ABVPlayerController::ToggleInventoryUI()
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
			PlayerAudioComponent->PlayUISound(EBVUISoundEvent::InventoryClose);
		}

		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		SetInputMode(InputMode);
	}
	else
	{
		CloseCurrentUI();

		if (UBVInventoryWidget* InvWidget = Cast<UBVInventoryWidget>(InventoryWidget))
		{
			InvWidget->RefreshInventory();
		}

		InventoryWidget->SetVisibility(ESlateVisibility::Visible);
		if (PlayerAudioComponent)
		{
			PlayerAudioComponent->PlayUISound(EBVUISoundEvent::InventoryOpen);
		}

		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		SetInputMode(InputMode);
	}
}

void ABVPlayerController::ToggleQuestPageUI()
{
	ToggleStandaloneUI(QuestPageWidget, QuestPageWidgetClass);
}

void ABVPlayerController::ToggleSkillTreeUI()
{
	ToggleStandaloneUI(SkillTreeWidget, SkillTreeWidgetClass);
}

void ABVPlayerController::ToggleStandaloneUI(TObjectPtr<UUserWidget>& Widget, TSubclassOf<UUserWidget> WidgetClass)
{
	const bool bIsQuestPage = (&Widget == &QuestPageWidget);
	const bool bIsSkillTree = (&Widget == &SkillTreeWidget);
	const EBVUISoundEvent OpenSoundEvent = bIsQuestPage
		? EBVUISoundEvent::QuestPageOpen
		: (bIsSkillTree ? EBVUISoundEvent::SkillTreeOpen : EBVUISoundEvent::GenericOpen);
	const EBVUISoundEvent CloseSoundEvent = bIsQuestPage
		? EBVUISoundEvent::QuestPageClose
		: (bIsSkillTree ? EBVUISoundEvent::SkillTreeClose : EBVUISoundEvent::GenericClose);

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

void ABVPlayerController::HandleHUDShortcutRequested(EBVHUDShortcut Shortcut)
{
	MarkUIClickConsumed();

	switch (Shortcut)
	{
	case EBVHUDShortcut::Inventory:
		ToggleInventoryUI();
		break;
	case EBVHUDShortcut::QuestPage:
		ToggleQuestPageUI();
		break;
	case EBVHUDShortcut::SkillTree:
		ToggleSkillTreeUI();
		break;
	default:
		break;
	}
}

void ABVPlayerController::MarkUIClickConsumed()
{
	bUIClickConsumed = true;
	bIsDragSelecting = false;
	bDragMovedBeyondThreshold = false;
}

bool ABVPlayerController::IsCursorOverBlockingUI() const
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

bool ABVPlayerController::ShouldBlockCameraEdgeScroll() const
{
	return IsCursorOverBlockingUI();
}

void ABVPlayerController::ToggleConstructionMenuUI(ABVCityBase* ContextCity)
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
			PlayerAudioComponent->PlayUISound(EBVUISoundEvent::ConstructionMenuClose);
		}

		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		SetInputMode(InputMode);
	}
	else
	{
		ABVCityBase* CityToRestore = ContextCity;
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
		if (UBVConstructionMenuWidget* MenuW = Cast<UBVConstructionMenuWidget>(ConstructionMenuWidget))
		{
			MenuW->Populate(ContextCity);
		}

		ConstructionMenuWidget->SetVisibility(ESlateVisibility::Visible);
		if (PlayerAudioComponent)
		{
			PlayerAudioComponent->PlayUISound(EBVUISoundEvent::ConstructionMenuOpen);
		}

		FInputModeGameAndUI InputMode;
		InputMode.SetWidgetToFocus(ConstructionMenuWidget->TakeWidget());
		SetInputMode(InputMode);
	}
}

// EW: DP-PANELS
void ABVPlayerController::CloseCurrentUI()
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
			PlayerAudioComponent->PlayUISound(EBVUISoundEvent::InventoryClose);
		}
	}

	// Close Quest Page
	if (QuestPageWidget && QuestPageWidget->GetVisibility() == ESlateVisibility::Visible)
	{
		QuestPageWidget->SetVisibility(ESlateVisibility::Hidden);
		if (PlayerAudioComponent)
		{
			PlayerAudioComponent->PlayUISound(EBVUISoundEvent::QuestPageClose);
		}
	}

	// Close Skill Tree
	if (SkillTreeWidget && SkillTreeWidget->GetVisibility() == ESlateVisibility::Visible)
	{
		SkillTreeWidget->SetVisibility(ESlateVisibility::Hidden);
		if (PlayerAudioComponent)
		{
			PlayerAudioComponent->PlayUISound(EBVUISoundEvent::SkillTreeClose);
		}
	}

	// Close Construction Menu
	if (ConstructionMenuWidget && ConstructionMenuWidget->GetVisibility() == ESlateVisibility::Visible)
	{
		ConstructionMenuWidget->SetVisibility(ESlateVisibility::Hidden);
		if (PlayerAudioComponent)
		{
			PlayerAudioComponent->PlayUISound(EBVUISoundEvent::ConstructionMenuClose);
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

void ABVPlayerController::ShowBuildingDetail(ABVBuildingBase* InBuilding)
{
	if (!InBuilding) return;
	ClearItemSelection();

	// 이전 선택 건물이 있고 새 선택과 다르다면, 링 해제
	if (ABVBuildingBase* Previous = DetailBuilding.Get())
	{
		if (Previous != InBuilding && Previous->Implements<UBVSelectableInterface>())
		{
			IBVSelectableInterface::Execute_SetSelected(Previous, false);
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
	if (InBuilding->Implements<UBVSelectableInterface>())
	{
		IBVSelectableInterface::Execute_SetSelected(InBuilding, true);
	}
}

void ABVPlayerController::HideBuildingDetail()
{
	ABVBuildingBase* Previous = DetailBuilding.Get();

	// 선택 해제 시 링 OFF.
	if (Previous)
	{
		if (Previous->Implements<UBVSelectableInterface>())
		{
			IBVSelectableInterface::Execute_SetSelected(Previous, false);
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

void ABVPlayerController::ShowCaptureAnnouncement(const FText& Message)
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
	if (UBVCaptureAnnouncementWidget* AnnounceW = Cast<UBVCaptureAnnouncementWidget>(CaptureAnnouncementWidget))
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
			if (UBVCaptureAnnouncementWidget* AnnounceW = Cast<UBVCaptureAnnouncementWidget>(CaptureAnnouncementWidget))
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

void ABVPlayerController::ShowUnitDetail(ABVUnitBase* InUnit)
{
	if (!InUnit) return;
	ClearItemSelection();

	// Legacy floating unit detail is no longer used; keep it hidden if an old instance exists.
	if (UnitDetailWidget)
	{
		if (UBVUnitDetailWidget* DetailW = Cast<UBVUnitDetailWidget>(UnitDetailWidget))
		{
			DetailW->SetFromUnit(nullptr);
		}
		UnitDetailWidget->SetVisibility(ESlateVisibility::Hidden);
	}

	DetailUnit = InUnit;
	ShowSelectionSummary(InUnit);

	// 선택된 유닛에 링 ON.
	if (InUnit->Implements<UBVSelectableInterface>())
	{
		IBVSelectableInterface::Execute_SetSelected(InUnit, true);
	}
}

void ABVPlayerController::HideUnitDetail()
{
	ABVUnitBase* Previous = DetailUnit.Get();
	if (Previous)
	{
		if (Previous->Implements<UBVSelectableInterface>())
		{
			IBVSelectableInterface::Execute_SetSelected(Previous, false);
		}
	}

	DetailUnit = nullptr;
	if (Previous)
	{
		ClearSelectionSummary(Previous);
	}

	if (UnitDetailWidget && UnitDetailWidget->GetVisibility() == ESlateVisibility::Visible)
	{
		if (UBVUnitDetailWidget* DetailW = Cast<UBVUnitDetailWidget>(UnitDetailWidget))
		{
			DetailW->SetFromUnit(nullptr);
		}
		UnitDetailWidget->SetVisibility(ESlateVisibility::Hidden);
	}
}

void ABVPlayerController::OpenShopUI(ABVNPCBase* TargetNPC)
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
		UBVShopWidget* MyShopWidget = Cast<UBVShopWidget>(ShopWidget);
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

void ABVPlayerController::CloseShopUI()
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

void ABVPlayerController::ShowGoldReward(int32 Amount, FVector WorldLocation)
{
	if (!GoldPopupWidgetClass) return;

	// Widget
	UUserWidget* NewWidget = CreateWidget<UUserWidget>(this, GoldPopupWidgetClass);
	if (NewWidget)
	{
		if (UBVGoldPopupWidget* GoldWidget = Cast<UBVGoldPopupWidget>(NewWidget))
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
