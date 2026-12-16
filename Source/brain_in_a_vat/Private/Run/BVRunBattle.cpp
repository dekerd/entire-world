#include "EW/Run/BVRunStateSubsystem.h"

FBVRunBattleResult UBVRunStateSubsystem::BeginBattleResult()
{
	FBVRunBattleResult Result;
	Result.BattleInstanceId = FGuid::NewGuid();
	PendingBattles.Add(Result.BattleInstanceId);
	return Result;
}

void UBVRunStateSubsystem::SetLastBattleResult(const FBVRunBattleResult& BattleResult)
{
	const FGuid& Id = BattleResult.BattleInstanceId;
	if (bHasLastBattleResult && LastBattleResult.BattleInstanceId == Id) return;
	if (!Id.IsValid() || !PendingBattles.Remove(Id)) return;
	LastBattleResult = BattleResult;
	LastBattleResult.SurvivingArmy.Compact();
	LastBattleResult.RewardResources.Compact();
	bHasLastBattleResult = true;
	Settlement = {};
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

	Settlement.Apply(bApplySurvivingArmy, bApplyRewardResources, [this]
	{
		if (LastBattleResult.bHasCasualtyReport)
		{
			ArmyRoster.ApplyLosses(LastBattleResult.Casualties);
		}
		else
		{
			// Blueprint callers can also supply an explicit full roster snapshot.
			SetArmyRoster(LastBattleResult.SurvivingArmy);
		}
	}, [this]
	{
		const int32 OldGold = GetResourceAmount(EBVResourceType::Gold);
		ResourceInventory.AddResources(LastBattleResult.RewardResources.Resources);
		bGoldInitialized |= GetResourceAmount(EBVResourceType::Gold) != OldGold;
		PublishGold(OldGold);
	});
}
