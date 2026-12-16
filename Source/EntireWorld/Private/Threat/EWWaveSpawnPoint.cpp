#include "EW/Threat/EWWaveSpawnPoint.h"

AEWWaveSpawnPoint::AEWWaveSpawnPoint()
{
	PrimaryActorTick.bCanEverTick = false;
}

FVector AEWWaveSpawnPoint::GetSpawnLocation() const
{
	if (SpawnRadius <= 0.f)
	{
		return GetActorLocation();
	}

	const FVector2D Offset2D = FMath::RandPointInCircle(SpawnRadius);
	return GetActorLocation() + FVector(Offset2D.X, Offset2D.Y, 0.f);
}
