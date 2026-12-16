#include "EW/Construction/BVBuildingBase.h"
#include "EW/Forces/BVUnitBase.h"
#include "EW/Overhead/BVSpawnCooltimeBar.h"
#include "EW/Construction/BVBuildingData.h"
#include "EW/City/BVCityBase.h"
#include "EngineUtils.h"
#include "EW/Orders/BVPlayerController.h"
#include "Components/WidgetComponent.h"
#include "Components/BoxComponent.h"
#include "EW/Combat/BVHealthComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Perception/AIPerceptionStimuliSourceComponent.h"
#include "EW/Combat/CombatAttributeSet.h"
#include "Perception/AISense_Sight.h"
#include "EW/Contracts/BVCollision.h"
#include "EW/Forces/UnitStats.h"
#include "Kismet/GameplayStatics.h"
#include "EW/Overhead/UBVBuildingOverheadWidget.h"
#include "EW/Combat/GASTags.h"
#include "Components/DecalComponent.h"
#include "EW/Feedback/BVStaticHoverRingComponent.h"
#include "EW/Feedback/BVSelectionHighlightComponent.h"
#include "Materials/MaterialInterface.h"

ABVBuildingBase::ABVBuildingBase()
{
	PrimaryActorTick.bCanEverTick = true;

	// <--------------- Components ----------------> //
	// Root Component
	SceneRootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRootComponent;
	
	BoxComponent = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	BoxComponent->SetupAttachment(RootComponent);
	BoxComponent->InitBoxExtent(FVector(30.f, 30.f, 30.f));
	BoxComponent->SetCollisionProfileName(TEXT("Building"));
	BoxComponent->SetGenerateOverlapEvents(true);

	StaticMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StaticMesh"));
	StaticMeshComponent->SetupAttachment(RootComponent);
	// 마우스 호버 전용. 실루엣을 정확히 잡으려고 메시 자체의 콜리전 사용.
	// 게임플레이 충돌(Projectile/Pawn/Vision 등)은 BoxComponent가 담당.
	StaticMeshComponent->SetCollisionProfileName(TEXT("Hoverable"));
	// 다른 건물/거점의 호버 링이 이 메시 위에 투영되지 않도록 차단.
	StaticMeshComponent->SetReceivesDecals(false);

	// [GAS] ASC & Attributes

	ASC = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("ASC"));
	ASC->SetIsReplicated(true);

	CombatAttributes = CreateDefaultSubobject<UCombatAttributeSet>(TEXT("CombatAttributes"));

	// Stimuli Source Component
	StimuliSourceComponent = CreateDefaultSubobject<UAIPerceptionStimuliSourceComponent>(TEXT("StimuliSource"));

	// Health Component
	HealthComponent = CreateDefaultSubobject<UBVHealthComponent>(TEXT("HealthComponent"));

	// <--------------- Assets ----------------> //

	static ConstructorHelpers::FClassFinder<UGameplayEffect> InitStatGEClass(TEXT("/Script/Engine.Blueprint'/Game/GAS/GE/GE_InitStat.GE_InitStat_C'"));
	if (InitStatGEClass.Succeeded())
	{
		InitStatsEffect = InitStatGEClass.Class;
	}

	// <--------------- Widgets ----------------> //
	
	OverheadWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("OverheadWidget"));
	OverheadWidgetComponent->SetupAttachment(RootComponent);
	OverheadWidgetComponent->SetWidgetSpace(EWidgetSpace::World);
	OverheadWidgetComponent->SetDrawSize(FVector2D(120.f, 12.f));
	OverheadWidgetComponent->SetRelativeScale3D(FVector(1.f));
	OverheadWidgetComponent->SetUsingAbsoluteRotation(true);

	// <--------------- Hover Ring Decal ----------------> //
	// 바닥에 투영되는 호버 링. 머티리얼은 아래에서 기본 에셋을 자동 할당, 런타임에 MID로 래핑.
	HoverRingDecal = CreateDefaultSubobject<UDecalComponent>(TEXT("HoverRingDecal"));
	HoverRingDecal->SetupAttachment(RootComponent);
	// -90 Pitch: 데칼 박스의 +X(투영 방향)가 아래를 향함 → 바닥에 투영.
	HoverRingDecal->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
	HoverRingDecal->SetVisibility(false);
	HoverRingDecal->SetHiddenInGame(true);

	// 기본 링 머티리얼(소프트 참조). 에셋 없으면 BeginPlay에서 조용히 스킵.
	HoverRingMaterial = TSoftObjectPtr<UMaterialInterface>(
		FSoftObjectPath(TEXT("/Game/Materials/M_HoverRingDecal.M_HoverRingDecal")));

	// 새 StaticMesh 기반 링 ? 실제 렌더링 담당. 위 HoverRingDecal은 BP 호환성을 위해 남아있지만 미사용.
	StaticHoverRingComponent = CreateDefaultSubobject<UBVStaticHoverRingComponent>(TEXT("StaticHoverRingComponent"));
	StaticHoverRingComponent->SetupAttachment(RootComponent);

	SelectionHighlightComponent = CreateDefaultSubobject<UBVSelectionHighlightComponent>(TEXT("SelectionHighlightComponent"));
}

void ABVBuildingBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 호버 페이드(메시 MID + 오버레이 + 스텐실)는 파괴 여부와 무관하게 갱신.
	UpdateHoverAnim(DeltaTime);

	// If destroyed, do nothing
	if (bIsDestroyed) return;

	if (RespawnInterval <= 0.f) return;

	ElapsedTime += DeltaTime;
	
	float Percent = FMath::Fmod(ElapsedTime, RespawnInterval) / RespawnInterval;

	// 리스폰 프로그레스는 빌딩 상세 패널(BVBuildingDetailWidget)에서 표시.
}

void ABVBuildingBase::DestroyBuilding()
{
	bIsDestroyed = true;

	// Disable collisions
	if (BoxComponent)
		BoxComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (StaticMeshComponent)
		StaticMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Stop Respawn Timer
	GetWorldTimerManager().ClearTimer(SpawnTimerHandle);
	ElapsedTime = 0.0f;

	// 생산 중 펄스 off
	SetIsProducing(false);

	// Hide Widget
	if (OverheadWidgetComponent)
		OverheadWidgetComponent->SetVisibility(false);

	// Destroy
	SetLifeSpan(1.0f);

}

void ABVBuildingBase::FinishConstruction()
{

}

void ABVBuildingBase::HandleHealthDepleted()
{
	DestroyBuilding();
}

void ABVBuildingBase::HandleDamageReceived(const AActor* Attacker, float DamageAmount)
{
	// 기본 동작은 가해자 팀을 기록하는 것까지.
	// 파생 클래스(거점 등)는 이후 Super 호출 후 점령 로직을 더함.
	RecordDamageFrom(Attacker);
}

void ABVBuildingBase::RecordDamageFrom(const AActor* Attacker)
{
	if (!Attacker) return;

	if (const IGenericTeamAgentInterface* TeamAgent = Cast<const IGenericTeamAgentInterface>(Attacker))
	{
		const FGenericTeamId Id = TeamAgent->GetGenericTeamId();
		LastDamagerTeam = static_cast<EBVTeam>(Id.GetId());
		return;
	}

	// Pawn이면 컨트롤러에서도 확인
	if (const APawn* Pawn = Cast<APawn>(Attacker))
	{
		if (const AController* Controller = Pawn->GetController())
		{
			if (const IGenericTeamAgentInterface* ControllerAgent = Cast<const IGenericTeamAgentInterface>(Controller))
			{
				const FGenericTeamId Id = ControllerAgent->GetGenericTeamId();
				LastDamagerTeam = static_cast<EBVTeam>(Id.GetId());
			}
		}
	}
}

UAbilitySystemComponent* ABVBuildingBase::GetAbilitySystemComponent() const
{
	return ASC;	
}

void ABVBuildingBase::HandleHealthChangedForAudio(float NewHealthRatio)
{
	if (NewHealthRatio < PreviousHealthRatio)
	{
		// 거점은 기지가 아니라 점령 가능한 구조물 → 어나운스 비활성 (bPlayBaseUnderAttackAnnouncer=false).
		// 또한 팀 전환 직후 날아오던 잔여 투사체가 맞는 엣지 케이스도 이 플래그로 억제됨.
		if (bPlayBaseUnderAttackAnnouncer && TeamType == EBVTeam::Player)
		{
			if (ABVPlayerController* BVPC = Cast<ABVPlayerController>(GetWorld()->GetFirstPlayerController()))
			{
				BVPC->PlayAnnouncerVoice(EBVAnnouncerEvent::BaseUnderAttack);
			}
		}
	}

	PreviousHealthRatio = NewHealthRatio;
}

void ABVBuildingBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// 데이터 에셋이 할당되어 있고, 그 안에 건물 메시(BuildingMesh)가 설정되어 있다면
	if (BuildingData && StaticMeshComponent)
	{
		if (BuildingData->BuildingMesh)
		{
			StaticMeshComponent->SetStaticMesh(BuildingData->BuildingMesh);

			// 메시 바운딩 박스를 읽어서 피벗을 바닥 중앙으로 보정.
			// X/Y는 메시 중앙, Z는 바닥면이 Actor 원점(0,0,0)에 오도록 오프셋.
			const FBox MeshBounds = BuildingData->BuildingMesh->GetBoundingBox();
			const FVector MeshCenter = MeshBounds.GetCenter();
			StaticMeshComponent->SetRelativeLocation(FVector(-MeshCenter.X, -MeshCenter.Y, -MeshBounds.Min.Z));
		}

		// DA에서 Yaw 회전 오프셋 적용 (메시 방향 보정)
		StaticMeshComponent->SetRelativeRotation(FRotator(0.f, BuildingData->BuildingYaw, 0.f));

		// DA에서 균일 스케일 적용
		const float S = BuildingData->BuildingScale;
		SetActorScale3D(FVector(S));

		// 아이콘 정보도 동기화 (UI에서 바로 쓸 수 있도록)
		if (BuildingData->BuildingIcon)
		{
			BuildingIcon = BuildingData->BuildingIcon;
		}
	}

	if (StaticMeshComponent && StaticMeshComponent->GetStaticMesh() && BoxComponent)
	{
		const FBox MeshBounds = StaticMeshComponent->GetStaticMesh()->GetBoundingBox();
		const FVector MeshCenter = MeshBounds.GetCenter();
		BoxComponent->SetBoxExtent(MeshBounds.GetExtent());
		// 메시와 동일하게 바닥+중앙 피벗 보정
		BoxComponent->SetRelativeLocation(FVector(-MeshCenter.X, -MeshCenter.Y, -MeshBounds.Min.Z));
		// 메시와 동일한 Yaw 회전 적용
		const float YawOffset = BuildingData ? BuildingData->BuildingYaw : 0.f;
		BoxComponent->SetRelativeRotation(FRotator(0.f, YawOffset, 0.f));
	}
	
}

void ABVBuildingBase::FixPivotToBottom()
{
	if (!StaticMeshComponent || !StaticMeshComponent->GetStaticMesh()) return;

	const FBox MeshBounds = StaticMeshComponent->GetStaticMesh()->GetBoundingBox();
	const FVector MeshCenter = MeshBounds.GetCenter();
	const FVector Offset(-MeshCenter.X, -MeshCenter.Y, -MeshBounds.Min.Z);

	StaticMeshComponent->SetRelativeLocation(Offset);

	// DA Yaw 오프셋도 함께 반영
	const float YawOffset = BuildingData ? BuildingData->BuildingYaw : 0.f;
	StaticMeshComponent->SetRelativeRotation(FRotator(0.f, YawOffset, 0.f));

	if (BoxComponent)
	{
		BoxComponent->SetBoxExtent(MeshBounds.GetExtent());
		BoxComponent->SetRelativeLocation(Offset);
		BoxComponent->SetRelativeRotation(FRotator(0.f, YawOffset, 0.f));
	}

#if WITH_EDITOR
	// 에디터에서 변경 사항이 dirty로 마크되어 저장 시 반영되도록.
	Modify();
	if (StaticMeshComponent) StaticMeshComponent->Modify();
	if (BoxComponent) BoxComponent->Modify();
#endif
}

bool ABVBuildingBase::IsCombatTargetDestroyed_Implementation() const
{
	return bIsDestroyed;
}

UBVHealthComponent* ABVBuildingBase::GetCombatTargetHealthComponent_Implementation() const
{
	return HealthComponent;
}

void ABVBuildingBase::NotifyDamageReceived_Implementation(AActor* Attacker, float DamageAmount)
{
	HandleDamageReceived(Attacker, DamageAmount);
}

