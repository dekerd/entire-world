#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "EW/Frontier/EWFrontierBoard.h"

using namespace EW::Frontier;

namespace
{
FRealm RealmFixture(int Seed=310)
{
	TArray<FCity> Cities;
	Cities.SetNum(3);
	Cities[0].At={0,0};
	Cities[1].At={-8200,1000};
	Cities[2].At={8300,800};
	const TArray<FSite> Camps={{{4000,0},0,0},{{1200,900},0,0},{{6300,600},0,0},{{6000,2000},0,0}};
	return FRealm(Cities,Camps,ERealmStart::NewGame,Seed);
}

void PlayBattle(FRealm& World)
{
	World.Tick(3);
	World.ConfirmDeployment();
	World.Tick(65);
	World.Tick(1);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmCompaniesTest,"EntireWorld.Map.FrontierCompanies",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmCompaniesTest::RunTest(const FString& Parameters)
{
	using C=ECompany;
	using O=FRealmObject;
	const auto Hero=O::Actor(0), Home=O::Town(0);
	TSet<C> Openers;
	for (int Seed=0;Seed<32;++Seed)
	{
		const auto World=RealmFixture(Seed);
		TSet<C> Seen;
		for (const auto& S:World.Sites) if (S.Camp())
		{
			Seen.Add(S.Company);
			if (S.Guards==6)
			{
				Openers.Add(S.Company);
				TestTrue(TEXT("First camp in starting vision"),World.Territory.Known(S.At));
			}
		}
		TestEqual(TEXT("Four distinct camps"),Seen.Num(),4);
	}
	TestEqual(TEXT("Any company can be the first"),Openers.Num(),4);
	for (auto Kind:FRealm::Companies)
	{
		auto World=RealmFixture();
		const int Id=World.Sites.IndexOfByPredicate([Kind](const auto& S){return S.Company==Kind;});
		if (!TestTrue(TEXT("Camp exists"),Id>=0)) return false;
		auto& S=World.Sites[Id];
		auto& H=World.Leaders[0];
		World.Territory.Reveal(S.At,950);
		H.At=S.At;
		H.Army.Put(0,{0,1,23});
		TestFalse(TEXT("No recruits before victory"),World.Recruit(0,1,-1,Kind));
		const FRealmPair Pair{Hero,O::Site(Id)};
		TestTrue(TEXT("Hero engages camp"),World.Interact(Pair,ERealmIntent::Command)==ERealmEffect::Moving);
		World.Tick(1);
		TestTrue(TEXT("Withdraw"),World.Interact(Pair,ERealmIntent::Withdraw)==ERealmEffect::Done && !S.Taken);
		TestTrue(TEXT("Return"),World.Explore(0,Id));
		World.Tick(1);
		TestTrue(TEXT("Confirm"),World.ResolveEncounter(0,true));
		World.Tick(3);
		if (!TestTrue(TEXT("Camp uses actual specialty"),World.Phase==ERoundStage::Draft &&
			World.Engagement().Battle.Units.Last().Company==Kind)) return false;
		PlayBattle(World);
		if (!TestTrue(TEXT("Earn a contract"),World.Phase==ERoundStage::Report && World.Engagement().Won &&
			S.Taken && !S.Guards && !World.Available(Id))) return false;
		World.ResumeDayBattle(); World.Tick(3);
		const int Gold=World.Wealth, People=World.Works[0].Residents;
		World.Liberate(1);
		TestTrue(TEXT("Share one weekly company quota across towns"),World.Recruit(0,4,-1,Kind) &&
			World.MaxOrder(1,-1,Kind)==2 && !World.Recruit(1,3,-1,Kind) && World.Recruit(1,2,-1,Kind) &&
			!World.MaxOrder(0,-1,Kind) && !World.Recruit(0,1,-1,Kind));
		TestTrue(TEXT("Exact cost, no merge with regulars"),World.Wealth==Gold-6*World.UnitCost(Kind) &&
			World.Works[0].Residents==People-4 && World.Works[0].Garrison[0].Count==46 &&
			World.Works[0].Garrison[1].Company==Kind && World.Works[1].Garrison[1].Tier==2);
		H.At=World.Cities[0].At;
		H.Army={};
		H.Army.Put(0,{0,1,16});
		TestTrue(TEXT("Transfer, split, merge rules"),World.PreviewMove({Home,Hero},1,0).Swap &&
			World.Interact({Home,Hero},ERealmIntent::MoveStack,4,1,3)==ERealmEffect::Done &&
			H.Army[3].Company==Kind && H.Army.Pick(20)[3].Company==Kind);
		World.Round=6;
		World.EndDay(); World.Tick(2);
		TestTrue(TEXT("Not a daily pool"),World.WaveTonight() && !S.Recruits);
		World.EndDay(); World.Tick(3);
		TestTrue(TEXT("Specialty in battle slot"),World.Defense.Battle.SlotCompany[3]==Kind);
		PlayBattle(World);
		World.NextWave(); World.Tick(3);
		TestTrue(TEXT("Weekly supply resets, surviving specialty retains identity"),World.Week()==2 &&
			S.Recruits==FRealm::CompanyLimit && H.Army[3].Company==Kind);
	}

	// Isolate one attack tick. The other stacks cannot act until the snapshot is resolved.
	auto Strike=[](C Attacker,C Protector)
	{
		FBattlefront B;
		B.Units.Add({0,1,0,ERaidKind::Unknown,{100,10,380,1000},320,100,0,1});
		B.Units[0].Company=Attacker;
		B.Units.Add({-1,1,0,ERaidKind::Infantry,{100,1,84,1000},540,100,0,1,5});
		B.Units.Add({-1,1,1,ERaidKind::Infantry,{100,1,300,1000},550,100,112,1,5});
		B.Units[2].Company=Protector;
		B.Step(.05f);
		return B;
	};
	auto Bow=Strike(C::Ranger,C::Regular);
	TestEqual(TEXT("Opening volley"),Bow.Units[1].HP,80);
	Bow.Step(1.f);
	TestEqual(TEXT("Only once"),Bow.Units[1].HP,70);
	TestEqual(TEXT("Guard reduces allied damage taken"),Strike(C::Ranger,C::Warden).Units[1].HP,88);
	TestEqual(TEXT("Splash hits adjacent stack"),Strike(C::Alchemist,C::Regular).Units[2].HP,95);
	TestEqual(TEXT("Assassin targets back line"),Strike(C::Shade,C::Regular).Units[2].HP,90);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmDiscoveriesTest,"EntireWorld.Map.FrontierDiscoveries",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmDiscoveriesTest::RunTest(const FString& Parameters)
{
	using D=EDiscovery;
	using Obj=FRealmObject;
	using Act=ERealmIntent;
	using Result=ERealmEffect;
	for (D Kind:{D::Spring,D::Beacon,D::Caravan,D::Tablet})
	{
		auto W=RealmFixture();
		const int Id=W.Sites.IndexOfByPredicate([Kind](const auto& S){return S.Discovery==Kind;});
		if (!TestTrue(TEXT("Site drawn"),Id>=0)) return false;
		const FRealmPair Pair{Obj::Actor(0),Obj::Site(Id)};
		auto& H=W.Leaders[0];
		H.At=W.Sites[Id].At;
		H.Movement=4;
		W.Territory.Reveal(H.At,900);
		const int Gold=W.Wealth;
		TestTrue(TEXT("No remote reward"),W.Interact(Pair,Act::Choose,0)==Result::None);
		TestTrue(TEXT("Approach without troops"),W.Interact(Pair,Act::Command)==Result::Moving);
		W.Tick(2);
		TestTrue(TEXT("Choice locks turn and rejects combat"),!W.CanEndTurn() && !W.ResolveEncounter(0,true) &&
			W.Interact(Pair,Act::Choose,2)==Result::None);
		TestTrue(TEXT("Withdraw safely"),W.Interact(Pair,Act::Withdraw)==Result::Done && W.Available(Id) && W.Explore(0,Id));
		W.Tick(2);
		W.Liberate(1);
		TestTrue(TEXT("Only the visitor can choose"),W.Interact({Obj::Actor(1),Pair.To},Act::Choose,1)==Result::None);
		auto Alt=W;
		TestTrue(TEXT("Choose and close"),W.Interact(Pair,Act::Choose,0)==Result::Done && W.CanEndTurn() &&
			!W.Available(Id) && W.Interact(Pair,Act::Choose,1)==Result::None && !H.Equipment);
		if (Kind==D::Spring) TestEqual(TEXT("Restore fatigue"),H.Movement,FCommander::DailyMove);
		if (Kind==D::Beacon) TestTrue(TEXT("Reveal another town"),W.Territory.Known(W.Cities[2].At));
		if (Kind==D::Caravan) TestEqual(TEXT("One payment"),W.Wealth,Gold+60);
		if (Kind==D::Tablet) TestTrue(TEXT("Four resources"),W.Tokens[0]==5 && W.Tokens[1]==4 && W.Tokens[2]==3 && W.Tokens[3]==6);
		auto& Bearer=Alt.Leaders[0];
		TestTrue(TEXT("Item bound to visitor"),Alt.Interact(Pair,Act::Choose,1)==Result::Done &&
			Bearer.Equipped(Kind) && !Alt.Leaders[1].Equipped(Kind) && Alt.Wealth==Gold && Alt.Tokens[2]==0);
		if (Kind==D::Spring)
		{
			Alt.EndDay(); Alt.Tick(2);
			TestTrue(TEXT("Boots only affect bearer"),Bearer.Movement==14 && Alt.Leaders[1].Movement==12);
		}
		if (Kind==D::Beacon) TestEqual(TEXT("Horn grants 3 leadership"),Bearer.Capacity(),26);
		Bearer.Army.Put(0,{0,2,20});
		Alt.Round=7;
		Alt.EndDay(); Alt.Tick(3);
		TestTrue(TEXT("Begin defense"),Alt.ConfirmDeployment());
		auto& Ally=Alt.Defense.Battle.Units[0];
		Ally.Cooldown=.9f;
		TestTrue(TEXT("Tablet readies allies on cast"),Alt.Cast(0) && Ally.Cooldown==(Kind==D::Tablet ? 0.f : .9f));
		const int Before=Alt.Wealth;
		Alt.Tick(60); Alt.Tick(1);
		TestTrue(TEXT("Purse pays exactly once per victory"),Alt.Defense.Won && Alt.Wealth==Before+(Kind==D::Caravan ? 12 : 0));
	}
	return true;
}
#endif
