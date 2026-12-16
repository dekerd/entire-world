#include "EW/Run/BVRunStateSubsystem.h"

void UBVRunStateSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	ResetRunState();
}

void UBVRunStateSubsystem::Deinitialize()
{
	ResetRunState();

	Super::Deinitialize();
}

// EW: DP-LIFETIME
void UBVRunStateSubsystem::ResetRunState()
{
	const int32 OldGold = GetResourceAmount(EBVResourceType::Gold);
	ArmyRoster.Clear();
	ResourceInventory.Resources.Reset();
	bGoldInitialized = false;
	CurrentWaveIndex = FMath::Max(1, InitialWaveIndex);
	WaveTimeRemaining = FMath::Max(0.0f, DefaultWaveIntervalSeconds);
	ClearWorldMapReturnState();
	PendingBattles.Reset();
	ClearLastBattleResult();
	PublishGold(OldGold);
}

void UBVRunStateSubsystem::SaveWorldMapReturnState(FName MapName, const FTransform& ReturnTransform)
{
	WorldMapName = MapName;
	WorldMapReturnTransform = ReturnTransform;
	bHasWorldMapReturnState = !WorldMapName.IsNone();
}

void UBVRunStateSubsystem::ClearWorldMapReturnState()
{
	bHasWorldMapReturnState = false;
	WorldMapName = NAME_None;
	WorldMapReturnTransform = FTransform::Identity;
}
