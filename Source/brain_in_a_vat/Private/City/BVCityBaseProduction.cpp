#include "EW/City/BVCityBase.h"
#include "EW/Forces/BVUnitBase.h"
#include "EW/Navigation/BVLane.h"

void ABVCityBase::SpawnUnit()
{
	if (TeamType == EBVTeam::Neutral || !SpawnUnitClass || !GetWorld()) return;
	const bool bPlayer = TeamType == EBVTeam::Player;
	FVector Direction = bPlayer ? PlayerSpawnDirection() : GetActorForwardVector().GetSafeNormal2D();
	if (Direction.IsNearlyZero()) Direction = FVector::ForwardVector;
	const FVector Location = GetActorLocation() + Direction * SpawnRadiusFromBounds() + FVector(0, 0, 50);
	SpawnProducedUnit(FTransform(Direction.Rotation(), Location), bPlayer ? PlayerTeamLane.Get() : EnemyTeamLane.Get());
}

// EW: DP-CITYSPAWN
void ABVCityBase::ResetSpawnTimerForCurrentTeam()
{
	FTimerManager& TimerManager = GetWorldTimerManager();
	TimerManager.ClearTimer(SpawnTimerHandle);
	ElapsedTime = 0.f;

	const bool bWillProduce =
		(TeamType != EBVTeam::Neutral) && SpawnUnitClass && RespawnInterval > 0.f;

	// 생산 상태를 머티리얼에도 반영(펄스 on/off).
	SetIsProducing(bWillProduce);

	if (!bWillProduce) return;

	TimerManager.SetTimer(
		SpawnTimerHandle,
		this,
		&ABVBuildingBase::SpawnUnit,
		RespawnInterval,
		true,
		RespawnInterval);
}
