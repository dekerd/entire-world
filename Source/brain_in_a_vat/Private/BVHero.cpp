// Fill out your copyright notice in the Description page of Project Settings.


#include "BVHero.h"
#include "BVPlayerController.h"
#include "Components/PrimitiveComponent.h"

#include <ThirdParty/ShaderConductor/ShaderConductor/External/DirectXShaderCompiler/include/dxc/DXIL/DxilConstants.h>

#include "AIController.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Buildings/BVBuildingBase.h"
#include "Components/SphereComponent.h"
#include "Characters/BVUnitBase.h"
#include "Weapons/Projectiles/BVLaserBeamBase.h"
#include "Collision/BVCollision.h"
#include "Item/BVItemData.h"
#include "Interface/BVCombatTargetInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Data/BVHeroData.h"
#include "Data/BVProjectileData.h"
#include "Data/BVPlayerData.h"
#include "Data/BVUnitData.h"
#include "Weapons/Projectiles/BVProjectileBase.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "AbilitySystemComponent.h"
#include "GAS/CombatAttributeSet.h"
#include "Components/BVHealthComponent.h"
#include "Components/BVStaticHoverRingComponent.h"
#include "Components/BVSelectionHighlightComponent.h"
#include "Perception/AIPerceptionStimuliSourceComponent.h"
#include "Perception/AISense_Sight.h"
#include "Perception/AISense_Damage.h"
#include "Components/WidgetComponent.h"
#include "Widget/BVUnitOverheadWidget.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"

// Sets default values
ABVHero::ABVHero()
{
	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	TeamType = EBVTeam::Player;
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

UAbilitySystemComponent* ABVHero::GetAbilitySystemComponent() const
{
	return ASC;
}

bool ABVHero::IsUnitDead() const
{
	return bIsDead;
}

float ABVHero::GetUnitVisionRadius() const
{
	return VisionRadius;
}

UBVHealthComponent* ABVHero::GetUnitHealthComponent() const
{
	return HealthComponent.Get();
}

void ABVHero::IssueUnitMoveCommand(const FVector& Destination)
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

void ABVHero::IssueUnitAttackMoveCommand(const FVector& Destination)
{
	// Hero auto-fire is always active, so attack-move currently shares move behavior.
	IssueUnitMoveCommand(Destination);
}

void ABVHero::StopUnitCommand()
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

void ABVHero::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	ApplyPresentationFromDataAsset();
}

const UBVPlayerData* ABVHero::GetResolvedHeroData() const
{
	return HeroData ? HeroData.Get() : PlayerData.Get();
}

void ABVHero::ApplyPresentationFromDataAsset()
{
	const UBVPlayerData* ResolvedHeroData = GetResolvedHeroData();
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
void ABVHero::BeginPlay()
{
	Super::BeginPlay();

	if (VisionSphere)
	{
		VisionSphere->SetSphereRadius(VisionRadius);
		VisionSphere->OnComponentBeginOverlap.AddDynamic(this, &ABVHero::OnVisionRadiusBeginOverlap);
		VisionSphere->OnComponentEndOverlap.AddDynamic(this, &ABVHero::OnVisionRadiusEndOverlap);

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
	const UBVPlayerData* ResolvedHeroData = GetResolvedHeroData();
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
			if (UBVUnitOverheadWidget* OverheadWidget = Cast<UBVUnitOverheadWidget>(UserWidget))
			{
				OverheadWidget->InitWithHealthComponent(HealthComponent);
			}
		}
	}
}

void ABVHero::ApplyInitStatFromDataAsset()
{
	if (!ASC || !CombatAttributes)
	{
		return;
	}

	// Called when the game starts or when spawned
	ApplyPresentationFromDataAsset();

	const UBVPlayerData* ResolvedHeroData = GetResolvedHeroData();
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
		if (UnitData->TeamType != EBVTeam::Neutral)
		{
			TeamType = UnitData->TeamType;
			SetGenericTeamId(FGenericTeamId(static_cast<uint8>(TeamType)));
		}
		AttackMontage = UnitData->AttackMontage;
		DeathMontage = UnitData->DeathMontage;
	}

	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetMaxHealthAttribute(),     MaxHP);
	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetHealthAttribute(),        MaxHP);
	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetHealthRegenAttribute(),   HPRegen);
	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetMaxManaAttribute(),       MaxMP);
	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetManaAttribute(),          MaxMP);
	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetManaRegenAttribute(),     MPRegen);
	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetDamageAttribute(),        Dmg);
	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetDefenseAttribute(),       Def);
	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetAttackSpeedAttribute(),   AS);
	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetAttackRangeAttribute(),   AR);
	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetMovementSpeedAttribute(), MS);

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

