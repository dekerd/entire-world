#include "Systems/BVRunStateSubsystem.h"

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

void UBVRunStateSubsystem::ResetRunState()
{
	ArmyRoster.Clear();
	ResourceInventory.Resources.Reset();
	CurrentWaveIndex = FMath::Max(1, InitialWaveIndex);
	WaveTimeRemaining = FMath::Max(0.0f, DefaultWaveIntervalSeconds);
	ClearWorldMapReturnState();
	ClearLastBattleResult();
}

void UBVRunStateSubsystem::SetArmyRoster(const FBVArmyRoster& NewArmyRoster)
{
	ArmyRoster = NewArmyRoster;
	ArmyRoster.Compact();
}

void UBVRunStateSubsystem::ClearArmyRoster()
{
	ArmyRoster.Clear();
}

int32 UBVRunStateSubsystem::AddUnitStack(const FBVUnitStack& UnitStack)
{
	return ArmyRoster.AddStack(UnitStack);
}

bool UBVRunStateSubsystem::RemoveUnitStack(const FBVUnitStack& UnitStack)
{
	return ArmyRoster.RemoveStack(UnitStack);
}

int32 UBVRunStateSubsystem::GetTotalUnitCount() const
{
	return ArmyRoster.GetTotalUnitCount();
}

void UBVRunStateSubsystem::SetResourceInventory(const FBVResourceInventory& NewResourceInventory)
{
	ResourceInventory = NewResourceInventory;
	ResourceInventory.Compact();
}

int32 UBVRunStateSubsystem::GetResourceAmount(EBVResourceType ResourceType) const
{
	return ResourceInventory.GetAmount(ResourceType);
}

void UBVRunStateSubsystem::SetResourceAmount(EBVResourceType ResourceType, int32 Amount)
{
	ResourceInventory.SetAmount(ResourceType, Amount);
}

void UBVRunStateSubsystem::AddResource(EBVResourceType ResourceType, int32 Amount)
{
	ResourceInventory.AddResource(ResourceType, Amount);
}

bool UBVRunStateSubsystem::CanAffordResources(const TArray<FBVResourceCost>& Costs) const
{
	return ResourceInventory.CanAfford(Costs);
}

bool UBVRunStateSubsystem::TrySpendResources(const TArray<FBVResourceCost>& Costs)
{
	return ResourceInventory.TrySpend(Costs);
}

void UBVRunStateSubsystem::SetCurrentWaveIndex(int32 NewWaveIndex)
{
	CurrentWaveIndex = FMath::Max(1, NewWaveIndex);
}

int32 UBVRunStateSubsystem::AdvanceWaveIndex()
{
	++CurrentWaveIndex;
	return CurrentWaveIndex;
}

void UBVRunStateSubsystem::SetWaveTimeRemaining(float NewTimeRemaining)
{
	WaveTimeRemaining = FMath::Max(0.0f, NewTimeRemaining);
}

void UBVRunStateSubsystem::ResetWaveCountdown()
{
	WaveTimeRemaining = FMath::Max(0.0f, DefaultWaveIntervalSeconds);
}

bool UBVRunStateSubsystem::ConsumeWaveTime(float DeltaSeconds)
{
	if (DeltaSeconds <= 0.0f)
	{
		return WaveTimeRemaining <= 0.0f;
	}

	WaveTimeRemaining = FMath::Max(0.0f, WaveTimeRemaining - DeltaSeconds);
	return WaveTimeRemaining <= 0.0f;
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

void UBVRunStateSubsystem::SetLastBattleResult(const FBVRunBattleResult& BattleResult)
{
	LastBattleResult = BattleResult;
	LastBattleResult.SurvivingArmy.Compact();
	LastBattleResult.RewardResources.Compact();
	bHasLastBattleResult = true;
}

void UBVRunStateSubsystem::ClearLastBattleResult()
{
	bHasLastBattleResult = false;
	LastBattleResult = FBVRunBattleResult();
}

void UBVRunStateSubsystem::ApplyLastBattleResultToRunState(bool bApplySurvivingArmy, bool bApplyRewardResources)
{
	if (!bHasLastBattleResult)
	{
		return;
	}

	if (bApplySurvivingArmy)
	{
		SetArmyRoster(LastBattleResult.SurvivingArmy);
	}

	if (bApplyRewardResources)
	{
		ResourceInventory.AddResources(LastBattleResult.RewardResources.Resources);
	}
}
