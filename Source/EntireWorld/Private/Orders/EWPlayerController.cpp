#include "EW/Orders/EWPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "EW/Hud/EWHUDShortcutBarWidget.h"
#include "EW/Hud/EWSelectionSummaryWidget.h"
#include "EW/City/EWBuildingData.h"
#include "EW/Camera/EWRTSCameraPawn.h"
#include "EW/City/EWCityBase.h"
#include "EW/Hero/EWItemActor.h"
#include "EW/Forces/EWUnitBase.h"
#include "EW/Contracts/EWCollision.h"
#include "InputMappingContext.h"
#include "EnhancedInputComponent.h"
#include "EW/Hero/EWHero.h"
#include "EW/City/EWBuildingBase.h"
#include "Components/BoxComponent.h"
#include "EW/Construction/EWBuildingConstructionComponent.h"
#include "EW/Feedback/EWPlayerAudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/ShapeComponent.h"
#include "Components/Widget.h"
#include "Components/WidgetComponent.h"
#include "EW/Contracts/EWCombatTargetInterface.h"
#include "EW/Contracts/EWSelectableInterface.h"
#include "EW/Contracts/EWUnitInterface.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "EW/CityUI/EWBuildingDetailWidget.h"
#include "EW/CityUI/EWCityDetailWidget.h"
#include "EW/Hud/EWMainHUDWidget.h"
#include "EW/Hud/EWUnitDetailWidget.h"
#include "EW/Hud/EWTimeOfDayWidget.h"

namespace
{
	constexpr int32 MainHUDZOrder = 100;
	constexpr int32 TimeOfDayWidgetZOrder = 150;
}

AEWPlayerController::AEWPlayerController()
{
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Default;
	PlayerAudioComponentClass = UEWPlayerAudioComponent::StaticClass();
	TimeOfDayWidgetClass = UEWTimeOfDayWidget::StaticClass();
	BuildingConstructionComponent = CreateDefaultSubobject<UEWBuildingConstructionComponent>(TEXT("BuildingConstructionComponent"));
}

void AEWPlayerController::BeginPlay()
{
	Super::BeginPlay();
	InitializePlayerAudioComponent();
	if (BuildingConstructionComponent)
	{
		BuildingConstructionComponent->Configure(BuildMappingContext, GhostActorClass, GhostMaterialBase, ConstructionGhostMaterialBase, ConstructionSiteClass);
	}

	// Setup Input Mapping Context
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		if (InputMappingContext)
		{
			Subsystem->AddMappingContext(InputMappingContext, 0);
		}
	}

	// Blue Team by default
	TeamID = FGenericTeamId(1);

	// Use Mouse Cursor
	// 마우스를 항상 뷰포트 안에 가둠 ? 엣지 스크롤 끊김 방지.
	// 개발 중 다른 모니터로 나가야 할 땐 Shift+F1로 수동 해제 가능.
	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
	SetInputMode(InputMode);

	// Camera Move + 시작부터 Hero가 선택된 상태로.
	HeroCharacter = Cast<AEWHero>(UGameplayStatics::GetActorOfClass(GetWorld(), AEWHero::StaticClass()));
	if (HeroCharacter)
	{
		OnSelectHeroPressed();
	}

	// Fog of War
	if (RT_Discovered)
	{
		UKismetRenderingLibrary::ClearRenderTarget2D(this, RT_Discovered, FLinearColor::Black);
	}

	// 0.15초마다 한 번씩(초당 약 6.6회) UpdateFogOfWar 실행.
	// 매 프레임 호출하면 K2_DrawMaterial * (Vision/Discovered 2 × 시야 제공자 수) 만큼의
	// GPU 호출 + 렌더 스레드 동기화가 일어나서 프레임 드랍의 주요 원인이 된다.
	UpdateFogOfWar(); // 첫 프레임이 0.15초 동안 안개 미적용 상태로 깜빡이지 않도록 즉시 1회
	GetWorldTimerManager().SetTimer(FogTimerHandle, this, &AEWPlayerController::UpdateFogOfWar, 0.15f, true);

	// Home city 캐시 ? 모든 레벨 액터의 BeginPlay가 끝난 다음 틱에 실행.
	GetWorldTimerManager().SetTimerForNextTick(this, &AEWPlayerController::CacheHomeCityIfNeeded);

	// <------------------ Widgets ------------------>
	// MainHUDWidget
	if (MainHUDWidgetClass)
	{
		MainHUDWidget = CreateWidget<UEWMainHUDWidget>(this, MainHUDWidgetClass);
		if (MainHUDWidget)
		{
			MainHUDWidget->AddToViewport(MainHUDZOrder);
			MainHUDWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);

			// 임베디드 상세 패널들은 처음엔 비표시. (Switcher가 있으면 빈 인덱스는 디자이너가 0번에 두는 가정.)
			if (MainHUDWidget->CityDetailPanel)
			{
				MainHUDWidget->CityDetailPanel->SetVisibility(ESlateVisibility::Collapsed);
			}
			if (MainHUDWidget->BuildingDetailPanel)
			{
				MainHUDWidget->BuildingDetailPanel->SetVisibility(ESlateVisibility::Collapsed);
			}
			if (MainHUDWidget->SelectionSummaryPanel)
			{
				MainHUDWidget->SelectionSummaryPanel->Clear();
			}
			if (MainHUDWidget->ShortcutBarWidget)
			{
				MainHUDWidget->ShortcutBarWidget->OnShortcutRequested.RemoveDynamic(this, &AEWPlayerController::HandleHUDShortcutRequested);
				MainHUDWidget->ShortcutBarWidget->OnShortcutRequested.AddDynamic(this, &AEWPlayerController::HandleHUDShortcutRequested);
			}
		}
	}

	if (TimeOfDayWidgetClass)
	{
		TimeOfDayWidget = CreateWidget<UEWTimeOfDayWidget>(this, TimeOfDayWidgetClass);
		if (TimeOfDayWidget)
		{
			TimeOfDayWidget->AddToViewport(TimeOfDayWidgetZOrder);
			TimeOfDayWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
	}

	if (SelectedHero.IsValid())
	{
		ShowSelectionSummary(SelectedHero.Get());
	}

}

