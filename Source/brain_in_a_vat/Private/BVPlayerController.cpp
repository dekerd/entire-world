// Fill out your copyright notice in the Description page of Project Settings.


#include "BVPlayerController.h"

#include "BVRTSCameraPawn.h"
#include "EngineUtils.h"
#include "Characters/BVUnitBase.h"
#include "Collision/BVCollision.h"
#include "InputMappingContext.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "BVHero.h"
#include "Buildings/BVBuildingBase.h"
#include "Buildings/BVBuildingGhost.h"
#include "Characters/BVNPCBase.h"
#include "Components/BoxComponent.h"
#include "Components/BVBuildingConstructionComponent.h"
#include "Components/BVPlayerAudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/ShapeComponent.h"
#include "Components/Widget.h"
#include "Components/WidgetComponent.h"
#include "Data/BVBuildingData.h"
#include "Engine/Canvas.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Interface/BVCombatTargetInterface.h"
#include "Interface/BVSelectableInterface.h"
#include "Interface/BVUnitInterface.h"
#include "Item/BVItemActor.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "NavigationSystem.h"
#include "Buildings/BVCityBase.h"
#include "Buildings/BVConstructionSite.h"
#include "Widget/BVBuildingDetailWidget.h"
#include "Widget/BVCaptureAnnouncementWidget.h"
#include "Widget/BVCityDetailWidget.h"
#include "Widget/BVHUDShortcutBarWidget.h"
#include "Widget/BVMainHUDWidget.h"
#include "Widget/BVSelectionSummaryWidget.h"
#include "Data/BVCityData.h"
#include "Widget/BVConstructionMenuWidget.h"
#include "Widget/BVUnitDetailWidget.h"
#include "Widget/BVGoldPopupWidget.h"
#include "Widget/BVInventoryWidget.h"
#include "Widget/BVMinimapWidget.h"
#include "Widget/BVShopWidget.h"
#include "Widget/BVTimeOfDayWidget.h"
#include "Components/WidgetSwitcher.h"

namespace
{
	constexpr int32 MainHUDZOrder = 100;
	constexpr int32 TimeOfDayWidgetZOrder = 150;
	constexpr int32 StandaloneUIZOrder = 50;
	constexpr int32 AnnouncementZOrder = 200;
}

ABVPlayerController::ABVPlayerController()
{
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Default;
	PlayerAudioComponentClass = UBVPlayerAudioComponent::StaticClass();
	TimeOfDayWidgetClass = UBVTimeOfDayWidget::StaticClass();
	BuildingConstructionComponent = CreateDefaultSubobject<UBVBuildingConstructionComponent>(TEXT("BuildingConstructionComponent"));
}

