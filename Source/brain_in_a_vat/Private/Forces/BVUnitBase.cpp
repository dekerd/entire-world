#include "EW/Forces/BVUnitBase.h"
#include "EW/Forces/BVUnitData.h"
#include "EW/Navigation/BVAIController.h"
#include "Navigation/PathFollowingComponent.h" // FPathFollowingRequestResult 완전 정의 (MoveTo 반환형)
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "EW/Combat/CombatAttributeSet.h"
#include "Components/CapsuleComponent.h"
#include "AbilitySystemInterface.h"
#include "EW/Combat/GASTags.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BrainComponent.h"
#include "EW/Feedback/BVAnimInstance.h"
#include "EW/Contracts/BVCollision.h"
#include "Components/WidgetComponent.h"
#include "EW/Combat/BVHealthComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "EW/Contracts/BVPlayerPorts.h"
#include "EW/Contracts/BVCombatTargetInterface.h"
#include "EW/Overhead/BVUnitOverheadWidget.h"
#include "EngineUtils.h"

ABVUnitBase::ABVUnitBase()
{
	// AI
	AIControllerClass = ABVAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	// Capsule ? Unit 프리셋으로 통일 (Pawn 타입, Building/Player Block, Projectile Overlap 등)
	GetCapsuleComponent()->InitCapsuleSize(30.f, 42.0f);
	GetCapsuleComponent()->SetCollisionProfileName(TEXT("Unit"));

	// Mesh ? 마우스 호버 전용
	float CapsuleHalfHeight = GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, -CapsuleHalfHeight), FRotator(0.0f, -90.0f, 0.0f));
	GetMesh()->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	GetMesh()->SetCollisionProfileName(TEXT("Hoverable"));

	// Movement
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->bUseControllerDesiredRotation = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	GetCharacterMovement()->JumpZVelocity = 400.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 150.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;

	GetCharacterMovement()->bUseRVOAvoidance = true;
	GetCharacterMovement()->AvoidanceConsiderationRadius = 200.f;

	// HealthComponent
	HealthComponent = CreateDefaultSubobject<UBVHealthComponent>(TEXT("HealthComponent"));

	// <------------ Widgets ------------>
	// Unit Overhead Widget
	OverheadWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("OverheadWidgetComponent"));
	OverheadWidgetComponent->SetupAttachment(RootComponent);

	OverheadWidgetComponent->SetWidgetSpace(EWidgetSpace::World);
	OverheadWidgetComponent->SetDrawSize(FVector2D(150.f, 20.f));
	OverheadWidgetComponent->SetRelativeScale3D(FVector(0.5f, 0.5f, 0.5f)); // 이 값을 조절하여 게임 내 위젯 크기를 맞추세요.
	OverheadWidgetComponent->SetUsingAbsoluteRotation(true); // 유닛이 회전해도 위젯은 돌아가지 않도록 고정!

	// Gameplay Ability System (GAS)
	ASC = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("ASC"));
	ASC->SetIsReplicated(true);
	ASC->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	CombatAttributes = CreateDefaultSubobject<UCombatAttributeSet>(TEXT("CombatAttributes"));

	static ConstructorHelpers::FClassFinder<UGameplayEffect> InitStatGEClass(TEXT("/Script/Engine.Blueprint'/Game/GAS/GE/GE_InitStat.GE_InitStat_C'"));
	if (InitStatGEClass.Succeeded())
	{
		InitStatsEffect = InitStatGEClass.Class;
	}

	static ConstructorHelpers::FClassFinder<UGameplayEffect> DamageGEClass(TEXT("/Script/Engine.Blueprint'/Game/GAS/GE/GE_MeleeDamage.GE_MeleeDamage_C'"));
	if (DamageGEClass.Succeeded())
	{
		DamageEffect = DamageGEClass.Class;
	}

}

void ABVUnitBase::FixPivotToBottom()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	UCapsuleComponent* Capsule = GetCapsuleComponent();
	if (!MeshComp || !Capsule || !MeshComp->GetSkeletalMeshAsset()) return;

	const float HalfHeight = Capsule->GetUnscaledCapsuleHalfHeight();
	const FBoxSphereBounds& MeshBounds = MeshComp->GetSkeletalMeshAsset()->GetBounds();
	const float MeshMinZ = MeshBounds.Origin.Z - MeshBounds.BoxExtent.Z;
	const float ZOffset = -HalfHeight - MeshMinZ;

	const FVector CurrentLoc = MeshComp->GetRelativeLocation();
	MeshComp->SetRelativeLocation(FVector(CurrentLoc.X, CurrentLoc.Y, ZOffset));

