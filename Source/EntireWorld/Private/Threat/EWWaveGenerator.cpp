#include "EW/Threat/EWWaveGenerator.h"

#include "AIController.h"
#include "EW/Forces/EWUnitBase.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "EW/Threat/EWWaveSpawnPoint.h"

const FEWWaveDefinition AEWWaveGenerator::EmptyWaveDefinition = FEWWaveDefinition();

AEWWaveGenerator::AEWWaveGenerator()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AEWWaveGenerator::BeginPlay()
{
	Super::BeginPlay();

	CacheSpawnPoints();

	if (bAutoStart)
	{
		StartWaves();
	}
}

void AEWWaveGenerator::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopWaves();
	Super::EndPlay(EndPlayReason);
}

void AEWWaveGenerator::StartWaves()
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
		&AEWWaveGenerator::StartNextWave,
		FMath::Max(WaveInterval, 1.0f),
		true,
		FMath::Max(InitialDelay, 0.0f));
}

void AEWWaveGenerator::StopWaves()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(WaveTimerHandle);
	}
}

void AEWWaveGenerator::StartNextWave()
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

	const FEWWaveDefinition& Wave = Waves[CurrentWaveIndex];
	for (const FEWWaveSpawnGroup& SpawnGroup : Wave.SpawnGroups)
	{
		SpawnGroupUnits(SpawnGroup);
	}

	++CurrentWaveIndex;
}

FEWWaveDefinition AEWWaveGenerator::GetNextWaveDefinition() const
{
	if (Waves.IsValidIndex(CurrentWaveIndex))
	{
		return Waves[CurrentWaveIndex];
	}

	return EmptyWaveDefinition;
}

void AEWWaveGenerator::CacheSpawnPoints()
{
	SpawnPoints.Reset();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (TActorIterator<AEWWaveSpawnPoint> It(World); It; ++It)
	{
		if (IsValid(*It))
		{
			SpawnPoints.Add(*It);
		}
	}
}

AActor* AEWWaveGenerator::ResolveCentralBase() const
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

AEWWaveSpawnPoint* AEWWaveGenerator::FindSpawnPoint(FName DirectionId) const
{
	for (AEWWaveSpawnPoint* SpawnPoint : SpawnPoints)
	{
		if (IsValid(SpawnPoint) && SpawnPoint->GetDirectionId() == DirectionId)
		{
			return SpawnPoint;
		}
	}

	return nullptr;
}

// EW: DP-WAVES
void AEWWaveGenerator::SpawnGroupUnits(const FEWWaveSpawnGroup& SpawnGroup)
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
		SpawnDelegate.BindUObject(this, &AEWWaveGenerator::SpawnOneUnit, SpawnGroup);
		FTimerHandle TempHandle;
		GetWorldTimerManager().SetTimer(TempHandle, SpawnDelegate, Delay, false);
	}
}

void AEWWaveGenerator::SpawnOneUnit(FEWWaveSpawnGroup SpawnGroup)
{
	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld() || !SpawnGroup.UnitClass)
	{
		return;
	}

	AEWWaveSpawnPoint* SpawnPoint = FindSpawnPoint(SpawnGroup.DirectionId);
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

	AEWUnitBase* Unit = World->SpawnActorDeferred<AEWUnitBase>(
		SpawnGroup.UnitClass,
		SpawnTransform,
		this,
		nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);

	if (!Unit)
	{
		return;
	}

	Unit->InitializeDeployment(FGenericTeamId(static_cast<uint8>(SpawnTeam)), false, nullptr);

	UGameplayStatics::FinishSpawningActor(Unit, SpawnTransform);

	if (!Unit->GetController())
	{
		Unit->SpawnDefaultController();
	}

	GetWorldTimerManager().SetTimerForNextTick(
		FTimerDelegate::CreateUObject(
			this,
			&AEWWaveGenerator::IssueInitialCommand,
			TWeakObjectPtr<AEWUnitBase>(Unit),
			TargetLocation));
}

FVector AEWWaveGenerator::ResolveTargetLocation(AActor* Target) const
{
	FVector TargetLocation = IsValid(Target) ? Target->GetActorLocation() : GetActorLocation();
	if (TargetScatterRadius > 0.f)
	{
		const FVector2D Scatter = FMath::RandPointInCircle(TargetScatterRadius);
		TargetLocation += FVector(Scatter.X, Scatter.Y, 0.f);
	}
	return TargetLocation;
}

void AEWWaveGenerator::IssueInitialCommand(TWeakObjectPtr<AEWUnitBase> Unit, FVector TargetLocation)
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
