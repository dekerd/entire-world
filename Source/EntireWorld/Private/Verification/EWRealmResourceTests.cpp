#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "Engine/GameInstance.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "EW/Frontier/EWFrontierBoard.h"
#include "EW/Run/EWRunStateSubsystem.h"
#include "EWFrontier.hpp"

using namespace EW::Frontier;

namespace
{
using EBudgetAction=ERealmIntent;
using EBudgetResult=ERealmEffect;
using FBudgetTarget=FRealmObject;

bool StartResourceMap(FSession& Session)
{
	auto* Level=UWorld::FindWorldInPackage(LoadPackage(nullptr,TEXT("/Game/Levels/Frontier"),LOAD_None));
	if (!Level) return false;
	for (auto Actor:Level->PersistentLevel->Actors)
		if (auto* Board=Cast<AEWFrontierBoard>(Actor))
		{
			auto* Run=NewObject<UEWRunStateSubsystem>(NewObject<UGameInstance>());
			return Session.Start(Run,Board->Places,Board->Sites,310,{},ERules::Legions,ELevelSource::Generated);
		}
	return false;
}

bool LeaveHome(FRealm& W,int Count)
{
	if (!W.Visit(0,0)) return false;
	W.Tick(4);
	return W.Interact({FBudgetTarget::Town(0),FBudgetTarget::Actor(0)},EBudgetAction::MoveStack,Count,0,0)==EBudgetResult::Done;
}

bool VisitEstate(FRealm& W,int Site)
{
	const FRealmPair Pair{FBudgetTarget::Actor(0),FBudgetTarget::Site(Site)};
	if (W.Interact(Pair,EBudgetAction::Command)!=EBudgetResult::Moving) return false;
	W.Tick(4);
	if (W.Interact(Pair,EBudgetAction::Engage)!=EBudgetResult::Done) return false;
	W.Tick(3);
	if (!W.ConfirmDeployment()) return false;
	W.Tick(2.55f);
	W.Cast(0);
	W.Tick(60);
	W.Tick(1);
	return W.Phase==ERoundStage::Report && W.Engagement().Site==Site;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmBudgetTest,"EntireWorld.Map.RealmBudget",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmBudgetTest::RunTest(const FString& Parameters)
{
	FSession Session;
	if (!TestTrue(TEXT("Frontier map loaded"),StartResourceMap(Session))) return false;
	for (int Seed:{310,0,1948,9})
	{
		if (!Session.Restart(Seed)) return false;
		FRealm W(Session.View().Towns(),Session.View().Camps(),ERealmStart::NewGame,Seed);
		const int Id=W.Sites.IndexOfByPredicate([&](const FRealmSite& S)
		{
			return S.Kind==EEstate::Wheat && W.Territory.Known(S.At) && W.EstateRegion(S.At)==0;
		});
		if (!TestTrue(TEXT("Opening field and starting budget"),Id>=0 && W.Wealth==162 &&
			W.Income()==12 && W.MaxOrder(0)==20 && W.Works[0].Residents==120)) return false;

		auto Field=W;
		if (!TestTrue(TEXT("A real opening expedition reaches the field"),
			LeaveHome(Field,18) && VisitEstate(Field,Id) && Field.Engagement().Won)) return false;
		UE_LOG(LogTemp,Display,TEXT("EW-ECON opening seed=%d loss=%d gold=%d steps=%d"),
			Seed,18-Field.Leaders[0].Total(),Field.Wealth,Field.Leaders[0].Movement);
		TestEqual(TEXT("The first field covers one regular recruit"),Field.Wealth,168);
		Field.ResumeDayBattle(); Field.Tick(3);
		TestTrue(TEXT("Returning to the same field cannot pay twice"),!Field.Available(Id) &&
			!Field.Explore(0,Id) && Field.Wealth==168 && Field.Income()==12 && Field.Yield(0).Growth==3);
		TestTrue(TEXT("Settlement is a separate choice"),Field.Interact({FBudgetTarget::Site(Id),FBudgetTarget::Town(0)},
			EBudgetAction::Settle)==EBudgetResult::Done && Field.Wealth==168 && Field.Works[0].Residents==115 &&
			Field.Income()==11 && Field.Yield(0).Growth==5);
		Field.EndDay(); Field.Tick(2);
		TestTrue(TEXT("Only the pre-growth tax arrives at dawn"),Field.Wealth==179 && Field.Works[0].Residents==120);

		for (int Site=FRealm::Landmarks;Site<W.Sites.Num();++Site)
		{
			const auto& S=W.Sites[Site];
			if (!S.Estate() || !W.Territory.Known(S.At) || W.EstateRegion(S.At)!=0) continue;
			auto Sortie=W;
			if (!LeaveHome(Sortie,18) || !VisitEstate(Sortie,Site)) continue;
			UE_LOG(LogTemp,Display,TEXT("EW-ECON field seed=%d kind=%d guard=%d won=%d loss=%d gold=%d steps=%d"),
				Seed,int(S.Kind),S.Guards,Sortie.Engagement().Won,18-Sortie.Leaders[0].Total(),
				Sortie.Wealth-W.Wealth,Sortie.Leaders[0].Movement);
		}

		auto Loss=W;
		if (!TestTrue(TEXT("A failed expedition earns no loot"),LeaveHome(Loss,1) && VisitEstate(Loss,Id) &&
			!Loss.Engagement().Won && Loss.Wealth==162 && Loss.Sites[Id].Guards>0)) return false;

		for (int Node=1;Node<=4;++Node)
			if (!TestTrue(TEXT("First four projects need no extra income"),W.Construct(0,Node,0))) return false;
		if (!TestTrue(TEXT("Research competes with a second hero"),W.Wealth==37 && !W.CanHire(0,1))) return false;
		W.EndDay(); W.Tick(2);
		TestTrue(TEXT("Tier three is usable the next morning"),W.Round==2 && W.Wealth==49 && W.Cities[0].Population==3);
		if (!TestTrue(TEXT("Budget for one group of three school recruits"),W.Recruit(0,3,INDEX_NONE,ECompany::Astronomer))) return false;
		while (W.Round<7)
		{
			if (!TestTrue(TEXT("No blocked day before defense"),W.CanEndTurn() && !W.WaveTonight())) return false;
			const int Day=W.Round;
			W.EndDay(); W.Tick(2);
			if (!TestEqual(TEXT("One sunrise"),W.Round,Day+1)) return false;
		}
		TestTrue(TEXT("Twelve regulars and one replacement left in the first week's budget"),
			W.WaveTonight() && W.Recruit(0,12) && W.Wealth==6 && W.MaxOrder(0)==1);
		UE_LOG(LogTemp,Display,TEXT("EW-ECON school seed=%d day=%d gold=%d people=%d tax=%d"),
			Seed,W.Round,W.Wealth,W.Works[0].Residents,W.Income());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmReceiptsTest,"EntireWorld.Map.RealmReceipts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmReceiptsTest::RunTest(const FString& Parameters)
{
	FSession Session;
	if (!TestTrue(TEXT("Frontier map loaded"),StartResourceMap(Session))) return false;
	const FRealm Initial(Session.View().Towns(),Session.View().Camps(),ERealmStart::NewGame,310);
	constexpr EEstate Sources[]={EEstate::Academy,EEstate::Abbey,EEstate::Shrine,EEstate::Ruins};
	for (int I=0;I<4;++I)
	{
		auto W=Initial;
		const int Id=W.Sites.IndexOfByPredicate([&](const auto& S){return S.Kind==Sources[I];});
		if (!TestTrue(TEXT("A source exists for each school"),Id>=0)) return false;
		auto& S=W.Sites[Id];
		// Keep the real defenders but isolate the reward from map placement.
		S.At=W.Sites[FRealm::Landmarks].At;
		if (!TestTrue(TEXT("Home garrison can lend a full force"),LeaveHome(W,23))) return false;
		W.Leaders[0].Army[0].Tier=4;
		const int Original=W.Tokens[I];
		const auto Loot=S.LiberationReward();
		if (!TestTrue(TEXT("One unambiguous school preview"),!Loot.Gold && Loot.Tokens[I]==1 &&
			VisitEstate(W,Id) && W.Engagement().Won)) return false;
		W.ResumeDayBattle(); W.Tick(3);
		TestTrue(TEXT("One grant without an annexation"),W.Wealth==162 && W.Tokens[I]==Original+1 && !W.NextIncome().Funds.Tokens[I]);
		for (int J=0;J<4;++J) if (J!=I) TestEqual(TEXT("Other schools unchanged"),W.Tokens[J],Initial.Tokens[J]);
		if (!TestTrue(TEXT("Settlement does not repeat the grant"),
			W.Interact({FBudgetTarget::Site(Id),FBudgetTarget::Town(0)},EBudgetAction::Settle)==EBudgetResult::Done &&
			W.Tokens[I]==Original+1)) return false;
		const auto Day=W.NextIncome();
		TestTrue(TEXT("Tax and production from the owned source"),Day.Taxes==10 && Day.Funds.Gold==10 &&
			Day.Funds.Tokens[I]==1 && Day.Growth[0]==3);
		W.EndDay(); W.Tick(.31f); W.Tick(2);
		TestTrue(TEXT("Before growth, once across a split sunrise"),W.Tokens[I]==Original+2 && W.Wealth==172 &&
			W.Works[0].Residents==108);
		W.Liberate(1);
		W.Cities[0].Friendly=false;
		TestTrue(TEXT("No collection from the lost holding"),!W.NextIncome().Funds.Tokens[I] && W.Income()==12);
		W.EndDay(); W.Tick(2);
		TestTrue(TEXT("The remaining town alone pays"),W.Tokens[I]==Original+2 && W.Wealth==184 && W.Works[0].Residents==108);
		W.Liberate(0);
		TestTrue(TEXT("Recapture restores production but not the grant"),W.Tokens[I]==Original+2 && W.NextIncome().Funds.Tokens[I]==1);
	}
	return true;
}
#endif