void AEWPlayerController::InitializePlayerAudioComponent()
{
	if (PlayerAudioComponent)
	{
		return;
	}

	PlayerAudioComponent = FindComponentByClass<UEWPlayerAudioComponent>();
	if (PlayerAudioComponent || !PlayerAudioComponentClass)
	{
		return;
	}

	PlayerAudioComponent = NewObject<UEWPlayerAudioComponent>(this, PlayerAudioComponentClass, TEXT("PlayerAudioComponent"));
	if (PlayerAudioComponent)
	{
		PlayerAudioComponent->CreationMethod = EComponentCreationMethod::Instance;
		AddInstanceComponent(PlayerAudioComponent);
		PlayerAudioComponent->RegisterComponent();
		PlayerAudioComponent->StartAutoAudio();
	}
}

void AEWPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	// --- Box selection drag tracking ---
	if (bIsDragSelecting)
	{
		float MX = 0.f, MY = 0.f;
		if (GetMousePosition(MX, MY))
		{
			DragCurrentScreenPos = FVector2D(MX, MY);

			if (!bDragMovedBeyondThreshold)
			{
				if (FVector2D::Distance(DragCurrentScreenPos, DragStartScreenPos) > DragThresholdPixels)
				{
					bDragMovedBeyondThreshold = true;
				}
			}

			if (bDragMovedBeyondThreshold)
			{
				UpdateBoxHover();
			}
		}
	}

	// Construction Ghost
	if (IsConstructionModeActive())
	{
		UpdateGhostLocation();
		RestoreConstructionContextSelection();
	}

	// Hero-주도 건설 경로(현장 이동 후 착공)는 City-only 빌드로 전환되며 제거됨.

	// 마우스 호버 아웃라인(CustomDepth).
	// - 드래그 중에는 UpdateBoxHover가 박스 안 액터에 직접 SetHovered를 켜므로
	//   여기 단일 커서 호버 로직은 건너뛴다.
	if (!bIsDragSelecting)
	{
		FHitResult Hit;
		const bool bHit = GetHitResultUnderCursor(ECC_MouseHover, false, Hit);
		AActor* NewHitActor = bHit ? Hit.GetActor() : nullptr;

		if (NewHitActor != HoveredObject)
		{
			if (AActor* Prev = HoveredObject)
			{
				if (Prev->Implements<UEWSelectableInterface>())
				{
					IEWSelectableInterface::Execute_SetHovered(Prev, false);
				}
			}
			if (NewHitActor && NewHitActor->Implements<UEWSelectableInterface>())
			{
				IEWSelectableInterface::Execute_SetHovered(NewHitActor, true);
			}
			HoveredObject = NewHitActor;
		}
	}

	if (MainHUDWidget && MainHUDWidget->SelectionSummaryPanel &&
		MainHUDWidget->SelectionSummaryPanel->GetVisibility() == ESlateVisibility::Visible)
	{
		MainHUDWidget->SelectionSummaryPanel->RefreshLiveStats();
	}

	// 상세 패널이 열려 있을 때, 리스폰 프로그레스 갱신 + 건물 옆에 붙여 따라가기
	// (BuildingDetailWidget 또는 MainHUD의 CityDetailPanel 중 활성화된 쪽을 참조)
	if (ActiveDetailWidget && ActiveDetailWidget->GetVisibility() == ESlateVisibility::Visible)
	{
		if (AEWBuildingBase* DetailB = DetailBuilding.Get())
		{
			if (DetailB->bIsDestroyed)
			{
				HideBuildingDetail();
			}
			else
			{
				// 리스폰 프로그레스 갱신
				float Ratio = 0.f;
				if (DetailB->RespawnInterval > 0.f && DetailB->SpawnUnitClass)
				{
					Ratio = FMath::Fmod(DetailB->ElapsedTime, DetailB->RespawnInterval) / DetailB->RespawnInterval;
				}

				if (UEWBuildingDetailWidget* DetailW = Cast<UEWBuildingDetailWidget>(ActiveDetailWidget))
				{
					DetailW->SetRespawnProgress(Ratio);

					// 임베디드 모드(MainHUD->BuildingDetailPanel)면 위치 트래킹 불필요.
					const bool bIsEmbedded = (MainHUDWidget && DetailW == MainHUDWidget->BuildingDetailPanel);

					if (!bIsEmbedded)
					{
						// floating 패널: 건물 월드 위치 → 위젯 좌표 변환해 따라가기
						FVector2D WidgetPos;
						if (UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(
								this, DetailB->GetActorLocation(), WidgetPos, false))
						{
							const FVector2D PanelOffset(60.f, -30.f);
							DetailW->SetPositionInViewport(WidgetPos + PanelOffset, false);
							DetailW->SetVisibility(ESlateVisibility::Visible);
						}
						else
						{
							// 건물이 카메라 뒤/밖이면 숨김
							DetailW->SetVisibility(ESlateVisibility::Hidden);
						}
					}
				}
				else if (UEWCityDetailWidget* CityW = Cast<UEWCityDetailWidget>(ActiveDetailWidget))
				{
					// MainHUD에 임베디드 ? 위치 갱신 없이 리스폰만 갱신.
					CityW->SetRespawnProgress(Ratio);
				}
			}
		}
		else
		{
			HideBuildingDetail();
		}
	}

	// 유닛 상세 패널이 열려 있을 때: 라이브 스탯 갱신 + 유닛 옆에 붙여 따라가기
	if (UnitDetailWidget && UnitDetailWidget->GetVisibility() == ESlateVisibility::Visible)
	{
		if (AEWUnitBase* DetailU = DetailUnit.Get())
		{
			if (DetailU->IsUnitDead())
			{
				HideUnitDetail();
			}
			else
			{
				if (UEWUnitDetailWidget* DetailW = Cast<UEWUnitDetailWidget>(UnitDetailWidget))
				{
					DetailW->RefreshLiveStats();
				}

				FVector2D WidgetPos;
				if (UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(
						this, DetailU->GetActorLocation(), WidgetPos, false))
				{
					const FVector2D PanelOffset(60.f, -30.f);
					UnitDetailWidget->SetPositionInViewport(WidgetPos + PanelOffset, false);
					UnitDetailWidget->SetVisibility(ESlateVisibility::Visible);
				}
				else
				{
					UnitDetailWidget->SetVisibility(ESlateVisibility::Hidden);
				}
			}
		}
		else
		{
			HideUnitDetail();
		}
	}

	// Fog of war 는 BeginPlay에서 SetTimer(0.15s)로 주기 실행. 매 프레임 호출 안 함.
}

