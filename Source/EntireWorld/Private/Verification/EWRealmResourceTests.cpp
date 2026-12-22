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
		if (!TestTrue(TEXT("Research competes with a second hero"),W.Wealth==37 && W.Taverns[0].Seats[0]>0 &&
			!W.CanHire(0,W.Taverns[0].Seats[0]))) return false;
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmSupplyTest,"EntireWorld.Map.RealmSupply",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmSupplyTest::RunTest(const FString& Parameters)
{
	using S=EFieldService;
	FSession Session;
	if (!TestTrue(TEXT("Frontier map loaded"),StartResourceMap(Session))) return false;
	FRealm W(Session.View().Towns(),Session.View().Camps(),ERealmStart::NewGame,310);
	const int Id=W.Sites.IndexOfByPredicate([&](const auto& Site)
	{
		return Site.Kind==EEstate::Wheat && W.Territory.Known(Site.At) && W.EstateRegion(Site.At)==0;
	});
	if (!TestTrue(TEXT("Select a known field"),Id>=0 && W.SupplySite(0)<0 && !W.FieldOrder(0,S::March).Ready() &&
		!W.Supply({}) && !W.FieldOrder(-1,S::Muster,0).Ready())) return false;
	if (!TestTrue(TEXT("Contact and victory precede an offer"),LeaveHome(W,18) && VisitEstate(W,Id) &&
		W.Engagement().Won && !W.FieldOrder(0,S::March).Ready())) return false;
	W.ResumeDayBattle(); W.Tick(3);
	if (!TestTrue(TEXT("A small expedition can continue without moving settlers"),
		W.SupplySite(0)==Id && W.Sites[Id].City==INDEX_NONE && W.FieldOrder(0,S::March).Ready() &&
		!W.FieldOrder(0,S::Muster,0).Ready())) return false;

	auto Early=W;
	const auto Quote=Early.FieldOrder(0,S::March);
	const double Before=Early.Leaders[0].Reach();
	if (!TestTrue(TEXT("Pay only for movement actually restored"),Early.Supply(Quote) &&
		Quote.Amount==2 && Early.Wealth==168-6*Quote.Amount &&
		FMath::IsNearlyEqual(Early.Leaders[0].Reach()-Before,double(Quote.Amount*FCommander::StepDistance)) &&
		!Early.Supply(Quote))) return false;
	Early.Liberate(1);
	Early.Leaders[1].At=Early.Leaders[0].At;
	Early.Leaders[1].Movement=0;
	TestTrue(TEXT("A second hero cannot reuse today's stores"),!Early.FieldOrder(1,S::March).Ready());
	TestTrue(TEXT("Migration upgrades the post but cannot reset today's use"),
		Early.Interact({FBudgetTarget::Site(Id),FBudgetTarget::Town(0)},EBudgetAction::Settle)==EBudgetResult::Done &&
		!Early.FieldOrder(1,S::March).Ready());
	Early.EndDay(); Early.Tick(2);
	Early.Leaders[1].Movement=0;
	TestTrue(TEXT("A new morning allows one supply from this field"),!Early.Supply(Quote) &&
		Early.Supply(Early.FieldOrder(1,S::March)) && Early.Leaders[1].Movement==4);
	auto Poor=W;
	Poor.Wealth=5;
	TestTrue(TEXT("Below one point no gold can be spent"),!Poor.Supply(Quote) && !Poor.FieldOrder(0,S::March).Ready() &&
		Poor.Wealth==5 && !Poor.FieldOrder(0,S::March,INDEX_NONE,MAX_int32).Ready());
	Poor.Wealth=7;
	TestTrue(TEXT("The last six gold buy one point"),Poor.Supply(Poor.FieldOrder(0,S::March)) && Poor.Wealth==1);
	auto Away=W;
	Away.Travel(0,Away.Cities[0].At);
	TestTrue(TEXT("Do not supply a moving party"),!Away.Supply(Quote) && Away.Wealth==168);
	Away.Tick(5);
	TestTrue(TEXT("No delivery after leaving the field"),!Away.Supply(Quote) && Away.Wealth==168);

	const FRealmPair Back{FBudgetTarget::Actor(0),FBudgetTarget::Site(Id)};
	TestTrue(TEXT("A known cleared estate accepts a return order"),Away.Interact(Back,EBudgetAction::Command)==EBudgetResult::Moving);
	Away.Tick(5);
	TestTrue(TEXT("A return opens supply without another encounter"),Away.SupplySite(0)==Id && Away.EncounterHero<0 && Away.Wealth==168);
	for (int Node=1;Node<=4;++Node) if (!W.Construct(0,Node,3)) return false;
	if (!TestFalse(TEXT("No recruitment before inauguration"),W.FieldOrder(0,S::Muster,0).Ready())) return false;
	W.EndDay(); W.Tick(2);
	const auto Order=W.FieldOrder(0,S::Muster,0);
	if (!TestTrue(TEXT("Two remaining relics can pay for two native troops"),Order.Ready() && Order.Site==Id &&
		Order.Amount==2 && Order.Gold==24 && Order.School==3 && Order.Tier==3 && W.Wealth==55)) return false;
	const auto Reject=[&](FRealm& Changed,const FFieldOrder& Request)
	{
		const int People=Changed.Works[0].Residents, Gold=Changed.Wealth, Relics=Changed.Tokens[3], Guard=Changed.Guard(0);
		const int Army=Changed.Leaders[0].Total();
		return !Changed.Supply(Request) && Changed.Wealth==Gold && Changed.Tokens[3]==Relics &&
			Changed.Works[0].Residents==People && Changed.Guard(0)==Guard && Changed.Leaders[0].Total()==Army &&
			!Changed.Leaders[0].SuppliedDay && !Changed.Sites[Id].SuppliedDay;
	};
	auto Forged=Order;
	Forged.Gold=0;
	TestTrue(TEXT("Reject forged offer"),Reject(W,Forged));
	TestTrue(TEXT("No invalid amount or origin"),!W.FieldOrder(0,S::Muster,0,-2).Ready() &&
		!W.FieldOrder(0,S::Muster,0,MAX_int32).Ready() && !W.FieldOrder(0,S::Muster,2).Ready() &&
		!W.FieldOrder(0,S::Muster,INDEX_NONE).Ready());
	auto Changed=W;
	Changed.Wealth=23;
	TestTrue(TEXT("Lower gold needs a new quantity"),Reject(Changed,Order) && Changed.FieldOrder(0,S::Muster,0).Limit==1);
	Changed=W; Changed.Tokens[3]=1;
	TestTrue(TEXT("Lower stock needs a new quantity"),Reject(Changed,Order) && Changed.FieldOrder(0,S::Muster,0).Limit==1);
	Changed=W; Changed.Works[0].Residents=101;
	TestTrue(TEXT("A single available resident cannot supply two"),Reject(Changed,Order) && Changed.FieldOrder(0,S::Muster,0).Limit==1);
	Changed=W; Changed.Cities[0].Friendly=false;
	TestTrue(TEXT("Source ownership checked again"),Reject(Changed,Order));
	Changed=W; Changed.Sites[Id].City=1;
	TestTrue(TEXT("No support from captured settlements"),Reject(Changed,Order));
	Changed=W; Changed.Works[0].Building=5;
	TestTrue(TEXT("Projects suspend deliveries"),Reject(Changed,Order));
	Changed=W; Changed.Expedition=1; Changed.Destination=0;
	TestTrue(TEXT("No delivery from a reserved city"),Reject(Changed,Order));
	Changed=W; Changed.Leaders[0].Army[0].Count=Changed.Leaders[0].Capacity();
	TestTrue(TEXT("Over capacity"),Reject(Changed,Order));
	Changed=W;
	for (int I=0;I<FRealmArmy::Size;++I) Changed.Leaders[0].Army[I]={0,1,1};
	TestTrue(TEXT("No slot for the new tier"),Reject(Changed,Order));
	const int People=W.Works[0].Residents, Guard=W.Guard(0), Army=W.Leaders[0].Total();
	if (!TestTrue(TEXT("Dispatch fresh troops only and preserve the garrison"),W.Supply(Order) &&
		W.Wealth==31 && W.Works[0].Residents==People-2 && W.Tokens[3]==0 && W.Guard(0)==Guard &&
		W.Leaders[0].Total()==Army+2 && W.Leaders[0].Army[Order.Slot].Tier==3 &&
		W.Leaders[0].Army[Order.Slot]==W.NativeStack(0,3,2) && W.Leaders[0].Army[Order.Slot].School==3)) return false;
	W.Leaders[0].Movement=0;
	TestTrue(TEXT("One action shared by both offers"),!W.Supply(Order) && !W.FieldOrder(0,S::March).Ready());
	const int Other=W.Sites.IndexOfByPredicate([&](const auto& S){return S.Estate() && &S!=&W.Sites[Id];});
	if (!TestTrue(TEXT("Another estate exists"),Other>=0)) return false;
	W.Leaders[0].At=W.Sites[Other].At;
	W.Sites[Other].Guards=0;
	W.RevealField();
	TestTrue(TEXT("The same hero cannot chain another estate"),W.SupplySite(0)==Other && !W.FieldOrder(0,S::March).Ready());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmReachTest,"EntireWorld.Map.RealmReach",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmReachTest::RunTest(const FString& Parameters)
{
	FSession Session;
	if (!TestTrue(TEXT("Frontier map loaded"),StartResourceMap(Session))) return false;
	int Gained=0, TooFar=0, Seen=0, Hidden=0, Upgraded=0;
	for (int Seed:{310,0,1948,9})
	{
		if (!Session.Restart(Seed)) return false;
		const FRealm Home(Session.View().Towns(),Session.View().Camps(),ERealmStart::NewGame,Seed);
		for (int I=0;I<FRealmFunds::Schools;++I)
		{
			const int Choice=Home.ResourceSite(0,I);
			if (Choice<0)
			{
				++Hidden;
				TestFalse(TEXT("No source silently skipped"),Home.Sites.ContainsByPredicate([&](const auto& S)
					{return S.Kind==FRealmFunds::Sources[I] && Home.Territory.Known(S.At);}));
				continue;
			}
			++Seen;
			const auto& S=Home.Sites[Choice];
			TestTrue(TEXT("Only known and usable sources"),Home.Territory.Known(S.At) && !S.Taken &&
				(S.Kind==FRealmFunds::Sources[I] || S.Discovery==EDiscovery::Tablet ||
				(I==2 && Choice==FRealm::Den) || (I==3 && S.Shrine())));
			auto Settled=Home;
			if (S.Estate()) Settled.Sites[Choice].City=0;
			else Settled.Sites[Choice].Taken=true;
			TestNotEqual(TEXT("No repeat directions to an exhausted source"),Settled.ResourceSite(0,I),Choice);
		}
		TestTrue(TEXT("Reject unknown faction or commander"),Home.ResourceSite(-1,1)<0 && Home.ResourceSite(0,4)<0);
		int Fields=0, Free=0, Beyond=0, Opened=0, TotalCost=0, Minimal=MAX_int32, Extra=0;
		for (int Id=FRealm::Landmarks;Id<Home.Sites.Num();++Id)
		{
			const auto& S=Home.Sites[Id];
			if (!S.Estate() || !Home.Territory.Known(S.At) || Home.EstateRegion(S.At)!=0) continue;
			auto W=Home;
			if (!LeaveHome(W,18) || !VisitEstate(W,Id) || !W.Engagement().Won) continue;
			W.ResumeDayBattle(); W.Tick(3);
			const auto Offer=W.FieldOrder(0,EFieldService::March);
			if (!Offer.Ready()) continue;
			++Fields;
			for (int Next=0;Next<W.Sites.Num();++Next)
			{
				const auto& Site=W.Sites[Next];
				if (!W.Available(Next) || !W.Territory.Known(Site.At)) continue;
				const FRealmPair Target{FBudgetTarget::Actor(0),FBudgetTarget::Site(Next)};
				const auto Reaches=[&](FRealm& Trial)
				{
					return Trial.Interact(Target,EBudgetAction::Command)==EBudgetResult::Moving && Trial.Leaders[0].Site==Next;
				};
				auto Normal=W;
				if (Reaches(Normal)) { ++Free; continue; }
				int Cost=0;
				for (int N=1;N<=Offer.Limit;++N)
				{
					auto Paid=W;
					auto Q=Paid.FieldOrder(0,EFieldService::March,INDEX_NONE,N);
					if (!TestTrue(TEXT("Pay for an exact number of steps"),Paid.Supply(Q) && Paid.Wealth==W.Wealth-6*N)) return false;
					if (!Reaches(Paid)) continue;
					Paid.Tick(6);
					Cost=Q.Gold;
					TestTrue(TEXT("The extra movement arrives before sunset"),
						Paid.Round==1 && Paid.Leaders[0].Remaining==0 && Paid.Leaders[0].Site<0 &&
						(Paid.EncounterSite==Next || Paid.Sites[Next].Taken));
					if (!Opened) UE_LOG(LogTemp,Display,TEXT("EW-ECON path seed=%d from=%s to=%s steps=%d gold=%d"),
						Seed,*S.Name,*Site.Name,N,Cost);
					break;
				}
				if (!Cost)
				{
					++Beyond;
					auto Annexed=W;
					if (Annexed.Interact({FBudgetTarget::Site(Id),FBudgetTarget::Town(0)},EBudgetAction::Settle)!=EBudgetResult::Done) continue;
					auto Migrants=Annexed;
					const auto Full=Annexed.FieldOrder(0,EFieldService::March);
					if (Reaches(Migrants)) continue;
					if (Full.Ready() && Annexed.Supply(Full) && Reaches(Annexed))
					{
						++Extra;
						if (Extra==1) UE_LOG(LogTemp,Display,TEXT("EW-ECON post seed=%d from=%s to=%s steps=%d gold=%d settlers=%d"),
							Seed,*S.Name,*Site.Name,Full.Amount,Full.Gold,S.Settlers);
					}
					continue;
				}
				TotalCost+=Cost;
				Minimal=FMath::Min(Minimal,Cost);
				++Opened;
			}
		}
		UE_LOG(LogTemp,Display,TEXT("EW-ECON range seed=%d fields=%d normal=%d extra=%d beyond=%d min=%d sum=%d settled=%d"),
			Seed,Fields,Free,Opened,Beyond,Opened ? Minimal : 0,TotalCost,Extra);
		Gained+=Opened;
		TooFar+=Beyond;
		Upgraded+=Extra;
	}
	TestTrue(TEXT("Sources both revealed and hidden"),Seen>0 && Hidden>0);
	TestTrue(TEXT("Some new routes today, some remain beyond reach"),Gained>0 && TooFar>0);
	TestTrue(TEXT("There is a real route unlocked by bringing settlers"),Upgraded>0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmSettlementTest,"EntireWorld.Map.RealmSettlement",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmSettlementTest::RunTest(const FString& Parameters)
{
	FSession Session;
	if (!TestTrue(TEXT("Frontier map loaded"),StartResourceMap(Session))) return false;
	const FRealm BaseMap(Session.View().Towns(),Session.View().Camps(),ERealmStart::NewGame,310);
	const int Wheat=BaseMap.Sites.IndexOfByPredicate([&](const auto& S)
		{return S.Kind==EEstate::Wheat && BaseMap.EstateRegion(S.At)==0 && BaseMap.Territory.Known(S.At);});
	if (!TestTrue(TEXT("Opening field exists"),Wheat>=0)) return false;
	constexpr int Rewards[]={0,6,12,12,18,18,18,24,24,0,0,0,0};
	static_assert(UE_ARRAY_COUNT(Rewards)==int(EEstate::Count));
	for (int K=1;K<int(EEstate::Count);++K)
	{
		const int Id=BaseMap.Sites.IndexOfByPredicate([&](const auto& S){return S.Kind==EEstate(K);});
		if (!TestTrue(TEXT("All estate kinds are represented"),Id>=0)) return false;
		for (int District:{int(INDEX_NONE),int(EDistrict::Exchange),int(EDistrict::Granary)})
		{
			auto W=BaseMap;
			auto& S=W.Sites[Id];
			auto& Home=W.Works[0];
			const auto Stores=S.LiberationReward();
			TestEqual(TEXT("Bounded first reward"),Stores.Gold,Rewards[K]);
			S.At=W.Sites[Wheat].At;
			Home.Residents=120;
			if (District>=0) Home.Built|=1<<District;
			if (K==int(EEstate::Mill)) { W.Sites[Wheat].Guards=0; W.Sites[Wheat].City=0; }
			const auto Before=W.Yield(0);
			TestEqual(TEXT("Guarded field offers no new income"),W.Yield(0,Id).Gold,Before.Gold);
			S.Guards=0;
			if (S.Settlers>Home.Available())
			{
				TestTrue(TEXT("Not enough population"),!W.CanSettle(Id,0) && W.Yield(0,Id).Total==Before.Total);
				Home.Residents=FCityWorks::CivilianFloor+S.Settlers;
			}
			const auto Preview=W.Yield(0,Id);
			const int People=Home.Residents-S.Settlers, Money=W.Wealth;
			if (!TestTrue(TEXT("Migration quote preserves the field until confirmed"),
				Preview.Total==Before.Total+1 && S.City==INDEX_NONE && W.Wealth==Money &&
				W.Interact({FBudgetTarget::Site(Id),FBudgetTarget::Town(0)},EBudgetAction::Settle)==EBudgetResult::Done)) return false;
			TestTrue(TEXT("Migration is not repeated in a second preview"),W.Yield(0,Id).Total==Preview.Total);
			const auto Tomorrow=W.NextIncome();
			const int Prior[4]={W.Tokens[0],W.Tokens[1],W.Tokens[2],W.Tokens[3]};
			W.EndDay(); W.Tick(2);
			TestTrue(TEXT("Net change includes tax lost to migration and bonuses"),
				Home.Residents==People+Preview.Growth && W.Wealth==Money+Preview.Gold &&
				Tomorrow.Funds.Gold==Preview.Gold && Tomorrow.Growth[0]==Preview.Growth);
			for (int School=0;School<FRealmFunds::Schools;++School)
				TestEqual(TEXT("School production"),W.Tokens[School],Prior[School]+Preview.Count(FRealmFunds::Sources[School]));
			if (District==INDEX_NONE) UE_LOG(LogTemp,Display,TEXT("EW-ECON settle kind=%d stores=%d settlers=%d tax=%d gold=%d growth=%d"),
				K,Stores.Gold,S.Settlers,Tomorrow.Taxes,Preview.Gold,Preview.Growth);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmResupplyTest,"EntireWorld.Map.RealmResupply",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmResupplyTest::RunTest(const FString& Parameters)
{
	FSession Session;
	if (!TestTrue(TEXT("Frontier map loaded"),StartResourceMap(Session))) return false;
	int Witnesses=0;
	for (int Seed:{310,0,1948,9})
	{
		if (!Session.Restart(Seed)) return false;
		FRealm W(Session.View().Towns(),Session.View().Camps(),ERealmStart::NewGame,Seed);
		for (int Node=1;Node<=4;++Node) if (!W.Construct(0,Node,3)) return false;
		W.EndDay(); W.Tick(2);
		const int Id=W.Sites.IndexOfByPredicate([&](const auto& S)
			{ return S.Kind==EEstate::Wheat && W.EstateRegion(S.At)==0 && W.Territory.Known(S.At); });
		if (!TestTrue(TEXT("Take the original militia after construction"),Id>=0 && LeaveHome(W,18) &&
			VisitEstate(W,Id) && W.Engagement().Won)) return false;
		W.ResumeDayBattle(); W.Tick(3);
		const auto Escort=W.FieldOrder(0,EFieldService::Muster,0,2);
		const auto Ride=W.FieldOrder(0,EFieldService::March);
		if (!TestTrue(TEXT("Three real choices from the same second-day field"),
			W.Round==2 && W.Wealth==55 && Escort.Ready() && Escort.Gold==24 && Ride.Ready())) return false;
		auto Fast=W, Strong=W;
		if (!TestTrue(TEXT("The extra troops cannot also buy steps"),
			Fast.Supply(Ride) && Strong.Supply(Escort) && !Strong.Supply(Ride) && !Fast.Supply(Escort) &&
			W.Leaders[0].Reach()==Strong.Leaders[0].Reach() && W.Leaders[0].Reach()<Fast.Leaders[0].Reach() &&
			W.Wealth==55 && Strong.Wealth==31 && Strong.Tokens[3]==0 && Fast.Tokens[3]==2)) return false;
		int Duels=0, Saved=0;
		for (int Next=0;Next<W.Sites.Num();++Next)
		{
			const auto& S=W.Sites[Next];
			if (!S.Estate() || !W.Available(Next) || !W.Territory.Known(S.At)) continue;
			auto A=W, B=Strong;
			const bool Reached=VisitEstate(A,Next);
			if (!TestEqual(TEXT("No movement bonus for recruitment"),VisitEstate(B,Next),Reached)) return false;
			if (!Reached) continue;
			++Duels;
			const int Plain=W.Leaders[0].Total()-A.Leaders[0].Total();
			const int Reinforced=Strong.Leaders[0].Total()-B.Leaders[0].Total();
			if (B.Engagement().Won && (!A.Engagement().Won || Reinforced<Plain)) ++Witnesses;
			Saved+=Plain-Reinforced;
			UE_LOG(LogTemp,Display,TEXT("EW-ECON duel seed=%d kind=%d loss=%d supplied=%d won=%d/%d gold=%d/%d"),
				Seed,int(S.Kind),Plain,Reinforced,A.Engagement().Won,B.Engagement().Won,A.Wealth,B.Wealth);
		}
		UE_LOG(LogTemp,Display,TEXT("EW-ECON provision seed=%d duels=%d saved=%d march=%d muster=%d"),
			Seed,Duels,Saved,Ride.Gold,Escort.Gold);
	}
	TestTrue(TEXT("On at least one identical route the delivered units prevent a loss"),Witnesses>0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmFreightTest,"EntireWorld.Map.RealmFreight",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmFreightTest::RunTest(const FString& Parameters)
{
	FSession Session;
	if (!TestTrue(TEXT("Frontier map loaded"),StartResourceMap(Session))) return false;
	for (int Seed:{310,0,1948,9})
	{
		if (!Session.Restart(Seed)) return false;
		FRealm W(Session.View().Towns(),Session.View().Camps(),ERealmStart::NewGame,Seed);
		const int First=W.Sites.IndexOfByPredicate([&](const auto& S)
			{ return S.Kind==EEstate::Wheat && W.EstateRegion(S.At)==0 && W.Territory.Known(S.At); });
		if (!TestTrue(TEXT("Starter wheat is locally supplied"),First>=0 && W.FreightRate(0,First)==6 &&
			!W.FreightRate(-1,First) && !W.FreightRate(0,-1))) return false;
		int Band[3]{}, Local=0, Savings=0, Far=INDEX_NONE;
		for (int I=0;I<W.Sites.Num();++I)
		{
			const auto& S=W.Sites[I];
			if (!S.Estate()) continue;
			const int Fee=W.FreightRate(0,I);
			if (!TestTrue(TEXT("Three prices only"),Fee==6 || Fee==12 || Fee==18)) return false;
			++Band[Fee/6-1];
			const int Nearest=W.EstateRegion(S.At);
			const int Nearby=W.FreightRate(Nearest,I);
			if (Nearby==6) ++Local;
			if (Nearby<Fee) ++Savings;
			if (Fee==18 && Nearby==6 && Far<0) Far=I;
		}
		UE_LOG(LogTemp,Display,TEXT("EW-ECON freight seed=%d cities=%d near=%d middle=%d far=%d local=%d cheaper=%d"),
			Seed,W.Cities.Num(),Band[0],Band[1],Band[2],Local,Savings);
		if (!TestTrue(TEXT("Home, intermediate and frontier prices all occur"),Band[0] && Band[1] && Band[2] && Far>=0)) return false;

		// Isolate the transport decision on the generated map. The two schools
		// have the same tier, population, budget and stock for the comparison.
		const int Town=W.EstateRegion(W.Sites[Far].At);
		W.Liberate(Town);
		W.Sites[Far].Guards=0;
		W.Leaders[0].At=W.Sites[Far].At;
		W.RevealField();
		W.Wealth=72; W.Tokens[3]=6;
		for (int City:{0,Town})
		{
			auto& C=W.Cities[City];
			C.School=3; C.Population=3;
			auto& Home=W.Works[City];
			Home.Garrison={}; Home.Built=(1<<5)-1;
			Home.Residents=106;
		}
		auto Veteran=W.NativeStack(Town,3,1);
		Veteran.School=0;
		W.Leaders[0].Army.Put(0,Veteran);
		const auto Remote=W.FieldOrder(0,EFieldService::Muster,0);
		const auto Close=W.FieldOrder(0,EFieldService::Muster,Town);
		if (!TestTrue(TEXT("Seventy-two gold buys three or six depending on origin"),
			Remote.Ready() && Close.Ready() && Remote.Freight==18 && Close.Freight==6 &&
			Remote.Amount==3 && Close.Amount==6 && Remote.Gold==72 && Close.Gold==72)) return false;
		auto FalseQuote=Remote;
		FalseQuote.Freight=6;
		auto Changed=W;
		TestTrue(TEXT("Fee cannot be forged"),!Changed.Supply(FalseQuote) && Changed.Wealth==72 && Changed.Tokens[3]==6);
		Changed.Works[Town].Crew.People=5;
		TestTrue(TEXT("Crew cannot be drafted by a field order"),!Changed.Supply(Close) &&
			Changed.FieldOrder(0,EFieldService::Muster,Town).Limit==1 && Changed.Works[Town].Residents==106);
		auto Frontier=W;
		TestTrue(TEXT("Do not merge an older school into the new stack"),Frontier.Supply(Close) && Close.Slot!=0 && Frontier.Leaders[0].Army[0]==Veteran &&
			Frontier.Leaders[0].Army[Close.Slot]==Frontier.NativeStack(Town,3,6) &&
			Frontier.Works[Town].Residents==100 && Frontier.Wealth==0 && Frontier.Tokens[3]==0);
		TestTrue(TEXT("Remote transport debits the original city, leaves local population alone"),W.Supply(Remote) &&
			W.Leaders[0].Army[Remote.Slot]==W.NativeStack(0,3,3) && W.Wealth==0 && W.Tokens[3]==3 &&
			W.Works[0].Residents==103 && W.Works[Town].Residents==106);
		W.Cities[0].At={FRealmGlobe::Circumference*.5-100.,0};
		for (const int Extra:{0,1})
			for (const int Days:{1,2})
			{
				W.Sites[Far].At=FRealmGlobe::Canonical(W.Cities[0].At+FVector2D(Days*FRealm::FreightRange+Extra,0));
				TestEqual(TEXT("Freight bands cross the world seam"),W.FreightRate(0,Far),6*(Days+Extra));
			}
	}
	return true;
}
#endif