void ABVHero::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindMovementSpeedAttribute();

	Super::EndPlay(EndPlayReason);
}

void ABVHero::BindMovementSpeedAttribute()
{
	if (!ASC || MovementSpeedChangedDelegateHandle.IsValid())
	{
		return;
	}

	MovementSpeedChangedDelegateHandle = ASC->GetGameplayAttributeValueChangeDelegate(
		UCombatAttributeSet::GetMovementSpeedAttribute()).AddUObject(
			this,
			&ABVHero::HandleMovementSpeedChanged);
}

void ABVHero::UnbindMovementSpeedAttribute()
{
	if (!ASC || !MovementSpeedChangedDelegateHandle.IsValid())
	{
		return;
	}

	ASC->GetGameplayAttributeValueChangeDelegate(
		UCombatAttributeSet::GetMovementSpeedAttribute()).Remove(MovementSpeedChangedDelegateHandle);
	MovementSpeedChangedDelegateHandle.Reset();
}

void ABVHero::ApplyMovementSpeedToMovementComponent(float NewMovementSpeed)
{
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->MaxWalkSpeed = FMath::Max(NewMovementSpeed, 0.0f);
	}
}

void ABVHero::HandleMovementSpeedChanged(const FOnAttributeChangeData& Data)
{
	ApplyMovementSpeedToMovementComponent(Data.NewValue);
}

void ABVHero::HandleDeath()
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
void ABVHero::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	AutoFire(DeltaTime);

}

bool ABVHero::EquipItem(class UBVItemData* ItemToEquip)
{
	if (!ItemToEquip || EquippedWeapons.Num() >= MAX_EQUIP_ITEM) return false;

	if (InventoryItems.Contains(ItemToEquip))
	{
		InventoryItems.RemoveSingle(ItemToEquip);
		EquippedWeapons.Add(ItemToEquip);
		WeaponCoolTime.Add(0.0f);
		
		OnInventoryUpdated.Broadcast();
		return true;
	}
	return false;
}

bool ABVHero::UnequipItem(class UBVItemData* ItemToUnequip)
{
	if (!ItemToUnequip) return false;

	int32 Index = EquippedWeapons.Find(ItemToUnequip);
	if (Index != INDEX_NONE)
	{
		EquippedWeapons.RemoveAt(Index);
		WeaponCoolTime.RemoveAt(Index);
		InventoryItems.Add(ItemToUnequip);
		
		OnInventoryUpdated.Broadcast();
		return true;
	}
	return false;
}

bool ABVHero::AddItemToInventory(class UBVItemData* ItemData)
{

	if (!ItemData) return false;
	
	if (ItemData->ItemType == EItemType::Weapon && EquippedWeapons.Num() < MAX_EQUIP_ITEM)
	{
		EquippedWeapons.Add(ItemData);
		WeaponCoolTime.Add(0.0f);
	}
	else
	{
		InventoryItems.Add(ItemData);
	}

	if (ABVPlayerController* PlayerController = Cast<ABVPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		PlayerController->PlayRandomItemPickupSound();
	}
	OnInventoryUpdated.Broadcast();

	return true;
}

void ABVHero::OnVisionRadiusBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
                                               UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{

	if (!OtherActor || OtherActor == this) return;

	// 팀 필터를 overlap 시점에 걸지 않는다.
	// 도시 점령처럼 사거리 안에서 팀이 바뀌는 케이스에서 BeginOverlap이 다시 발사되지 않아
	// 옛 팀 기준의 결정이 그대로 굳어 버리는 문제가 생긴다 (예: 아군→적 도시 점령 후 미사일 미발사).
	// IGenericTeamAgentInterface를 구현하는 액터만 등록하고, 적/아군 분기는 발사 시점에 한다
	// (FindNearestEnemyInRange가 Damageable 인터페이스로 매 틱 판정).
	if (!Cast<IGenericTeamAgentInterface>(OtherActor)) return;

	EnemiesInRange.AddUnique(OtherActor);

}

