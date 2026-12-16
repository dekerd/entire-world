#include "EW/Forces/EWUnitBase.h"
#include "EW/Forces/EWUnitData.h"
#include "EW/Combat/EWHealthComponent.h"
#include "EW/Navigation/EWAIController.h"
#include "Navigation/PathFollowingComponent.h" // FPathFollowingRequestResult 완전 정의 (MoveTo 반환형)
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "AbilitySystemInterface.h"
#include "EW/Combat/EWGASTags.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BrainComponent.h"
#include "EW/Feedback/EWAnimInstance.h"
#include "EW/Contracts/EWCollision.h"
#include "Components/WidgetComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "EW/Contracts/EWPlayerPorts.h"
#include "EW/Contracts/EWStructureTarget.h"
#include "EW/Contracts/EWCombatTargetInterface.h"
#include "EW/Combat/EWProjectileBase.h"
#include "EngineUtils.h"
#include "EW/Combat/EWProjectileData.h"

AActor* AEWUnitBase::GetBBAttackTarget() const
{
	AEWAIController* AIController = Cast<AEWAIController>(GetController());
	if (!AIController) return nullptr;

	UBlackboardComponent* BB = AIController->GetBlackboardComponent();
	if (!BB) return nullptr;

	static const FName TargetKeyName(TEXT("AttackTargetActor"));
	return Cast<AActor>(BB->GetValueAsObject(TargetKeyName));
}

