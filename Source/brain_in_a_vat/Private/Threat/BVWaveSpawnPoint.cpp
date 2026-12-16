#include "EW/Threat/BVWaveSpawnPoint.h"

ABVWaveSpawnPoint::ABVWaveSpawnPoint()
{
	PrimaryActorTick.bCanEverTick = false;
}

FVector ABVWaveSpawnPoint::GetSpawnLocation() const
{
	if (SpawnRadius <= 0.f)
	{
		return GetActorLocation();
	}

	const FVector2D Offset2D = FMath::RandPointInCircle(SpawnRadius);
	return GetActorLocation() + FVector(Offset2D.X, Offset2D.Y, 0.f);
}