void ABVHero::OnVisionRadiusEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (OtherActor)
	{
		EnemiesInRange.Remove(OtherActor);
	}
}

void ABVHero::AutoFire(float DeltaSecond)
{
	// This function will be called for every tick

	GlobalFireTimer += DeltaSecond;
	// FireDefaultLaserBeam(DeltaSecond);

	// Fire weapons equipped
	for (int32 i = 0; i < EquippedWeapons.Num(); ++i)
	{
		if (EquippedWeapons[i])
		{
			FireWeapons(DeltaSecond, i);
		}
	}
	
}

void ABVHero::FireWeapons(float DeltaSecond, int32 WeaponIndex)
{

	UBVItemData* Weapon = EquippedWeapons[WeaponIndex];
	if (!Weapon || !Weapon->WeaponData)
	{
		return;
	}

	const UBVProjectileData* PData = Weapon->WeaponData;

	WeaponCoolTime[WeaponIndex] += DeltaSecond;
	if (WeaponCoolTime[WeaponIndex] < PData->FireInterval) return;
	if (GlobalFireTimer < MinFireInterval) return;

	AActor* Target = FindNearestEnemyInRange();

	if (Target)
	{
		// 사거리 게이트: WeaponData->ProjectileRange만 사용 (0 이하면 발사 금지).
		const float EffectiveRange = PData->ProjectileRange;
		if (EffectiveRange <= 0.f)
		{
			return;
		}

		const float Dist = FVector::Dist(GetActorLocation(), Target->GetActorLocation());
		if (Dist > EffectiveRange)
		{
			return;
		}

		FireDefaultMissile(Weapon, Target);
		WeaponCoolTime[WeaponIndex] = 0.0f;
		GlobalFireTimer = 0.0f;
	}

}

void ABVHero::FireDefaultMissile(UBVItemData* ItemData, AActor* Target)
{
	if (!ItemData || !Target || !ItemData->WeaponData) return;

	UWorld* World = GetWorld();
	if (!World) return;

	FVector SpawnLocation = GetActorLocation();
	SpawnLocation += FVector(0.0f, 0.0f, 30.0f);

	FVector TargetLocation = Target->GetActorLocation();
	if (const ACharacter* TargetChar = Cast<ACharacter>(Target))
	{
		TargetLocation.Z += TargetChar->GetDefaultHalfHeight() * 0.5f;
	}

	// --- DA에서 궤적/속도 읽기 ---
	const UBVProjectileData* PData = ItemData->WeaponData;
	EBVProjectileTrajectory Trajectory = PData->TrajectoryType;
	float ProjectileSpeed = PData->ProjectileSpeed > 0.f ? PData->ProjectileSpeed : 2500.f;
	float ArcValue = PData->ArcValue;

	// --- Launch 속도 계산 ---
	FVector LaunchVelocity = FVector::ZeroVector;
	float ArcGravityScale = 1.f; // Arc 궤적에서 ProjectileSpeed에 맞춰 조정
	if (Trajectory == EBVProjectileTrajectory::Arc)
	{
		const bool bArcOK = UGameplayStatics::SuggestProjectileVelocity_CustomArc(
			World,
			LaunchVelocity,
			SpawnLocation,
			TargetLocation,
			World->GetGravityZ(),
			ArcValue);

		if (!bArcOK || LaunchVelocity.IsNearlyZero())
		{
			// 포물선 계산 실패 시 직선 폴백
			const FVector Direction = (TargetLocation - SpawnLocation).GetSafeNormal();
			LaunchVelocity = Direction * ProjectileSpeed;
			Trajectory = EBVProjectileTrajectory::Straight;
		}
		else
		{
			// CustomArc는 ArcValue와 중력만으로 속도를 결정하므로 ProjectileSpeed가 무시된다.
			// 자연 속도를 ProjectileSpeed에 맞춰 스케일하고, 같은 착지점을 유지하려면
			// Default Laser
			const float NaturalSpeed = LaunchVelocity.Size();
			if (NaturalSpeed > KINDA_SMALL_NUMBER && ProjectileSpeed > 0.f)
			{
				const float k = ProjectileSpeed / NaturalSpeed;
				LaunchVelocity *= k;
				ArcGravityScale = k * k;
			}
		}
	}
	else
	{
		const FVector Direction = (TargetLocation - SpawnLocation).GetSafeNormal();
		LaunchVelocity = Direction * ProjectileSpeed;
	}

	// --- 스폰 (Deferred: DA 주입 후 FinishSpawning) ---
	const FTransform SpawnXform(LaunchVelocity.Rotation(), SpawnLocation);
	ABVProjectileBase* Projectile = World->SpawnActorDeferred<ABVProjectileBase>(
		ABVProjectileBase::StaticClass(),
		SpawnXform,
		this,
		this,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);

	if (!Projectile) return;

	Projectile->InitWithData(ItemData->WeaponData);
	UGameplayStatics::FinishSpawningActor(Projectile, SpawnXform);

	// 중력: 직선이면 제거, 포물선이면 유지
	if (UProjectileMovementComponent* Movement =
		Projectile->FindComponentByClass<UProjectileMovementComponent>())
	{
		Movement->ProjectileGravityScale =
			(Trajectory == EBVProjectileTrajectory::Straight) ? 0.f : ArcGravityScale;
	}

	Projectile->SetLaunchVelocity(LaunchVelocity);

	if (UPrimitiveComponent* ProjectileRoot = Cast<UPrimitiveComponent>(Projectile->GetRootComponent()))
	{
		ProjectileRoot->IgnoreActorWhenMoving(this, true);
	}
}

