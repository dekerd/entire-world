#include "EW/Threat/BVWaveGenerator.h"

#include "AIController.h"
#include "EW/Forces/BVUnitBase.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "EW/Threat/BVWaveSpawnPoint.h"

const FBVWaveDefinition ABVWaveGenerator::EmptyWaveDefinition = FBVWaveDefinition();

ABVWaveGenerator::ABVWaveGenerator()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ABVWaveGenerator::BeginPlay()
{
	Super::BeginPlay();

	CacheSpawnPoints();

	if (bAutoStart)
	{
		StartWaves();
	}
}

void ABVWaveGenerator::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopWaves();
	Super::EndPlay(EndPlayReason);
}

void ABVWaveGenerator::StartWaves()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	World->GetTimerManager().ClearTimer(WaveTimerHandle);
	World->GetTimerManager().SetTimer(
		WaveTimerHandle,
		this,
		&ABVWaveGenerator::StartNextWave,
		FMath::Max(WaveInterval, 1.0f),
		true,
		FMath::Max(InitialDelay, 0.0f));
}

void ABVWaveGenerator::StopWaves()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(WaveTimerHandle);
	}
}

void ABVWaveGenerator::StartNextWave()
{
	if (Waves.Num() == 0)
	{
		return;
	}

	if (CurrentWaveIndex >= Waves.Num())
	{
		if (!bLoopWaves)
		{
			StopWaves();
			return;
		}

		CurrentWaveIndex = 0;
	}

	const FBVWaveDefinition& Wave = Waves[CurrentWaveIndex];
	for (const FBVWaveSpawnGroup& SpawnGroup : Wave.SpawnGroups)
	{
		SpawnGroupUnits(SpawnGroup);
	}

	++CurrentWaveIndex;
}

FBVWaveDefinition ABVWaveGenerator::GetNextWaveDefinition() const
{
	if (Waves.IsValidIndex(CurrentWaveIndex))
	{
		return Waves[CurrentWaveIndex];
	}

	return EmptyWaveDefinition;
}

void ABVWaveGenerator::CacheSpawnPoints()
{
	SpawnPoints.Reset();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (TActorIterator<ABVWaveSpawnPoint> It(World); It; ++It)
	{
		if (IsValid(*It))
		{
			SpawnPoints.Add(*It);
		}
	}
}

AActor* ABVWaveGenerator::ResolveCentralBase() const
{
	if (IsValid(CentralBase))
	{
		return CentralBase;
	}

	UWorld* World = GetWorld();
	if (!World || CentralBaseTag == NAME_None)
	{
		return nullptr;
	}

	TArray<AActor*> TaggedActors;
	UGameplayStatics::GetAllActorsWithTag(World, CentralBaseTag, TaggedActors);
	for (AActor* Actor : TaggedActors)
	{
		if (IsValid(Actor))
		{
			return Actor;
		}
	}

	return nullptr;
}

ABVWaveSpawnPoint* ABVWaveGenerator::FindSpawnPoint(FName DirectionId) const
{
	for (ABVWaveSpawnPoint* SpawnPoint : SpawnPoints)
	{
		if (IsValid(SpawnPoint) && SpawnPoint->GetDirectionId() == DirectionId)
		{
			return SpawnPoint;
		}
	}

	return nullptr;
}

void ABVWaveGenerator::SpawnGroupUnits(const FBVWaveSpawnGroup& SpawnGroup)
{
	if (!SpawnGroup.UnitClass || SpawnGroup.Count <= 0)
	{
		return;
	}

	for (int32 Index = 0; Index < SpawnGroup.Count; ++Index)
	{
		const float Delay = FMath::Max(SpawnGroup.SpawnInterval, 0.0f) * Index;
		if (Delay <= 0.f)
		{
			SpawnOneUnit(SpawnGroup);
			continue;
		}

		FTimerDelegate SpawnDelegate;
		SpawnDelegate.BindUObject(this, &ABVWaveGenerator::SpawnOneUnit, SpawnGroup);
		FTimerHandle TempHandle;
		GetWorldTimerManager().SetTimer(TempHandle, SpawnDelegate, Delay, false);
	}
}

void ABVWaveGenerator::SpawnOneUnit(FBVWaveSpawnGroup SpawnGroup)
{
	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld() || !SpawnGroup.UnitClass)
	{
		return;
	}

	ABVWaveSpawnPoint* SpawnPoint = FindSpawnPoint(SpawnGroup.DirectionId);
	AActor* Target = ResolveCentralBase();
	if (!SpawnPoint || !Target)
	{
		return;
	}

	const FVector SpawnLocation = SpawnPoint->GetSpawnLocation();
	const FVector TargetLocation = ResolveTargetLocation(Target);
	const FVector DirectionToTarget = (TargetLocation - SpawnLocation).GetSafeNormal2D();
	const FRotator SpawnRotation = DirectionToTarget.IsNearlyZero()
		? FRotator::ZeroRotator
		: DirectionToTarget.Rotation();
	const FTransform SpawnTransform(SpawnRotation, SpawnLocation);

	ABVUnitBase* Unit = World->SpawnActorDeferred<ABVUnitBase>(
		SpawnGroup.UnitClass,
		SpawnTransform,
		this,
		nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);

	if (!Unit)
	{
		return;
	}

	Unit->SetGenericTeamId(FGenericTeamId(static_cast<uint8>(SpawnTeam)));
	Unit->bMoveOnlyByPlayerCommand = false;
	Unit->AssignedLane = nullptr;

	UGameplayStatics::FinishSpawningActor(Unit, SpawnTransform);

	if (!Unit->GetController())
	{
		Unit->SpawnDefaultController();
	}

	GetWorldTimerManager().SetTimerForNextTick(
		FTimerDelegate::CreateUObject(
			this,
			&ABVWaveGenerator::IssueInitialCommand,
			TWeakObjectPtr<ABVUnitBase>(Unit),
			TargetLocation));
}

FVector ABVWaveGenerator::ResolveTargetLocation(AActor* Target) const
{
	FVector TargetLocation = IsValid(Target) ? Target->GetActorLocation() : GetActorLocation();
	if (TargetScatterRadius > 0.f)
	{
		const FVector2D Scatter = FMath::RandPointInCircle(TargetScatterRadius);
		TargetLocation += FVector(Scatter.X, Scatter.Y, 0.f);
	}
	return TargetLocation;
}

void ABVWaveGenerator::IssueInitialCommand(TWeakObjectPtr<ABVUnitBase> Unit, FVector TargetLocation)
{
	ABVUnitBase* UnitPtr = Unit.Get();
	if (!UnitPtr || UnitPtr->bIsDead)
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
