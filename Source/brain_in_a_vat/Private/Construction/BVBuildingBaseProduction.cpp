#include "EW/Construction/BVBuildingBase.h"
#include "EW/Navigation/BVLane.h"
#include "EngineUtils.h"
#include "EW/Forces/BVUnitBase.h"
#include "Components/WidgetComponent.h"
#include "Components/BoxComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Perception/AIPerceptionStimuliSourceComponent.h"
#include "Perception/AISense_Sight.h"
#include "EW/Contracts/BVCollision.h"
#include "EW/Forces/UnitStats.h"
#include "Kismet/GameplayStatics.h"
#include "EW/Combat/GASTags.h"
#include "Components/DecalComponent.h"
#include "Materials/MaterialInterface.h"

void ABVBuildingBase::SpawnUnit()
{
	if (!SpawnUnitClass) return;

	UWorld* World = GetWorld();
	if (!World) return;

	const bool bPlayerOwnedSpawn = (TeamType == EBVTeam::Player);

	const float SpawnRadius = SpawnRadiusFromBounds();
	const FVector BuildingLoc = GetActorLocation();

	// 스폰 위치: 기본은 Forward 방향으로 반경만큼 이동한 지점.
	// City 산하면 lane 무시(도시 rally로 가야 하니까), 아니면 lane 우선.
	FVector SpawnLocation    = BuildingLoc + GetActorForwardVector() * SpawnRadius;
	FVector SpawnDirection   = GetActorForwardVector();

	if (bPlayerOwnedSpawn)
	{
		const FVector Dir2D = PlayerSpawnDirection();
		SpawnLocation = BuildingLoc + Dir2D * SpawnRadius;
		SpawnDirection = Dir2D;
	}
	else if (AssignedLane)
	{
		const FVector FootOnLane         = AssignedLane->GetPerpendicularFoot(BuildingLoc);
		const FVector BuildingToFoot     = FVector(FootOnLane.X - BuildingLoc.X, FootOnLane.Y - BuildingLoc.Y, 0.f);
		const float   DistanceToLane     = BuildingToFoot.Size();

		if (DistanceToLane <= SpawnRadius)
		{
			// 레인이 건물 반경 안/내부를 지나감.
			// 수선의 발에 그대로 스폰하면 건물 안쪽에 꽂혀서 낙하 버그 발생.
			// → 수선의 발에서 "적 베이스 방향"으로 SpawnRadius만큼 밀어서 건물 밖에 배치.
			FVector LaneDir =
				(AssignedLane->GetEnemyBaseLocation() - AssignedLane->GetFriendlyBaseLocation()).GetSafeNormal2D();
			if (LaneDir.IsNearlyZero())
			{
				LaneDir = FVector(GetActorForwardVector().X, GetActorForwardVector().Y, 0.f).GetSafeNormal();
			}
			SpawnLocation = FVector(FootOnLane.X, FootOnLane.Y, BuildingLoc.Z) + LaneDir * SpawnRadius;
		}
		else if (!BuildingToFoot.IsNearlyZero())
		{
			// 레인이 반경 밖 -> 반경 경계에서 레인 쪽으로 가장 가까운 점
			SpawnLocation = BuildingLoc + BuildingToFoot.GetSafeNormal() * SpawnRadius;
		}

		// 스폰 방향은 적 베이스 쪽으로
		const FVector ToEnemy = (AssignedLane->GetEnemyBaseLocation() - SpawnLocation).GetSafeNormal2D();
		if (!ToEnemy.IsNearlyZero())
		{
			SpawnDirection = ToEnemy;
		}
	}

	SpawnLocation.Z += 50.0f;
	const FRotator  SpawnRotation = SpawnDirection.Rotation();
	const FTransform SpawnTransform(SpawnRotation, SpawnLocation);

	SpawnProducedUnit(SpawnTransform, AssignedLane);
}

void ABVBuildingBase::SpawnProducedUnit(const FTransform& Transform, ABVLane* Lane)
{
	UWorld* World = GetWorld();
	if (!World || !SpawnUnitClass) return;
	ABVUnitBase* Unit = World->SpawnActorDeferred<ABVUnitBase>(
		SpawnUnitClass, Transform, this, nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Unit) return;

	// OnPossess must observe the final team and movement policy.
	Unit->SetGenericTeamId(GetGenericTeamId());
	Unit->bMoveOnlyByPlayerCommand = TeamType == EBVTeam::Player;
	if (!Unit->bMoveOnlyByPlayerCommand && Lane) Unit->AssignedLane = Lane;
	Unit->FinishSpawning(Transform);
}

void ABVBuildingBase::SetIsProducing(bool bIsProducing)
{
	const float Value = bIsProducing ? 1.f : 0.f;
	for (UMaterialInstanceDynamic* MID : DynamicMaterials)
	{
		if (MID)
		{
			MID->SetScalarParameterValue(IsProducingParamName, Value);
		}
	}
}

float ABVBuildingBase::SpawnRadiusFromBounds() const
{
	return BoxComponent ? BoxComponent->GetScaledBoxExtent().X + 100.f : 200.f;
}

FVector ABVBuildingBase::PlayerSpawnDirection() const
{
	FVector CameraLoc = FVector::ZeroVector;
	FRotator CameraRot = FRotator::ZeroRotator;
	FVector Dir2D = FVector::ZeroVector;

	if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
	{
		PC->GetPlayerViewPoint(CameraLoc, CameraRot);
		Dir2D = FVector(CameraLoc.X - GetActorLocation().X, CameraLoc.Y - GetActorLocation().Y, 0.f).GetSafeNormal();

		if (Dir2D.IsNearlyZero())
		{
			const FVector ViewDir = CameraRot.Vector();
			Dir2D = FVector(-ViewDir.X, -ViewDir.Y, 0.f).GetSafeNormal();
		}
	}

	if (Dir2D.IsNearlyZero())
	{
		Dir2D = FVector(GetActorForwardVector().X, GetActorForwardVector().Y, 0.f).GetSafeNormal();
	}
	if (Dir2D.IsNearlyZero())
	{
		Dir2D = FVector::ForwardVector;
	}

	return Dir2D;
}
