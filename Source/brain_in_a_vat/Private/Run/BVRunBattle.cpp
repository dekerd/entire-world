#include "EW/Run/BVRunStateSubsystem.h"

void UBVRunStateSubsystem::SetLastBattleResult(const FBVRunBattleResult& BattleResult)
{
	LastBattleResult = BattleResult;
	LastBattleResult.SurvivingArmy.Compact();
	LastBattleResult.RewardResources.Compact();
	bHasLastBattleResult = true;
	bArmyApplied = false;
	bRewardsApplied = false;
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

	if (bApplySurvivingArmy && !bArmyApplied)
	{
		bArmyApplied = true;
		if (LastBattleResult.bHasCasualtyReport)
		{
			ArmyRoster.ApplyLosses(LastBattleResult.Casualties);
		}
		else
		{
			// Blueprint callers can also supply an explicit full roster snapshot.
			SetArmyRoster(LastBattleResult.SurvivingArmy);
		}
	}

	if (bApplyRewardResources && !bRewardsApplied)
	{
		bRewardsApplied = true;
		const int32 OldGold = GetResourceAmount(EBVResourceType::Gold);
		ResourceInventory.AddResources(LastBattleResult.RewardResources.Resources);
		bGoldInitialized |= GetResourceAmount(EBVResourceType::Gold) != OldGold;
		PublishGold(OldGold);
	}
}
