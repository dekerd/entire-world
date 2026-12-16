#include "EW/Hero/EWHero.h"
#include "EW/Forces/EWUnitData.h"
#include "EW/Hero/EWHeroData.h"
#include "EW/Feedback/EWStaticHoverRingComponent.h"
#include "EW/Feedback/EWSelectionHighlightComponent.h"
#include "Components/PrimitiveComponent.h"
#include "AIController.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/SphereComponent.h"
#include "EW/Contracts/EWCollision.h"
#include "EW/Contracts/EWCombatTargetInterface.h"
#include "Kismet/GameplayStatics.h"
#include "EW/Hero/EWPlayerData.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "AbilitySystemComponent.h"
#include "EW/Combat/EWCombatAttributeSet.h"
#include "EW/Combat/EWHealthComponent.h"
#include "Perception/AIPerceptionStimuliSourceComponent.h"
#include "Perception/AISense_Sight.h"
#include "Perception/AISense_Damage.h"
#include "Components/WidgetComponent.h"
#include "EW/Overhead/EWUnitOverheadWidget.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"

AEWHero::AEWHero()
{
	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	TeamType = EEWTeam::Player;
	bMoveOnlyByPlayerCommand = true;
	SupplyDecayPerSecond = 0.0f;
	StarvationDamagePerSecond = 0.0f;

	// Capsule — PlayerCharacter 프리셋 (Player 타입, Unit/Building Block, Projectile/Item Overlap 등)
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);
	GetCapsuleComponent()->SetCollisionProfileName(TEXT("PlayerCharacter"));
	GetCapsuleComponent()->SetNotifyRigidBodyCollision(true); // For OnHit

	// Movement

	//// Make the character aligned to the input direction
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);
	
	GetCharacterMovement()->JumpZVelocity = 400.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 400.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;

	// Mesh
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -96.f), FRotator(0.f, -90.f, 0.f));
	GetMesh()->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// AI Controller
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AAIController::StaticClass();

	/*
	// Camera
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);

	CameraBoom->TargetArmLength = 1300.0f;
	CameraBoom->SetRelativeRotation(FRotator(-65.f, 0.f, 0.f));
	CameraBoom->bUsePawnControlRotation = false;
	CameraBoom->bDoCollisionTest = false;
	
	// --> For Quarter View
	CameraBoom->bInheritPitch = false;
	CameraBoom->bInheritYaw   = false;
	CameraBoom->bInheritRoll  = false;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	Camera->bUsePawnControlRotation = false;
	// Camera->ProjectionMode = ECameraProjectionMode::Orthographic;
	*/

	// Attack Sphere
	VisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("VisionRadius"));
	VisionSphere->SetupAttachment(RootComponent);
	VisionSphere->InitSphereRadius(VisionRadius);
	
	VisionSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	VisionSphere->SetCollisionObjectType(ECC_WorldDynamic);
	VisionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	VisionSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	VisionSphere->SetCollisionResponseToChannel(ECC_Building, ECR_Overlap);
	VisionSphere->SetGenerateOverlapEvents(true);

	// Weapon Cooltime
	// WeaponCoolTime.Init(0.0f, 5);

	if (ASC)
	{
		ASC->SetIsReplicated(false);
	}

	// --- AI Perception Stimuli (적이 시야로 감지) ---
	StimuliSourceComponent = CreateDefaultSubobject<UAIPerceptionStimuliSourceComponent>(TEXT("StimuliSource"));
	StimuliSourceComponent->bAutoRegister = true;
	StimuliSourceComponent->RegisterForSense(UAISense_Sight::StaticClass());
	StimuliSourceComponent->RegisterForSense(UAISense_Damage::StaticClass());

	if (OverheadWidgetComponent)
	{
		OverheadWidgetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}

UAbilitySystemComponent* AEWHero::GetAbilitySystemComponent() const
{
	return ASC;
}

bool AEWHero::IsUnitDead() const
{
	return bIsDead;
}

float AEWHero::GetUnitVisionRadius() const
{
	return VisionRadius;
}

