// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Construction/EWDefenseTower.h"

#include "Components/SphereComponent.h"
#include "EW/Combat/EWGASTags.h"
#include "EW/Contracts/EWCombatTargetInterface.h"
#include "EW/Combat/EWLaserBeamBase.h"
#include "EW/Contracts/EWPlayerPorts.h"
#include "Kismet/GameplayStatics.h"


// Sets default values
AEWDefenseTower::AEWDefenseTower()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	// [GAS] Damage GE
	if (!DamageEffect)
	{
		static ConstructorHelpers::FClassFinder<UGameplayEffect> DamageGEClass(TEXT("/Script/Engine.Blueprint'/Game/GAS/GE/GE_LaserDamage.GE_LaserDamage_C'"));
		if (DamageGEClass.Succeeded())
		{
			DamageEffect = DamageGEClass.Class;
		}
	}

	// Attack Range Component
	AttackRangeSphere = CreateDefaultSubobject<USphereComponent>(TEXT("AttackRangeSphere"));
	AttackRangeSphere->SetupAttachment(RootComponent);
	AttackRangeSphere->InitSphereRadius(AttackRange);
	AttackRangeSphere->SetCollisionProfileName(TEXT("Trigger"));
}

// Called when the game starts or when spawned
// EW: DP-TOWER
void AEWDefenseTower::BeginPlay()
{
	Super::BeginPlay();

	// Attack Range Setting (for towers)

	if (bCanAttack && AttackRangeSphere)
	{
		AttackRangeSphere->SetSphereRadius(AttackRange);
		AttackRangeSphere->OnComponentBeginOverlap.AddDynamic(this, &AEWDefenseTower::OnAttackRangeBeginOverlap);
		AttackRangeSphere->OnComponentEndOverlap.AddDynamic(this, &AEWDefenseTower::OnAttackRangeEndOverlap);

		TArray<AActor*> OverlappingActors;
		AttackRangeSphere->GetOverlappingActors(OverlappingActors);

		for (AActor* Actor : OverlappingActors)
		{
			if (!Actor || Actor == this) continue;

			const IGenericTeamAgentInterface* TargetTeamAgent = Cast<IGenericTeamAgentInterface>(Actor);
			if (!TargetTeamAgent) continue;

			FGenericTeamId OtherTeamId = TargetTeamAgent->GetGenericTeamId();
			FGenericTeamId MyTeamId = GetGenericTeamId();

			// 같은 팀이 아니면 전부 적대 대상(중립 거점 포함).
			if (OtherTeamId != MyTeamId)
			{
				EnemiesInRange.AddUnique(Actor);
			}
		}
	}
	else
	{
		AttackRangeSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		
	}
	
}

void AEWDefenseTower::OnAttackRangeBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	
	if (!OtherActor || OtherActor == this) return;
	
	const IGenericTeamAgentInterface* TargetTeamAgent = Cast<IGenericTeamAgentInterface>(OtherActor);
	if (!TargetTeamAgent) return;

	FGenericTeamId OtherTeamId = TargetTeamAgent->GetGenericTeamId();
	FGenericTeamId MyTeamId = GetGenericTeamId();

	// 같은 팀이 아니면 전부 적대 대상(중립 거점 포함).
	if (OtherTeamId != MyTeamId)
	{
		EnemiesInRange.AddUnique(OtherActor);
	}
}

void AEWDefenseTower::OnAttackRangeEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (OtherActor)
	{
		EnemiesInRange.Remove(OtherActor);
	}
}

void AEWDefenseTower::FireLaser(float DeltaTime)
{
	TimeSinceLastShot += DeltaTime;
	if (TimeSinceLastShot < FireInterval) return;

	AActor* Target = FindNearestEnemy();
	if (!Target) return;

	// Fire!
	TimeSinceLastShot = 0;

	if (UWorld* World = GetWorld())
	{

		// Set Fire Location
		FVector FireLocation;
		if (StaticMeshComponent && StaticMeshComponent->DoesSocketExist(FireSocketName))
		{
			FireLocation = StaticMeshComponent->GetSocketLocation(FireSocketName);
		}
		else
		{
			FireLocation = GetActorLocation() + FVector(0, 0, 150.f);
		}
		
		FVector TargetLocation = Target->GetActorLocation();

		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		AEWLaserBeamBase* Laser = World->SpawnActor<AEWLaserBeamBase>(AEWLaserBeamBase::StaticClass(),
																      FireLocation,
																      FRotator::ZeroRotator,
																      SpawnParams);
		if (Laser)
		{
			Laser->InitBeamEnd(FireLocation, TargetLocation);
		}
	}

	ApplyDamage(Target);
}

AActor* AEWDefenseTower::FindNearestEnemy()
{
	AActor* NearestTarget = nullptr;
	float BestDistSq = FLT_MAX;
	FVector MyLoc = GetActorLocation();

	for (int32 i = EnemiesInRange.Num() - 1; i >= 0; --i)
	{
		AActor* Target = EnemiesInRange[i].Get();

		// If the target is invalid or destroyed, then remove from the list
		if (!IsValid(Target) || (Target->Implements<UEWCombatTargetInterface>() && IEWCombatTargetInterface::Execute_IsCombatTargetDestroyed(Target)))
		{
			EnemiesInRange.RemoveAt(i);
			continue;
		}

		float DistSq = FVector::DistSquared(MyLoc, Target->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			NearestTarget = Target;
		}
	}

	return NearestTarget;
}

void AEWDefenseTower::ApplyDamage(AActor* Target)
{
	if (!ASC || !DamageEffect) return;

	IAbilitySystemInterface* TargetASI = Cast<IAbilitySystemInterface>(Target);
	if (!TargetASI) return;

	UAbilitySystemComponent* TargetASC = TargetASI->GetAbilitySystemComponent();
	if (!TargetASC) return;

	FGameplayEffectContextHandle ContextHandle = ASC->MakeEffectContext();
	ContextHandle.AddSourceObject(this);

	FGameplayEffectSpecHandle SpecHandle = ASC->MakeOutgoingSpec(DamageEffect, 1.f, ContextHandle);
	if (SpecHandle.IsValid())
	{
		SpecHandle.Data->SetSetByCallerMagnitude(TAG_Data_Damage, -AttackDamage);
		ASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);

		// 전투 위치 기록
		if (UWorld* World = GetWorld())
		{
			if (IEWWorldEvents* PC = Cast<IEWWorldEvents>(UGameplayStatics::GetPlayerController(World, 0)))
			{
				const FVector CombatMid = (GetActorLocation() + Target->GetActorLocation()) * 0.5f;
				PC->ReportCombatLocation(CombatMid);
			}
		}
	}
}

// Called every frame
void AEWDefenseTower::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Building Defense System
	if (bCanAttack)
	{
		FireLaser(DeltaTime);
	}
}

