// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GenericTeamAgentInterface.h"
#include "InputActionValue.h"
#include "GameFramework/PlayerController.h"
#include "EW/Contracts/EWAnnouncerEvent.h"
#include "EW/Contracts/EWTeam.h"
#include "EW/Hud/EWHUDShortcutBarWidget.h"
#include "EW/Contracts/EWPlayerPorts.h"
#include "EWPlayerController.generated.h"

namespace EW::Orders { class FPlayerOrders; }
class AEWNPCBase;
class AEWBuildingGhost;
class AEWBuildingBase;
class AEWCityBase;
class AEWConstructionSite;
class AEWItemActor;
class UEWBuildingConstructionComponent;
class UEWPlayerAudioComponent;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSelectionChanged, AActor*, NewSelectedActor);

/**
 * 
 */
UCLASS()
class ENTIREWORLD_API AEWPlayerController : public APlayerController, public IGenericTeamAgentInterface,
	public IEWPlayerView, public IEWWorldEvents, public IEWMenuActions
{
	GENERATED_BODY()

	friend class EW::Orders::FPlayerOrders;
	struct FWorldBindings;
	TSharedPtr<FWorldBindings> WorldBindings;
	void InitializeControls();
	const FWorldBindings& Controls() const { return *WorldBindings; }
	void ApplyToggleInventoryUI();
	void ApplyToggleQuestPageUI();
	void ApplyToggleSkillTreeUI();
	void ApplyCloseCurrentUI();
	void ApplyToggleOverheadWidgets();

public:
	virtual FGenericTeamId GetGenericTeamId() const override { return TeamID; }
	virtual void SetGenericTeamId(const FGenericTeamId& InTeamID) override { TeamID = InTeamID; }

	virtual ETeamAttitude::Type GetTeamAttitudeTowards(const AActor& Other) const override;

	AEWPlayerController();
	virtual FVector2D GetMapCenter() const override { return MapCenter; }
	virtual float GetMapSize() const override { return MapSize; }
	virtual UTextureRenderTarget2D* GetDiscoveredMask() const override { return RT_Discovered; }
	virtual FGenericTeamId GetViewerTeam() const override { return GetGenericTeamId(); }
	virtual AEWHero* GetControlledHero() const override { return HeroCharacter; }

	
protected:
	virtual void BeginPlay() override;

	virtual void PlayerTick(float DeltaTime) override;

// Input Setting
protected:

	virtual void SetupInputComponent() override;

	// 1. Basic IMC
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	TObjectPtr<class UInputMappingContext> InputMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputAction> MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputAction> SelectAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputAction> AttackMoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputAction> StopCommandAction;
	
	UPROPERTY(BlueprintReadOnly, Category = "Selection")
	TObjectPtr<AActor> SelectedActor;

	UPROPERTY(BlueprintAssignable, Category = "Selection")
	FOnSelectionChanged OnSelectionChanged;

	void MoveToLocation();
	void SelectObject();
	void OnAttackMovePressed();
	void OnStopCommandPressed();
	void IssueAttackMoveCommandUnderCursor();
	bool ResolveMoveCommandDestination(const FVector& RequestedDestination, const FVector& SourceLocation, FVector& OutDestination) const;

	UPROPERTY(Transient)
	bool bPendingAttackMoveCommand = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Navigation")
	FVector MoveCommandNavProjectionExtent = FVector(1500.0f, 1500.0f, 2500.0f);

	// 2. IMC for building

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	TObjectPtr<class UInputMappingContext> BuildMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputAction> BuildClickAction;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputAction> BuildAction;
	
	void OnBuildClick();
	void OnBuildKeyPressed();

	// R 키: 현재 선택된 Player 소유 City가 있으면, 다음 좌클릭을 "랠리포인트 지정"으로 소비.
	// 다음 좌클릭이 랠리포인트 배치로 소비되어야 함을 나타냄 (R 키 활성 직후 True).
	// 클릭이 소비되면 false로 복구.
	// 랠리 배치 플로우를 유지하고 있는 대상 도시. SelectedActor가 바뀌어도 R 시점의 도시를 기억.
	// OnSelectPressed에서 랠리 클릭을 소비했을 때 true. OnSelectReleased가 보고 SelectObject 스킵 후 클리어.
	// 3. Inputs for UIs

public:

	UFUNCTION(BlueprintCallable, Category = "UI")
	void ToggleInventoryUI();

	UFUNCTION(BlueprintCallable, Category = "UI")
	void ToggleQuestPageUI();

	UFUNCTION(BlueprintCallable, Category = "UI")
	void ToggleSkillTreeUI();

	// 지정된 도시의 BuildableBuildings로 슬롯을 채워 도시-컨텍스트 빌드 흐름을 탄다.
	UFUNCTION(BlueprintCallable, Category = "UI")
	void ToggleConstructionMenuUI(AEWCityBase* ContextCity = nullptr);

	UFUNCTION(BlueprintCallable, Category = "UI")
	void CloseCurrentUI();

protected:

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<class UInputAction> InventoryAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<class UInputAction> CloseUIAction;

	// Tab 키 등에 바인드: 모든 유닛/건물의 머리 위 위젯을 한 번에 끄고 켠다
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<class UInputAction> ToggleOverheadWidgetsAction;

public:
	UFUNCTION(BlueprintCallable, Category = "UI")
	void ToggleOverheadWidgets();

	// 새로 스폰되는 액터가 현재 토글 상태를 조회할 수 있도록 노출
	UFUNCTION(BlueprintPure, Category = "UI")
	virtual bool AreOverheadWidgetsVisible() const override;

protected:
	// 전체 오버헤드 위젯 표시 여부 (Tab 토글용)
	UPROPERTY(BlueprintReadOnly, Category = "UI")
	bool bOverheadWidgetsVisible = true;
	
	UPROPERTY()
	TObjectPtr<class UUserWidget> InventoryWidget;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<class UUserWidget> InventoryWidgetClass;

	UPROPERTY()
	TObjectPtr<class UUserWidget> QuestPageWidget;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<class UUserWidget> QuestPageWidgetClass;

	UPROPERTY()
	TObjectPtr<class UUserWidget> SkillTreeWidget;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<class UUserWidget> SkillTreeWidgetClass;

	UPROPERTY()
	TObjectPtr<class UUserWidget> ConstructionMenuWidget;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<class UUserWidget> ConstructionMenuWidgetClass;

	UFUNCTION()
	void HandleHUDShortcutRequested(EEWHUDShortcut Shortcut);

	void ToggleStandaloneUI(TObjectPtr<class UUserWidget>& Widget, TSubclassOf<class UUserWidget> WidgetClass);
	void MarkUIClickConsumed();
	bool IsCursorOverBlockingUI() const;

	UPROPERTY(Transient)
	bool bUIClickConsumed = false;

	// Player Team setting
private:
	FGenericTeamId TeamID = FGenericTeamId(1);

// Camera Moving
public:
	UPROPERTY(BlueprintReadWrite, Category = "Player")
	TObjectPtr<class AEWHero> HeroCharacter;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Edge Scroll", meta = (ClampMin = "0.0"))
	float EdgeScrollPanSpeed = 2000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Edge Scroll", meta = (ClampMin = "0.0"))
	float EdgeScrollMargin = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Edge Scroll")
	bool bEnableEdgeScroll = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Minimap", meta = (ClampMin = "1.0"))
	float MinimapCameraMoveSpeed = 80000.0f;

	virtual float GetEdgeScrollPanSpeed() const override { return EdgeScrollPanSpeed; }
	virtual float GetEdgeScrollMargin() const override { return EdgeScrollMargin; }
	virtual bool IsEdgeScrollEnabled() const override { return bEnableEdgeScroll; }
	virtual bool ShouldBlockCameraEdgeScroll() const override;
	virtual float GetMinimapCameraMoveSpeed() const override { return MinimapCameraMoveSpeed; }

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	TObjectPtr<class UInputAction> CameraPanAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	TObjectPtr<class UInputAction> CameraCenterAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	TObjectPtr<class UInputAction> CameraZoomAction;

	// Space+1: 레인에서 가장 마지막 전투 현장을 보여준다. (팔로우 해제)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	TObjectPtr<class UInputAction> FocusLastCombatAction;

	// Hero 강제 선택 (기본 키: Space). HeroCharacter를 즉시 SelectedHero로 세팅해 발밑 링을 켠다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	TObjectPtr<class UInputAction> SelectHeroAction;

	// 내 본진(시작 시점 가장 먼저 소유한 거점)으로 카메라 Jump (기본 키: 1).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	TObjectPtr<class UInputAction> FocusFirstCityAction;

	// 가장 최근에 점령한 거점으로 카메라 Jump (기본 키: 2).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	TObjectPtr<class UInputAction> FocusSecondCityAction;

	UPROPERTY()
	bool bIsWaitingForArrival = false;

	UPROPERTY()
	FVector TargetMoveLocation;

	// 줌 함수
	void OnCameraZoom(float Delta);
	void OnCameraPan(FVector2D Delta);
	void OnCameraCenterPressed();
	void OnFocusLastCombatPressed();
	void OnSelectHeroPressed();
	void OnFocusFirstCityPressed();
	void OnFocusSecondCityPressed();
	AActor* GetCameraCenterTargetFromSelection() const;
	void LockCameraToActor(AActor* TargetActor);
	void LockCameraToCurrentSelection();
	void ClearCameraLock();

	// BeginPlay 후 한 틱 지연으로 시작 시점 소유 도시를 HomeCity로 캐시.
	void CacheHomeCityIfNeeded();

	// Slot 1: 게임 시작 시점의 본진(고정). 한 번 세팅되면 더 이상 바뀌지 않음.
	TWeakObjectPtr<AEWCityBase> HomeCity;

	// Slot 2: 가장 최근에 Player 팀으로 점령된 거점. 우리가 그 도시를 잃으면 해제.
	TWeakObjectPtr<AEWCityBase> LastCapturedCity;

public:
	// 도시가 팀 전환될 때 AEWCityBase가 호출. Slot 2(LastCapturedCity) 트래킹을 갱신.
	virtual void NotifyCityOwnershipChanged(AEWCityBase* City, EEWTeam PrevTeam, EEWTeam NewTeam) override;

protected:

public:
	// 전투 발생 시 유닛/타워가 호출. 가장 최근 전투 좌표를 기록한다.
	UFUNCTION(BlueprintCallable, Category = "Camera|Combat")
	virtual void ReportCombatLocation(const FVector& WorldLocation) override;

	UFUNCTION(BlueprintPure, Category = "Camera|Combat")
	bool HasLastCombatLocation() const { return bHasLastCombatLocation; }

protected:
	UPROPERTY()
	FVector LastCombatLocation = FVector::ZeroVector;

	UPROPERTY()
	bool bHasLastCombatLocation = false;

// Fog of War
public:
	// --- 전장의 안개(Fog of War) 관련 변수 ---
	UPROPERTY(EditDefaultsOnly, Category = "FogOfWar")
	UTextureRenderTarget2D* RT_Discovered;

	UPROPERTY(EditDefaultsOnly, Category = "FogOfWar")
	UTextureRenderTarget2D* RT_Vision;

	UPROPERTY(EditDefaultsOnly, Category = "FogOfWar")
	UMaterialInterface* VisionBrushMaterial;

	// 맵의 실제 크기 (월드 좌표 기준). 맵 크기에 맞게 조절해야 합니다.
	UPROPERTY(EditDefaultsOnly, Category = "FogOfWar")
	float MapSize = 10000.0f; 

	// 맵의 중앙 좌표
	UPROPERTY(EditDefaultsOnly, Category = "FogOfWar")
	FVector2D MapCenter = FVector2D(0.0f, 0.0f);

protected:
	FTimerHandle FogTimerHandle;

private:
	void UpdateFogOfWar();
	void UpdateCityDiscoveryByPlayerProximity();

	UPROPERTY(EditDefaultsOnly, Category = "FogOfWar|Discovery", meta = (ClampMin = "0.0"))
	float CityDiscoveryProximityRadius = 2500.0f;

// Construction Mode
public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Build")
	TArray<TSubclassOf<class AEWBuildingBase>> AvailableBuildings;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Build")
	TSubclassOf<AEWConstructionSite> ConstructionSiteClass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Build", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UEWBuildingConstructionComponent> BuildingConstructionComponent;
	
	UFUNCTION(BlueprintCallable, Category = "Build")
	void EnterConstructionMode(TSubclassOf<AEWBuildingBase> InBuildingClass, float InConstructionTime);

	// 도시 패널의 "건설" 버튼이 호출. 도시 반경 안에서만 짓고 Hero 이동/도착 절차를 생략한다.
	UFUNCTION(BlueprintCallable, Category = "Build")
	virtual void EnterCityBuildMode(AEWCityBase* City, TSubclassOf<AEWBuildingBase> InBuildingClass, float InConstructionTime) override;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Build")
	TSubclassOf<class AEWBuildingBase> DefaultBuildingClass;

	UPROPERTY(EditAnywhere, Category = "Build")
	TSubclassOf<AEWBuildingGhost> GhostActorClass;

	UPROPERTY(EditAnywhere, Category = "Build")
	TObjectPtr<UMaterialInterface> GhostMaterialBase;

	UPROPERTY(EditAnywhere, Category = "Build")
	TObjectPtr<UMaterialInterface> ConstructionGhostMaterialBase;

	bool IsConstructionModeActive() const;
	void ExitConstructionMode();
	void UpdateGhostLocation();
	void RestoreConstructionContextSelection();
	
// Mouse Hovering (외곽선 아웃라인용)
protected:
	UPROPERTY()
	TObjectPtr<class AActor> HoveredObject;

// Box Selection (drag-select)
public:
	virtual bool IsBoxSelectActive() const override { return bIsDragSelecting && bDragMovedBeyondThreshold; }
	virtual FVector2D GetBoxSelectStart() const override { return DragStartScreenPos; }
	virtual FVector2D GetBoxSelectCurrent() const override { return DragCurrentScreenPos; }

protected:
	// 드래그 셀렉션 입력 핸들러
	void OnSelectPressed();
	void OnSelectReleased();

	// 드래그 박스 내부의 선택 후보 목록(BoxSelectedActors) 갱신. 링은 표시하지 않음.
	void UpdateBoxHover();

	// 박스 셀렉션 후보들 중 우선순위 규칙에 따라 실제 선택될 액터 1개를 반환.
	// 규칙:
	//   1) Hero 있으면 Hero
	//   2) 아니면 Unit 중 가장 왼쪽(스크린 X 최소)
	//   3) 아니면 City 중 가장 왼쪽
	//   4) 아니면 일반 건물: 같은 클래스로 가장 많이 모인 그룹의 건물 중 왼쪽
	//   5) 동수이면(각 1개씩) 그 중 가장 왼쪽
	AActor* ResolveBoxSelection(const TArray<TWeakObjectPtr<AActor>>& Candidates) const;

	// 박스 셀렉션 후보 리스트 초기화.
	void ClearBoxSelection();

	// 박스 셀렉션 상태
	UPROPERTY()
	bool bIsDragSelecting = false;

	UPROPERTY()
	bool bDragMovedBeyondThreshold = false;

	FVector2D DragStartScreenPos = FVector2D::ZeroVector;
	FVector2D DragCurrentScreenPos = FVector2D::ZeroVector;

	// 클릭 vs 드래그 구분을 위한 픽셀 임계치
	UPROPERTY(EditDefaultsOnly, Category = "Selection")
	float DragThresholdPixels = 6.f;

	// 드래그 박스 내부의 현재 후보 액터들. Release 시 ResolveBoxSelection이 이 목록에서 1개를 고른다.
	UPROPERTY()
	TArray<TWeakObjectPtr<AActor>> BoxSelectedActors;

	// 드래그 박스로 선택된 유닛 집합. 단일 유닛이 선택된 경우에도 [그 유닛 1개]로 유지.
	// Hero/Building/ground 선택이 발생하면 ClearUnitMultiSelection에서 비워진다.
	// 앞으로 이동 명령 등이 이 배열을 iterate 대상으로 삼음.
	UPROPERTY()
	TArray<TWeakObjectPtr<class AEWUnitBase>> SelectedUnits;

	// 모든 선택된 유닛의 링을 끄고 배열을 비운다. 단일-패널(DetailUnit)은 건드리지 않음.
	void ClearUnitMultiSelection();

// Player Audio
public:
	UFUNCTION(BlueprintCallable, Category = "Audio|Announcer")
	virtual void PlayAnnouncerVoice(EEWAnnouncerEvent EventType) override;

	UFUNCTION(BlueprintCallable, Category = "Audio|Pickup")
	virtual void PlayRandomItemPickupSound() override;

	UFUNCTION(BlueprintCallable, Category = "Audio|Discovery")
	virtual void PlayCityDiscoveredSound() override;

	UFUNCTION(BlueprintPure, Category = "Audio")
	UEWPlayerAudioComponent* GetPlayerAudioComponent() const { return PlayerAudioComponent; }

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UEWPlayerAudioComponent> PlayerAudioComponentClass;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Audio", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UEWPlayerAudioComponent> PlayerAudioComponent;

	void InitializePlayerAudioComponent();

// <--------------- Widgets --------------->
// Main HUD Widget
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<class UEWMainHUDWidget> MainHUDWidgetClass;

	UPROPERTY()
	TObjectPtr<class UEWMainHUDWidget> MainHUDWidget;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<class UEWTimeOfDayWidget> TimeOfDayWidgetClass;

	UPROPERTY()
	TObjectPtr<class UEWTimeOfDayWidget> TimeOfDayWidget;

protected:
	void ShowSelectionSummary(AActor* InActor);
	void ClearSelectionSummary(AActor* ExpectedActor = nullptr);
	
// Gold Popup Widget
public:
	virtual void ShowGoldReward(int32 Amount, FVector WorldLocation) override;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<class UUserWidget> GoldPopupWidgetClass;

// Building Detail Widget
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<class UUserWidget> BuildingDetailWidgetClass;

	UPROPERTY()
	TObjectPtr<class UUserWidget> BuildingDetailWidget;

	UFUNCTION(BlueprintCallable, Category = "UI")
	void ShowBuildingDetail(AEWBuildingBase* InBuilding);

	UFUNCTION(BlueprintCallable, Category = "UI")
	void HideBuildingDetail();

protected:
	// 현재 상세 패널이 표시 중인 건물 (약한 참조)
	TWeakObjectPtr<AEWBuildingBase> DetailBuilding;

	// 현재 활성화된 상세 위젯(BuildingDetailWidget 또는 MainHUD의 CityDetailPanel).
	// Tick에서 위치/프로그레스 업데이트 시 이걸 참조.
	UPROPERTY()
	TObjectPtr<class UUserWidget> ActiveDetailWidget;

// Capture Announcement (거점 점령 화면 중앙 메시지)
public:
	// WBP_CaptureAnnouncement 같은, UEWCaptureAnnouncementWidget 파생 클래스 지정.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<class UUserWidget> CaptureAnnouncementWidgetClass;

	UPROPERTY()
	TObjectPtr<class UUserWidget> CaptureAnnouncementWidget;

	// 메시지 표시 지속 시간(초). 이 시간 후 페이드아웃 → 숨김.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI", meta = (ClampMin = "0.1"))
	float CaptureAnnouncementDuration = 3.0f;

	// 중앙에 메시지를 띄운다. 3초 후 자동 숨김.
	UFUNCTION(BlueprintCallable, Category = "UI")
	virtual void ShowCaptureAnnouncement(const FText& Message) override;

protected:
	FTimerHandle CaptureAnnouncementHideTimerHandle;

// Unit Detail Widget
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<class UUserWidget> UnitDetailWidgetClass;

	UPROPERTY()
	TObjectPtr<class UUserWidget> UnitDetailWidget;

	UFUNCTION(BlueprintCallable, Category = "UI")
	void ShowUnitDetail(class AEWUnitBase* InUnit);

	UFUNCTION(BlueprintCallable, Category = "UI")
	void HideUnitDetail();

protected:
	TWeakObjectPtr<class AEWUnitBase> DetailUnit;

// Hero selection (ring under player character)
protected:
	// 클릭으로 선택된 Hero. 커서가 벗어나도 다음 선택 변경 전까지 HoverRing 유지.
	// Hero가 선택된 경우에만 우클릭이 이동 명령으로 해석된다.
	TWeakObjectPtr<class AEWHero> SelectedHero;

	void SetHeroSelected(class AEWHero* Hero);
	void ClearHeroSelection();

// Item selection
protected:
	TWeakObjectPtr<AEWItemActor> SelectedItem;

	void SetItemSelected(AEWItemActor* Item);
	void ClearItemSelection();

// NPC Interaction Widget
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<class UUserWidget> ShopWidgetClass;

	UPROPERTY()
	TObjectPtr<class UUserWidget> ShopWidget;

	UFUNCTION(BlueprintCallable, Category = "UI")
	virtual void OpenShopUI(AEWNPCBase* TargetNPC) override;

	UFUNCTION(BlueprintCallable, Category = "UI")
	virtual void CloseShopUI() override;

};