void AEWUnitBase::TickRangedAttack(float DeltaTime)
{
	// 원거리 설정이 없는 유닛은 스킵 (기존 근접 플로우 유지)
	if (!UnitData || !UnitData->WeaponData) return;

	UEWAnimInstance* AnimInst = Cast<UEWAnimInstance>(GetMesh() ? GetMesh()->GetAnimInstance() : nullptr);

	// 전투 포즈 해제 ? ForceIdle만 OFF. 몽타주는 자연 완주하도록 건드리지 않는다.
	// (Montage_Stop을 매 tick 걸어버리면 방금 시작된 공격 몽타주가 즉시 잘림)
	auto ExitCombatPose = [&]()
	{
		if (AnimInst) AnimInst->SetForceIdle(false);
	};

	// 죽음 시에만 확실히 몽타주 중단
	if (bIsDead)
	{
		ExitCombatPose();
		if (AttackMontage)
		{
			if (UAnimInstance* Anim = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
			{
				if (Anim->Montage_IsPlaying(AttackMontage))
				{
					Anim->Montage_Stop(0.2f, AttackMontage);
				}
			}
		}
		return;
	}

	if (IsMoveCommandActive())
	{
		if (AEWAIController* AICtl = Cast<AEWAIController>(GetController()))
		{
			AICtl->ClearFocus(EAIFocusPriority::Gameplay);
			if (UBlackboardComponent* BB = AICtl->GetBlackboardComponent())
			{
				BB->SetValueAsObject(TEXT("AttackTargetActor"), nullptr);
				BB->SetValueAsBool(TEXT("bIsAttacking"), false);
				BB->SetValueAsVector(TEXT("TargetLocation"), CommandDestination);
			}
		}
		ExitCombatPose();
		return;
	}

	// --- 사거리: DA의 ProjectileRange (투사체 최대 비행 거리) ---
	float ProjectileRange = 0.f;
	if (UnitData->WeaponData && UnitData->WeaponData->ProjectileRange > 0.f)
	{
		ProjectileRange = UnitData->WeaponData->ProjectileRange;
	}

	// 감지 범위 = 시야(VisionRadius). 발사 범위 = min(시야, 사거리).
	const float ScanRange = VisionRadius;
	const float FireRange = (ProjectileRange > 0.f) ? FMath::Min(VisionRadius, ProjectileRange) : VisionRadius;

	const auto IsValidTarget = [this](AActor* A) -> bool
	{
		if (!IsValid(A) || A == this) return false;
		if (!A->Implements<UEWCombatTargetInterface>()) return false;
		if (IEWCombatTargetInterface::Execute_IsCombatTargetDestroyed(A)) return false;

		const IGenericTeamAgentInterface* TargetTeam = Cast<IGenericTeamAgentInterface>(A);
		if (!TargetTeam || TargetTeam->GetGenericTeamId() == GetGenericTeamId()) return false;
		return true;
	};

	// --- 타겟 선정 ---
	// 1) BT가 골라둔 BB 타겟 우선
	AActor* Target = GetBBAttackTarget();

	// BB 타겟이 발사 범위 밖이면 무효 처리
	if (IsValidTarget(Target))
	{
		const float DistToBBTarget = FVector::Dist(GetActorLocation(), Target->GetActorLocation());
		if (DistToBBTarget > FireRange)
		{
			Target = nullptr;
		}
	}

	// 2) BB 타겟이 없거나 사거리 밖이면, 내 주변에서 가장 가까운 적 스캔
	if (!IsValidTarget(Target))
	{
		Target = nullptr;

		const float ScanRangeSq = FMath::Square(ScanRange);
		const FVector MyLoc = GetActorLocation();

		float BestDistSq = FLT_MAX;

		for (TActorIterator<AEWUnitBase> It(GetWorld()); It; ++It)
		{
			AEWUnitBase* Other = *It;
			if (!IsValidTarget(Other)) continue;
			const float DistSq = FVector::DistSquared(MyLoc, Other->GetActorLocation());
			if (DistSq <= ScanRangeSq && DistSq < BestDistSq)
			{
				BestDistSq = DistSq;
				Target = Other;
			}
		}

		for (TActorIterator<AEWStructureTarget> It(GetWorld()); It; ++It)
		{
			AEWStructureTarget* Other = *It;
			if (!IsValidTarget(Other)) continue;
			const float DistSq = FVector::DistSquared(MyLoc, Other->GetActorLocation());
			if (DistSq <= ScanRangeSq && DistSq < BestDistSq)
			{
				BestDistSq = DistSq;
				Target = Other;
			}
		}
	}

	// --- 쿨다운 누적 ---
	FireCooldownTimer += DeltaTime;

	if (!Target) { ExitCombatPose(); return; }

	const float DistToTarget = FVector::Dist(GetActorLocation(), Target->GetActorLocation());
	const bool bInFireRange = (DistToTarget <= FireRange);

	// --- 쿨다운/조준 윈도우 계산 ---
	const float ShotsPerSecond = (CombatAttributes && CombatAttributes->GetAttackSpeed() > 0.f)
		? CombatAttributes->GetAttackSpeed()
		: 1.f;
	const float FireInterval = 1.f / ShotsPerSecond;

	// 조준 윈도우: 발사 직전(쿨다운 완료 근처) + 공격 몽타주 재생 중에는 정지.
	// 몽타주가 끝나면 다음 쿨다운까지 전진 → 산개 효과.
	const bool bReady = (FireCooldownTimer >= FireInterval);

	// 공격 몽타주 재생 여부 ? 미끄러짐 방지의 핵심
	bool bAttackMontagePlaying = false;
	if (AttackMontage)
	{
		if (UAnimInstance* Anim = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
		{
			bAttackMontagePlaying = Anim->Montage_IsPlaying(AttackMontage);
		}
	}

	// 몽타주가 재생 중이면 사거리/쿨다운과 무관하게 무조건 정지.
	// (미끄러짐 방지 ? 몽타주가 끝난 뒤에만 전진 가능)
	const bool bShouldHold = bAttackMontagePlaying || (bInFireRange && bReady);

	if (bMoveOnlyByPlayerCommand && !IsAttackMoveCommandActive())
	{
		bool bManualMoveActive = false;
		if (AEWAIController* AICtl = Cast<AEWAIController>(GetController()))
		{
			if (UBlackboardComponent* BB = AICtl->GetBlackboardComponent())
			{
				bManualMoveActive = BB->GetValueAsBool(TEXT("bManualMoveActive"));
			}
		}

		if (bManualMoveActive)
		{
			ExitCombatPose();
			return;
		}

		if (AEWAIController* AICtl = Cast<AEWAIController>(GetController()))
		{
			if (bInFireRange)
			{
				AICtl->SetFocus(Target);
			}
			else
			{
				AICtl->ClearFocus(EAIFocusPriority::Gameplay);
			}

			AICtl->StopMovement();
			if (UBlackboardComponent* BB = AICtl->GetBlackboardComponent())
			{
				BB->SetValueAsVector(TEXT("TargetLocation"), GetActorLocation());
			}
		}

		if (UCharacterMovementComponent* Move = GetCharacterMovement())
		{
			Move->StopMovementImmediately();
			Move->Velocity = FVector::ZeroVector;
		}

		if (AnimInst) AnimInst->SetForceIdle(false);

		if (bReady && bInFireRange)
		{
			FireProjectile(Target);
			FireCooldownTimer = 0.f;
		}
		return;
	}

	if (bShouldHold)
	{
		// 제자리 + 타겟 바라보기.
		// ForceIdle은 쓰지 않는다 ? 공격 몽타주 슬롯 출력을 막아버리기 때문.
		if (AEWAIController* AICtl = Cast<AEWAIController>(GetController()))
		{
			AICtl->StopMovement();
			AICtl->SetFocus(Target);

			// BT의 MoveTo 가 이전 프레임에 세팅된 TargetLocation 으로 계속
			// 경로 재계산하면서 캐릭터를 끌고 가는 걸 막는다.
			// 자기 자신 위치로 덮어쓰면 MoveTo 는 "이미 도착"으로 간주.
			if (UBlackboardComponent* BB = AICtl->GetBlackboardComponent())
			{
				BB->SetValueAsVector(TEXT("TargetLocation"), GetActorLocation());
			}
		}
		if (UCharacterMovementComponent* Move = GetCharacterMovement())
		{
			Move->StopMovementImmediately();
			// 관성 제거 ? 몽타주 재생 중에 미끄러지는 주 원인.
			Move->Velocity = FVector::ZeroVector;
		}
		if (AnimInst) AnimInst->SetForceIdle(false);
	}
	else
	{
		// 쿨다운이 돌고 있는 동안에는 적 쪽으로 전진.
		// Focus 풀고, BB의 TargetLocation을 적 위치로 밀어서 BT MoveTo가 전진시키게 한다.
		if (AEWAIController* AICtl = Cast<AEWAIController>(GetController()))
		{
			AICtl->ClearFocus(EAIFocusPriority::Gameplay);
			if (UBlackboardComponent* BB = AICtl->GetBlackboardComponent())
			{
				// 적 위치로 직접 이동 ? perception의 hold-distance를 이 프레임에서 덮어쓴다.
				BB->SetValueAsVector(TEXT("TargetLocation"), Target->GetActorLocation());
			}
		}
		ExitCombatPose();
	}

	// --- 발사: 쿨다운 + 사거리 안 ---
	if (!bReady) return;
	if (!bInFireRange) return;

	FireProjectile(Target);
	FireCooldownTimer = 0.f;
}

void AEWUnitBase::Attack()
{
	if (!AttackMontage) return;
	
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();

	AnimInstance->OnMontageEnded.AddDynamic(this, &AEWUnitBase::OnAttackMontageEnded);
	
	if (AnimInstance && !AnimInstance->Montage_IsPlaying(AttackMontage))
	{
		// 몽타주가 발사 주기(1/AttackSpeed초) 안에 정확히 끝나도록 재생률 산출.
		// PlayRate = MontageLength * AttackSpeed * Multiplier
		const float MontageLen = AttackMontage->GetPlayLength();
		const float Atk = GetAttackSpeed();
		const float Mult = (UnitData && UnitData->AttackMontagePlayRateMultiplier > 0.f)
			? UnitData->AttackMontagePlayRateMultiplier : 1.f;
		const float PlayRate = (MontageLen > KINDA_SMALL_NUMBER && Atk > 0.f)
			? MontageLen * Atk * Mult
			: FMath::Max(Atk * Mult, 0.1f);
		AnimInstance->Montage_Play(AttackMontage, PlayRate);
	}

}

// EW: DP-HIT
void AEWUnitBase::PerformAttackHit()
{
	// This function is called by anim montage notifier
	// This function finds and validates the attack target
	// And call GAS function to finalize the damage application

	if (bIsDead || !IsValid(this)) return;

	AEWAIController* AIController = Cast<AEWAIController>(GetController());
	if (!AIController)
	{
		return;
	}

	UBlackboardComponent* BB = AIController->GetBlackboardComponent();
	if (!BB)
	{
		return;
	}

	static const FName TargetKeyName(TEXT("AttackTargetActor"));
	AActor* BBTarget = Cast<AActor>(BB->GetValueAsObject(TargetKeyName));

	// 원거리: 노티파이 시점에 실제 투사체 스폰 → 몽타주와 발사 타이밍 동기화
	if (UnitData && UnitData->WeaponData)
	{
		// 노티파이가 도착했으므로 폴백 타이머는 취소 (이중 스폰 방지)
		GetWorldTimerManager().ClearTimer(FireFallbackTimerHandle);

		// PendingFireTarget 이 유효할 때만 발사.
		// 비어있다면 이미 폴백 타이머가 처리했거나 유닛이 더 이상 사격할 상태가 아닌 것이므로
		// BBTarget 으로 폴백하지 않는다 (이중 스폰 방지).
		AActor* FireTarget = PendingFireTarget.Get();
		if (IsValid(FireTarget))
		{
			SpawnProjectileAtTarget(FireTarget);
		}
		PendingFireTarget.Reset();
		return;
	}

	// 근접: BB 타겟 필수
	if (!IsValid(BBTarget))
	{
		return;
	}
	ApplyDamageToTarget(BBTarget);
}

void AEWUnitBase::FireProjectile(AActor* TargetActor)
{
	if (!TargetActor || !UnitData || !UnitData->WeaponData) return;

	UWorld* World = GetWorld();
	if (!World) return;

	// 실제 스폰은 PerformAttackHit 노티파이 시점까지 미룬다.
	// 여기서는 공격 몽타주만 재생하고 타겟을 기억해둔다.
	PendingFireTarget = TargetActor;

	if (AttackMontage)
	{
		if (UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
		{
			// 몽타주가 발사 주기 안에 정확히 끝나도록 재생률 산출 (* DA 배수)
			const float MontageLen = AttackMontage->GetPlayLength();
			const float Atk = GetAttackSpeed();
			const float Mult = (UnitData && UnitData->AttackMontagePlayRateMultiplier > 0.f)
				? UnitData->AttackMontagePlayRateMultiplier : 1.f;
			const float PlayRate = (MontageLen > KINDA_SMALL_NUMBER && Atk > 0.f)
				? MontageLen * Atk * Mult
				: FMath::Max(Atk * Mult, 0.1f);
			// 발사 간격이 몽타주 길이보다 짧을 수 있으니 매번 재시작 (Montage_Play가 알아서 처리)
			AnimInstance->Montage_Play(AttackMontage, PlayRate);

			// 안전장치: 몽타주에 PerformAttackHit 노티파이가 배치돼 있지 않으면
			// 노티파이가 영원히 안 온다. 몽타주 길이의 90% 시점에 폴백 스폰을 예약.
			// 노티파이가 먼저 오면 PerformAttackHit 안에서 이 타이머를 취소한다.
			const float FallbackDelay = (MontageLen > KINDA_SMALL_NUMBER && PlayRate > 0.f)
				? (MontageLen / PlayRate) * 0.9f
				: 0.3f;
			GetWorldTimerManager().SetTimer(
				FireFallbackTimerHandle,
				this,
				&AEWUnitBase::FireFallbackSpawn,
				FMath::Max(FallbackDelay, 0.05f),
				false);
		}
	}
	else
	{
		// 몽타주가 없으면 노티파이가 올 수 없으므로 즉시 스폰
		SpawnProjectileAtTarget(TargetActor);
		PendingFireTarget.Reset();
	}
}

void AEWUnitBase::FireFallbackSpawn()
{
	// 노티파이가 이미 처리했으면 PendingFireTarget은 비어있다.
	if (!PendingFireTarget.IsValid()) return;

	AActor* FireTarget = PendingFireTarget.Get();
	if (IsValid(FireTarget))
	{
		SpawnProjectileAtTarget(FireTarget);
	}
	PendingFireTarget.Reset();
}

void AEWUnitBase::SpawnProjectileAtTarget(AActor* TargetActor)
{
	if (!IsValid(TargetActor) || !IsValid(UnitData) || !IsValid(UnitData->WeaponData)) return;
	if (bIsDead) return;

	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld()) return;

	// --- 스폰 위치: 메시 소켓 우선, 없으면 액터 로컬 오프셋 ---
	FVector SpawnLocation;
	if (USkeletalMeshComponent* MeshComp = GetMesh();
		MeshComp && UnitData->MuzzleSocketName != NAME_None && MeshComp->DoesSocketExist(UnitData->MuzzleSocketName))
	{
		SpawnLocation = MeshComp->GetSocketLocation(UnitData->MuzzleSocketName);
	}
	else
	{
		SpawnLocation = GetActorLocation() + GetActorRotation().RotateVector(UnitData->MuzzleFallbackOffset);
	}

	// --- 타겟 지점: 발 밑 대신 허리 높이 근처 ---
	FVector TargetLocation = TargetActor->GetActorLocation();
	if (const ACharacter* TargetChar = Cast<ACharacter>(TargetActor))
	{
		TargetLocation.Z += TargetChar->GetDefaultHalfHeight() * 0.5f;
	}

	// --- DA에서 궤적/속도 읽기 ---
	const UEWProjectileData* PData = UnitData->WeaponData;
	EEWProjectileTrajectory Trajectory = PData->TrajectoryType;
	float ProjectileSpeed = PData->ProjectileSpeed > 0.f ? PData->ProjectileSpeed : 2500.f;
	float ArcValue = PData->ArcValue;

	// --- Launch 속도 계산 ---
	FVector LaunchVelocity = FVector::ZeroVector;
	float ArcGravityScale = 1.f; // Arc 궤적에서 ProjectileSpeed에 맞춰 조정
	if (Trajectory == EEWProjectileTrajectory::Arc)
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
			const FVector Direction = (TargetLocation - SpawnLocation).GetSafeNormal();
			LaunchVelocity = Direction * ProjectileSpeed;
			Trajectory = EEWProjectileTrajectory::Straight;
		}
		else
		{
			// CustomArc는 ArcValue + 중력만으로 속도를 결정 → ProjectileSpeed 반영 필요.
			// 속도를 k배 스케일하고 중력을 k^2 배 스케일하면 같은 지점에 착탄한다.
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

	// --- 스폰 (Deferred: DA 주입 후 FinishSpawning에서 BeginPlay가 DA 자동 적용) ---
	const FTransform SpawnXform(LaunchVelocity.Rotation(), SpawnLocation);
	AEWProjectileBase* Projectile = World->SpawnActorDeferred<AEWProjectileBase>(
		AEWProjectileBase::StaticClass(),
		SpawnXform,
		this,
		this,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);

	if (!Projectile) return;

	Projectile->InitWithData(UnitData->WeaponData);
	UGameplayStatics::FinishSpawningActor(Projectile, SpawnXform);

	// 유닛의 현재 Damage 스탯으로 투사체 데미지 덮어쓰기
	if (CombatAttributes)
	{
		Projectile->SetDamageAmount(CombatAttributes->GetDamage());
	}

	// 중력/속도 최종 세팅 (DA에서 이미 설정됐지만 궤적 폴백이 발생했을 수 있으므로 확정)
	if (UProjectileMovementComponent* Movement =
		Projectile->FindComponentByClass<UProjectileMovementComponent>())
	{
		Movement->ProjectileGravityScale =
			(Trajectory == EEWProjectileTrajectory::Straight) ? 0.f : ArcGravityScale;
	}

	Projectile->SetLaunchVelocity(LaunchVelocity);

	// 자신과는 충돌하지 않도록
	if (UPrimitiveComponent* Root = Cast<UPrimitiveComponent>(Projectile->GetRootComponent()))
	{
		Root->IgnoreActorWhenMoving(this, true);
	}
}

void AEWUnitBase::ApplyDamageToTarget(AActor* TargetActor)
{
	
	if (!ASC || !DamageEffect || !CombatAttributes || !TargetActor) return;

	IAbilitySystemInterface* TargetASI = Cast<IAbilitySystemInterface>(TargetActor);
	if (!TargetASI)
	{
		return;
	}

	UAbilitySystemComponent* TargetASC = TargetASI->GetAbilitySystemComponent();
	if (!TargetASC)
	{
		return;
	}

	FGameplayEffectContextHandle ContextHandle = ASC->MakeEffectContext();
	ContextHandle.AddSourceObject(this);

	FGameplayEffectSpecHandle SpecHandle = ASC->MakeOutgoingSpec(DamageEffect, 1.f, ContextHandle);
	if (!SpecHandle.IsValid()) return;

	const float Damage = CombatAttributes->GetDamage();

	SpecHandle.Data->SetSetByCallerMagnitude(TAG_Data_Damage, -Damage);

	if (TargetActor->Implements<UEWCombatTargetInterface>())
	{
		IEWCombatTargetInterface::Execute_NotifyDamageReceived(TargetActor, this, Damage);
	}

	ASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);

	// 레인 전투 위치 기록: 공격자/피격자 중간 지점을 "전투 현장"으로 PC에 보고
	if (UWorld* World = GetWorld())
	{
		if (IEWWorldEvents* PC = Cast<IEWWorldEvents>(UGameplayStatics::GetPlayerController(World, 0)))
		{
			const FVector AttackerLoc = GetActorLocation();
			const FVector TargetLoc = TargetActor->GetActorLocation();
			const FVector CombatMid = (AttackerLoc + TargetLoc) * 0.5f;
			PC->ReportCombatLocation(CombatMid);
		}
	}
}

bool AEWUnitBase::IsRangedUnit() const
{
	return UnitData && UnitData->WeaponData;
}

float AEWUnitBase::GetProjectileRange() const
{
	return IsRangedUnit() ? FMath::Max(0.f, UnitData->WeaponData->ProjectileRange) : 0.f;
}