#if WITH_EDITOR
	Modify();
	MeshComp->Modify();
#endif
}

void ABVUnitBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// 에디터 뷰포트에서 UnitData가 할당되어 있다면 메쉬와 애니메이션을 즉시 적용!
	if (UnitData)
	{
		if (UnitData->UnitMesh)
		{
			GetMesh()->SetSkeletalMeshAsset(UnitData->UnitMesh);
		}

		if (UnitData->AnimClass)
		{
			GetMesh()->SetAnimInstanceClass(UnitData->AnimClass);
		}
	}

	// 메시의 발을 캡슐 바닥에 맞춰 자동 보정.
	// 피벗이 발에 있든(Min.Z=0) 중앙에 있든(Min.Z<0) 올바른 Z 오프셋을 계산.
	// mesh.Z = -CapsuleHalfHeight - MeshBounds.Min.Z
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		if (USkeletalMesh* SkelMesh = MeshComp->GetSkeletalMeshAsset())
		{
			if (UCapsuleComponent* Capsule = GetCapsuleComponent())
			{
				const float HalfHeight = Capsule->GetUnscaledCapsuleHalfHeight();
				const FBoxSphereBounds& MeshBounds = SkelMesh->GetBounds();
				const float MeshMinZ = MeshBounds.Origin.Z - MeshBounds.BoxExtent.Z;
				const float ZOffset = -HalfHeight - MeshMinZ;

				const FVector CurrentLoc = MeshComp->GetRelativeLocation();
				MeshComp->SetRelativeLocation(FVector(CurrentLoc.X, CurrentLoc.Y, ZOffset));
			}
		}
	}
}


// Called when the game starts or when spawned
void ABVUnitBase::BeginPlay()
{
	Super::BeginPlay();

	// [Perf] URO + OnlyTickMontagesWhenNotRendered는 BVCharacterBase 생성자에서 설정됨.
	// fog로 가려진 유닛은 렌더링 안 돼 본 refresh가 스킵된다.

	// Get the height of the autobot
	float TopZ = GetActorLocation().Z;
	if (GetCapsuleComponent())
	{
		TopZ += GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	}


	// Disable Jitter Effect of Hovering
	UKismetSystemLibrary::ExecuteConsoleCommand(GetWorld(), TEXT("r.CustomDepthTemporalAAJitter 0"));

	GetMesh()->SetCollisionProfileName(TEXT("Hoverable"));

	// Setting Team Information
	AAIController* AIController = Cast<AAIController>(GetController());

	// [GAS] Initialize ASC
	if (ASC && CombatAttributes)
	{
		ASC->InitAbilityActorInfo(this, this);

		// Initialize Health Component
		if (HealthComponent)
		{
			HealthComponent->InitFromGAS(ASC, CombatAttributes);
		}

		// Initialize GAS stats from DataAsset
		ApplyInitStatFromDataAsset();

	}

	// Setting Widget
	if (OverheadWidgetClass && OverheadWidgetComponent)
	{
		OverheadWidgetComponent->SetWidgetClass(OverheadWidgetClass);
		OverheadWidgetComponent->InitWidget();
	}

	if (OverheadWidgetComponent)
	{
		// [수정된 부분] BP 설정을 무시하고 BeginPlay에서 강제 덮어쓰기!
		OverheadWidgetComponent->SetWidgetSpace(EWidgetSpace::World);
		OverheadWidgetComponent->SetUsingAbsoluteRotation(true);
		OverheadWidgetComponent->SetWorldRotation(FRotator(65.f, 180.f, 0.f)); // 카메라 정면 응시

		// 두께는 WBP의 WorldThickness 프로퍼티로 결정, 길이만 유닛 지름에 비례.
		const FVector2D WidgetDesignSize(120.f, 12.f);

		float WorldThickness = 12.f;
		if (UUserWidget* UserWidget = OverheadWidgetComponent->GetUserWidgetObject())
		{
			if (UBVUnitOverheadWidget* UnitWidget = Cast<UBVUnitOverheadWidget>(UserWidget))
			{
				WorldThickness = UnitWidget->WorldThickness;
			}
		}
		const float BaseScale = WorldThickness / WidgetDesignSize.Y;

		const float UnitDiameter     = GetCapsuleComponent() ? GetCapsuleComponent()->GetScaledCapsuleRadius() * 2.0f : 60.f;
		const float TargetWorldWidth = FMath::Max(UnitDiameter * 1.0f, 40.f);
		const float TargetDrawWidth  = TargetWorldWidth / BaseScale;
		OverheadWidgetComponent->SetDrawSize(FVector2D(TargetDrawWidth, WidgetDesignSize.Y));
		OverheadWidgetComponent->SetWorldScale3D(FVector(BaseScale));

		OverheadWidgetComponent->SetPivot(FVector2D(0.5f, 1.0f));
		FVector WidgetLoc = GetActorLocation();
		WidgetLoc.Z = TopZ + 20.0f;  // 이름이 없으니 머리 바로 위로 가깝게
		OverheadWidgetComponent->SetWorldLocation(WidgetLoc);

		if (UUserWidget* UserWidget = OverheadWidgetComponent->GetUserWidgetObject())
		{
			if (UBVUnitOverheadWidget* OverheadWidget = Cast<UBVUnitOverheadWidget>(UserWidget))
			{
				OverheadWidget->InitWithHealthComponent(HealthComponent);
			}
		}

		// Tab으로 전역 off 상태라면 스폰 즉시 위젯 숨기기
		if (IBVPlayerView* BVPC = Cast<IBVPlayerView>(GetWorld()->GetFirstPlayerController()))
		{
			if (!BVPC->AreOverheadWidgetsVisible())
			{
				OverheadWidgetComponent->SetVisibility(false);
			}
		}
	}

	// Setting Material

	FadeMIDs.Empty();
	USkeletalMeshComponent* MeshComp = GetMesh();
	int32 MatCount = MeshComp->GetNumMaterials();
	for (int32 i = 0; i < MatCount; ++i)
	{
		UMaterialInstanceDynamic* MID = MeshComp->CreateAndSetMaterialInstanceDynamic(i);
		if (MID)
		{
			MID->SetScalarParameterValue(TEXT("Opacity"), 1.0f);
			FadeMIDs.Add(MID);
		}
	}
}

void ABVUnitBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsFading)
	{
		FadeElapsed += DeltaTime;
		float Alpha = FMath::Clamp(FadeElapsed/FadeDuration, 0.0f, 1.0f);

		float NewOpacity = 1.0f - Alpha;
		for (UMaterialInstanceDynamic* MID : FadeMIDs)
		{
			if (MID) {MID->SetScalarParameterValue(TEXT("Opacity"), NewOpacity);}
		}

	}

	TickCommandArrival();

	// 원거리 유닛은 쿨다운 기반으로 자동 발사 (애님 노티파이와 무관)
	TickRangedAttack(DeltaTime);

}

void ABVUnitBase::StartFadeOut()
{
	if (bIsFading) return;

	bIsFading = true;
	FadeElapsed = 0.0f;

}

void ABVUnitBase::OnAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
	{
		AnimInstance->OnMontageEnded.RemoveDynamic(this, &ABVUnitBase::OnAttackMontageEnded);
	}

	AAIController* AIController = Cast<AAIController>(GetController());
	OnAttackFinished.Broadcast(AIController);
}

void ABVUnitBase::PlayFootstepSound()
{
	if (FootstepSounds.Num() > 0)
	{
		int32 RandomIndex = FMath::RandRange(0, FootstepSounds.Num()-1);
		UGameplayStatics::PlaySoundAtLocation(this, FootstepSounds[RandomIndex], GetActorLocation(), FootstepSoundVolume);
	}
}

void ABVUnitBase::PlayAttackSound()
{
	if (AttackSounds.Num() > 0)
	{
		int32 RandomIndex = FMath::RandRange(0, AttackSounds.Num()-1);
		UGameplayStatics::PlaySoundAtLocation(this, AttackSounds[RandomIndex], GetActorLocation(), AttackSoundVolume);
	}
}

UAbilitySystemComponent* ABVUnitBase::GetAbilitySystemComponent() const
{
	return ASC;
}

bool ABVUnitBase::IsUnitDead() const
{
	return bIsDead;
}

float ABVUnitBase::GetUnitVisionRadius() const
{
	return VisionRadius;
}