void ABVHero::PlayRandomMoveSound()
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

void ABVHero::PlayFootstepSound()
{
	if (FootstepSounds.Num() > 0)
	{
		int32 RandomIndex = FMath::RandRange(0, FootstepSounds.Num()-1);
		UGameplayStatics::PlaySoundAtLocation(this, FootstepSounds[RandomIndex], GetActorLocation(), 0.045f);
	}
}

void ABVHero::FireDefaultLaserBeam(float DeltaSecond)
{

	TimeSinceLastShot += DeltaSecond;
	if (TimeSinceLastShot < FireInterval) return;

	AActor* Target = FindNearestEnemyInRange();
	if (!Target) return;

	UWorld* World = GetWorld();
	if (!World) return;

	const FVector FireLocation = GetActorLocation();
	const FVector TargetLocation = Target->GetActorLocation();

	FVector FireDir = (TargetLocation - FireLocation).GetSafeNormal();
	if (FireDir.IsNearlyZero()) return;

	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.Instigator = this;

	// Default Laser
	ABVLaserBeamBase* Projectile = World->SpawnActor<ABVLaserBeamBase>(ABVLaserBeamBase::StaticClass(), FireLocation, FireDir.Rotation(), Params);
	if (Projectile)
	{
		Projectile->InitVelocity(FireDir);
		Projectile->InitBeamEnd(FireLocation, TargetLocation);
	}

	TimeSinceLastShot = 0.f;
	
}


class AActor* ABVHero::FindNearestEnemyInRange() const
{
	const FVector MyLocation = GetActorLocation();

	AActor* Nearest = nullptr;
	float BestDistSq = FLT_MAX;

	for (const TWeakObjectPtr<AActor>& WeakActor : EnemiesInRange)
	{
		AActor* TargetActor = WeakActor.Get();
		if (!IsValid(TargetActor)) continue;
		if (!TargetActor->Implements<UBVCombatTargetInterface>()) continue;
		const IGenericTeamAgentInterface* TargetTeam = Cast<IGenericTeamAgentInterface>(TargetActor);
		if (!TargetTeam || TargetTeam->GetGenericTeamId() == GetGenericTeamId()) continue;
		if (IBVCombatTargetInterface::Execute_IsCombatTargetDestroyed(TargetActor)) continue;

		const float DistSq = FVector::DistSquared(MyLocation, TargetActor->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Nearest = TargetActor;
		}

	}

	return Nearest;

}

void ABVHero::SetSelected_Implementation(bool bInSelected)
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

void ABVHero::SetHovered_Implementation(bool bInHovered)
{
	if (SelectionHighlightComponent)
	{
		SelectionHighlightComponent->SetHovered(bInHovered, TeamType);
	}
}

