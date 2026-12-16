#include "EW/Encounter/EWBattleSpawnPoint.h"

AEWBattleSpawnPoint::AEWBattleSpawnPoint()
{
	PrimaryActorTick.bCanEverTick = false;
}

FVector AEWBattleSpawnPoint::GetSpawnLocationForIndex(int32 Index) const
{
	const FVector SafeDirection = RowDirection.IsNearlyZero() ? FVector::RightVector : RowDirection.GetSafeNormal();
	return GetActorLocation() + SafeDirection * UnitSpacing * static_cast<float>(FMath::Max(0, Index));
}
