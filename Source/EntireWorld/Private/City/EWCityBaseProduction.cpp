#include "EW/City/EWCityBase.h"
#include "EW/Forces/EWUnitBase.h"
#include "EW/Navigation/EWLane.h"

void AEWCityBase::SpawnUnit()
{
	if (TeamType == EEWTeam::Neutral || !SpawnUnitClass || !GetWorld()) return;
	const bool bPlayer = TeamType == EEWTeam::Player;
	FVector Direction = bPlayer ? PlayerSpawnDirection() : GetActorForwardVector().GetSafeNormal2D();
	if (Direction.IsNearlyZero()) Direction = FVector::ForwardVector;
	const FVector Location = GetActorLocation() + Direction * SpawnRadiusFromBounds() + FVector(0, 0, 50);
	SpawnProducedUnit(FTransform(Direction.Rotation(), Location), bPlayer ? PlayerTeamLane.Get() : EnemyTeamLane.Get());
}

// EW: DP-CITYSPAWN
void AEWCityBase::ResetSpawnTimerForCurrentTeam()
{
	FTimerManager& TimerManager = GetWorldTimerManager();
	TimerManager.ClearTimer(SpawnTimerHandle);
	ElapsedTime = 0.f;

	const bool bWillProduce =
		(TeamType != EEWTeam::Neutral) && SpawnUnitClass && RespawnInterval > 0.f;

	// 생산 상태를 머티리얼에도 반영(펄스 on/off).
	SetIsProducing(bWillProduce);

	if (!bWillProduce) return;

	TimerManager.SetTimer(
		SpawnTimerHandle,
		this,
		&AEWBuildingBase::SpawnUnit,
		RespawnInterval,
		true,
		RespawnInterval);
}
