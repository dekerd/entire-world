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
	TMap<C,int> Openers;
	for (int Seed=0;Seed<96;++Seed)
	{
		const auto World=RealmFixture(Seed);
		TSet<C> Seen;
		int Ranged=0;
		for (const auto& S:World.Sites) if (S.Camp())
		{
			Seen.Add(S.Company);
			if (World.CompanyInfo(S.Company).Grades[0].Range>150) ++Ranged;
			if (S.Guards==6)
			{
				Openers.Add(S.Company,Seed);
				TestTrue(TEXT("First camp in starting vision"),World.Territory.Known(S.At));
			}
		}
		TestEqual(TEXT("Four distinct camps"),Seen.Num(),4);
		TestEqual(TEXT("Exactly two ranged and two melee"),Ranged,2);
		for (auto Kind:FRealm::Companies)
			if (!Seen.Contains(Kind)) TestFalse(TEXT("A company absent this run cannot be recruited"),World.MaxOrder(0,-1,Kind)>0);
	}
	if (!TestEqual(TEXT("Any company can be the first"),Openers.Num(),8)) return false;
	for (auto Kind:FRealm::Companies)
	{
		auto World=RealmFixture(Openers.FindChecked(Kind));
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
	auto Strike=[](C Attacker,C Protector,float Distance=0)
	{
		FBattlefront B;
		B.Units.Add({0,1,0,ERaidKind::Unknown,{100,10,380,1000},320,100,0,1});
		B.Units[0].Company=Attacker;
		B.Units[0].Distance=Distance;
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
	TestEqual(TEXT("Short approach"),Strike(C::Lancer,C::Regular,299).Units[1].HP,90);
	auto Charge=Strike(C::Lancer,C::Regular,300);
	TestEqual(TEXT("First attack after a long charge"),Charge.Units[1].HP,80);
	Charge.Step(1.f);
	TestEqual(TEXT("Next attack returns to normal"),Charge.Units[1].HP,70);
	TestEqual(TEXT("Anti-heavy doubles against high individual health"),Strike(C::Hunter,C::Regular).Units[1].HP,80);
	// Both shots have the same range. A slower approach leaves room for the charge.
	auto LanceHit=[](float X,C Support)
	{
		FBattlefront B;
		B.Units.Add({0,1,0,ERaidKind::Unknown,FRealm::CompanyInfo(C::Lancer).Grades[0],X,23,0,1});
		B.Units[0].Company=C::Lancer;
		B.Units.Add({0,1,1,ERaidKind::Unknown,FRealm::CompanyInfo(C::Frost).Grades[0],510,16,135,1});
		B.Units[1].Company=Support;
		B.Units.Add({-1,1,0,ERaidKind::Infantry,{150,1,82,1000},1050,150,0,1,15});
		for (int Tick=0;Tick<120;++Tick)
		{
			B.Step(.05f);
			for (const auto& Event:B.Strikes)
				if (Event.Company==C::Lancer) return Event.Damage;
		}
		return 0;
	};
	// At long range the riders can charge either way. At close range the
	// support spell arrives too late. Check the band between the two.
	int ExtraCharges=0;
	for (float X=400;X<=520;X+=10)
	{
		const int Basic=LanceHit(X,C::Regular), Slowed=LanceHit(X,C::Frost);
		if (Basic==4 && Slowed==8) ++ExtraCharges;
		TestTrue(TEXT("Frost never prevents the charge"),Basic>0 && Slowed>=Basic);
		if (X==400) TestEqual(TEXT("Long approach charges unaided"),Basic,8);
		if (X==520) TestEqual(TEXT("Late frost cannot save a short approach"),Slowed,4);
	}
	TestTrue(TEXT("Frost grants extra charge positions"),ExtraCharges>0);
	UE_LOG(LogTemp,Display,TEXT("Realm frost added %d of 13 charge positions"),ExtraCharges);
	auto Cold=Strike(C::Frost,C::Regular);
	auto Warm=Strike(C::Regular,C::Regular);
	Cold.Units[0].Cooldown=Warm.Units[0].Cooldown=10;
	Cold.Step(.5f); Warm.Step(.5f);
	TestTrue(TEXT("Frost slows movement"),Cold.Units[1].Chilled>1 && Warm.Units[1].X<Cold.Units[1].X-18);
	Cold.Step(2.f);
	TestEqual(TEXT("Frost expires"),Cold.Units[1].Chilled,0.f);
	FBattlefront Healers;
	Healers.Units.Add({0,1,0,ERaidKind::Unknown,{20,1,310,1000},460,120,0,6});
	Healers.Units.Last().Company=C::Priest;
	Healers.Units.Add({0,1,1,ERaidKind::Unknown,{20,1,310,1000},460,35,130,3});
	Healers.Units.Add({-1,1,0,ERaidKind::Infantry,{150,1,310,1000},700,150,0,1,15});
	Healers.Step(.05f);
	TestTrue(TEXT("Priest caps healing at the current living count"),Healers.Units[1].HP==40 && Healers.Units[1].Count()==2 &&
		Healers.Strikes.ContainsByPredicate([](const auto& V){return V.Restored==5;}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmSchoolsTest,"EntireWorld.Map.FrontierSchools",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmSchoolsTest::RunTest(const FString& Parameters)
{
	using C=ECompany;
	for (int Path=0;Path<4;++Path)
	{
		auto W=RealmFixture();
		const auto Local=W.Academies[Path];
		W.Wealth=550;
		W.Tokens[Path]=3;
		W.Liberate(1);
		TestTrue(TEXT("Build prerequisites"),W.Construct(0,1,Path) && W.Construct(0,2,Path) && W.Construct(0,4,Path));
		TestTrue(TEXT("No advance recruiting"),!W.OffersUnit(0,Local) && !W.Recruit(0,1,-1,Local));
		W.EndDay(); W.Tick(2);
		TestTrue(TEXT("Building still needs city T3"),W.Works[0].Has(4) && !W.OffersUnit(0,Local));
		if (!TestTrue(TEXT("Complete city T3"),W.Construct(0,3,Path) && W.Graduate(0)==Local)) return false;
		for (const auto Kind:W.Academies)
		{
			TestTrue(TEXT("Only this city's academy"),W.OffersUnit(0,Kind)==(Kind==Local) && !W.OffersUnit(1,Kind));
			if (Kind!=Local) TestFalse(TEXT("Reject forged school order"),W.Recruit(0,2,-1,Kind));
		}
		TestFalse(TEXT("No enemy academy recruitment"),W.OffersUnit(2,Local));
		TestFalse(TEXT("No raider recruitment"),W.Recruit(0,1,-1,C::Warlord));
		const auto Before=W.Wealth;
		const auto Pop=W.Works[0].Residents;
		if (!TestTrue(TEXT("Local school costs"),W.Recruit(0,3,3,Local) && W.Wealth==Before-3*W.UnitCost(Local) &&
			W.Works[0].Residents==Pop-3 && W.Works[0].Garrison[3].Company==Local && W.Works[0].Garrison[3].Tier==3))
			return false;
		const auto Base=W.Cities[0].Unit(3).Base;
		const auto Regular=W.UnitStats(0,3,true);
		TestTrue(TEXT("School bonus on city unit"),Regular.Attack==Base.Attack+(Path==0 ? 2 : 0)
			&& Regular.Health==Base.Health+(Path==1 ? 8 : 0) && Regular.Range==Base.Range+(Path==3 ? 40 : 0)
			&& (Regular.IntervalMs<Base.IntervalMs)==(Path==2));
		TestEqual(TEXT("No retroactive T1 change"),W.UnitStats(0,1,true).Range,82);
		for (int T=3;T<=5;++T)
		{
			const auto Stats=W.UnitStats(0,T,true,Local);
			TestTrue(TEXT("Valid school grades"),Stats.Health>0 && Stats.Attack>0 && Stats.Range>0 && Stats.IntervalMs>0);
		}
	}
	auto Attack=[](C Kind,int X,int Losses,int KeeperHP=0)
	{
		FBattlefront B;
		B.Units.Add({0,3,0,ERaidKind::Unknown,{40,12,455,1200},200,40});
		B.Units[0].Company=Kind;
		B.Units.Add({-1,1,0,ERaidKind::Infantry,{100,1,82,1000},float(X),100,0,1,15});
		if (KeeperHP)
		{
			B.Units.Add({-1,3,1,ERaidKind::Infantry,{100,1,82,1000},float(X),KeeperHP,150,1,15});
			B.Units.Last().Company=C::Vowguard;
		}
		B.AlliedLosses=Losses/2;
		B.EnemyLosses=Losses-B.AlliedLosses;
		B.Step(.05f);
		return B;
	};
	TestEqual(TEXT("Star focus at distance"),Attack(C::Astronomer,500,0).Units[1].HP,76);
	TestEqual(TEXT("Near shot"),Attack(C::Astronomer,499,0).Units[1].HP,88);
	TestEqual(TEXT("Spirit at 10 casualties"),Attack(C::Medium,490,10).Units[1].HP,82);
	TestEqual(TEXT("Spirit cap"),Attack(C::Medium,490,30).Units[1].HP,76);
	const auto Protected=Attack(C::Regular,480,0,100);
	TestTrue(TEXT("One third redirected"),Protected.Units[1].HP==92 && Protected.Units[2].HP==96);
	const auto LastOath=Attack(C::Regular,480,0,2);
	TestTrue(TEXT("A fallen keeper cannot absorb excess"),LastOath.Units.Num()==2 && LastOath.Units[1].HP==90);
	FBattlefront B;
	B.Units.Add({0,3,0,ERaidKind::Unknown,{53,10,95,850},335,53});
	B.Units[0].Company=C::Riftblade;
	B.Units.Add({-1,1,0,ERaidKind::Infantry,{100,1,82,1000},800,100,0,1,15});
	B.Units.Add({-1,1,1,ERaidKind::Infantry,{100,1,350,1000},1170,100,0,1,15});
	B.Step(.7f);
	TestFalse(TEXT("Blade windup"),B.Units[0].Shifted);
	B.Step(.25f);
	TestTrue(TEXT("Break through once and hit the rear"),B.Units[0].Shifted && B.Units[0].X>B.Units[2].X &&
		B.Units[0].Turned && B.Units[2].HP==90 && B.Units[1].HP==100);
	B.Units[0].X=340;
	B.Step(1);
	TestTrue(TEXT("One jump per battle"),B.Units[0].X<500);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmDistrictsTest,"EntireWorld.Map.FrontierDistricts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmDistrictsTest::RunTest(const FString& Parameters)
{
	using D=EDistrict;
	auto World=RealmFixture();
	World.Wealth=200;
	TestFalse(TEXT("Requires second tier"),World.Construct(0,int(D::Granary),0));
	if (!TestTrue(TEXT("Unlocks at T2"),World.Construct(0,1,0) && World.Construct(0,2,0))) return false;
	for (auto& S:World.Sites) if (S.Kind==EEstate::Wheat && S.City==-1) {S.City=0; S.Taken=true; break;}
	const auto Base=World.Yield(0);
	for (int N=int(D::Granary);N<int(D::End);++N)
	{
		auto W=World;
		auto& City=W.Works[0];
		const auto P=W.Project(0,N,0);
		TestTrue(TEXT("Unique construction, once per city"),W.Construct(0,N,0) && City.District()==N &&
			W.Wealth==World.Wealth-P.Gold && !W.Construct(0,N,0));
		if (P.Turns==2)
		{
			TestTrue(TEXT("Shares queue, consumption and recruit lock"),!W.MaxOrder(0) && !City.Has(N) &&
				City.BuildLeft==1 && !W.Construct(0,3,0));
			W.EndDay(); W.Tick(2);
		}
		TestTrue(TEXT("Construction does not advance regular tier"),City.Has(N) && City.Building<0 &&
			W.Cities[0].Population==2 && W.MaxOrder(0)>0 && !W.Construct(0,int(D::Exchange),2));
		if (D(N)==D::Granary) TestEqual(TEXT("Farm synergy"),W.Yield(0).Growth,Base.Growth+6);
		if (D(N)==D::Exchange) TestEqual(TEXT("Trade scales with estates"),W.Income(),City.Income()+6);
		W.Liberate(1);
		W.Sites[0].Taken=W.Sites[1].Taken=true;
		W.Wealth=100;
		TestTrue(TEXT("Independent specialization, both discounts"),W.Construct(1,int(D::Granary),0) &&
			W.Works[1].Has(D::Granary) && W.Wealth==68);
		if (D(N)==D::Stables)
		{
			auto& H=W.Leaders[0];
			H.At=W.Cities[0].At;
			H.Equipment|=1<<int(EDiscovery::Spring);
			H.RefreshMovement();
			TestTrue(TEXT("Boot and stable stack once"),W.Visit(0,0) && H.Movement==17);
			H.Movement=1;
			TestTrue(TEXT("No repeat visit exploit"),W.Visit(0,0) && H.Movement==1);
			W.EndDay(); W.Tick(2);
			TestTrue(TEXT("Borrowed horses return at dawn"),H.Movement==14 && !H.Riding);
		}
		if (D(N)==D::Infirmary)
		{
			auto& H=W.Leaders[0];
			H.Army.Put(0,{0,2,3});
			H.Army.Put(3,{0,2,5,ECompany::Warden});
			H.Army.Put(4,{1,2,4});
			H.Army.Put(7,{1,2,10,ECompany::Ranger});
			W.Round=7;
			W.EndDay(); W.Tick(3);
			if (!TestTrue(TEXT("Deploy"),W.ConfirmDeployment())) return false;
			auto& B=W.Defense.Battle;
			B.Units.RemoveAll([](const auto& U){return !(U.Friendly() && U.Slot==7);});
			B.AlliedLosses=12;
			W.Tick(1); W.Tick(1);
			TestTrue(TEXT("Only local losses recover in their original slot after victory"),
				W.Defense.Won && W.Defense.Recovered==2 && H.Total()==12 && H.Army[3].Count==2 &&
				H.Army[3].Company==ECompany::Warden && H.Army[4].Count==0);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmRelicsTest,"EntireWorld.Map.FrontierRelics",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmRelicsTest::RunTest(const FString& Parameters)
{
	using O=FRealmObject;
	for (int City:{1,2})
	{
		auto M=RealmFixture();
		const int Id=M.Sites.IndexOfByPredicate([City](const auto& S){return S.RelicCity==City;});
		if (!TestTrue(TEXT("Each castle has a shrine"),Id>=0 && M.ShrineFor(0) && !M.ShrineFor(-1))) return false;
		auto& S=M.Sites[Id];
		auto& H=M.Leaders[0];
		M.Liberate(City);
		TestTrue(TEXT("Capture reveals full trial"),M.Territory.Known(S.At) && S.Guardians.Groups()==3 && S.Guards==S.Guardians.Total());
		const FRealmPair Pair{O::Actor(0),O::Site(Id)};
		H.At=S.At;
		H.Army.Put(0,{0,1,1});
		for (const bool Retry:{false,true})
		{
			if (Retry)
			{
				H.Army={};
				H.Army.Put(0,{0,5,19});
				H.Army.Put(1,{1,5,4,ECompany::Ranger});
			}
			if (!TestTrue(TEXT("Visit a trial"),M.Interact(Pair,ERealmIntent::Command)==ERealmEffect::Moving)) return false;
			M.Tick(1);
			if (!TestTrue(TEXT("Fight"),M.Interact(Pair,ERealmIntent::Engage)==ERealmEffect::Done)) return false;
			M.Tick(3);
			const auto& Battle=M.Engagement().Battle;
			TestTrue(TEXT("All defenders shown in their slots"),Battle.EnemyTotal==S.Guards && M.Phase==ERoundStage::Draft);
			for (const auto& U:Battle.Units)
				if (!U.Friendly()) TestTrue(TEXT("Guard identity"),U.Company==S.Guardians[U.Slot].Company &&
					U.Count()==S.Guardians[U.Slot].Count && U.EnemyFamily==City);
			PlayBattle(M);
			if (!TestTrue(*FString::Printf(TEXT("Relic trial city %d retry %d won %d, guards %d, total %d, relic %d"),
				City,Retry,M.Engagement().Won,S.Guards,S.Guardians.Total(),H.Carries(City)),M.Phase==ERoundStage::Report && M.Engagement().Won==Retry &&
				S.Taken==Retry && H.Carries(City)==Retry && S.Guards==S.Guardians.Total() && (S.Guards==0)==Retry)) return false;
			M.ResumeDayBattle(); M.Tick(3);
		}
		TestTrue(TEXT("No repeat or substitution"),!M.Available(Id) && !M.Offer(1,City) && !M.Offer(0,0));
		M.Wealth=600;
		M.Tokens[0]=3;
		M.Works[City].Built=127;
		M.Cities[City].Population=4;
		TestTrue(TEXT("Legend requires this city's relic"),!M.Construct(City,8,0));
		H.At=FGlobe::Canonical(M.Cities[City].At+FVector2D(1200,0));
		H.RefreshMovement();
		TestTrue(TEXT("Remote offer can only travel"),M.Offer(0,City) && H.Delivering && !M.Works[City].Offered);
		M.Tick(4);
		TestTrue(TEXT("Visiting hero offers once"),M.CanOffer(0,City) && M.Interact({O::Actor(0),O::Town(City)},ERealmIntent::Offer)==ERealmEffect::Done &&
			!M.Offer(0,City) && !H.Carries(City) && M.Works[City].Offered && !M.Works[0].Offered);
		TestTrue(TEXT("Start first tier 5 project"),M.Construct(City,7,0));
		M.EndDay(); M.Tick(2);
		TestTrue(TEXT("Start legendary project"),M.Construct(City,8,0));
		M.EndDay(); M.Tick(2); M.EndDay(); M.Tick(2);
		TestTrue(TEXT("Fifth tier recruitable"),M.Cities[City].Population==5 && M.Recruit(City,1) &&
			M.Works[City].Garrison[1].Tier==5 && M.Works[City].Garrison[1].Count==1);
	}
	// Wiped stacks have already been removed from FBattlefront::Units at settlement.
	auto Draw=RealmFixture();
	const int Trial=Draw.Sites.IndexOfByPredicate([](const auto& S){return S.RelicCity==2;});
	if (Trial<0) return false;
	auto& Sanctuary=Draw.Sites[Trial];
	Draw.Leaders[0].At=Sanctuary.At;
	Draw.Leaders[0].Army.Put(0,{0,1,1});
	Sanctuary.Guardians={};
	Sanctuary.Guardians.Put(2,{2,2,1,ECompany::Shade});
	Sanctuary.Guards=1;
	if (!Draw.Explore(0,Trial)) return false;
	Draw.Tick(1);
	if (!Draw.ResolveEncounter(0,true)) return false;
	Draw.Tick(3);
	for (auto& U:Draw.Engagement().Battle.Units)
	{
		U.HP=1; U.Stats.Range=150;
		U.X=U.Friendly() ? 600 : 700;
		U.Y=0;
	}
	PlayBattle(Draw);
	TestTrue(TEXT("Mutual wipe keeps only one guardian, in its old slot"),Draw.Phase==ERoundStage::Report &&
		!Draw.Engagement().Won && Sanctuary.Guards==1 && Sanctuary.Guardians.Total()==1 && Sanctuary.Guardians[2].Count==1 &&
		Sanctuary.Guardians[2].Company==ECompany::Shade && !Sanctuary.Taken && !Draw.Leaders[0].Carries(2));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmVanguardTest,"EntireWorld.Map.FrontierVanguard",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmVanguardTest::RunTest(const FString& Parameters)
{
	using C=ECompany;
	constexpr C Rotation[]={C::Ranger,C::Warden,C::Alchemist,C::Shade};
	for (const bool Last:{false,true})
	{
		auto M=RealmFixture();
		M.Leaders[0].Army.Put(0,{0,1,23});
		if (Last) { M.Liberate(1); M.Liberate(2); }
		for (int Week=1;Week<=64;++Week)
		{
			M.Round=7*Week;
			const auto Wave=M.PreviewInvasion();
			if (!TestTrue(TEXT("Weekly stack limit including the commander"),Wave.Units.Num()<=FBattlefront::Slots)) return false;
			int Total=0,Bosses=0,Specialists=0;
			bool MainSeen=false;
			for (int I=0;I<Wave.Units.Num();++I)
			{
				const auto& U=Wave.Units[I];
				for (int J=0;J<I;++J)
				{
					if (FVector2D::Distance(U.At(),Wave.Units[J].At())<FBattlefront::FriendlySpacing)
						return TestTrue(*FString::Printf(TEXT("Starting formations overlap in week %d, slots %d and %d"),Week,I,J),false);
				}
				Total+=U.Count();
				TestTrue(TEXT("One slot per group and no empty groups"),U.Slot==I && U.Count()>0 &&
					U.Count()==U.Initial && !U.Friendly() && U.EnemyFamily==INDEX_NONE);
				if (U.Company==C::Warlord) Bosses+=U.Count();
				else if (U.Company!=C::Regular)
				{
					if (Week>=2 && U.Company==Rotation[(Week-2)%4]) MainSeen=true;
					++Specialists;
				}
			}
			TestTrue(TEXT("Weekly specialists with a single final commander and fixed total"),Total==6+2*(Week-1) &&
				Total==Wave.EnemyTotal && Bosses==int(Last) && MainSeen==(Week>1) && Specialists==int(Week>1)+int(Week>=6));
		}
		M.Round=42;
		const auto Preview=M.PreviewInvasion();
		M.EndDay(); M.Tick(3);
		const auto& Deployed=M.Defense.Battle;
		if (!TestTrue(TEXT("Preview and deployment use one roster"),M.Phase==ERoundStage::Draft &&
			Deployed.Units.Num()==Preview.Units.Num()+1 && M.FinalWave==Last)) return false;
		for (int I=0;I<Preview.Units.Num();++I)
		{
			const auto& U=Preview.Units[I];
			const auto& V=Deployed.Units[I+1];
			TestTrue(TEXT("Identity, position, count, rank and health are exact"),V.Company==U.Company &&
				U.Kind==V.Kind && U.At()==V.At() && U.Initial==V.Initial && U.Tier==V.Tier && U.HP==V.HP);
		}
	}
	FBattlefront Field;
	for (int Slot=0;Slot<3;++Slot)
	{
		Field.Units.Add({0,1,Slot,ERaidKind::Unknown,{120,1,310,1000},Slot==0 ? 605.f : 695.f,120,Slot==0 ? 0.f : Slot==1 ? 135.f : -237.f});
		Field.Units.Last().Cooldown=60;
	}
	Field.Units.Add({INDEX_NONE,1,0,ERaidKind::Raiders,{650,45,110,2900},695,650});
	Field.Units.Last().Company=C::Warlord;
	Field.Step(.5f);
	TestTrue(TEXT("Visible windup before damage"),Field.Units.Last().ChargingSlam() && Field.Strikes.IsEmpty());
	Field.Step(1.1f);
	TestTrue(TEXT("Slam hits two nearby squads and spares the distant squad"),Field.Strikes.Num()==2 &&
		Field.Units[0].HP==75 && Field.Units[1].HP==75 && Field.Units[2].HP==120);
	return true;
}
#endif