ETeamAttitude::Type AEWPlayerController::GetTeamAttitudeTowards(const AActor& Other) const
{
	const IGenericTeamAgentInterface* OtherTeamAgent = Cast<IGenericTeamAgentInterface>(&Other);
	if (!OtherTeamAgent) return ETeamAttitude::Neutral;

	FGenericTeamId MyTeamId = GetGenericTeamId();
	FGenericTeamId OtherTeamId = OtherTeamAgent->GetGenericTeamId();

	// 중립(EEWTeam::Neutral = 255)은 거점 점령을 위해 Hostile로 취급.
	// 같은 팀만 Friendly, 나머지(다른 팀 / 중립 / 미지정)는 모두 Hostile.
	return (MyTeamId == OtherTeamId) ? ETeamAttitude::Friendly : ETeamAttitude::Hostile;

}

// EW: DP-INPUT
void AEWPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

		if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent))
		{
			// [Camera Move]
			if (CameraPanAction)
			{
				EnhancedInputComponent->BindAction(CameraPanAction, ETriggerEvent::Triggered, this, &AEWPlayerController::OnCameraPan);
			}

			if (CameraCenterAction)
			{
				EnhancedInputComponent->BindAction(CameraCenterAction, ETriggerEvent::Started, this, &AEWPlayerController::OnCameraCenterPressed);
			}

			if (CameraZoomAction)
			{
				EnhancedInputComponent->BindAction(CameraZoomAction, ETriggerEvent::Triggered, this, &AEWPlayerController::OnCameraZoom);
			}

			// Space + 1: 마지막 전투 현장으로 점프 (팔로우 해제)
			if (FocusLastCombatAction)
			{
				EnhancedInputComponent->BindAction(FocusLastCombatAction, ETriggerEvent::Started, this, &AEWPlayerController::OnFocusLastCombatPressed);
			}

			// Hero 강제 선택 (Space 등)
			if (SelectHeroAction)
			{
				EnhancedInputComponent->BindAction(SelectHeroAction, ETriggerEvent::Started, this, &AEWPlayerController::OnSelectHeroPressed);
			}

			// 내 본진으로 카메라 Jump (1)
			if (FocusFirstCityAction)
			{
				EnhancedInputComponent->BindAction(FocusFirstCityAction, ETriggerEvent::Started, this, &AEWPlayerController::OnFocusFirstCityPressed);
			}

			// 최근 점령한 거점으로 카메라 Jump (2)
			if (FocusSecondCityAction)
			{
				EnhancedInputComponent->BindAction(FocusSecondCityAction, ETriggerEvent::Started, this, &AEWPlayerController::OnFocusSecondCityPressed);
			}


			// [Normal Mode]
			if (MoveAction)
			{
				// Right Click -> Move
				EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Started, this, &AEWPlayerController::MoveToLocation);
			}

			if (AttackMoveAction)
			{
				EnhancedInputComponent->BindAction(AttackMoveAction, ETriggerEvent::Started, this, &AEWPlayerController::OnAttackMovePressed);
			}

			if (StopCommandAction)
			{
				EnhancedInputComponent->BindAction(StopCommandAction, ETriggerEvent::Started, this, &AEWPlayerController::OnStopCommandPressed);
			}

			if (SelectAction)
			{
				// Left Click Pressed -> 드래그 시작 기록 (단일선택은 Released에서 판정)
				EnhancedInputComponent->BindAction(SelectAction, ETriggerEvent::Started, this, &AEWPlayerController::OnSelectPressed);
				EnhancedInputComponent->BindAction(SelectAction, ETriggerEvent::Completed, this, &AEWPlayerController::OnSelectReleased);
				EnhancedInputComponent->BindAction(SelectAction, ETriggerEvent::Canceled, this, &AEWPlayerController::OnSelectReleased);
			}

			// [Build Mode]
			if (BuildAction)
			{
				// B -> Enter to Build Mode
				EnhancedInputComponent->BindAction(BuildAction, ETriggerEvent::Started, this, &AEWPlayerController::OnBuildKeyPressed);
			}

			if (BuildClickAction)
			{
				// Left Click in Build Mode -> Confirm the construction
				EnhancedInputComponent->BindAction(BuildClickAction, ETriggerEvent::Started, this, &AEWPlayerController::OnBuildClick);
			}

			// R: 선택된 Player 도시의 랠리포인트를 다음 클릭 위치로 지정.
			// Inventory Widget
			if (InventoryAction)
			{
				EnhancedInputComponent->BindAction(InventoryAction, ETriggerEvent::Started, this, &AEWPlayerController::ToggleInventoryUI);
			}

			// ESC: Widget Close
			if (CloseUIAction)
			{
				EnhancedInputComponent->BindAction(CloseUIAction, ETriggerEvent::Started, this, &AEWPlayerController::CloseCurrentUI);
			}

			// Tab: Toggle all overhead widgets (units + buildings)
			if (ToggleOverheadWidgetsAction)
			{
				EnhancedInputComponent->BindAction(ToggleOverheadWidgetsAction, ETriggerEvent::Started, this, &AEWPlayerController::ToggleOverheadWidgets);
			}
		}
}

void AEWPlayerController::PlayAnnouncerVoice(EEWAnnouncerEvent EventType)
{
	if (PlayerAudioComponent)
	{
		PlayerAudioComponent->PlayAnnouncerVoice(EventType);
	}
}

void AEWPlayerController::PlayRandomItemPickupSound()
{
	if (PlayerAudioComponent)
	{
		PlayerAudioComponent->PlayRandomItemPickupSound();
	}
}

void AEWPlayerController::PlayCityDiscoveredSound()
{
	if (PlayerAudioComponent)
	{
		PlayerAudioComponent->PlayCityDiscoveredSound();
	}
}
