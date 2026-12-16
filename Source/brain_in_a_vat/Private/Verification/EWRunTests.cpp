#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/GameInstance.h"
#include "EW/Run/BVRunStateSubsystem.h"
#include "EW/Production/BVProductionRules.h"
#include "EW/Forces/BVUnitBase.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWSharedWallet, "EntireWorld.Run.SharedWallet",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEWSharedWallet::RunTest(const FString& Parameters)
{
	UBVRunStateSubsystem* State = NewObject<UBVRunStateSubsystem>(NewObject<UGameInstance>());
	State->InitializeGold(100);
	State->InitializeGold(500);
	FBVResourceCost Price;
	Price.Amount = 60;
	TestFalse(TEXT("Cannot charge 120 against 100"), State->CanAffordResources({Price, Price}));
	TestFalse(TEXT("Duplicate rows rejected atomically"), State->TrySpendResources({Price, Price}));
	TestEqual(TEXT("Unchanged"), State->GetResourceAmount(EBVResourceType::Gold), 100);
	FBVResourceCost Wood;
	Wood.ResourceType = EBVResourceType::Wood;
	Wood.Amount = 1;
	TestFalse(TEXT("Wood missing"), State->TrySpendResources({Price, Wood}));
	Price.Amount = 40;
	TestTrue(TEXT("Can charge 80"), State->TrySpendResources({Price, Price}));
	TestEqual(TEXT("Remaining gold"), State->GetResourceAmount(EBVResourceType::Gold), 20);
	State->ResetRunState();
	State->InitializeGold(55);
	TestEqual(TEXT("New run"), State->GetResourceAmount(EBVResourceType::Gold), 55);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWReinforcements, "EntireWorld.Run.Reinforcements",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEWReinforcements::RunTest(const FString& Parameters)
{
	UBVRunStateSubsystem* State = NewObject<UBVRunStateSubsystem>(NewObject<UGameInstance>());
	FBVUnitStack Stack;
	Stack.UnitClass = ABVUnitBase::StaticClass();
	Stack.Count = 3;
	State->AddUnitStack(Stack);
	FBVRunBattleResult Result;
	Result.bHasCasualtyReport = true;
	Stack.Count = 1;
	Result.Casualties.AddStack(Stack);
	FBVResourceAmount Reward;
	Reward.Amount = 10;
	Result.RewardResources.Resources.Add(Reward);
	Stack.Count = 2;
	State->AddUnitStack(Stack);
	State->SetLastBattleResult(Result);
	State->ApplyLastBattleResultToRunState(true, false);
	State->ApplyLastBattleResultToRunState(true, true);
	State->ApplyLastBattleResultToRunState(true, true);
	TestEqual(TEXT("3 deployed + 2 later - 1 loss"), State->GetTotalUnitCount(), 4);
	TestEqual(TEXT("Pay once"), State->GetResourceAmount(EBVResourceType::Gold), 10);
	State->ResetRunState();
	TestFalse(TEXT("No stale result"), State->HasLastBattleResult());
	TestEqual(TEXT("Empty after reset"), State->GetTotalUnitCount(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWProduction, "EntireWorld.Run.Production",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEWProduction::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Base interval"), EW::Production::Cooldown(10.f, 1, .25f), 10.f);
	TestEqual(TEXT("Population bonus"), EW::Production::Cooldown(10.f, 5, .25f), 5.f);
	TestEqual(TEXT("Min interval"), EW::Production::Cooldown(0.f, 1, 0.f), .1f);
	float Progress = 2.f;
	TestEqual(TEXT("Multi-cycle update"), EW::Production::Advance(Progress, 10.f, 5.f), 2);
	TestEqual(TEXT("Retained remainder"), Progress, 2.f);
	TestEqual(TEXT("Exact boundary"), EW::Production::Advance(Progress, 3.f, 5.f), 1);
	TestEqual(TEXT("New cycle"), Progress, 0.f);
	return true;
}
#endif