void ABVPlayerController::BeginPlay()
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
	HeroCharacter = Cast<ABVHero>(UGameplayStatics::GetActorOfClass(GetWorld(), ABVHero::StaticClass()));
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
	GetWorldTimerManager().SetTimer(FogTimerHandle, this, &ABVPlayerController::UpdateFogOfWar, 0.15f, true);

	// Home city 캐시 ? 모든 레벨 액터의 BeginPlay가 끝난 다음 틱에 실행.
	GetWorldTimerManager().SetTimerForNextTick(this, &ABVPlayerController::CacheHomeCityIfNeeded);
	
	// <------------------ Widgets ------------------>
	// MainHUDWidget
	if (MainHUDWidgetClass)
	{
		MainHUDWidget = CreateWidget<UBVMainHUDWidget>(this, MainHUDWidgetClass);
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
				MainHUDWidget->ShortcutBarWidget->OnShortcutRequested.RemoveDynamic(this, &ABVPlayerController::HandleHUDShortcutRequested);
				MainHUDWidget->ShortcutBarWidget->OnShortcutRequested.AddDynamic(this, &ABVPlayerController::HandleHUDShortcutRequested);
			}
		}
	}

	if (TimeOfDayWidgetClass)
	{
		TimeOfDayWidget = CreateWidget<UBVTimeOfDayWidget>(this, TimeOfDayWidgetClass);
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

void ABVPlayerController::InitializePlayerAudioComponent()
{
	if (PlayerAudioComponent)
	{
		return;
	}

	PlayerAudioComponent = FindComponentByClass<UBVPlayerAudioComponent>();
	if (PlayerAudioComponent || !PlayerAudioComponentClass)
	{
		return;
	}

	PlayerAudioComponent = NewObject<UBVPlayerAudioComponent>(this, PlayerAudioComponentClass, TEXT("PlayerAudioComponent"));
	if (PlayerAudioComponent)
	{
		PlayerAudioComponent->CreationMethod = EComponentCreationMethod::Instance;
		AddInstanceComponent(PlayerAudioComponent);
		PlayerAudioComponent->RegisterComponent();
		PlayerAudioComponent->StartAutoAudio();
	}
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

void ABVPlayerController::PlayerTick(float DeltaTime)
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
				if (Prev->Implements<UBVSelectableInterface>())
				{
					IBVSelectableInterface::Execute_SetHovered(Prev, false);
				}
			}
			if (NewHitActor && NewHitActor->Implements<UBVSelectableInterface>())
			{
				IBVSelectableInterface::Execute_SetHovered(NewHitActor, true);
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
		if (ABVBuildingBase* DetailB = DetailBuilding.Get())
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

				if (UBVBuildingDetailWidget* DetailW = Cast<UBVBuildingDetailWidget>(ActiveDetailWidget))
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
				else if (UBVCityDetailWidget* CityW = Cast<UBVCityDetailWidget>(ActiveDetailWidget))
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
		if (ABVUnitBase* DetailU = DetailUnit.Get())
		{
			if (DetailU->bIsDead)
			{
				HideUnitDetail();
			}
			else
			{
				if (UBVUnitDetailWidget* DetailW = Cast<UBVUnitDetailWidget>(UnitDetailWidget))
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

ETeamAttitude::Type ABVPlayerController::GetTeamAttitudeTowards(const AActor& Other) const
{
	const IGenericTeamAgentInterface* OtherTeamAgent = Cast<IGenericTeamAgentInterface>(&Other);
	if (!OtherTeamAgent) return ETeamAttitude::Neutral;

	FGenericTeamId MyTeamId = GetGenericTeamId();
	FGenericTeamId OtherTeamId = OtherTeamAgent->GetGenericTeamId();

	// 중립(EBVTeam::Neutral = 255)은 거점 점령을 위해 Hostile로 취급.
	// 같은 팀만 Friendly, 나머지(다른 팀 / 중립 / 미지정)는 모두 Hostile.
	return (MyTeamId == OtherTeamId) ? ETeamAttitude::Friendly : ETeamAttitude::Hostile;

}

void ABVPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

		if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent))
		{
			// [Camera Move]
			if (CameraPanAction)
			{
				EnhancedInputComponent->BindAction(CameraPanAction, ETriggerEvent::Triggered, this, &ABVPlayerController::OnCameraPan);
			}

			if (CameraCenterAction)
			{
				EnhancedInputComponent->BindAction(CameraCenterAction, ETriggerEvent::Started, this, &ABVPlayerController::OnCameraCenterPressed);
			}

			if (CameraZoomAction)
			{
				EnhancedInputComponent->BindAction(CameraZoomAction, ETriggerEvent::Triggered, this, &ABVPlayerController::OnCameraZoom);
			}

			// Space + 1: 마지막 전투 현장으로 점프 (팔로우 해제)
			if (FocusLastCombatAction)
			{
				EnhancedInputComponent->BindAction(FocusLastCombatAction, ETriggerEvent::Started, this, &ABVPlayerController::OnFocusLastCombatPressed);
			}

			// Hero 강제 선택 (Space 등)
			if (SelectHeroAction)
			{
				EnhancedInputComponent->BindAction(SelectHeroAction, ETriggerEvent::Started, this, &ABVPlayerController::OnSelectHeroPressed);
			}

			// 내 본진으로 카메라 Jump (1)
			if (FocusFirstCityAction)
			{
				EnhancedInputComponent->BindAction(FocusFirstCityAction, ETriggerEvent::Started, this, &ABVPlayerController::OnFocusFirstCityPressed);
			}

			// 최근 점령한 거점으로 카메라 Jump (2)
			if (FocusSecondCityAction)
			{
				EnhancedInputComponent->BindAction(FocusSecondCityAction, ETriggerEvent::Started, this, &ABVPlayerController::OnFocusSecondCityPressed);
			}


			// [Normal Mode]
			if (MoveAction)
			{
				// Right Click -> Move
				EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Started, this, &ABVPlayerController::MoveToLocation);
			}

			if (AttackMoveAction)
			{
				EnhancedInputComponent->BindAction(AttackMoveAction, ETriggerEvent::Started, this, &ABVPlayerController::OnAttackMovePressed);
			}

			if (StopCommandAction)
			{
				EnhancedInputComponent->BindAction(StopCommandAction, ETriggerEvent::Started, this, &ABVPlayerController::OnStopCommandPressed);
			}

			if (SelectAction)
			{
				// Left Click Pressed -> 드래그 시작 기록 (단일선택은 Released에서 판정)
				EnhancedInputComponent->BindAction(SelectAction, ETriggerEvent::Started, this, &ABVPlayerController::OnSelectPressed);
				EnhancedInputComponent->BindAction(SelectAction, ETriggerEvent::Completed, this, &ABVPlayerController::OnSelectReleased);
				EnhancedInputComponent->BindAction(SelectAction, ETriggerEvent::Canceled, this, &ABVPlayerController::OnSelectReleased);
			}

			// [Build Mode]
			if (BuildAction)
			{
				// B -> Enter to Build Mode
				EnhancedInputComponent->BindAction(BuildAction, ETriggerEvent::Started, this, &ABVPlayerController::OnBuildKeyPressed);
			}
			
			if (BuildClickAction)
			{
				// Left Click in Build Mode -> Confirm the construction
				EnhancedInputComponent->BindAction(BuildClickAction, ETriggerEvent::Started, this, &ABVPlayerController::OnBuildClick);
			}

			// R: 선택된 Player 도시의 랠리포인트를 다음 클릭 위치로 지정.
			// Inventory Widget
			if (InventoryAction)
			{
				EnhancedInputComponent->BindAction(InventoryAction, ETriggerEvent::Started, this, &ABVPlayerController::ToggleInventoryUI);
			}

			// ESC: Widget Close
			if (CloseUIAction)
			{
				EnhancedInputComponent->BindAction(CloseUIAction, ETriggerEvent::Started, this, &ABVPlayerController::CloseCurrentUI);
			}

			// Tab: Toggle all overhead widgets (units + buildings)
			if (ToggleOverheadWidgetsAction)
			{
				EnhancedInputComponent->BindAction(ToggleOverheadWidgetsAction, ETriggerEvent::Started, this, &ABVPlayerController::ToggleOverheadWidgets);
			}
		}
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

void ABVPlayerController::MoveToLocation(const FInputActionValue& Value)
{
	bPendingAttackMoveCommand = false;

	if (IsConstructionModeActive())
	{
		// 건설 위치 지정 중 우클릭은 ghost 배치 취소만 수행한다.
		// 거점 선택/하단 요약은 유지해야 곧바로 다시 건설 메뉴를 열 수 있다.
		ExitConstructionMode();
		return;
	}

	// 우클릭 = 상세 패널 닫기. 단, 이동 명령을 받을 대상(유닛/히어로)이 있으면
	// 유닛 선택/링을 보존해야 하므로 HideUnitDetail은 건너뛴다.
	// (HideUnitDetail은 DetailUnit에 SetSelected(false)를 걸어 링까지 끄기 때문)
	HideBuildingDetail();
	const bool bHasMovableSelection = (SelectedUnits.Num() > 0) || SelectedHero.IsValid();
	if (!bHasMovableSelection)
	{
		HideUnitDetail();
	}

	// Hero 이동은 Hero가 '선택된' 상태일 때만 수행. Hero가 있으면 우선 처리 후 종료.
	ABVHero* MoveHero = SelectedHero.Get();
	if (MoveHero)
	{
		FHitResult Hit;
		if (GetHitResultUnderCursor(ECC_Visibility, false, Hit))
		{
			FVector DestLocation = Hit.ImpactPoint;
			if (!ResolveMoveCommandDestination(Hit.ImpactPoint, MoveHero->GetActorLocation(), DestLocation))
			{
				return;
			}

			if (IBVUnitInterface* HeroUnit = Cast<IBVUnitInterface>(MoveHero))
			{
				HeroUnit->IssueUnitMoveCommand(DestLocation);
			}
		}
		return;
	}

	// Hero 없고 드래그/클릭으로 선택된 유닛이 있으면 → 멀티 유닛 이동 명령.
	// 각 유닛에게 SetRallyDestination으로 클릭 지점을 지시. 도시 Dispatch 컨텍스트는 해제
	// (수동 이동이 이전 자동 출격 흐름을 오버라이드한다는 규약).
	if (SelectedUnits.Num() == 0) return;

	FHitResult UnitHit;
	if (!GetHitResultUnderCursor(ECC_Visibility, false, UnitHit)) return;

	FVector UnitSourceCenter = FVector::ZeroVector;
	int32 ValidUnitCount = 0;
	for (const TWeakObjectPtr<ABVUnitBase>& Weak : SelectedUnits)
	{
		ABVUnitBase* U = Weak.Get();
		if (!U)
		{
			continue;
		}

		if (IBVUnitInterface* UnitCommand = Cast<IBVUnitInterface>(U))
		{
			if (!UnitCommand->IsUnitDead())
			{
				UnitSourceCenter += U->GetActorLocation();
				++ValidUnitCount;
			}
		}
	}

	if (ValidUnitCount <= 0)
	{
		return;
	}

	UnitSourceCenter /= static_cast<float>(ValidUnitCount);

	FVector UnitDest = UnitHit.ImpactPoint;
	if (!ResolveMoveCommandDestination(UnitHit.ImpactPoint, UnitSourceCenter, UnitDest))
	{
		return;
	}

	for (const TWeakObjectPtr<ABVUnitBase>& Weak : SelectedUnits)
	{
		ABVUnitBase* U = Weak.Get();
		if (!U) continue;

		if (IBVUnitInterface* UnitCommand = Cast<IBVUnitInterface>(U))
		{
			if (!UnitCommand->IsUnitDead())
			{
				UnitCommand->IssueUnitMoveCommand(UnitDest);
			}
		}
	}
}

bool ABVPlayerController::ResolveMoveCommandDestination(const FVector& RequestedDestination, const FVector& SourceLocation, FVector& OutDestination) const
{
	OutDestination = RequestedDestination;

	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	if (!NavSystem)
	{
		return true;
	}

	FNavLocation ProjectedLocation;
	if (NavSystem->ProjectPointToNavigation(RequestedDestination, ProjectedLocation, MoveCommandNavProjectionExtent))
	{
		OutDestination = ProjectedLocation.Location;
		return true;
	}

	constexpr int32 BacktrackSteps = 12;
	for (int32 Step = 1; Step <= BacktrackSteps; ++Step)
	{
		const float Alpha = static_cast<float>(Step) / static_cast<float>(BacktrackSteps);
		const FVector Candidate = FMath::Lerp(RequestedDestination, SourceLocation, Alpha);
		if (NavSystem->ProjectPointToNavigation(Candidate, ProjectedLocation, MoveCommandNavProjectionExtent))
		{
			OutDestination = ProjectedLocation.Location;
			return true;
		}
	}

	return false;
}

void ABVPlayerController::OnAttackMovePressed()
{
	if (SelectedUnits.Num() == 0 && !SelectedHero.IsValid())
	{
		bPendingAttackMoveCommand = false;
		return;
	}

	bPendingAttackMoveCommand = true;
}

void ABVPlayerController::OnStopCommandPressed()
{
	bPendingAttackMoveCommand = false;

	for (const TWeakObjectPtr<ABVUnitBase>& Weak : SelectedUnits)
	{
		if (ABVUnitBase* Unit = Weak.Get())
		{
			if (IBVUnitInterface* UnitCommand = Cast<IBVUnitInterface>(Unit))
			{
				if (!UnitCommand->IsUnitDead())
				{
					UnitCommand->StopUnitCommand();
				}
			}
		}
	}

	if (ABVHero* Hero = SelectedHero.Get())
	{
		if (IBVUnitInterface* HeroUnit = Cast<IBVUnitInterface>(Hero))
		{
			HeroUnit->StopUnitCommand();
		}
	}
}

void ABVPlayerController::IssueAttackMoveCommandUnderCursor()
{
	FHitResult Hit;
	if (!GetHitResultUnderCursor(ECC_Visibility, false, Hit))
	{
		return;
	}

	FVector SourceCenter = FVector::ZeroVector;
	int32 SourceCount = 0;
	for (const TWeakObjectPtr<ABVUnitBase>& Weak : SelectedUnits)
	{
		if (ABVUnitBase* Unit = Weak.Get())
		{
			if (IBVUnitInterface* UnitCommand = Cast<IBVUnitInterface>(Unit))
			{
				if (!UnitCommand->IsUnitDead())
				{
					SourceCenter += Unit->GetActorLocation();
					++SourceCount;
				}
			}
		}
	}
	if (ABVHero* Hero = SelectedHero.Get())
	{
		if (IBVUnitInterface* HeroUnit = Cast<IBVUnitInterface>(Hero))
		{
			if (!HeroUnit->IsUnitDead())
			{
				SourceCenter += Hero->GetActorLocation();
				++SourceCount;
			}
		}
	}

	if (SourceCount <= 0)
	{
		return;
	}

	SourceCenter /= static_cast<float>(SourceCount);

	FVector Destination = Hit.ImpactPoint;
	if (!ResolveMoveCommandDestination(Hit.ImpactPoint, SourceCenter, Destination))
	{
		return;
	}

	for (const TWeakObjectPtr<ABVUnitBase>& Weak : SelectedUnits)
	{
		if (ABVUnitBase* Unit = Weak.Get())
		{
			if (IBVUnitInterface* UnitCommand = Cast<IBVUnitInterface>(Unit))
			{
				if (!UnitCommand->IsUnitDead())
				{
					UnitCommand->IssueUnitAttackMoveCommand(Destination);
				}
			}
		}
	}

	if (ABVHero* Hero = SelectedHero.Get())
	{
		if (IBVUnitInterface* HeroUnit = Cast<IBVUnitInterface>(Hero))
		{
			if (!HeroUnit->IsUnitDead())
			{
				HeroUnit->IssueUnitAttackMoveCommand(Destination);
			}
		}
	}
}

void ABVPlayerController::SelectObject()
{
	FHitResult Hit;

	if (GetHitResultUnderCursor(ECC_Visibility, false, Hit))
	{
		AActor* HitActor = Hit.GetActor();
		SelectedActor = HitActor;
		OnSelectionChanged.Broadcast(SelectedActor);

		// 단일 클릭은 항상 기존 멀티 유닛 선택을 해제 (Toggle은 아래 Unit 분기에서 별도 처리).
		ClearUnitMultiSelection();

		if (SelectedActor)
		{
			ABVNPCBase* ClickedNPC = Cast<ABVNPCBase>(SelectedActor);
			if (ClickedNPC)
			{
				ABVHero* MyCharacter = HeroCharacter;
				if (MyCharacter)
				{
					float Distance = FVector::Dist(MyCharacter->GetActorLocation(), ClickedNPC->GetActorLocation());
					float InteractableDistance = 300.0f;

					if (Distance <= InteractableDistance)
					{
						ClickedNPC->Interact(MyCharacter);
					}
				}
			}

			// Hero(플레이어 캐릭터) 클릭: 선택 상태로 전환해 아래에 HoverRing 유지.
			if (ABVHero* ClickedHero = Cast<ABVHero>(SelectedActor))
			{
				HideBuildingDetail();
				HideUnitDetail();
				SetHeroSelected(ClickedHero);
			}
			// 건물 클릭: 첫 클릭은 패널 열기/전환, 같은 건물 재클릭은 카메라 점프.
			// (닫기는 우클릭 전담.)
			else if (ABVBuildingBase* ClickedBuilding = Cast<ABVBuildingBase>(SelectedActor))
			{
				ClearHeroSelection();
				HideUnitDetail();

				if (DetailBuilding.Get() == ClickedBuilding)
				{
					// 이미 선택된 건물이면 선택은 유지하고 카메라만 그 건물로 점프.
					ShowBuildingDetail(ClickedBuilding);
					LockCameraToActor(ClickedBuilding);
				}
				else
				{
					// 처음 열거나 다른 건물로 전환.
					ShowBuildingDetail(ClickedBuilding);
					LockCameraToActor(ClickedBuilding);
				}
			}
			// 유닛 클릭 시 상세 패널 토글
			else if (ABVUnitBase* ClickedUnit = Cast<ABVUnitBase>(SelectedActor))
			{
				ClearHeroSelection();
				HideBuildingDetail();
				if (DetailUnit.Get() == ClickedUnit)
				{
					// 이미 선택된 유닛이면 선택은 유지하고 카메라만 그 유닛으로 점프.
					ShowUnitDetail(ClickedUnit);
					SelectedUnits.AddUnique(ClickedUnit);
					LockCameraToActor(ClickedUnit);
				}
				else
				{
					ShowUnitDetail(ClickedUnit);
					// SelectedUnits를 "현재 선택 유닛 집합"으로 일관되게 유지 ? 단일도 1개 원소로.
					SelectedUnits.AddUnique(ClickedUnit);
					LockCameraToActor(ClickedUnit);
				}
			}
			else if (ABVItemActor* ClickedItem = Cast<ABVItemActor>(SelectedActor))
			{
				const bool bWasAlreadySelected = SelectedItem.Get() == ClickedItem;
				ClearHeroSelection();
				HideBuildingDetail();
				HideUnitDetail();
				SetItemSelected(ClickedItem);
				ClearCameraLock();
				if (bWasAlreadySelected)
				{
					if (ABVRTSCameraPawn* CamPawn = Cast<ABVRTSCameraPawn>(GetPawn()))
					{
						CamPawn->JumpToLocation(ClickedItem->GetActorLocation());
					}
				}
			}
			else
			{
				ClearHeroSelection();
				HideBuildingDetail();
				HideUnitDetail();
				ClearItemSelection();
				ClearSelectionSummary();
				ClearCameraLock();
			}
		}
		else
		{
			// 빈 공간 클릭 -> 선택/상세 패널 모두 해제
			ClearHeroSelection();
			HideBuildingDetail();
			HideUnitDetail();
			ClearItemSelection();
			ClearSelectionSummary();
			ClearCameraLock();
		}
	}
}

void ABVPlayerController::SetHeroSelected(ABVHero* Hero)
{
	ClearItemSelection();

	if (ABVHero* Prev = SelectedHero.Get())
	{
		if (Prev != Hero && Prev->Implements<UBVSelectableInterface>())
		{
			IBVSelectableInterface::Execute_SetSelected(Prev, false);
		}
	}

	SelectedHero = Hero;

	if (Hero && Hero->Implements<UBVSelectableInterface>())
	{
		IBVSelectableInterface::Execute_SetSelected(Hero, true);
	}

	if (Hero)
	{
		ShowSelectionSummary(Hero);
		LockCameraToActor(Hero);
	}
}

void ABVPlayerController::ClearHeroSelection()
{
	ABVHero* Prev = SelectedHero.Get();
	if (Prev)
	{
		if (Prev->Implements<UBVSelectableInterface>())
		{
			IBVSelectableInterface::Execute_SetSelected(Prev, false);
		}
	}
	SelectedHero = nullptr;
	ClearSelectionSummary(Prev);
}

void ABVPlayerController::SetItemSelected(ABVItemActor* Item)
{
	if (ABVItemActor* Prev = SelectedItem.Get())
	{
		if (Prev != Item && Prev->Implements<UBVSelectableInterface>())
		{
			IBVSelectableInterface::Execute_SetSelected(Prev, false);
		}
	}

	SelectedItem = Item;

	if (Item)
	{
		if (Item->Implements<UBVSelectableInterface>())
		{
			IBVSelectableInterface::Execute_SetSelected(Item, true);
		}
		ShowSelectionSummary(Item);
	}
}

void ABVPlayerController::ClearItemSelection()
{
	ABVItemActor* Prev = SelectedItem.Get();
	if (Prev)
	{
		if (Prev->Implements<UBVSelectableInterface>())
		{
			IBVSelectableInterface::Execute_SetSelected(Prev, false);
		}
	}

	SelectedItem = nullptr;
	if (Prev)
	{
		ClearSelectionSummary(Prev);
	}
}

void ABVPlayerController::ClearUnitMultiSelection()
{
	for (const TWeakObjectPtr<ABVUnitBase>& Weak : SelectedUnits)
	{
		ABVUnitBase* U = Weak.Get();
		if (!U) continue;

		// DetailUnit과 겹치는 경우엔 HideUnitDetail이 나중에 또 끌 수 있지만 무해 (idempotent).
		if (U->Implements<UBVSelectableInterface>())
		{
			IBVSelectableInterface::Execute_SetSelected(U, false);
		}
	}
	SelectedUnits.Empty();
}

void ABVPlayerController::OnBuildKeyPressed()
{
	if (IsConstructionModeActive())
	{
		ExitConstructionMode();
		return;
	}

	// 건설메뉴가 이미 열려 있으면 B를 다시 누를 때 곧장 닫는다.
	if (ConstructionMenuWidget && ConstructionMenuWidget->GetVisibility() == ESlateVisibility::Visible)
	{
		ToggleConstructionMenuUI(nullptr);
		return;
	}

	// City-only 빌드: 현재 선택된 건물이 거점일 때만 B키가 먹힌다.
	// 도시가 아닌 상태에서는 B키 무시 (Hero 주도 글로벌 빌드 경로는 제거됨).
	ABVCityBase* ContextCity = Cast<ABVCityBase>(DetailBuilding.Get());

	if (!ContextCity)
	{
		return;
	}

	// 적군/중립 거점은 패널은 보여도 빌드 액션은 막는다 (정보 열람만 허용).
	if (ContextCity->TeamType != static_cast<EBVTeam>(GetGenericTeamId().GetId()))
	{
		return;
	}

	ToggleConstructionMenuUI(ContextCity);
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

void ABVPlayerController::OnBuildClick()
{
	if (!BuildingConstructionComponent)
	{
		return;
	}

	ABVConstructionSite* ConstructionSite = nullptr;
	ABVCityBase* CityToReSelect = nullptr;
	if (!BuildingConstructionComponent->ConfirmBuild(this, ConstructionSite, CityToReSelect))
	{
		return;
	}

	PlayAnnouncerVoice(EBVAnnouncerEvent::ConstructionStarted);

	// 착공 후 거점 선택(Detail 패널 + hover ring)을 유지.
	if (CityToReSelect)
	{
		ShowBuildingDetail(CityToReSelect);
		LockCameraToActor(CityToReSelect);
	}
}

bool ABVPlayerController::IsConstructionModeActive() const
{
	return BuildingConstructionComponent && BuildingConstructionComponent->IsConstructionMode();
}

void ABVPlayerController::OnCameraZoom(const FInputActionValue& Value)
{
	if (ABVRTSCameraPawn* CamPawn = Cast<ABVRTSCameraPawn>(GetPawn()))
	{
		// 휠 스크롤 값(float)을 넘겨줍니다.
		CamPawn->ZoomCamera(Value.Get<float>());
	}
}

void ABVPlayerController::OnCameraPan(const FInputActionValue& Value)
{
	AActor* LockTarget = GetCameraCenterTargetFromSelection();
	const bool bIsFallbackHero = LockTarget == HeroCharacter && !SelectedHero.IsValid();
	const bool bIsItemSelection = LockTarget && LockTarget == SelectedItem.Get();
	if (LockTarget && !bIsFallbackHero && !bIsItemSelection)
	{
		return;
	}

	if (ABVRTSCameraPawn* CamPawn = Cast<ABVRTSCameraPawn>(GetPawn()))
	{
		CamPawn->MoveCamera(Value.Get<FVector2D>());
	}
}

void ABVPlayerController::OnCameraCenterPressed()
{
	if (ABVRTSCameraPawn* CamPawn = Cast<ABVRTSCameraPawn>(GetPawn()))
	{
		AActor* Target = GetCameraCenterTargetFromSelection();
		if (!Target)
		{
			return;
		}

		CamPawn->ResetZoomToDefault(/*bInstant=*/true);
		CamPawn->CenterOnActor(Target);
	}
}

void ABVPlayerController::LockCameraToActor(AActor* TargetActor)
{
	if (!IsValid(TargetActor))
	{
		return;
	}

	if (ABVRTSCameraPawn* CamPawn = Cast<ABVRTSCameraPawn>(GetPawn()))
	{
		CamPawn->CenterOnActor(TargetActor);
	}
}

void ABVPlayerController::LockCameraToCurrentSelection()
{
	AActor* Target = GetCameraCenterTargetFromSelection();
	if (!Target || Target == HeroCharacter)
	{
		return;
	}

	LockCameraToActor(Target);
}

void ABVPlayerController::ClearCameraLock()
{
	if (ABVRTSCameraPawn* CamPawn = Cast<ABVRTSCameraPawn>(GetPawn()))
	{
		CamPawn->ClearFollowTarget();
	}
}

void ABVPlayerController::OnFocusLastCombatPressed()
{
	if (!bHasLastCombatLocation)
	{
		return;
	}

	ABVRTSCameraPawn* CamPawn = Cast<ABVRTSCameraPawn>(GetPawn());
	if (!CamPawn)
	{
		return;
	}

	CamPawn->JumpToLocation(LastCombatLocation);
}

void ABVPlayerController::OnSelectHeroPressed()
{
	OnCameraCenterPressed();
}

AActor* ABVPlayerController::GetCameraCenterTargetFromSelection() const
{
	TArray<ABVUnitBase*> ValidUnits;
	ValidUnits.Reserve(SelectedUnits.Num());

	FVector UnitCenter = FVector::ZeroVector;
	for (const TWeakObjectPtr<ABVUnitBase>& WeakUnit : SelectedUnits)
	{
		ABVUnitBase* Unit = WeakUnit.Get();
		if (!IsValid(Unit) || Unit->bIsDead)
		{
			continue;
		}

		ValidUnits.Add(Unit);
		UnitCenter += Unit->GetActorLocation();
	}

	if (ValidUnits.Num() == 1)
	{
		return ValidUnits[0];
	}

	if (ValidUnits.Num() > 1)
	{
		UnitCenter /= static_cast<float>(ValidUnits.Num());

		ABVUnitBase* CenterUnit = ValidUnits[0];
		float BestDistSq = FVector::DistSquared2D(CenterUnit->GetActorLocation(), UnitCenter);
		for (ABVUnitBase* Unit : ValidUnits)
		{
			const float DistSq = FVector::DistSquared2D(Unit->GetActorLocation(), UnitCenter);
			if (DistSq < BestDistSq)
			{
				BestDistSq = DistSq;
				CenterUnit = Unit;
			}
		}
		return CenterUnit;
	}

	if (ABVBuildingBase* Building = DetailBuilding.Get())
	{
		if (IsValid(Building) && !Building->bIsDestroyed)
		{
			return Building;
		}
	}

	if (ABVHero* Hero = SelectedHero.Get())
	{
		if (IsValid(Hero))
		{
			return Hero;
		}
	}

	if (ABVUnitBase* Unit = DetailUnit.Get())
	{
		if (IsValid(Unit) && !Unit->bIsDead)
		{
			return Unit;
		}
	}

	if (ABVItemActor* Item = SelectedItem.Get())
	{
		if (IsValid(Item))
		{
			return Item;
		}
	}

	return HeroCharacter;
}

void ABVPlayerController::OnFocusFirstCityPressed()
{
	// Slot 1 = HomeCity(시작 시점 본진). 새로 점령한 도시가 슬롯 1을 빼앗지 않도록 고정.
	CacheHomeCityIfNeeded();

	ABVCityBase* TargetCity = HomeCity.Get();
	// HomeCity가 적에게 넘어갔거나 유효하지 않으면, 내 팀 소유 거점 중 첫 번째로 폴백.
	if (!TargetCity || TargetCity->GetGenericTeamId() != GetGenericTeamId())
	{
		const FGenericTeamId MyTeamId = GetGenericTeamId();
		for (TActorIterator<ABVCityBase> It(GetWorld()); It; ++It)
		{
			ABVCityBase* City = *It;
			if (City && City->GetGenericTeamId() == MyTeamId)
			{
				TargetCity = City;
				break;
			}
		}
	}

	if (!TargetCity) return;

	// 거점 자동 선택 (Detail 패널 표시) + 다른 선택 상태 해제.
	ClearHeroSelection();
	HideUnitDetail();
	ShowBuildingDetail(TargetCity);
	LockCameraToActor(TargetCity);
}

void ABVPlayerController::OnFocusSecondCityPressed()
{
	// Slot 2 = LastCapturedCity(가장 최근에 아군이 점령한 거점).
	// 그 사이에 잃었으면(GetGenericTeamId != MyTeam) 무시.
	ABVCityBase* TargetCity = LastCapturedCity.Get();
	if (!TargetCity || TargetCity->GetGenericTeamId() != GetGenericTeamId())
	{
		return;
	}

	ClearHeroSelection();
	HideUnitDetail();
	ShowBuildingDetail(TargetCity);
	LockCameraToActor(TargetCity);
}

void ABVPlayerController::CacheHomeCityIfNeeded()
{
	if (HomeCity.IsValid()) return;

	const FGenericTeamId MyTeamId = GetGenericTeamId();
	for (TActorIterator<ABVCityBase> It(GetWorld()); It; ++It)
	{
		ABVCityBase* City = *It;
		if (City && City->GetGenericTeamId() == MyTeamId)
		{
			HomeCity = City;
			return;
		}
	}
}

void ABVPlayerController::NotifyCityOwnershipChanged(ABVCityBase* City, EBVTeam PrevTeam, EBVTeam NewTeam)
{
	if (!City) return;

	if (NewTeam == EBVTeam::Player && PrevTeam != EBVTeam::Player)
	{
		// 본진이 아직 정해지지 않았고 다른 아군 거점이 전혀 없다면 이번 점령을 본진으로 확정.
		// (맵 시작 시 아군 도시 없이 시작하는 케이스 보호.)
		CacheHomeCityIfNeeded();
		if (!HomeCity.IsValid())
		{
			HomeCity = City;
			return;
		}

		// 본진이 이미 있으면 이번 점령은 Slot 2로.
		if (HomeCity.Get() != City)
		{
			LastCapturedCity = City;
		}
	}
	else if (NewTeam != EBVTeam::Player && LastCapturedCity.Get() == City)
	{
		// Slot 2였던 도시를 잃었으면 트래킹 해제.
		LastCapturedCity = nullptr;
	}
}

void ABVPlayerController::ReportCombatLocation(const FVector& WorldLocation)
{
	LastCombatLocation = WorldLocation;
	bHasLastCombatLocation = true;
}

void ABVPlayerController::UpdateFogOfWar()
{
	if (!RT_Discovered || !RT_Vision || !VisionBrushMaterial) return;

	UKismetRenderingLibrary::ClearRenderTarget2D(this, RT_Vision, FLinearColor::Black);

	struct FVisionTarget
	{
		AActor* TargetActor;
		float Radius;
	};

	TArray<FVisionTarget> VisionProviders;

	if (HeroCharacter)
	{
		if (IBVUnitInterface* HeroUnit = Cast<IBVUnitInterface>(HeroCharacter))
		{
			if (!HeroUnit->IsUnitDead())
			{
				VisionProviders.Add({HeroCharacter, HeroUnit->GetUnitVisionRadius()});
			}
		}
	}

	for (TActorIterator<ABVBuildingBase> It(GetWorld()); It; ++It)
	{
		if (It->GetGenericTeamId() == GetGenericTeamId() && !It->bIsDestroyed)
		{
			VisionProviders.Add({*It, It->VisionRadius});
		}
	}

	for (TActorIterator<ABVUnitBase> It(GetWorld()); It; ++It)
	{
		IBVUnitInterface* Unit = Cast<IBVUnitInterface>(*It);
		if (It->GetGenericTeamId() == GetGenericTeamId() && Unit && !Unit->IsUnitDead())
		{
			VisionProviders.Add({*It, Unit->GetUnitVisionRadius()});
		}
	}

	UpdateCityDiscoveryByPlayerProximity();

	// 1. Draw to RT_Vision
	UCanvas* CanvasVision;
	FVector2D SizeVision;
	FDrawToRenderTargetContext ContextVision;

	UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this, RT_Vision, CanvasVision, SizeVision, ContextVision);
	if (CanvasVision)
	{
		for (const FVisionTarget& Provider : VisionProviders)
		{
			FVector Loc = Provider.TargetActor->GetActorLocation();
			float NormalizedX = ((Loc.X - MapCenter.X) / MapSize) + 0.5f;
			float NormalizedY = ((Loc.Y - MapCenter.Y) / MapSize) + 0.5f;

			// 브러시는 원이 사각형에 inscribed 되는 머티리얼이라, 한 변 = 지름(2R) 이어야 한다.
			float BrushSize = (Provider.Radius * 2.0f / MapSize) * SizeVision.X;
			FVector2D BrushExtent(BrushSize, BrushSize);
			FVector2D BrushOffset(BrushSize / 2.0f, BrushSize / 2.0f);

			FVector2D DrawPos(NormalizedX * SizeVision.X, NormalizedY * SizeVision.Y);
			FVector2D FinalPos = DrawPos - BrushOffset;

			CanvasVision->K2_DrawMaterial(
				VisionBrushMaterial, FinalPos, BrushExtent,
				FVector2D::ZeroVector, FVector2D::UnitVector, 0.0f, FVector2D(0.5f, 0.5f)
			);
		}
	}
	UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this, ContextVision);

	// 2. Draw to RT_Discovered
	UCanvas* CanvasDiscovered;
	FVector2D SizeDiscovered;
	FDrawToRenderTargetContext ContextDiscovered;

	UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this, RT_Discovered, CanvasDiscovered, SizeDiscovered, ContextDiscovered);
	if (CanvasDiscovered)
	{
		for (const FVisionTarget& Provider : VisionProviders)
		{
			FVector Loc = Provider.TargetActor->GetActorLocation();
			float NormalizedX = ((Loc.X - MapCenter.X) / MapSize) + 0.5f;
			float NormalizedY = ((Loc.Y - MapCenter.Y) / MapSize) + 0.5f;

			// RT_Vision과 동일하게 지름 기준
			float BrushSize = (Provider.Radius * 2.0f / MapSize) * SizeDiscovered.X;
			FVector2D BrushExtent(BrushSize, BrushSize);
			FVector2D BrushOffset(BrushSize / 2.0f, BrushSize / 2.0f);

			FVector2D DrawPos(NormalizedX * SizeDiscovered.X, NormalizedY * SizeDiscovered.Y);
			FVector2D FinalPos = DrawPos - BrushOffset;

			CanvasDiscovered->K2_DrawMaterial(
				VisionBrushMaterial, FinalPos, BrushExtent,
				FVector2D::ZeroVector, FVector2D::UnitVector, 0.0f, FVector2D(0.5f, 0.5f)
			);
		}
	}
	UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this, ContextDiscovered);

	// 적 건물 숨기기
	for (TActorIterator<ABVBuildingBase> It(GetWorld()); It; ++It)
	{
		// 아군이 아닌 '적(Hostile)' 건물만 검사합니다.
		if (It->GetGenericTeamId() != GetGenericTeamId() && !It->bIsDestroyed)
		{
			bool bIsVisible = false;

			// 모든 아군의 시야 반경과 적 건물의 거리를 비교
			for (const FVisionTarget& Provider : VisionProviders)
			{
				float Distance = FVector::Distance(It->GetActorLocation(), Provider.TargetActor->GetActorLocation());
				if (Distance <= Provider.Radius)
				{
					bIsVisible = true; // 단 한 명의 아군이라도 보고 있다면 시야 확보!
					break;
				}
			}

			// 위젯 끄기/켜기 (Tab 전역 토글과 AND)
			if (It->OverheadWidgetComponent)
			{
				It->OverheadWidgetComponent->SetVisibility(bIsVisible && bOverheadWidgetsVisible);
			}
			It->SetActorHiddenInGame(!bIsVisible);
		}
	}

	// 적 유닛 숨기기
	for (TActorIterator<ABVUnitBase> It(GetWorld()); It; ++It)
	{
		// 아군이 아닌 '적(Hostile)' 유닛만 검사합니다.
		if (It->GetGenericTeamId() != GetGenericTeamId() && !It->bIsDead)
		{
			bool bIsVisible = false;

			for (const FVisionTarget& Provider : VisionProviders)
			{
				float Distance = FVector::Distance(It->GetActorLocation(), Provider.TargetActor->GetActorLocation());
				if (Distance <= Provider.Radius)
				{
					bIsVisible = true;
					break;
				}
			}

			// 위젯 끄기/켜기 (Tab 전역 토글과 AND)
			if (It->OverheadWidgetComponent)
			{
				It->OverheadWidgetComponent->SetVisibility(bIsVisible && bOverheadWidgetsVisible);
			}

			It->SetActorHiddenInGame(!bIsVisible);
		}
		else if (It->GetGenericTeamId() == GetGenericTeamId() && !It->bIsDead)
		{
			// 아군 유닛: 항상 액터는 보이고, 위젯만 Tab 토글에 따른다
			if (It->OverheadWidgetComponent)
			{
				It->OverheadWidgetComponent->SetVisibility(bOverheadWidgetsVisible);
			}
			It->SetActorHiddenInGame(false);
		}
	}
}

