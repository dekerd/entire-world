#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/GameInstance.h"
#include "EW/Run/EWRunStateSubsystem.h"
#include "EW/Production/EWProductionRules.h"
#include "EW/Forces/EWUnitBase.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWSharedWallet, "EntireWorld.Run.SharedWallet",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-REGRESSION
bool FEWSharedWallet::RunTest(const FString& Parameters)
{
	UEWRunStateSubsystem* State = NewObject<UEWRunStateSubsystem>(NewObject<UGameInstance>());
	State->SaveWorldMapReturnState(FName(TEXT("World")), FTransform::Identity);
	TestTrue(TEXT("Return position stored"), State->HasWorldMapReturnState());
	State->InitializeGold(100);
	State->InitializeGold(500);
	FEWResourceCost Price;
	Price.Amount = 60;
	TestFalse(TEXT("Cannot charge 120 against 100"), State->CanAffordResources({Price, Price}));
	TestFalse(TEXT("Duplicate rows rejected atomically"), State->TrySpendResources({Price, Price}));
	TestEqual(TEXT("Unchanged"), State->GetResourceAmount(EEWResourceType::Gold), 100);
	FEWResourceCost Wood;
	Wood.ResourceType = EEWResourceType::Wood;
	Wood.Amount = 1;
	TestFalse(TEXT("Wood missing"), State->TrySpendResources({Price, Wood}));
	Price.Amount = 40;
	TestTrue(TEXT("Can charge 80"), State->TrySpendResources({Price, Price}));
	TestEqual(TEXT("Remaining gold"), State->GetResourceAmount(EEWResourceType::Gold), 20);
	State->ResetRunState();
	TestFalse(TEXT("Return position cleared"), State->HasWorldMapReturnState());
	State->InitializeGold(55);
	TestEqual(TEXT("Other currency reset"), State->GetResourceAmount(EEWResourceType::Wood), 0);
	auto* Second = NewObject<UEWRunStateSubsystem>(NewObject<UGameInstance>());
	Second->InitializeGold(88);
	Second->SetCurrentWaveIndex(9);
	TestEqual(TEXT("Independent clock"), State->GetCurrentWaveIndex(), 1);
	TestEqual(TEXT("Independent wallet"), Second->GetResourceAmount(EEWResourceType::Gold), 88);
	TestEqual(TEXT("New run"), State->GetResourceAmount(EEWResourceType::Gold), 55);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWReinforcements, "EntireWorld.Run.Reinforcements",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-REGRESSION
bool FEWReinforcements::RunTest(const FString& Parameters)
{
	UEWRunStateSubsystem* State = NewObject<UEWRunStateSubsystem>(NewObject<UGameInstance>());
	FEWUnitStack Stack;
	Stack.UnitClass = AEWUnitBase::StaticClass();
	Stack.Count = 3;
	State->AddUnitStack(Stack);
	FEWRunBattleResult Result = State->BeginBattleResult();
	Result.bHasCasualtyReport = true;
	Stack.Count = 1;
	Result.Casualties.AddStack(Stack);
	FEWResourceAmount Reward;
	Reward.Amount = 10;
	Result.RewardResources.Resources.Add(Reward);
	Stack.Count = 2;
	State->AddUnitStack(Stack);
	TestTrue(TEXT("First registration"), State->SetLastBattleResult(Result));
	State->ApplyLastBattleResultToRunState(true, false);
	State->ApplyLastBattleResultToRunState(true, true);
	State->ApplyLastBattleResultToRunState(true, true);
	TestFalse(TEXT("Duplicate receipt rejected"), State->SetLastBattleResult(Result));
	State->ApplyLastBattleResultToRunState();
	State->ClearLastBattleResult();
	TestFalse(TEXT("Duplicate receipt rejected"), State->SetLastBattleResult(Result));
	State->ApplyLastBattleResultToRunState();
	TestEqual(TEXT("3 deployed + 2 later - 1 loss"), State->GetTotalUnitCount(), 4);
	TestEqual(TEXT("Pay once"), State->GetResourceAmount(EEWResourceType::Gold), 10);
	FEWRunBattleResult Next = State->BeginBattleResult();
	Next.bHasCasualtyReport = true;
	Next.RewardResources = Result.RewardResources;
	State->SetLastBattleResult(Next);
	State->ApplyLastBattleResultToRunState();
	TestFalse(TEXT("Duplicate receipt rejected"), State->SetLastBattleResult(Result));
	State->ApplyLastBattleResultToRunState();
	TestEqual(TEXT("New battle and late replay"), State->GetResourceAmount(EEWResourceType::Gold), 20);
	FEWRunBattleResult Interrupted = State->BeginBattleResult();
	State->ResetRunState();
	TestFalse(TEXT("Stale ticket"), State->SetLastBattleResult(Interrupted));
	TestFalse(TEXT("No stale result"), State->HasLastBattleResult());
	TestEqual(TEXT("Empty after reset"), State->GetTotalUnitCount(), 0);
	Stack.Count = 3;
	State->AddUnitStack(Stack);
	FEWRunBattleResult Snapshot = State->BeginBattleResult();
	Stack.Count = 2;
	Snapshot.SurvivingArmy.AddStack(Stack);
	State->AddUnitStack(Stack);
	TestTrue(TEXT("Snapshot accepted"), State->SetLastBattleResult(Snapshot));
	State->ApplyLastBattleResultToRunState();
	TestEqual(TEXT("Snapshot keeps reinforcements"), State->GetTotalUnitCount(), 4);
	FEWRunBattleResult Excess = State->BeginBattleResult();
	State->AddUnitStack(Stack);
	Excess.bHasCasualtyReport = true;
	Stack.Count = 20;
	Excess.Casualties.AddStack(Stack);
	TestTrue(TEXT("Loss report"), State->SetLastBattleResult(Excess));
	State->ApplyLastBattleResultToRunState();
	TestEqual(TEXT("Losses bounded by deployment"), State->GetTotalUnitCount(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWProduction, "EntireWorld.Run.Production",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-REGRESSION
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWPurchase, "EntireWorld.Run.Purchase",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-REGRESSION
bool FEWPurchase::RunTest(const FString& Parameters)
{
	UEWRunStateSubsystem* State = NewObject<UEWRunStateSubsystem>(NewObject<UGameInstance>());
	State->InitializeGold(100);
	int32 Deliveries = 0, Notifications = 0;
	int32 LastAmount = 0;
	State->OnGoldChanged().AddLambda([&](int32 Value) { ++Notifications; LastAmount = Value; });
	auto Deliver = [&] { ++Deliveries; return true; };
	TestFalse(TEXT("Insufficient"), State->TryPurchase(101, Deliver));
	TestFalse(TEXT("Negative price"), State->TryPurchase(-1, Deliver));
	TestFalse(TEXT("Site creation failed"), State->TryPurchase(60, [] { return false; }));
	TestEqual(TEXT("No debit"), State->GetResourceAmount(EEWResourceType::Gold), 100);
	TestEqual(TEXT("No transient wallet event"), Notifications, 0);
	TestTrue(TEXT("Site created"), State->TryPurchase(60, [&]
	{
		TestFalse(TEXT("Nested confirmation"), State->TryPurchase(1, Deliver));
		return Deliver();
	}));
	TestEqual(TEXT("Exactly one delivery"), Deliveries, 1);
	TestEqual(TEXT("One debit"), State->GetResourceAmount(EEWResourceType::Gold), 40);
	TestEqual(TEXT("One event"), Notifications, 1);
	TestEqual(TEXT("Published committed balance"), LastAmount, 40);
	State->SetResourceAmount(EEWResourceType::Gold,40);
	State->AddResource(EEWResourceType::Research,1);
	TestEqual(TEXT("No event for unchanged gold"), Notifications, 1);
	State->ResetRunState();
	TestEqual(TEXT("Reset notifies once"), Notifications, 2);
	TestEqual(TEXT("Reset balance"), LastAmount, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWWaveClock, "EntireWorld.Run.WaveClock",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-REGRESSION
bool FEWWaveClock::RunTest(const FString& Parameters)
{
	UEWRunStateSubsystem* State = NewObject<UEWRunStateSubsystem>(NewObject<UGameInstance>());
	State->SetCurrentWaveIndex(-2);
	TestEqual(TEXT("First wave"), State->GetCurrentWaveIndex(), 1);
	State->SetCurrentWaveIndex(MAX_int32);
	TestEqual(TEXT("No wrap"), State->AdvanceWaveIndex(), MAX_int32);
	State->SetWaveTimeRemaining(10.f);
	TestFalse(TEXT("Negative time ignored"), State->ConsumeWaveTime(-10.f));
	TestTrue(TEXT("Deadline"), State->ConsumeWaveTime(10.f));
	TestEqual(TEXT("No negative countdown"), State->GetWaveTimeRemaining(), 0.f);
	return true;
}
#endif