UEWHealthComponent* AEWHero::GetUnitHealthComponent() const
{
	return HealthComponent.Get();
}

// EW: DP-HERO
void AEWHero::IssueUnitMoveCommand(const FVector& Destination)
{
	if (bIsDead)
	{
		return;
	}

	if (AController* UnitController = GetController())
	{
		UAIBlueprintHelperLibrary::SimpleMoveToLocation(UnitController, Destination);
	}
}

void AEWHero::IssueUnitAttackMoveCommand(const FVector& Destination)
{
	// Hero auto-fire is always active, so attack-move currently shares move behavior.
	IssueUnitMoveCommand(Destination);
}

void AEWHero::StopUnitCommand()
{
	if (AController* UnitController = GetController())
	{
		UnitController->StopMovement();
	}

	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->StopMovementImmediately();
		Move->Velocity = FVector::ZeroVector;
	}
}

void AEWHero::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	ApplyPresentationFromDataAsset();
}

const UEWPlayerData* AEWHero::GetResolvedHeroData() const
{
	return HeroData ? HeroData.Get() : PlayerData.Get();
}

void AEWHero::ApplyPresentationFromDataAsset()
{
	const UEWPlayerData* ResolvedHeroData = GetResolvedHeroData();
	if (!ResolvedHeroData && !UnitData)
	{
		return;
	}

	if (!ResolvedHeroData)
	{
		if (UnitData->OverheadWidgetClass)
		{
			OverheadWidgetClass = UnitData->OverheadWidgetClass;
		}

		if (USkeletalMeshComponent* MeshComp = GetMesh())
		{
			if (UnitData->UnitMesh)
			{
				MeshComp->SetSkeletalMeshAsset(UnitData->UnitMesh);
			}

			if (UnitData->AnimClass)
			{
				MeshComp->SetAnimationMode(EAnimationMode::AnimationBlueprint);
				MeshComp->SetAnimInstanceClass(UnitData->AnimClass);
			}

			if (const USkeletalMesh* MeshAsset = MeshComp->GetSkeletalMeshAsset())
			{
				if (const UCapsuleComponent* Capsule = GetCapsuleComponent())
				{
					const FBoxSphereBounds Bounds = MeshAsset->GetBounds();
					const float MeshMinZ = Bounds.Origin.Z - Bounds.BoxExtent.Z;
					const float ZOffset = -Capsule->GetUnscaledCapsuleHalfHeight() - MeshMinZ;
					const FVector CurrentLocation = MeshComp->GetRelativeLocation();
					MeshComp->SetRelativeLocation(FVector(CurrentLocation.X, CurrentLocation.Y, ZOffset));
				}
			}
		}
		return;
	}

	const float Scale = FMath::Max(ResolvedHeroData->CharacterScale, KINDA_SMALL_NUMBER);
	const float ScaledCapsuleHalfHeight = ResolvedHeroData->CapsuleHalfHeight * Scale;

	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->InitCapsuleSize(ResolvedHeroData->CapsuleRadius * Scale, ScaledCapsuleHalfHeight);
	}

	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		if (ResolvedHeroData->CharacterMesh)
		{
			MeshComp->SetSkeletalMeshAsset(ResolvedHeroData->CharacterMesh);
		}

		if (ResolvedHeroData->AnimClass)
		{
			MeshComp->SetAnimationMode(EAnimationMode::AnimationBlueprint);
			MeshComp->SetAnimInstanceClass(ResolvedHeroData->AnimClass);
		}

		FVector MeshRelativeLocation = ResolvedHeroData->MeshGroundOffset;
		if (const USkeletalMesh* MeshAsset = MeshComp->GetSkeletalMeshAsset())
		{
			const FBoxSphereBounds Bounds = MeshAsset->GetBounds();
			const FVector BottomCenterLocal(Bounds.Origin.X, Bounds.Origin.Y, Bounds.Origin.Z - Bounds.BoxExtent.Z);
			const FVector BottomCenterAfterScaleAndRotation =
				ResolvedHeroData->MeshRelativeRotation.RotateVector(BottomCenterLocal * Scale);
			const FVector CapsuleBottom(0.f, 0.f, -ScaledCapsuleHalfHeight);
			MeshRelativeLocation = CapsuleBottom - BottomCenterAfterScaleAndRotation + ResolvedHeroData->MeshGroundOffset;
		}

		MeshComp->SetRelativeLocationAndRotation(MeshRelativeLocation, ResolvedHeroData->MeshRelativeRotation);
		MeshComp->SetRelativeScale3D(FVector(Scale));
	}
}