// Called when the game starts or when spawned
void ABVBuildingBase::BeginPlay()
{
	Super::BeginPlay();

	// 메시 로컬 바운딩 박스의 Top 중앙점을 월드로 변환 → 메시가 시각적으로 그려지는 위치 위
	// (BoxComponent나 RelativeLocation 상태에 의존하지 않음)
	FVector MeshTopCenterWorld = GetActorLocation();
	FVector MeshWorldExtent(50.f);
	if (StaticMeshComponent && StaticMeshComponent->GetStaticMesh())
	{
		const FBox LocalBox = StaticMeshComponent->GetStaticMesh()->GetBoundingBox();
		const FVector LocalTopCenter(LocalBox.GetCenter().X, LocalBox.GetCenter().Y, LocalBox.Max.Z);
		MeshTopCenterWorld = StaticMeshComponent->GetComponentTransform().TransformPosition(LocalTopCenter);
		MeshWorldExtent = StaticMeshComponent->Bounds.BoxExtent;
	}
	const FVector BoundsCenter = MeshTopCenterWorld;
	const float TopZ = MeshTopCenterWorld.Z;

	// [GAS] Initialize ASC

	if (ASC && CombatAttributes)
	{
		ASC->InitAbilityActorInfo(this, this);

		// Initialize Health Component
		if (HealthComponent)
		{
			HealthComponent->InitFromGAS(ASC, CombatAttributes);
			HealthComponent->OnHealthChangedUI.AddDynamic(this, &ABVBuildingBase::HandleHealthChangedForAudio);
			PreviousHealthRatio = HealthComponent->GetHealthRatio();
		}

		ApplyInitStatFromDataTable();
	}

	// Add StimuliSource
	StimuliSourceComponent->RegisterForSense(UAISense_Sight::StaticClass());
	StimuliSourceComponent->RegisterWithPerceptionSystem();

	// DA에 위젯 클래스가 지정되어 있으면 그걸 우선 사용
	if (BuildingData && BuildingData->OverheadWidgetClass)
	{
		OverheadWidgetClass = BuildingData->OverheadWidgetClass;
	}

	if (OverheadWidgetClass && OverheadWidgetComponent)
	{
		OverheadWidgetComponent->SetWidgetClass(OverheadWidgetClass);
	}
	
	// Building Overhead Widget
	if (OverheadWidgetComponent)
	{
		// 두께는 WBP의 WorldThickness 프로퍼티로 결정, 길이만 풋프린트에 비례.
		const FVector2D WidgetDesignSize(120.f, 12.f);

		// 먼저 UserWidget을 가져와서 WorldThickness 읽기 (없으면 기본 36)
		float WorldThickness = 36.f;
		if (UUserWidget* UserWidget = OverheadWidgetComponent->GetUserWidgetObject())
		{
			if (UUBVBuildingOverheadWidget* BuildingWidget = Cast<UUBVBuildingOverheadWidget>(UserWidget))
			{
				WorldThickness = BuildingWidget->WorldThickness;
			}
		}
		const float BaseScale = WorldThickness / WidgetDesignSize.Y; // DrawSize.Y(=12) × scale = WorldThickness

		const float BuildingFootprint = FMath::Max(MeshWorldExtent.X, MeshWorldExtent.Y) * 2.0f;
		const float TargetWorldWidth  = FMath::Max(BuildingFootprint * 1.0f, 40.f);
		const float TargetDrawWidth   = TargetWorldWidth / BaseScale;
		OverheadWidgetComponent->SetDrawSize(FVector2D(TargetDrawWidth, WidgetDesignSize.Y));
		OverheadWidgetComponent->SetWorldScale3D(FVector(BaseScale));

		OverheadWidgetComponent->SetPivot(FVector2D(0.5f, 1.0f));
		FVector WidgetLoc = BoundsCenter;
		WidgetLoc.Z = TopZ + 120.0f;  // 건물 위로 좀 더 띄우기
		OverheadWidgetComponent->SetWorldLocation(WidgetLoc);
		OverheadWidgetComponent->SetWorldRotation(FRotator(65.f, 180.f, 0.f));
		
		if (UUserWidget* UserWidget = OverheadWidgetComponent->GetUserWidgetObject())
		{
			OverheadWidget = Cast<UUBVBuildingOverheadWidget>(UserWidget);
			if (OverheadWidget)
			{
				OverheadWidget->InitWithHealthComponent(HealthComponent);
			}
		}

		// Tab으로 전역 off 상태라면 스폰 즉시 위젯 숨기기
		if (ABVPlayerController* BVPC = Cast<ABVPlayerController>(GetWorld()->GetFirstPlayerController()))
		{
			if (!BVPC->AreOverheadWidgetsVisible())
			{
				OverheadWidgetComponent->SetVisibility(false);
			}
		}
	}


	ElapsedTime = 0.0f;

	// 런타임에 IsProducing 파라미터를 조작하려면 MID 필요.
	InitDynamicMaterials();

	// 건물 전체가 다른 호버 링 데칼을 받지 않도록 일괄 차단.
	TArray<UPrimitiveComponent*> AllPrims;
	GetComponents<UPrimitiveComponent>(AllPrims);
	for (UPrimitiveComponent* Prim : AllPrims)
	{
		if (Prim)
		{
			Prim->SetReceivesDecals(false);
		}
	}

	// 호버 링 데칼 세팅: 메시 풋프린트 기준으로 크기 자동 계산 + MID 초기화.
	if (HoverRingDecal)
	{
		// 캘리브레이션 계수: 메시 바운딩 박스는 여백을 포함해서 실제 풋프린트보다 큼.
		// 시각적으로 맞는 기본값이 0.65라서 Padding에 곱함.
		constexpr float CalibrationFactor = 0.65f;

		// 메시 로컬 바운딩의 가로/세로 중 큰 쪽을 풋프린트로 사용.
		float LocalDiameter = 256.f;
		if (StaticMeshComponent && StaticMeshComponent->GetStaticMesh())
		{
			const FBox LocalBox = StaticMeshComponent->GetStaticMesh()->GetBoundingBox();
			const FVector Extent = LocalBox.GetExtent();
			const float Footprint = FMath::Max(Extent.X, Extent.Y) * 2.f;
			LocalDiameter = Footprint * HoverRingPadding * CalibrationFactor;
		}

		HoverRingDecal->DecalSize = FVector(HoverRingDepth, LocalDiameter, LocalDiameter);
		HoverRingDecal->SetRelativeLocation(HoverRingOffset);

		// 월드 지름 = 로컬 지름 × 액터 스케일. UV 두께 = 월드 두께 / 월드 지름 → 크기 무관 일정.
		const float ActorScale = GetActorScale3D().GetMax();
		const float WorldDiameter = LocalDiameter * FMath::Max(ActorScale, KINDA_SMALL_NUMBER);
		const float UVThickness = FMath::Clamp(HoverRingThickness / WorldDiameter, 0.002f, 0.3f);

		if (!HoverRingMaterial.IsNull())
		{
			if (UMaterialInterface* Src = HoverRingMaterial.LoadSynchronous())
			{
				HoverRingMID = UMaterialInstanceDynamic::Create(Src, this);
				HoverRingDecal->SetDecalMaterial(HoverRingMID);
				if (HoverRingMID)
				{
					HoverRingMID->SetScalarParameterValue(RingIntensityParamName, 0.f);
					HoverRingMID->SetVectorParameterValue(RingTintParamName, FLinearColor::White);
					HoverRingMID->SetScalarParameterValue(RingThicknessParamName, UVThickness);
				}
			}
		}
	}

	// City 반경 안에 들어와 있으면 OwningCity로 캐싱 ? SpawnUnit이 이걸 보고 게리슨 라우팅 결정.
	// (도시 자신은 ResolveOwningCity 내부에서 자기 자신을 owning city로 갖지 않도록 가드.)
	ResolveOwningCity();

	// DA에 OwningCity가 명시됐으면 자동 탐색 결과를 덮어씀 (수동 지정이 우선).
	// 도시 자신은 자기 자신/다른 도시를 OwningCity로 가질 수 없음.
	if (!Cast<ABVCityBase>(this) && BuildingData && !BuildingData->OwningCity.IsNull())
	{
		if (ABVCityBase* ManualCity = BuildingData->OwningCity.LoadSynchronous())
		{
			OwningCity = ManualCity;
		}
	}

	// OwningCity가 유효하면 시작 시 팀 상태를 동기화 + 이후 점령 변경 구독.
	// 규칙:
	//  - 도시가 이미 BeginPlay를 마쳤으면(점령된 상태 포함) 현재 City->TeamType을 그대로 신뢰.
	//    (런타임 건설 시 이 브랜치로 들어와 점령된 팀을 즉시 반영)
	//  - 아직 BeginPlay 전이면(초기 레벨 로드 레이스) City->BuildingData의 DA 초기 팀을 사용.
	if (ABVCityBase* City = OwningCity.Get())
	{
		if (City->HasActorBegunPlay())
		{
			TeamType = City->TeamType;
		}
		else if (City->BuildingData)
		{
			TeamType = City->BuildingData->TeamType;
		}
		else
		{
			TeamType = City->TeamType;
		}

		// 중복 바인딩 방지.
		City->OnCityTeamChanged.RemoveDynamic(this, &ABVBuildingBase::HandleOwningCityTeamChanged);
		City->OnCityTeamChanged.AddDynamic(this, &ABVBuildingBase::HandleOwningCityTeamChanged);

		// 점령된 도시 위에 새로 지은 건물이 도시 색을 그대로 따라가게 emission 동기화.
		ApplyOwningCityEmissionColor();
	}

	const bool bWillProduce = SpawnUnitClass && RespawnInterval > 0.f;

	// 생산 중 펄스 on/off 초기 상태 반영 (머티리얼에 IsProducing 파라미터 없어도 안전).
	SetIsProducing(bWillProduce);

	if (bWillProduce)
	{
		GetWorldTimerManager().SetTimer(
			SpawnTimerHandle,
			this,
			&ABVBuildingBase::SpawnUnit,
			RespawnInterval,
			true,
			RespawnInterval
			);
	}

}

