#include "EW/Hero/BVHero.h"
#include "EW/Forces/BVUnitBase.h"
#include "EW/Orders/BVPlayerController.h"
#include "EW/Construction/BVBuildingBase.h"
#include "Components/PrimitiveComponent.h"
#include "AIController.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/SphereComponent.h"
#include "EW/Combat/BVLaserBeamBase.h"
#include "EW/Contracts/BVCollision.h"
#include "EW/Hero/BVItemData.h"
#include "EW/Contracts/BVCombatTargetInterface.h"
#include "Kismet/GameplayStatics.h"
#include "EW/Combat/BVProjectileData.h"
#include "EW/Combat/BVProjectileBase.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "AbilitySystemComponent.h"
#include "Perception/AIPerceptionStimuliSourceComponent.h"
#include "Perception/AISense_Sight.h"
#include "Perception/AISense_Damage.h"
#include "Components/WidgetComponent.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"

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
