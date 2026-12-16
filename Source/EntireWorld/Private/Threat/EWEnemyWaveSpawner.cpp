#include "EW/Threat/EWEnemyWaveSpawner.h"

#include "AIController.h"
#include "EW/Orders/EWPlayerController.h"
#include "EW/City/EWCityBase.h"
#include "EW/Forces/EWUnitBase.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "EW/Hero/EWHero.h"
#include "NavigationSystem.h"

AEWEnemyWaveSpawner::AEWEnemyWaveSpawner()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AEWEnemyWaveSpawner::BeginPlay()
{
	Super::BeginPlay();

	if (bAutoStart)
	{
		StartSpawning();
	}
}

void AEWEnemyWaveSpawner::StartSpawning()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	World->GetTimerManager().ClearTimer(SpawnTimerHandle);
	World->GetTimerManager().SetTimer(
		SpawnTimerHandle,
		this,
		&AEWEnemyWaveSpawner::SpawnWave,
		FMath::Max(SpawnInterval, 0.1f),
		true,
		FMath::Max(InitialDelay, 0.f));
}

void AEWEnemyWaveSpawner::StopSpawning()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SpawnTimerHandle);
	}
}

// EW: DP-LOCAL
void AEWEnemyWaveSpawner::SpawnWave()
{
	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld())
	{
		return;
	}

	PruneSpawnedUnits();

	const int32 AliveCount = SpawnedUnits.Num();
	if (MaxAliveSpawnedUnits > 0 && AliveCount >= MaxAliveSpawnedUnits)
	{
		return;
	}

	AActor* Target = ResolveTargetActor();
	if (!Target)
	{
		return;
	}

	const int32 SpawnBudget = MaxAliveSpawnedUnits > 0
		? FMath::Min(UnitsPerWave, MaxAliveSpawnedUnits - AliveCount)
		: UnitsPerWave;

	for (int32 Index = 0; Index < SpawnBudget; ++Index)
	{
		TSubclassOf<AEWUnitBase> UnitClass = PickUnitClass();
		if (!UnitClass)
		{
			return;
		}

		FVector SpawnLocation;
		if (!FindSpawnLocation(SpawnLocation))
		{
			continue;
		}

		const FVector TargetLocation = ResolveTargetLocation(Target);
		const FVector DirectionToTarget = (TargetLocation - SpawnLocation).GetSafeNormal2D();
		const FRotator SpawnRotation = DirectionToTarget.IsNearlyZero()
			? FRotator::ZeroRotator
			: DirectionToTarget.Rotation();

		const FTransform SpawnTransform(SpawnRotation, SpawnLocation);
		AEWUnitBase* Unit = World->SpawnActorDeferred<AEWUnitBase>(
			UnitClass,
			SpawnTransform,
			this,
			nullptr,
			ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);

		if (!Unit)
		{
			continue;
		}

		Unit->InitializeDeployment(FGenericTeamId(static_cast<uint8>(SpawnTeam)), false, nullptr);

		UGameplayStatics::FinishSpawningActor(Unit, SpawnTransform);

		if (!Unit->GetController())
		{
			Unit->SpawnDefaultController();
		}

		SpawnedUnits.Add(Unit);

		GetWorldTimerManager().SetTimerForNextTick(
			FTimerDelegate::CreateUObject(
				this,
				&AEWEnemyWaveSpawner::IssueInitialCommand,
				TWeakObjectPtr<AEWUnitBase>(Unit),
				TargetLocation));
	}
}

void AEWEnemyWaveSpawner::PruneSpawnedUnits()
{
	SpawnedUnits.RemoveAll([](const TWeakObjectPtr<AEWUnitBase>& Unit)
	{
		const AEWUnitBase* UnitPtr = Unit.Get();
		return !UnitPtr || UnitPtr->IsActorBeingDestroyed() || UnitPtr->IsUnitDead();
	});
}