void ABVBuildingBase::ResolveOwningCity()
{
	OwningCity.Reset();

	// 도시 자신은 owning city를 갖지 않는다 (자기 자신을 게리슨으로 잡으면 무한 루프 위험).
	if (Cast<ABVCityBase>(this)) return;

	UWorld* World = GetWorld();
	if (!World) return;

	const FVector MyLoc = GetActorLocation();

	// 자기 위치를 BuildRadius 안에 포함하는 도시 중 가장 가까운 것을 선택.
	// (반경이 겹치는 경우 발생 가능 ? 가장 가까운 도시 = 가장 자연스러운 owner.)
	ABVCityBase* BestCity = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();

	for (TActorIterator<ABVCityBase> It(World); It; ++It)
	{
		ABVCityBase* City = *It;
		if (!City) continue;
		if (!City->IsLocationWithinBuildRadius(MyLoc)) continue;

		const float DistSq = FVector::DistSquared2D(MyLoc, City->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			BestCity = City;
		}
	}

	if (BestCity)
	{
		OwningCity = BestCity;
	}
}

void ABVBuildingBase::HandleOwningCityTeamChanged(EBVTeam /*PrevTeam*/, EBVTeam NewTeam)
{
	// 도시의 소유 팀이 바뀌었으니 자기 팀도 따라간다.
	// TeamType은 GetGenericTeamId의 백킹 필드 ? 이 대입 하나로 AI 인지/데미지 필터까지 반영됨.
	TeamType = NewTeam;

	// 도시 점령자 변경 → 산하 건물 emission도 새 팀 색으로 갱신.
	ApplyOwningCityEmissionColor();
}