UBVHealthComponent* ABVUnitBase::GetUnitHealthComponent() const
{
	return HealthComponent.Get();
}

bool ABVUnitBase::IsSelectable_Implementation() const
{
	return !bIsDead && !IsActorBeingDestroyed();
}

bool ABVUnitBase::IsCombatTargetDestroyed_Implementation() const
{
	return bIsDead;
}

UBVHealthComponent* ABVUnitBase::GetCombatTargetHealthComponent_Implementation() const
{
	return HealthComponent;
}

void ABVUnitBase::NotifyDamageReceived_Implementation(AActor* Attacker, float DamageAmount)
{
}

// EW: DP-UNITS
void ABVUnitBase::ApplyInitStatFromDataAsset()
{
	if (!ASC || !UnitData || !CombatAttributes)
	{
		return;
	}

	if (UnitData->OverheadWidgetClass)
	{
		OverheadWidgetClass = UnitData->OverheadWidgetClass;
	}

	if (GetGenericTeamId() == FGenericTeamId::NoTeam && UnitData->TeamType != EBVTeam::Neutral)
	{
		SetGenericTeamId(FGenericTeamId(static_cast<uint8>(UnitData->TeamType)));
	}

	if (UnitData->UnitMesh)
	{
		GetMesh()->SetSkeletalMeshAsset(UnitData->UnitMesh);
	}

	if (UnitData->AnimClass)
	{
		GetMesh()->SetAnimInstanceClass(UnitData->AnimClass);
	}

	VisionRadius = UnitData->VisionRadius;
	AttackMontage = UnitData->AttackMontage;
	DeathMontage  = UnitData->DeathMontage;

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->MaxWalkSpeed = UnitData->MovementSpeed;
	}

	// --- 초기 Attribute 세팅: GE SetByCaller 체인 대신 직접 Base Value 세팅 ---
	// MaxHealth를 먼저 세팅해야 Health Clamp가 올바르게 동작함.
	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetMaxHealthAttribute(),   UnitData->MaxHealth);
	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetMaxManaAttribute(),     UnitData->MaxMana);
	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetHealthAttribute(),      UnitData->MaxHealth);
	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetManaAttribute(),        UnitData->MaxMana);
	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetHealthRegenAttribute(), UnitData->HealthRegen);
	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetManaRegenAttribute(),   UnitData->ManaRegen);
	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetDamageAttribute(),      UnitData->Damage);
	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetDefenseAttribute(),     UnitData->Defense);
	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetAttackSpeedAttribute(), UnitData->AttackSpeed);
	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetAttackRangeAttribute(), UnitData->AttackRange);
	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetMovementSpeedAttribute(), UnitData->MovementSpeed);
}

void ABVUnitBase::Dead()
{

	if (bIsDead) return;
	bIsDead = true;

	// Stop Any playing montage
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance)
	{
		AnimInstance->Montage_Stop(0.2f);
	}

	// Stop Movement
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->DisableMovement();
	}
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Set AnimInstance bIsDead to 1
	if (UBVAnimInstance* BVAnim = Cast<UBVAnimInstance>(GetMesh()->GetAnimInstance()))
	{
		BVAnim->SetIsDead();
	}

	// Stop AI
	if (ABVAIController* AIController = Cast<ABVAIController>(GetController()) )
	{
		if (UBrainComponent* BrainComp = AIController->GetBrainComponent())
		{
			BrainComp->StopLogic(TEXT("Dead"));
		}

		AIController->StopMovement();
	}

	// Hide Widget ? 쓰러지는 즉시 제거
	if (OverheadWidgetComponent)
	{
		OverheadWidgetComponent->SetVisibility(false, true);
		OverheadWidgetComponent->SetHiddenInGame(true, true);
		OverheadWidgetComponent->DestroyComponent();
		OverheadWidgetComponent = nullptr;
	}

	// 죽자마자 페이드 시작 → 2초 안에 사라짐
	StartFadeOut();

	HandleDeathRewards();

	// Destroy this object
	FTimerHandle DeadTimerHandle;
	SetLifeSpan(2.0f);

	// Death Sound

	if (DeathSounds)
	{
		UGameplayStatics::PlaySoundAtLocation(this, DeathSounds, GetActorLocation(), DeathSoundVolume);
	}

}

void ABVUnitBase::HandleDeathRewards()
{
}