AActor* AEWEnemyWaveSpawner::ResolveTargetActor() const
{
	if (IsValid(TargetActor))
	{
		return TargetActor;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	if (TargetActorTag != NAME_None)
	{
		TArray<AActor*> TaggedActors;
		UGameplayStatics::GetAllActorsWithTag(World, TargetActorTag, TaggedActors);
		for (AActor* Actor : TaggedActors)
		{
			if (IsValid(Actor))
			{
				return Actor;
			}
		}
	}

	if (bFallbackToPlayerOwnedCity)
	{
		AActor* BestCity = nullptr;
		float BestDistSq = TNumericLimits<float>::Max();
		const FVector2D Center2D = ResolveSpawnCenter();
		const FVector Center(Center2D.X, Center2D.Y, 0.f);

		for (TActorIterator<AEWCityBase> It(World); It; ++It)
		{
			AEWCityBase* City = *It;
			if (!IsValid(City) || City->bIsDestroyed)
			{
				continue;
			}

			if (City->GetGenericTeamId() != FGenericTeamId(static_cast<uint8>(EEWTeam::Player)))
			{
				continue;
			}

			const float DistSq = FVector::DistSquared2D(City->GetActorLocation(), Center);
			if (DistSq < BestDistSq)
			{
				BestDistSq = DistSq;
				BestCity = City;
			}
		}

		if (BestCity)
		{
			return BestCity;
		}
	}

	if (bFallbackToHero)
	{
		if (const AEWPlayerController* PC = Cast<AEWPlayerController>(UGameplayStatics::GetPlayerController(World, 0)))
		{
			if (IsValid(PC->HeroCharacter))
			{
				return PC->HeroCharacter;
			}
		}
	}

	return nullptr;
}

FVector AEWEnemyWaveSpawner::ResolveTargetLocation(AActor* Target) const
{
	FVector TargetLocation = IsValid(Target) ? Target->GetActorLocation() : GetActorLocation();
	if (TargetScatterRadius > 0.f)
	{
		const FVector2D Scatter = FMath::RandPointInCircle(TargetScatterRadius);
		TargetLocation += FVector(Scatter.X, Scatter.Y, 0.f);
	}
	return TargetLocation;
}

FVector2D AEWEnemyWaveSpawner::ResolveSpawnCenter() const
{
	if (bUsePlayerControllerMapCenter)
	{
		if (const AEWPlayerController* PC = Cast<AEWPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
		{
			return PC->MapCenter;
		}
	}

	if (bUseActorLocationAsFallbackCenter)
	{
		const FVector ActorLocation = GetActorLocation();
		return FVector2D(ActorLocation.X, ActorLocation.Y);
	}

	return SpawnCenter;
}

float AEWEnemyWaveSpawner::ResolveOuterRadius() const
{
	if (bUsePlayerControllerMapSizeAsOuterRadius)
	{
		if (const AEWPlayerController* PC = Cast<AEWPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
		{
			return FMath::Max(PC->MapSize * 0.5f, 1.f);
		}
	}

	return FMath::Max(SpawnOuterRadius, 1.f);
}

float AEWEnemyWaveSpawner::ResolveInnerRadius(float OuterRadius) const
{
	const float ClampedThickness = FMath::Clamp(SpawnRingThickness, 1.f, OuterRadius);
	return FMath::Max(OuterRadius - ClampedThickness, 0.f);
}

TSubclassOf<AEWUnitBase> AEWEnemyWaveSpawner::PickUnitClass() const
{
	TArray<TSubclassOf<AEWUnitBase>> ValidClasses;
	for (TSubclassOf<AEWUnitBase> UnitClass : UnitClasses)
	{
		if (UnitClass)
		{
			ValidClasses.Add(UnitClass);
		}
	}

	if (ValidClasses.Num() == 0)
	{
		return nullptr;
	}

	return ValidClasses[FMath::RandRange(0, ValidClasses.Num() - 1)];
}

bool AEWEnemyWaveSpawner::FindSpawnLocation(FVector& OutLocation) const
{
	const FVector2D Center = ResolveSpawnCenter();
	const float OuterRadius = ResolveOuterRadius();
	const float InnerRadius = ResolveInnerRadius(OuterRadius);
	const float InnerRadiusSq = FMath::Square(InnerRadius);
	const float OuterRadiusSq = FMath::Square(OuterRadius);

	for (int32 Attempt = 0; Attempt < FMath::Max(SpawnAttemptsPerUnit, 1); ++Attempt)
	{
		const float Angle = FMath::FRandRange(0.f, 2.f * PI);
		const float Radius = FMath::Sqrt(FMath::FRandRange(InnerRadiusSq, OuterRadiusSq));
		const FVector2D CandidateXY(
			Center.X + FMath::Cos(Angle) * Radius,
			Center.Y + FMath::Sin(Angle) * Radius);

		if (ProjectSpawnCandidateToWorld(CandidateXY, OutLocation))
		{
			return true;
		}
	}

	return false;
}

bool AEWEnemyWaveSpawner::ProjectSpawnCandidateToWorld(const FVector2D& CandidateXY, FVector& OutLocation) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const FVector TraceStart(CandidateXY.X, CandidateXY.Y, GetActorLocation().Z + GroundTraceStartHeight);
	const FVector TraceEnd(CandidateXY.X, CandidateXY.Y, GetActorLocation().Z - GroundTraceDepth);

	FVector GroundLocation(CandidateXY.X, CandidateXY.Y, GetActorLocation().Z);
	FHitResult GroundHit;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(EWEnemyWaveSpawnerGroundTrace), false, this);
	if (World->LineTraceSingleByChannel(GroundHit, TraceStart, TraceEnd, ECC_Visibility, QueryParams))
	{
		GroundLocation = GroundHit.ImpactPoint;
	}

	if (UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World))
	{
		FNavLocation NavLocation;
		if (NavSystem->ProjectPointToNavigation(GroundLocation, NavLocation, NavProjectionExtent))
		{
			OutLocation = NavLocation.Location + FVector(0.f, 0.f, SpawnZOffset);
			return true;
		}
	}

	if (GroundHit.bBlockingHit)
	{
		OutLocation = GroundLocation + FVector(0.f, 0.f, SpawnZOffset);
		return true;
	}

	return false;
}

void AEWEnemyWaveSpawner::IssueInitialCommand(TWeakObjectPtr<AEWUnitBase> Unit, FVector TargetLocation)
{
	AEWUnitBase* UnitPtr = Unit.Get();
	if (!UnitPtr || UnitPtr->IsUnitDead())
	{
		return;
	}

	if (!UnitPtr->GetController())
	{
		UnitPtr->SpawnDefaultController();
	}

	UnitPtr->IssueAttackMoveCommand(TargetLocation);

	if (AAIController* AIController = Cast<AAIController>(UnitPtr->GetController()))
	{
		AIController->MoveToLocation(TargetLocation, UnitPtr->CommandArrivalRadius, true);
	}
}