// Called when the game starts or when spawned
void AEWHero::BeginPlay()
{
	Super::BeginPlay();

	if (VisionSphere)
	{
		VisionSphere->SetSphereRadius(VisionRadius);
		VisionSphere->OnComponentBeginOverlap.AddDynamic(this, &AEWHero::OnVisionRadiusBeginOverlap);
		VisionSphere->OnComponentEndOverlap.AddDynamic(this, &AEWHero::OnVisionRadiusEndOverlap);

		// 바인딩 이전에 이미 겹쳐 있던 액터들(주로 레벨 배치 건물)은 초기 BeginOverlap
		// 이벤트를 놓치므로 여기서 수동으로 처리.
		TArray<AActor*> AlreadyOverlapping;
		VisionSphere->GetOverlappingActors(AlreadyOverlapping);
		for (AActor* Actor : AlreadyOverlapping)
		{
			if (Actor && Actor != this)
			{
				OnVisionRadiusBeginOverlap(VisionSphere, Actor, nullptr, 0, false, FHitResult());
			}
		}
	}

	// --- GAS 초기화 ---
	if (ASC)
	{
		ASC->InitAbilityActorInfo(this, this);
	}

	// --- PlayerData 스탯 주입 ---
	ApplyInitStatFromDataAsset();
	BindMovementSpeedAttribute();
	ApplyMovementSpeedToMovementComponent(GetMovementSpeed());

	// --- HealthComponent 바인딩 ---
	if (HealthComponent)
	{
		HealthComponent->InitFromGAS(ASC, CombatAttributes);
	}

	// --- Overhead Health Bar Widget ---
	const UEWPlayerData* ResolvedHeroData = GetResolvedHeroData();
	TSubclassOf<UUserWidget> HeroOverheadWidgetClass = nullptr;
	if (ResolvedHeroData && ResolvedHeroData->OverheadWidgetClass)
	{
		HeroOverheadWidgetClass = ResolvedHeroData->OverheadWidgetClass;
	}
	else if (UnitData && UnitData->OverheadWidgetClass)
	{
		HeroOverheadWidgetClass = UnitData->OverheadWidgetClass;
	}

	if (OverheadWidgetComponent && HeroOverheadWidgetClass)
	{
		OverheadWidgetComponent->SetWidgetClass(HeroOverheadWidgetClass);
		OverheadWidgetComponent->InitWidget();

		OverheadWidgetComponent->SetWidgetSpace(EWidgetSpace::World);
		OverheadWidgetComponent->SetUsingAbsoluteRotation(true);
		OverheadWidgetComponent->SetWorldRotation(FRotator(65.f, 180.f, 0.f));

		// 캡슐 머리 위로 위치 보정
		const float TopZ = GetCapsuleComponent()
			? GetActorLocation().Z + GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 30.f
			: GetActorLocation().Z + 120.f;
		FVector WidgetLoc = GetActorLocation();
		WidgetLoc.Z = TopZ;
		OverheadWidgetComponent->SetWorldLocation(WidgetLoc);
		OverheadWidgetComponent->SetPivot(FVector2D(0.5f, 1.0f));

		if (UUserWidget* UserWidget = OverheadWidgetComponent->GetUserWidgetObject())
		{
			if (UEWUnitOverheadWidget* OverheadWidget = Cast<UEWUnitOverheadWidget>(UserWidget))
			{
				OverheadWidget->InitWithHealthComponent(HealthComponent);
			}
		}
	}
}