void ABVPlayerController::UpdateCityDiscoveryByPlayerProximity()
{
	if (!HeroCharacter || CityDiscoveryProximityRadius <= 0.0f)
	{
		return;
	}

	const FVector PlayerLocation = HeroCharacter->GetActorLocation();
	const float DiscoveryRadiusSq = FMath::Square(CityDiscoveryProximityRadius);

	for (TActorIterator<ABVCityBase> It(GetWorld()); It; ++It)
	{
		ABVCityBase* City = *It;
		if (!City || City->bDiscoveredByPlayer)
		{
			continue;
		}

		const float DistSq = FVector::DistSquared2D(PlayerLocation, City->GetActorLocation());
		if (DistSq <= DiscoveryRadiusSq)
		{
			City->MarkDiscoveredByPlayer();
		}
	}
}

void ABVPlayerController::EnterConstructionMode(TSubclassOf<ABVBuildingBase> InBuildingClass, float InConstructionTime)
{
	ABVCityBase* ContextCity = Cast<ABVCityBase>(DetailBuilding.Get());
	EnterCityBuildMode(ContextCity, InBuildingClass, InConstructionTime);
}

void ABVPlayerController::EnterCityBuildMode(ABVCityBase* City, TSubclassOf<ABVBuildingBase> InBuildingClass, float InConstructionTime)
{
	if (!BuildingConstructionComponent)
	{
		return;
	}

	if (ConstructionMenuWidget && ConstructionMenuWidget->GetVisibility() == ESlateVisibility::Visible)
	{
		ToggleConstructionMenuUI();
	}

	if (BuildingConstructionComponent->BeginCityBuildMode(this, City, InBuildingClass, InConstructionTime))
	{
		// ghost 배치 모드 동안에도 거점 선택 상태(DetailBuilding + hover ring)는 유지하되,
		// 패널 자체는 잠시 숨김 (화면 가림 방지). 착공/취소 후 다시 표시됨.
		SelectedActor = City;
		OnSelectionChanged.Broadcast(SelectedActor);
		ShowBuildingDetail(City);
		LockCameraToActor(City);
		if (MainHUDWidget && MainHUDWidget->CityDetailPanel)
		{
			MainHUDWidget->CityDetailPanel->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void ABVPlayerController::ExitConstructionMode()
{
	if (BuildingConstructionComponent)
	{
		BuildingConstructionComponent->Cancel(this);
	}
}

void ABVPlayerController::UpdateGhostLocation()
{
	if (BuildingConstructionComponent)
	{
		BuildingConstructionComponent->TickPreview(this);
	}
}

void ABVPlayerController::RestoreConstructionContextSelection()
{
	if (!BuildingConstructionComponent || !BuildingConstructionComponent->IsConstructionMode())
	{
		return;
	}

	ABVCityBase* City = BuildingConstructionComponent->GetCurrentBuildCity();
	if (!City)
	{
		return;
	}

	if (SelectedActor != City)
	{
		SelectedActor = City;
		OnSelectionChanged.Broadcast(SelectedActor);
	}

	if (DetailBuilding.Get() != City)
	{
		ShowBuildingDetail(City);
	}
	else
	{
		if (City->Implements<UBVSelectableInterface>())
		{
			IBVSelectableInterface::Execute_SetSelected(City, true);
		}

		if (MainHUDWidget && MainHUDWidget->SelectionSummaryPanel &&
			MainHUDWidget->SelectionSummaryPanel->GetBoundActor() != City)
		{
			ShowSelectionSummary(City);
		}
	}
}

void ABVPlayerController::PlayAnnouncerVoice(EBVAnnouncerEvent EventType)
{
	if (PlayerAudioComponent)
	{
		PlayerAudioComponent->PlayAnnouncerVoice(EventType);
	}
}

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

void ABVPlayerController::PlayRandomItemPickupSound()
{
	if (PlayerAudioComponent)
	{
		PlayerAudioComponent->PlayRandomItemPickupSound();
	}
}

void ABVPlayerController::PlayCityDiscoveredSound()
{
	if (PlayerAudioComponent)
	{
		PlayerAudioComponent->PlayCityDiscoveredSound();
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

void ABVPlayerController::OnSelectPressed()
{
	if (IsConstructionModeActive())
	{
		return;
	}

	if (IsCursorOverBlockingUI())
	{
		MarkUIClickConsumed();
		return;
	}

	// 기존 박스 셀렉션 먼저 해제
	ClearBoxSelection();

	// 드래그 중엔 박스가 아웃라인을 전담. 기존 커서 호버 상태는 비우고,
	// 드래그 종료 후 PlayerTick이 재평가하도록 HoveredObject를 리셋.
	if (AActor* Prev = HoveredObject)
	{
		if (Prev->Implements<UBVSelectableInterface>())
		{
			IBVSelectableInterface::Execute_SetHovered(Prev, false);
		}
	}
	HoveredObject = nullptr;

	bIsDragSelecting = true;
	bDragMovedBeyondThreshold = false;

	float MX = 0.f, MY = 0.f;
	if (GetMousePosition(MX, MY))
	{
		DragStartScreenPos = FVector2D(MX, MY);
		DragCurrentScreenPos = DragStartScreenPos;
	}
}

void ABVPlayerController::OnSelectReleased()
{
	// BuildClickAction과 SelectAction이 같은 좌클릭을 공유하면,
	// BuildClickAction 처리 뒤의 Select release가 일반 선택으로 흘러가지 않게 막는다.
	if (BuildingConstructionComponent && BuildingConstructionComponent->ConsumeBuildClickIfRecent(GetWorld()))
	{
		bIsDragSelecting = false;
		bDragMovedBeyondThreshold = false;
		return;
	}

	// Build IMC가 BP에서 누락/비활성화되어도 좌클릭 release로 건설을 확정할 수 있게 한다.
	if (IsConstructionModeActive())
	{
		bIsDragSelecting = false;
		bDragMovedBeyondThreshold = false;
		ClearBoxSelection();

		OnBuildClick();

		// 이 release 자체에서 빌드 처리가 끝났으므로 다음 입력까지 소비 플래그를 남기지 않는다.
		if (BuildingConstructionComponent)
		{
			BuildingConstructionComponent->ClearBuildClickConsumed();
		}
		return;
	}

	if (bUIClickConsumed || IsCursorOverBlockingUI())
	{
		bUIClickConsumed = false;
		bIsDragSelecting = false;
		bDragMovedBeyondThreshold = false;
		ClearBoxSelection();
		return;
	}

	if (bPendingAttackMoveCommand)
	{
		bPendingAttackMoveCommand = false;
		bIsDragSelecting = false;
		bDragMovedBeyondThreshold = false;
		ClearBoxSelection();
		IssueAttackMoveCommandUnderCursor();
		return;
	}

	const bool bWasDrag = bIsDragSelecting && bDragMovedBeyondThreshold;

	bIsDragSelecting = false;
	bDragMovedBeyondThreshold = false;

	if (bWasDrag)
	{
		// 박스 후보를 Hero/Units/기타로 분리.
		// 규칙:
		//   - Hero가 박스에 들어오면 Hero 단일 선택(기존 동작).
		//   - Hero가 없고 Unit이 하나라도 있으면 → Unit 다수 선택.
		//     (N==1이면 UnitDetail 패널 + 링. N>=2면 패널은 숨기고 링만 다 켬.)
		//   - Hero/Unit 모두 없으면 → 기존 ResolveBoxSelection로 건물 1개 선택.
		ABVHero* HeroInBox = nullptr;
		TArray<ABVUnitBase*> UnitsInBox;

		for (const TWeakObjectPtr<AActor>& Weak : BoxSelectedActors)
		{
			AActor* A = Weak.Get();
			if (!A) continue;

			if (ABVHero* H = Cast<ABVHero>(A))
			{
				HeroInBox = H; // 박스에 Hero는 한 명만 존재.
			}
			else if (ABVUnitBase* U = Cast<ABVUnitBase>(A))
			{
				UnitsInBox.Add(U);
			}
		}

		if (HeroInBox)
		{
			HideBuildingDetail();
			HideUnitDetail();
			ClearUnitMultiSelection();
			SetHeroSelected(HeroInBox);
		}
		else if (UnitsInBox.Num() >= 1)
		{
			ClearHeroSelection();
			HideBuildingDetail();
			ClearUnitMultiSelection(); // 이전 멀티 선택 링 정리 후 새로 채움.

			if (UnitsInBox.Num() == 1)
			{
				// 단일: 기존 UnitDetail 경로 재사용 ? 링 on + 패널 오픈.
				ShowUnitDetail(UnitsInBox[0]);
				SelectedUnits.Add(UnitsInBox[0]);
				LockCameraToActor(UnitsInBox[0]);
			}
			else
			{
				// 다수: 패널은 숨기고 링만 모두 on. 장래 이동 명령은 SelectedUnits 이터레이션.
				HideUnitDetail();
				for (ABVUnitBase* U : UnitsInBox)
				{
					if (!U) continue;
					if (U->Implements<UBVSelectableInterface>())
					{
						IBVSelectableInterface::Execute_SetSelected(U, true);
					}
					SelectedUnits.Add(U);
				}
				ShowSelectionSummary(UnitsInBox[0]);
				LockCameraToCurrentSelection();
			}
		}
		else
		{
			// 유닛/Hero 없음 → 건물만 남은 경우: 기존 ResolveBoxSelection로 1개 선택.
			if (AActor* Chosen = ResolveBoxSelection(BoxSelectedActors))
			{
				if (ABVBuildingBase* Building = Cast<ABVBuildingBase>(Chosen))
				{
					ClearHeroSelection();
					HideUnitDetail();
					ClearUnitMultiSelection();
					ShowBuildingDetail(Building);
					LockCameraToActor(Building);
				}
			}
			else
			{
				// 박스 비었음 → 상세 패널 닫기 (Hero 선택은 유지).
				HideBuildingDetail();
				HideUnitDetail();
				ClearUnitMultiSelection();
			}
		}

		// 후보 목록 비우기. 최종 링은 위 분기에서 각자 붙였음.
		ClearBoxSelection();
		return;
	}

	// 짧은 클릭 → 기존 단일 셀렉트 동작
	SelectObject();
}

void ABVPlayerController::UpdateBoxHover()
{
	// 박스 사각형 계산 (스크린 좌표)
	const FVector2D Min(FMath::Min(DragStartScreenPos.X, DragCurrentScreenPos.X),
	                    FMath::Min(DragStartScreenPos.Y, DragCurrentScreenPos.Y));
	const FVector2D Max(FMath::Max(DragStartScreenPos.X, DragCurrentScreenPos.X),
	                    FMath::Max(DragStartScreenPos.Y, DragCurrentScreenPos.Y));

	// 현재 박스 내부에 있는 액터 수집 (유닛 + 건물)
	TArray<TWeakObjectPtr<AActor>> NewSet;

	const FGenericTeamId MyTeamId = GetGenericTeamId();

	auto TestAndAdd = [&](AActor* A)
	{
		if (!A) return;
		if (!A->Implements<UBVSelectableInterface>()) return;
		if (!IBVSelectableInterface::Execute_IsSelectable(A)) return;

		// 죽은 유닛 / 파괴된 건물 제외
		if (A->Implements<UBVCombatTargetInterface>() &&
			IBVCombatTargetInterface::Execute_IsCombatTargetDestroyed(A)) return;
		if (ABVUnitBase* Bot = Cast<ABVUnitBase>(A))
		{
			if (Bot->bIsDead) return;
		}

		// 아군만 선택 ? 팀이 없거나(NoTeam) 다른 팀이면 제외
		if (const IGenericTeamAgentInterface* TeamAgent = Cast<IGenericTeamAgentInterface>(A))
		{
			const FGenericTeamId OtherId = TeamAgent->GetGenericTeamId();
			if (OtherId == FGenericTeamId::NoTeam) return;
			if (OtherId != MyTeamId) return;
		}
		else
		{
			return;
		}

		FVector2D Screen;
		if (!ProjectWorldLocationToScreen(A->GetActorLocation(), Screen)) return;
		if (Screen.X < Min.X || Screen.X > Max.X) return;
		if (Screen.Y < Min.Y || Screen.Y > Max.Y) return;

		NewSet.Emplace(A);
	};

	UWorld* World = GetWorld();
	if (!World) return;

	for (TActorIterator<ABVUnitBase> It(World); It; ++It)
	{
		TestAndAdd(*It);
	}
	for (TActorIterator<ABVBuildingBase> It(World); It; ++It)
	{
		TestAndAdd(*It);
	}
	for (TActorIterator<ABVHero> It(World); It; ++It)
	{
		TestAndAdd(*It);
	}

	// 드래그 중 아웃라인(SetHovered) 갱신 ? 박스에 새로 들어온/빠진 액터에 대해서만 토글.
	// 링(SetSelected)은 Release 시에만 붙는다.

	// 박스에서 빠진 액터 → 아웃라인 OFF.
	for (const TWeakObjectPtr<AActor>& Old : BoxSelectedActors)
	{
		AActor* OldActor = Old.Get();
		if (!OldActor) continue;

		bool bStillIn = false;
		for (const TWeakObjectPtr<AActor>& N : NewSet)
		{
			if (N.Get() == OldActor) { bStillIn = true; break; }
		}
		if (!bStillIn && OldActor->Implements<UBVSelectableInterface>())
		{
			IBVSelectableInterface::Execute_SetHovered(OldActor, false);
		}
	}

	// 박스에 새로 들어온 액터 → 아웃라인 ON.
	for (const TWeakObjectPtr<AActor>& N : NewSet)
	{
		AActor* A = N.Get();
		if (!A) continue;

		bool bWasIn = false;
		for (const TWeakObjectPtr<AActor>& Old : BoxSelectedActors)
		{
			if (Old.Get() == A) { bWasIn = true; break; }
		}
		if (!bWasIn && A->Implements<UBVSelectableInterface>())
		{
			IBVSelectableInterface::Execute_SetHovered(A, true);
		}
	}

	BoxSelectedActors = NewSet;
}

void ABVPlayerController::ClearBoxSelection()
{
	// 박스에 남아있던 액터들의 아웃라인 OFF.
	for (const TWeakObjectPtr<AActor>& W : BoxSelectedActors)
	{
		if (AActor* A = W.Get())
		{
			if (A->Implements<UBVSelectableInterface>())
			{
				IBVSelectableInterface::Execute_SetHovered(A, false);
			}
		}
	}
	BoxSelectedActors.Reset();
}

AActor* ABVPlayerController::ResolveBoxSelection(const TArray<TWeakObjectPtr<AActor>>& Candidates) const
{
	if (Candidates.Num() == 0) return nullptr;

	// 스크린 X 좌표(없으면 월드 X 폴백). 정렬 키로 사용.
	auto GetScreenX = [this](AActor* A) -> float
	{
		if (!A) return TNumericLimits<float>::Max();
		FVector2D Screen;
		if (ProjectWorldLocationToScreen(A->GetActorLocation(), Screen))
		{
			return Screen.X;
		}
		return A->GetActorLocation().X;
	};

	// 카테고리별로 분류. BVHero는 ABVUnitBase/ABVBuildingBase와 별도 계층.
	ABVHero* FoundHero = nullptr;
	TArray<ABVUnitBase*> Units;
	TArray<ABVCityBase*> Cities;
	TArray<ABVBuildingBase*> OtherBuildings;

	for (const TWeakObjectPtr<AActor>& W : Candidates)
	{
		AActor* A = W.Get();
		if (!A) continue;

		if (ABVHero* Hero = Cast<ABVHero>(A))
		{
			FoundHero = Hero; // Hero는 사실상 1명이라고 가정.
			continue;
		}
		if (ABVUnitBase* Unit = Cast<ABVUnitBase>(A))
		{
			Units.Add(Unit);
			continue;
		}
		if (ABVCityBase* City = Cast<ABVCityBase>(A))
		{
			Cities.Add(City);
			continue;
		}
		if (ABVBuildingBase* Building = Cast<ABVBuildingBase>(A))
		{
			OtherBuildings.Add(Building);
			continue;
		}
	}

	// Rule 1: Hero
	if (FoundHero) return FoundHero;

	// Rule 2: Unit 중 가장 왼쪽
	if (Units.Num() > 0)
	{
		Units.Sort([&GetScreenX](ABVUnitBase& A, ABVUnitBase& B)
		{
			return GetScreenX(&A) < GetScreenX(&B);
		});
		return Units[0];
	}

	// Rule 3: City 중 가장 왼쪽
	if (Cities.Num() > 0)
	{
		Cities.Sort([&GetScreenX](ABVCityBase& A, ABVCityBase& B)
		{
			return GetScreenX(&A) < GetScreenX(&B);
		});
		return Cities[0];
	}

	// Rule 4 + 5: 일반 건물만 남음. 클래스별로 묶어 최다 그룹에서 가장 왼쪽을 고름.
	// 동수(Rule 5, 각 1개씩 포함)면 동수 그룹들의 모든 건물 중 가장 왼쪽.
	if (OtherBuildings.Num() > 0)
	{
		TMap<UClass*, TArray<ABVBuildingBase*>> Groups;
		for (ABVBuildingBase* B : OtherBuildings)
		{
			if (B) Groups.FindOrAdd(B->GetClass()).Add(B);
		}

		int32 MaxCount = 0;
		for (const auto& Pair : Groups)
		{
			MaxCount = FMath::Max(MaxCount, Pair.Value.Num());
		}

		TArray<ABVBuildingBase*> BestCandidates;
		for (const auto& Pair : Groups)
		{
			if (Pair.Value.Num() == MaxCount)
			{
				BestCandidates.Append(Pair.Value);
			}
		}

		if (BestCandidates.Num() > 0)
		{
			BestCandidates.Sort([&GetScreenX](ABVBuildingBase& A, ABVBuildingBase& B)
			{
				return GetScreenX(&A) < GetScreenX(&B);
			});
			return BestCandidates[0];
		}
	}

	return nullptr;
}