void ABVBuildingBase::ApplyInitStatFromDataTable()
{

	if (!BuildingData) return;

	BuildingName = BuildingData->BuildingName;
	VisionRadius = BuildingData->VisionRadius;

	if (TeamType == EBVTeam::Neutral)
	{
		TeamType = BuildingData->TeamType;
	}

	// 스폰 관련 필드는 bCanSpawnUnits가 true일 때만 DA 값 적용.
	// false면 DA의 잔존 데이터로 덮어쓰지 않는다.
	if (BuildingData->bCanSpawnUnits)
	{
		if (BuildingData->SpawnUnitClass)
		{
			SpawnUnitClass = BuildingData->SpawnUnitClass;
		}

		if (BuildingData->SpawnInterval > 0.f)
		{
			RespawnInterval = BuildingData->SpawnInterval;
		}
	}

	if (!ASC || !InitStatsEffect) return;

	FGameplayEffectContextHandle GEContext = ASC->MakeEffectContext();
	GEContext.AddSourceObject(this);

	FGameplayEffectSpecHandle GESpec = ASC->MakeOutgoingSpec(InitStatsEffect, 1.f, GEContext);
	if (!GESpec.IsValid()) return;

	GESpec.Data->SetSetByCallerMagnitude(FGameplayTag::RequestGameplayTag(TEXT("Data.MaxHealth")), BuildingData->MaxHealth);
	GESpec.Data->SetSetByCallerMagnitude(FGameplayTag::RequestGameplayTag(TEXT("Data.Health")), BuildingData->MaxHealth);

	// 공격력은 bCanAttack이 true일 때만 적용.
	if (BuildingData->bCanAttack)
	{
		GESpec.Data->SetSetByCallerMagnitude(FGameplayTag::RequestGameplayTag(TEXT("Data.Damage")), BuildingData->Damage);
	}

	ASC->ApplyGameplayEffectSpecToSelf(*GESpec.Data.Get());

}