void AEWHero::ApplyInitStatFromDataAsset()
{
	if (!ASC || !CombatAttributes)
	{
		return;
	}

	// Called when the game starts or when spawned
	ApplyPresentationFromDataAsset();

	const UEWPlayerData* ResolvedHeroData = GetResolvedHeroData();
	const float MaxHP   = ResolvedHeroData ? ResolvedHeroData->MaxHealth     : (UnitData ? UnitData->MaxHealth     : 500.f);
	const float HPRegen = ResolvedHeroData ? ResolvedHeroData->HealthRegen   : (UnitData ? UnitData->HealthRegen   : 0.f);
	const float MaxMP   = ResolvedHeroData ? ResolvedHeroData->MaxMana       : (UnitData ? UnitData->MaxMana       : 100.f);
	const float MPRegen = ResolvedHeroData ? ResolvedHeroData->ManaRegen     : (UnitData ? UnitData->ManaRegen     : 0.f);
	const float Dmg     = ResolvedHeroData ? ResolvedHeroData->Damage        : (UnitData ? UnitData->Damage        : 20.f);
	const float Def     = ResolvedHeroData ? ResolvedHeroData->Defense       : (UnitData ? UnitData->Defense       : 5.f);
	const float AS      = ResolvedHeroData ? ResolvedHeroData->AttackSpeed   : (UnitData ? UnitData->AttackSpeed   : 1.f);
	const float AR      = ResolvedHeroData ? ResolvedHeroData->AttackRange   : (UnitData ? UnitData->AttackRange   : 1500.f);
	const float MS      = ResolvedHeroData ? ResolvedHeroData->MovementSpeed : (UnitData ? UnitData->MovementSpeed : 600.f);
	VisionRadius        = ResolvedHeroData ? ResolvedHeroData->VisionRadius  : (UnitData ? UnitData->VisionRadius  : VisionRadius);

	if (!ResolvedHeroData && UnitData)
	{
		if (UnitData->OverheadWidgetClass)
		{
			OverheadWidgetClass = UnitData->OverheadWidgetClass;
		}
		if (UnitData->TeamType != EEWTeam::Neutral)
		{
			TeamType = UnitData->TeamType;
			SetGenericTeamId(FGenericTeamId(static_cast<uint8>(TeamType)));
		}
		AttackMontage = UnitData->AttackMontage;
		DeathMontage = UnitData->DeathMontage;
	}

	ASC->SetNumericAttributeBase(UEWCombatAttributeSet::GetMaxHealthAttribute(),     MaxHP);
	ASC->SetNumericAttributeBase(UEWCombatAttributeSet::GetHealthAttribute(),        MaxHP);
	ASC->SetNumericAttributeBase(UEWCombatAttributeSet::GetHealthRegenAttribute(),   HPRegen);
	ASC->SetNumericAttributeBase(UEWCombatAttributeSet::GetMaxManaAttribute(),       MaxMP);
	ASC->SetNumericAttributeBase(UEWCombatAttributeSet::GetManaAttribute(),          MaxMP);
	ASC->SetNumericAttributeBase(UEWCombatAttributeSet::GetManaRegenAttribute(),     MPRegen);
	ASC->SetNumericAttributeBase(UEWCombatAttributeSet::GetDamageAttribute(),        Dmg);
	ASC->SetNumericAttributeBase(UEWCombatAttributeSet::GetDefenseAttribute(),       Def);
	ASC->SetNumericAttributeBase(UEWCombatAttributeSet::GetAttackSpeedAttribute(),   AS);
	ASC->SetNumericAttributeBase(UEWCombatAttributeSet::GetAttackRangeAttribute(),   AR);
	ASC->SetNumericAttributeBase(UEWCombatAttributeSet::GetMovementSpeedAttribute(), MS);

	if (GetCharacterMovement())
	{
		ApplyMovementSpeedToMovementComponent(MS);
		if (ResolvedHeroData)
		{
			GetCharacterMovement()->RotationRate = FRotator(0.f, ResolvedHeroData->RotationRateYaw, 0.f);
			GetCharacterMovement()->JumpZVelocity = ResolvedHeroData->JumpZVelocity;
			GetCharacterMovement()->AirControl = ResolvedHeroData->AirControl;
			GetCharacterMovement()->BrakingDecelerationWalking = ResolvedHeroData->BrakingDecelerationWalking;
			GetCharacterMovement()->MinAnalogWalkSpeed = ResolvedHeroData->MinAnalogWalkSpeed;
		}
	}

	if (VisionSphere)
	{
		VisionSphere->SetSphereRadius(VisionRadius, true);
		VisionSphere->UpdateOverlaps();
	}
}

