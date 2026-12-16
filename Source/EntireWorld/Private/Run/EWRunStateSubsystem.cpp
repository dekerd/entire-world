#include "EW/Run/EWRunStateSubsystem.h"

void UEWRunStateSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	ResetRunState();
}

void UEWRunStateSubsystem::Deinitialize()
{
	ResetRunState();

	Super::Deinitialize();
}

// EW: DP-LIFETIME
void UEWRunStateSubsystem::ResetRunState()
{
	const int32 OldGold = GetResourceAmount(EEWResourceType::Gold);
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

void UEWRunStateSubsystem::SaveWorldMapReturnState(FName MapName, const FTransform& ReturnTransform)
{
	WorldMapName = MapName;
	WorldMapReturnTransform = ReturnTransform;
	bHasWorldMapReturnState = !WorldMapName.IsNone();
}

void UEWRunStateSubsystem::ClearWorldMapReturnState()
{
	bHasWorldMapReturnState = false;
	WorldMapName = NAME_None;
	WorldMapReturnTransform = FTransform::Identity;
}
