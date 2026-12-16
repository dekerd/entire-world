#include "EW/Run/BVRunStateSubsystem.h"

FBVRunBattleResult UBVRunStateSubsystem::BeginBattleResult()
{
	FBVRunBattleResult Result;
	Result.BattleInstanceId = FGuid::NewGuid();
	PendingBattles.Add(Result.BattleInstanceId, ArmyRoster);
	return Result;
}

// EW: DP-LOSSES
bool UBVRunStateSubsystem::SetLastBattleResult(const FBVRunBattleResult& BattleResult)
{
	const FGuid& Id = BattleResult.BattleInstanceId;
	FBVArmyRoster Deployed;
	if (!Id.IsValid() || !PendingBattles.RemoveAndCopyValue(Id, Deployed)) return false;
	LastBattleResult = BattleResult;
	LastBattleResult.SurvivingArmy.Compact();
	if (BattleResult.bHasCasualtyReport)
	{
		// Only losses from the deployment can affect the live roster.
		FBVArmyRoster Unaffected = Deployed;
		Unaffected.ApplyLosses(BattleResult.Casualties);
		Deployed.ApplyLosses(Unaffected);
	}
	else
	{
		Deployed.ApplyLosses(LastBattleResult.SurvivingArmy);
	}
	LastBattleResult.Casualties = MoveTemp(Deployed);
	LastBattleResult.bHasCasualtyReport = true;
	LastBattleResult.RewardResources.Compact();
	bHasLastBattleResult = true;
	Settlement = {};
	return true;
}

void UBVRunStateSubsystem::ClearLastBattleResult()
{
	bHasLastBattleResult = false;
	LastBattleResult = FBVRunBattleResult();
}

// EW: DP-LOSSES
void UBVRunStateSubsystem::ApplyLastBattleResultToRunState(bool bApplySurvivingArmy, bool bApplyRewardResources)
{
	if (!bHasLastBattleResult)
	{
		return;
	}

	Settlement.Apply(bApplySurvivingArmy, bApplyRewardResources, [this]
	{
		ArmyRoster.ApplyLosses(LastBattleResult.Casualties);
	}, [this]
	{
		const int32 OldGold = GetResourceAmount(EBVResourceType::Gold);
		ResourceInventory.AddResources(LastBattleResult.RewardResources.Resources);
		bGoldInitialized |= GetResourceAmount(EBVResourceType::Gold) != OldGold;
		PublishGold(OldGold);
	});
}