void AEWHero::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindMovementSpeedAttribute();

	Super::EndPlay(EndPlayReason);
}

void AEWHero::BindMovementSpeedAttribute()
{
	if (!ASC || MovementSpeedChangedDelegateHandle.IsValid())
	{
		return;
	}

	MovementSpeedChangedDelegateHandle = ASC->GetGameplayAttributeValueChangeDelegate(
		UEWCombatAttributeSet::GetMovementSpeedAttribute()).AddUObject(
			this,
			&AEWHero::HandleMovementSpeedChanged);
}

void AEWHero::UnbindMovementSpeedAttribute()
{
	if (!ASC || !MovementSpeedChangedDelegateHandle.IsValid())
	{
		return;
	}

	ASC->GetGameplayAttributeValueChangeDelegate(
		UEWCombatAttributeSet::GetMovementSpeedAttribute()).Remove(MovementSpeedChangedDelegateHandle);
	MovementSpeedChangedDelegateHandle.Reset();
}

void AEWHero::ApplyMovementSpeedToMovementComponent(float NewMovementSpeed)
{
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->MaxWalkSpeed = FMath::Max(NewMovementSpeed, 0.0f);
	}
}

void AEWHero::HandleMovementSpeedChanged(const FOnAttributeChangeData& Data)
{
	ApplyMovementSpeedToMovementComponent(Data.NewValue);
}

void AEWHero::HandleDeath()
{
	if (bIsDead) return;
	bIsDead = true;

	// 입력 / 이동 차단
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		DisableInput(PC);
	}
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->StopMovementImmediately();
		MoveComp->DisableMovement();
	}
	// 콜리전 off
	if (UCapsuleComponent* Caps = GetCapsuleComponent())
	{
		Caps->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}

// Called every frame
void AEWHero::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	AutoFire(DeltaTime);

}

void AEWHero::PlayRandomMoveSound()
{
	if (MoveSounds.Num() == 0) return;

	float CurrentTime = GetWorld()->GetTimeSeconds();
	if (CurrentTime - LastMoveSoundTime < MoveSoundCooldown) return;

	int32 RandomIndex = FMath::RandRange(0, MoveSounds.Num()-1);
	if (MoveSounds[RandomIndex])
	{
		UGameplayStatics::PlaySoundAtLocation(this, MoveSounds[RandomIndex], GetActorLocation());
		LastMoveSoundTime = CurrentTime;
	}
}

void AEWHero::PlayFootstepSound()
{
	if (FootstepSounds.Num() > 0)
	{
		int32 RandomIndex = FMath::RandRange(0, FootstepSounds.Num()-1);
		UGameplayStatics::PlaySoundAtLocation(this, FootstepSounds[RandomIndex], GetActorLocation(), 0.045f);
	}
}

void AEWHero::SetSelected_Implementation(bool bInSelected)
{
	if (SelectionHighlightComponent)
	{
		SelectionHighlightComponent->SetSelected(bInSelected, TeamType);
	}

	// 선택 링 렌더링.
	if (StaticHoverRingComponent)
	{
		StaticHoverRingComponent->SetHovered(false, TeamType);
	}
}

void AEWHero::SetHovered_Implementation(bool bInHovered)
{
	if (SelectionHighlightComponent)
	{
		SelectionHighlightComponent->SetHovered(bInHovered, TeamType);
	}
}
