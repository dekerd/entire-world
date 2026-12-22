#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "EW/Frontier/EWRealmStories.h"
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
			World.Works[0].Residents==People-4 && World.Works[0].Garrison[0].Count==23 &&
			World.Works[0].Garrison[1].Company==Kind && World.Works[1].Garrison[4].Tier==2 && World.Works[1].Garrison[4].Company==Kind);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmWildsTest,"EntireWorld.Map.FrontierWilds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmWildsTest::RunTest(const FString& Parameters)
{
	using C=ECompany;
	using O=FRealmObject;
	for (auto Kind:FRealm::Beasts)
	{
		auto W=RealmFixture(310);
		const int Id=W.Sites.IndexOfByPredicate([Kind](const auto& S){ return S.Habitat()==Kind; });
		if (!TestTrue(TEXT("Every species has a habitat"),Id>=0)) return false;
		auto& S=W.Sites[Id];
		auto& H=W.Leaders[0];
		const int Town=W.EstateRegion(S.At);
		if (Town) W.Liberate(Town);
		const auto Source=O::Town(Town);
		W.Works[Town].Residents=190;
		W.Wealth=500;
		W.Territory.Reveal(S.At,950);
		H.At=S.At;
		H.Army.Put(0,{0,1,23});
		TestTrue(TEXT("Habitat is separate from mercenaries"),!S.Camp() && !W.OffersUnit(Town,Kind) && !W.CampFor(Kind));
		TestTrue(TEXT("Only occupied estates supply units"),!W.Recruit(Town,1,-1,Kind) && !W.CanSettle(Id,Town));
		if (!TestTrue(TEXT("Explore estate"),W.Explore(0,Id))) return false;
		W.Tick(1);
		if (!TestTrue(TEXT("Start encounter"),W.ResolveEncounter(0,true))) return false;
		W.Tick(3);
		if (!TestTrue(TEXT("Fight the actual local species"),W.Phase==ERoundStage::Draft && W.Engagement().Battle.Units.Last().Company==Kind))
			return false;
		PlayBattle(W);
		if (!TestTrue(TEXT("Initial army can liberate this habitat"),W.Phase==ERoundStage::Report && W.Engagement().Won && !S.Guards))
			return false;
		W.ResumeDayBattle(); W.Tick(3);
		TestFalse(TEXT("No recruits before settlers arrive"),W.Recruit(Town,1,-1,Kind));
		if (!TestTrue(TEXT("Settling opens that town"),W.Interact({O::Site(Id),Source},ERealmIntent::Settle)==ERealmEffect::Done &&
			W.WeeklyStock(Town,Kind)==W.HabitatLimit && W.OffersUnit(Town,Kind))) return false;
		const int Other=Town ? 0 : 1;
		if (!W.Cities[Other].Friendly) W.Liberate(Other);
		TestTrue(TEXT("No shared source"),!W.OffersUnit(Other,Kind) && !W.Recruit(Other,1,-1,Kind));
		const int People=W.Works[Town].Residents, Gold=W.Wealth, Slot=W.RecruitSlot(Town,-1,Kind);
		if (!TestTrue(TEXT("Exact local cost and quota"),Slot>=0 && !W.Recruit(Town,4,-1,Kind) && W.Recruit(Town,3,-1,Kind) &&
			W.Works[Town].Residents==People-3 && W.Wealth==Gold-3*W.UnitCost(Kind) && !W.Recruit(Town,1,-1,Kind) &&
			W.Works[Town].Garrison[Slot].Company==Kind && W.WeeklyStock(Town,Kind)==0)) return false;
		H.At=W.Cities[Town].At;
		H.Army={};
		H.Army.Put(0,{0,2,14});
		TestTrue(TEXT("Beast joins hero without changing type"),W.Interact({Source,O::Actor(0)},ERealmIntent::MoveStack,3,Slot,1)==ERealmEffect::Done &&
			H.Army[1].Company==Kind);
		W.Round=6;
		W.EndDay(); W.Tick(2);
		TestEqual(TEXT("No daily refill"),W.WeeklyStock(Town,Kind),0);
		W.EndDay(); W.Tick(3);
		TestTrue(TEXT("Same creature defends at night"),W.Defense.Battle.SlotCompany[1]==Kind);
		PlayBattle(W);
		W.NextWave(); W.Tick(3);
		TestTrue(TEXT("Weekly refill stays local"),W.WeeklyStock(Town,Kind)==3 && !W.WeeklyStock(Other,Kind));
		W.Cities[Town].Friendly=false;
		TestFalse(TEXT("Occupation closes local orders"),W.Recruit(Town,1,-1,Kind));
	}
	auto W=RealmFixture();
	W.Wealth=500;
	W.Works[0].Residents=180;
	for (int I=0;I<2;++I)
	{
		FRealmSite S;
		S.Kind=EEstate::Wheat; S.City=0; S.Recruits=W.HabitatLimit;
		W.Sites.Add(S);
	}
	TestTrue(TEXT("Two sources spend across one boundary exactly once"),W.MaxOrder(0,-1,C::BriarBoar)==6 &&
		W.Recruit(0,4,-1,C::BriarBoar) && W.WeeklyStock(0,C::BriarBoar)==2 &&
		W.Recruit(0,2,-1,C::BriarBoar) && !W.WeeklyStock(0,C::BriarBoar));
	auto Duel=[](C Attacker,C Defender,int Reach=98,int Gap=92)
	{
		FBattlefront B;
		B.Stage=ERoundStage::Fight;
		B.Units.Add({0,1,0,ERaidKind::Infantry,{100,20,Reach,1000},400,100,0,1});
		B.Units[0].Company=Attacker;
		B.Units.Add({-1,1,0,ERaidKind::Infantry,{100,1,95,1000},float(400+Gap),100,0,1,10});
		B.Units[1].Company=Defender;
		return B;
	};
	auto Contact=Duel(C::Regular,C::BriarBoar);
	Contact.Step(.05f);
	TestTrue(TEXT("Thorns reflect melee only"),Contact.Units[0].HP==96 && Contact.Units[1].HP==80);
	auto Finish=Duel(C::BriarBoar,C::BriarBoar);
	Finish.Units[1].HP=5;
	Finish.Step(.05f);
	TestTrue(TEXT("Thorns cap overkill and cannot trigger each other"),Finish.Units.Num()==1 && Finish.Units[0].HP==99 &&
		Finish.Strikes.FilterByPredicate([](const auto& S){return S.Thorns;}).Num()==1);
	auto Linked=Duel(C::Regular,C::BriarBoar);
	Linked.Units.Add({-1,1,1,ERaidKind::Infantry,{100,1,95,1000},526,100,115,1,10});
	Linked.Units[2].Company=C::Vowguard;
	Linked.Step(.05f);
	TestTrue(TEXT("A protecting knight takes its share before thorn damage"),Linked.Units[0].HP==97 &&
		Linked.Units[1].HP==86 && Linked.Units[2].HP==94);
	auto Arrow=Duel(C::Regular,C::BriarBoar,330,250);
	Arrow.Step(.05f);
	TestTrue(TEXT("No thorns on arrows"),Arrow.Units[0].HP==100 && Arrow.Units[1].HP==80);
	auto Shell=Duel(C::Regular,C::QuartzGolem,330,250);
	Shell.Step(.05f);
	TestEqual(TEXT("Quartz over half HP halves arrows"),Shell.Units[1].HP,90);
	Shell.Units[1].HP=50; Shell.Units[0].Cooldown=0;
	Shell.Step(.05f);
	TestEqual(TEXT("Broken shell takes full damage"),Shell.Units[1].HP,30);
	auto Arc=Duel(C::StormHawk,C::Regular,340,280);
	for (int I=1;I<=2;++I)
	{
		auto Second=Arc.Units[1];
		Second.Slot=I;
		Second.Y=I==1 ? -120 : 164;
		Arc.Units.Add(Second);
	}
	Arc.Step(.05f);
	TestTrue(TEXT("Lightning hits only the closest secondary target"),Arc.Units[1].HP==80 && Arc.Units[2].HP==90 && Arc.Units[3].HP==100 &&
		Arc.Strikes.ContainsByPredicate([](const auto& S){ return S.Damage==10 && S.From==FVector2D(680,0); }));
	auto Mist=Duel(C::Regular,C::MistStag);
	Mist.Step(.05f);
	TestTrue(TEXT("Escape to a safe landing"),Mist.Units[1].Shifted && (Mist.Units[1].At()-Mist.Units[0].At()).Size()>210);
	Mist.Units[1].X=492; Mist.Units[1].Y=0;
	Mist.Step(.05f);
	TestTrue(TEXT("Cannot chain escapes"),(Mist.Units[1].At()-Mist.Units[0].At()).Size()<120);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmBelfryTest,"EntireWorld.Map.FrontierBelfry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmBelfryTest::RunTest(const FString& Parameters)
{
	using Obj=FRealmObject;
	using Intent=ERealmIntent;
	using Effect=ERealmEffect;
	for (int Seed=0;Seed<32;++Seed)
	{
		const auto A=RealmFixture(Seed);
		const auto I=A.Sites.IndexOfByPredicate([](const auto& S){return S.Belfry();});
		if (!TestTrue(TEXT("Tower exists"),I>=0)) return false;
		const auto& Tower=A.Sites[I];
		TestTrue(TEXT("One tower outside the estate deck"),Tower.At==RealmFixture(Seed).Sites[I].At &&
			!Tower.Camp() && !Tower.Shrine() && !Tower.Estate() && Tower.Guards==8 && Tower.Guardians.Total()==8);
		for (const auto& S:A.Sites) if (&S!=&Tower) TestTrue(TEXT("Tower clear of other sites"),FRealmGlobe::Distance(S.At,Tower.At)>800.);
	}
	auto Initial=RealmFixture();
	Initial.Liberate(1);
	Initial.Started=true;
	const auto Id=Initial.Sites.IndexOfByPredicate([](const auto& S){return S.Belfry();});
	const auto At=Initial.Sites[Id].At;
	const FRealmPair Visit{Obj::Actor(0),Obj::Site(Id)};
	auto& Leader=Initial.Leaders[0];
	Leader.At=At;
	Leader.Army={};
	Leader.Army.Put(0,{0,4,6});
	Leader.Army.Put(1,{0,4,6});
	Leader.Army.Put(2,{1,4,6});
	Leader.Army.Put(3,{0,4,5,ECompany::Ranger});
	Initial.Territory.Reveal(At,900);
	auto Enter=[&](FRealm& W)
	{
		if (W.Interact(Visit,Intent::Command)!=Effect::Moving) return false;
		W.Tick(2);
		return W.EncounterSite==Id && W.Interact(Visit,Intent::Engage)==Effect::Done;
	};
	const int Gold=Initial.Wealth;
	{
		auto W=Initial;
		W.Leaders[0].Army={};
		W.Explore(0,Id); W.Tick(2);
		TestTrue(TEXT("Scout without commitment"),W.EncounterSite==Id && !W.ResolveEncounter(0,true) &&
			W.ResolveEncounter(0,false) && W.Available(Id));
	}
	for (int Exit=1;Exit<=3;++Exit)
	{
		auto W=Initial;
		if (!TestTrue(TEXT("Enter the tower"),Enter(W))) return false;
		for (int Floor=1;Floor<=Exit;++Floor)
		{
			const auto Party=W.Leaders[0].Army;
			W.Tick(2);
			if (!TestTrue(TEXT("Every floor starts in deployment"),W.DayBattle.IsSet() && W.Phase==ERoundStage::Draft &&
				W.Sites[Id].BellFloor==Floor && W.DayBattle->Battle.EnemyTotal==W.BellGuard(Floor).Total() &&
				W.DayBattle->Sent()==Party.Total() && !W.CanEndTurn() && W.ConfirmDeployment())) return false;
			W.Tick(2.3f); W.Cast(0); W.Tick(61); W.Tick(1);
			UE_LOG(LogTemp,Display,TEXT("Realm tower stage %d survived %d won %d"),Floor,W.Leaders[0].Total(),W.DayBattle->Won);
			if (!TestTrue(TEXT("Floor cleared"),W.DayBattle->Won && W.Phase==ERoundStage::Report)) return false;
			TestTrue(TEXT("No replacement or unrelated interaction"),
				W.Interact({Obj::Actor(1),Visit.To},Intent::Ascend)==Effect::None &&
				W.Interact({Visit.From,Obj::Site(0)},Intent::Ascend)==Effect::None);
			if (Floor<3) TestTrue(TEXT("No premature loot"),W.Wealth==Gold && !W.Sites[Id].Taken && !W.Leaders[0].EchoBell);
			if (Floor<Exit)
			{
				if (!TestTrue(TEXT("Ascend once"),W.Interact(Visit,Intent::Ascend)==Effect::Done &&
					W.Interact(Visit,Intent::Ascend)==Effect::None)) return false;
				W.ResumeDayBattle();
				TestEqual(TEXT("Cannot also cash out"),W.Wealth,Gold);
			}
		}
		if (Exit==3) TestTrue(TEXT("No fourth floor"),W.Interact(Visit,Intent::Ascend)==Effect::None);
		W.ResumeDayBattle(); W.ResumeDayBattle(); W.Tick(2);
		TestTrue(TEXT("Pay once and seal tower"),W.Wealth==Gold+W.BellGold(Exit) &&
			!W.Available(Id) && W.Sites[Id].Taken && W.Phase==ERoundStage::Manage && W.Round==Initial.Round &&
			W.Leaders[0].EchoBell==(Exit==3) && !W.Leaders[1].EchoBell);
		const auto& Claims=W.Leaders[0].Growth.Pending;
		TestEqual(TEXT("Exactly one gear choice for cashing out on floors two and three"),
			Claims.FilterByPredicate([](const FHeroClaim& C){return C.Cause==EHeroSource::Belfry;}).Num(),int(Exit>=2));
		W.Phase=ERoundStage::Fight;
		W.Defense.Leader=0;
		W.Defense.Battle.Stage=ERoundStage::Fight;
		TestTrue(TEXT("No instant duplicate cast"),W.Cast(0) && !W.Cast(0));
		W.Defense.Battle.FightSeconds=4.99f;
		TestFalse(TEXT("Echo not yet ready"),W.Cast(0));
		W.Defense.Battle.FightSeconds=5;
		TestTrue(TEXT("Only the bell owner receives one echo"),W.Cast(0)==(Exit==3) && !W.Cast(0));
		W.Defense.Battle.FightSeconds=30;
		TestFalse(TEXT("No third cast"),W.Cast(0));
	}
	for (bool FallBack:{false,true})
	{
		auto W=Initial;
		if (!TestTrue(TEXT("Second floor attempt"),Enter(W))) return false;
		PlayBattle(W);
		if (!TestTrue(TEXT("Stake floor one"),W.Interact(Visit,Intent::Ascend)==Effect::Done)) return false;
		W.Tick(2);
		if (!FallBack)
			for (auto& U:W.DayBattle->Battle.Units) if (U.Friendly()) { U.HP=1; U.Stats.Attack=1; U.Cooldown=45; }
		if (!W.ConfirmDeployment()) return false;
		if (FallBack) TestTrue(TEXT("Retreat from second floor"),W.Retreat());
		W.Tick(60); W.Tick(1);
		TestTrue(TEXT("Losing forfeits pending gold"),!W.DayBattle->Won && W.DayBattle->Retreated==FallBack &&
			W.Wealth==Gold && !W.Leaders[0].EchoBell && W.Interact(Visit,Intent::Ascend)==Effect::None);
		W.ResumeDayBattle(); W.Tick(2);
		TestTrue(TEXT("Lost tower seals until next week"),W.Sites[Id].Reopens==8 && !W.Available(Id) && !W.Explore(0,Id));
		W.Round=8;
		TestTrue(TEXT("Tower resets without another payment"),W.Available(Id) && W.Sites[Id].BellFloor==1 &&
			W.Sites[Id].Guardians.Total()==8 && W.Wealth==Gold);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmStoryTest,"EntireWorld.Map.FrontierStory",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmStoryTest::RunTest(const FString& Parameters)
{
	auto W=RealmFixture();
	using D=EDiscovery;
	W.Liberate(1);
	TSet<FString> Records;
	for (int Family=0;Family<Atlas::End;++Family)
	{
		const auto Base=Stories::Skyline(Family,1,false);
		TestTrue(TEXT("A first visit starts a town mystery"),*Base.Title && *Base.Reply && FString(Base.Reply)!=Base.Trace);
		for (int Node=0;Node<FCityBlueprint::End;++Node)
		{
			const auto Built=1|(1<<Node);
			const auto Line=Stories::BuildingMemory(Family,Node);
			const auto Before=Stories::Skyline(Family,Built,false);
			const auto After=Stories::Skyline(Family,Built,true);
			TestTrue(TEXT("The building can be inspected before and after the offering"),
				(Node ? Before.Reply : Before.Trace)==Line && After.Trace==Line && *After.Reply && FString(After.Reply)!=Base.Reply && FString(After.Reply)==Stories::Skyline(Family,1,true).Reply);
			TestFalse(TEXT("Different buildings never share the same witness"),Records.Contains(FString(Line)));
			Records.Add(FString(Line));
		}
	}
	TSet<FString> Writers;
	auto ReadSignature=[&](const FRealmSite& Site,int Index)
	{
		const TCHAR* Line=Stories::Margin(Site,Index);
		FString Words,Writer;
		if (TestTrue(TEXT("A margin note has a signature"),Line && FString(Line).Split(TEXT("— "),&Words,&Writer) && !Writer.IsEmpty()))
		{
			TestEqual(TEXT("The signature matches the traveler, independent of seat"),Writer,FString(FHeroProfile::Get(Stories::Signature(Site,Index)).Name));
			Writers.Add(Writer);
		}
	};
	for (int I=0;I<int(D::None);++I)
	{
		FRealmSite Site;
		Site.Discovery=D(I);
		ReadSignature(Site,INDEX_NONE);
	}
	for (int Index:{0,1,FRealm::Den}) ReadSignature(W.Sites[Index],Index);
	FRealmSite Tower;
	Tower.BellFloor=1;
	ReadSignature(Tower,INDEX_NONE);
	TestEqual(TEXT("Each traveler leaves a distinct note"),Writers.Num(),16);
	auto Testimony=W;
	Testimony.Leaders[1].Id=EHeroId::Kadir;
	TestFalse(TEXT("A hired merchant is not Serin"),FString(Stories::Inscription(Testimony,D::Beacon)).Contains(TEXT("세린")));
	TestEqual(TEXT("The merchant tells his own story"),FString(Stories::Hero(Testimony,1)),FString(Stories::Witness(EHeroId::Kadir).First));
	Testimony.Leaders.AddDefaulted();
	++Testimony.HeroCount;
	Testimony.Leaders[2].Id=EHeroId::Reve;
	TestEqual(TEXT("A third recruit responds across the party"),FString(Stories::Hero(Testimony,1)),FString(Stories::Witness(EHeroId::Kadir).Together));
	for (auto& Place:Testimony.Sites) if (Place.Discovery==D::Caravan) Place.Taken=true;
	TestEqual(TEXT("Evidence takes precedence over hearsay"),FString(Stories::Hero(Testimony,1)),FString(Stories::Witness(EHeroId::Kadir).Testimony));
	Testimony.Leaders[2].Id=EHeroId::Serin;
	TestTrue(TEXT("The real Serin may join later"),FString(Stories::Inscription(Testimony,D::Beacon)).Contains(TEXT("세린")));
	using G=EHeroGear;
	for (int Item=0;Item<int(G::Count);++Item)
		TestFalse(TEXT("No equipment is anonymous"),FString(Stories::Gear(W,G(Item))).IsEmpty());
	Testimony.Leaders[0].Receive(G::Watch);
	const FString Stopped=Stories::Gear(Testimony,G::Watch);
	Testimony.Leaders[2].Receive(G::GateShield);
	Testimony.Leaders[2].Receive(G::EchoBell);
	TestTrue(TEXT("An unequipped bell held by another hero can explain the watch"),
		!Testimony.Leaders[2].Wears(G::EchoBell) && Stopped!=Stories::Gear(Testimony,G::Watch));
	const FString Before=Stories::Hero(W,1);
	W.Leaders[0].Equipment=1<<int(D::Beacon);
	TestTrue(TEXT("The companion recalls the horn"),Before!=Stories::Hero(W,1));
	const FString Original=Stories::Inscription(W,D::Post);
	W.Leaders[0].Equipment|=1<<int(D::Post);
	W.Leaders[1].Equipment|=1<<int(D::Light);
	TestTrue(TEXT("A second hero can supply the matching item"),Original!=Stories::Inscription(W,D::Post));
	W.Ending=ERealmEnding::Defeat;
	const FString Loss=Stories::Ending(W);
	W.Ending=ERealmEnding::Victory;
	TestTrue(TEXT("Victory and loss resolve the same signal differently"),Loss!=Stories::Ending(W));
	FDefense Defense;
	Defense.Won=true;
	const FString Quiet=Stories::Defense(Defense);
	Defense.Battle.EnemyFeat.Skill=ECitySkill::Moonfall;
	TestEqual(TEXT("Enemy magic cannot trigger the friendly payoff"),FString(Stories::Defense(Defense)),Quiet);
	Defense.Battle.FriendlyFeat.Skill=ECitySkill::Moonfall;
	TestTrue(TEXT("Friendly magic completes the siege story"),Quiet!=Stories::Defense(Defense));
	Defense.CityLost=true;
	TestTrue(TEXT("Loss takes precedence over a spell"),FString(Stories::Defense(Defense)).Contains(TEXT("문밖")));
	const FString Lost=Stories::Defense(Defense);
	Defense.Conscripted=2;
	TestTrue(TEXT("Only an actual draft leaves a bakery unattended"),Lost!=Stories::Defense(Defense));
	const FString Alone=Stories::Siege(Defense);
	Defense.StoodDown.Put(0,{1,2,2});
	const FString Together=Stories::Siege(Defense);
	Defense.Won=false;
	TestTrue(TEXT("A closed gate, a rescue and an unassisted return have distinct witnesses"),
		Together!=Alone && Together!=Stories::Siege(Defense) && Alone!=Stories::Siege(Defense));
	for (int I=1;I<int(EProvince::Count);++I)
	{
		const auto Area=EProvince(I);
		TestTrue(TEXT("A united province tells a different story"),FString(Stories::Region(Area,2))!=Stories::Region(Area,3));
	}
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
		for (const auto* World:{&W,&Alt})
		{
			const auto& Notes=World->Leaders[0].Journal;
			if (!TestTrue(TEXT("Exactly one travel note for the actual visitor"),Notes.Num()==1 &&
				Notes[0].Site==Id && Notes[0].Day==World->Round && World->Leaders[1].Journal.IsEmpty())) return false;
			const FString Ending=Stories::Outcome(*World,Id);
			TestFalse(TEXT("The chosen ending is readable"),Ending.IsEmpty());
			TestTrue(TEXT("The note preserves the selected branch"),Ending==(World==&W ? Stories::Visit(Kind).Used : Stories::Visit(Kind).Kept));
		}
		TestNotEqual(TEXT("Using and keeping tell different stories"),FString(Stories::Outcome(W,Id)),FString(Stories::Outcome(Alt,Id)));
		{
			auto Changed=Alt;
			TestTrue(TEXT("The visitor actually takes off the equipment"),Changed.ToggleGear(0,FHeroCard::Find(Kind)) &&
				!Changed.Leaders[0].Equipped(Kind));
			TestTrue(TEXT("Putting away an item preserves the story and image in the notebook"),
				Changed.Sites[Id].ChoseItem && !W.Sites[Id].ChoseItem &&
				FString(Stories::Outcome(Changed,Id))==Stories::Visit(Kind).Kept);
		}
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
			W.Works[1].BuildLeft==1 && !W.MaxOrder(1) && W.Wealth==74);
		W.EndDay(); W.Tick(2);
		TestTrue(TEXT("Quarry never skips the construction night"),W.Works[1].Has(D::Granary) && W.MaxOrder(1)>0);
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
					U.Count()==S.Guardians[U.Slot].Count && U.EnemyFamily==City &&
					(U.Company!=ECompany::Regular || U.Stats.Skill==M.Cities[City].RealmProfile(U.Tier).Skill));
			PlayBattle(M);
			if (!TestTrue(*FString::Printf(TEXT("Relic trial city %d retry %d won %d, guards %d, total %d, relic %d"),
				City,Retry,M.Engagement().Won,S.Guards,S.Guardians.Total(),H.Carries(City)),M.Phase==ERoundStage::Report && M.Engagement().Won==Retry &&
				S.Taken==Retry && H.Carries(City)==Retry && S.Guards==S.Guardians.Total() && (S.Guards==0)==Retry)) return false;
			TestEqual(TEXT("Only victory leaves a shrine note"),H.Journal.Num(),Retry ? 1 : 0);
			M.ResumeDayBattle(); M.Tick(3);
		}
		const FString BeforeOffering=Stories::Outcome(M,Id);
		TestTrue(TEXT("No repeat or substitution"),!M.Available(Id) && !M.Offer(1,City) && !M.Offer(0,0));
		M.Wealth=600;
		M.Tokens[0]=3;
		M.Works[City].Built=127;
		M.Cities[City].Population=4;
		TestTrue(TEXT("Legend requires this city's relic"),!M.Construct(City,8,0));
		H.At=FRealmGlobe::Canonical(M.Cities[City].At+FVector2D(1200,0));
		H.RefreshMovement();
		TestTrue(TEXT("Remote offer can only travel"),M.Offer(0,City) && H.Delivering && !M.Works[City].Offered);
		M.Tick(4);
		TestTrue(TEXT("Visiting hero offers once"),M.CanOffer(0,City) && M.Interact({O::Actor(0),O::Town(City)},ERealmIntent::Offer)==ERealmEffect::Done &&
			!M.Offer(0,City) && !H.Carries(City) && M.Works[City].Offered && !M.Works[0].Offered);
		TestTrue(TEXT("The same shrine note now records the offering"),H.Journal.Num()==1 &&
			H.Journal[0].Site==Id && BeforeOffering!=Stories::Outcome(M,Id) &&
			FString(Stories::Outcome(M,Id))==Stories::City(M.Cities[City].Family).Offering);
		TestTrue(TEXT("Start first tier 5 project"),M.Construct(City,7,0));
		M.EndDay(); M.Tick(2);
		TestTrue(TEXT("Start legendary project"),M.Construct(City,8,0));
		M.EndDay(); M.Tick(2); M.EndDay(); M.Tick(2);
		const int Slot=M.RecruitSlot(City);
		TestTrue(TEXT("Fifth tier recruitable"),M.Cities[City].Population==5 && Slot>=0 && M.Recruit(City,1) &&
			M.Works[City].Garrison[Slot].Tier==5 && M.Works[City].Garrison[Slot].Count==1);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWCityAbilityTest,"EntireWorld.Map.FrontierCityAbility",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWCityAbilityTest::RunTest(const FString& Parameters)
{
	const auto World=RealmFixture();
	const auto Guard=World.UnitStats(0,2,true), Moon=World.UnitStats(1,2,false), Stone=World.UnitStats(2,3,false);
	TestTrue(TEXT("City ability follows recruits, not the flag"),Moon.Skill==ECitySkill::Moonfall &&
		World.UnitStats(1,2,true).Skill==Moon.Skill && Stone.Skill==ECitySkill::Crush && Guard.Skill==ECitySkill::Hold &&
		World.UnitStats(1,2,true,ECompany::Ranger).Skill==ECitySkill::None);

	FBattlefront Line;
	Line.Units.Add({0,2,0,ERaidKind::Unknown,Guard,580,Guard.Health*8,0,8});
	Line.Units.Add({1,2,1,ERaidKind::Unknown,Moon,460,Moon.Health*5,0,5});
	Line.Units.Add({-1,3,0,ERaidKind::Infantry,Stone,390,Stone.Health*3,0,3});
	TestEqual(TEXT("Nearby guard draws melee from the caster"),Line.TargetFor(Line.Units[2]),0);
	Line.Units[0].X=720;
	TestEqual(TEXT("Distant guard cannot intercept"),Line.TargetFor(Line.Units[2]),1);

	FBattlefront Ring;
	Ring.Units.Add({1,2,0,ERaidKind::Unknown,Moon,400,Moon.Health*3,0,3});
	for (int I=0;I<3;++I)
		Ring.Units.Add({-1,3,I,ERaidKind::Infantry,Stone,680,Stone.Health*5,float(140*I),5});
	Ring.PrepareRanks();
	TestEqual(TEXT("First moon strike must charge"),Ring.Units[0].Cooldown,Moon.AttackSeconds());
	Ring.Units[0].Cooldown=.1f;
	Ring.Step(.05f);
	TestTrue(TEXT("No premature damage"),Ring.Strikes.IsEmpty());
	Ring.Step(.05f);
	TestTrue(TEXT("Moonfall strikes exactly the two units in range"),Ring.Strikes.Num()==2 &&
		Ring.Units[1].HP==Ring.Units[2].HP && Ring.Units[1].HP<Stone.Health*5 && Ring.Units[3].HP==Stone.Health*5);

	auto Hit=[&](int Count,bool Lord=false)
	{
		FBattlefront B;
		B.Units.Add({2,3,0,ERaidKind::Unknown,Stone,600,Stone.Health*12,0,12});
		B.Units.Add({-1,2,0,ERaidKind::Infantry,Guard,684,Guard.Health*Count,0,Count});
		if (Lord)
		{
			B.Units.Last().Company=ECompany::Warlord;
			B.Units.Last().Stats.Health*=Count;
			B.Units.Last().Initial=1;
		}
		B.PrepareRanks();
		B.Step(.05f);
		return Guard.Health*Count-B.Units.Last().HP;
	};
	TestEqual(TEXT("Front rank limits the strike"),Hit(6),Stone.Attack*FUnitProfile::FrontRank);
	TestTrue(TEXT("Crush rewards striking a dense formation"),Hit(12)>Hit(6) && Hit(6)>Hit(3));
	TestEqual(TEXT("The lord alone weighs as much as two full ranks"),Hit(24,true),Hit(12));

	auto Magic=RealmFixture();
	auto& Captain=Magic.Leaders[0];
	Captain.Spells=7;
	Captain.At=Magic.Cities[1].At;
	Magic.RevealField();
	for (int I=0;I<3;++I) Captain.Army.Put(I,{I,I==2 ? 3 : 2,4});
	// Separate city spell modifiers from Leon's cross-city trait with exactly
	// the same armies and spells, led by a commander with no combat stat bonus.
	auto Control=Magic;
	Control.Leaders[0].Id=EHeroId::Kadir;
	Control.Interact({FRealmObject::Actor(0),FRealmObject::Town(1)},ERealmIntent::Siege);
	Control.Tick(3);
	if (!TestTrue(TEXT("Control deployment"),Control.ConfirmDeployment() && Control.Engagement().Battle.Units.Num()>=4)) return false;
	const auto& Unled=Control.Engagement().Battle.Units;
	TestEqual(TEXT("City spell alone grants exactly two attack"),Unled[1].Stats.Attack,Moon.Attack+2);
	Magic.Interact({FRealmObject::Actor(0),FRealmObject::Town(1)},ERealmIntent::Siege);
	Magic.Tick(3);
	if (!TestTrue(TEXT("Deploy city troops with learned spells"),Magic.ConfirmDeployment())) return false;
	const auto& Ranks=Magic.Engagement().Battle.Units;
	TestTrue(TEXT("Commander augments allied specialties only"),Ranks[0].Stats.CoverReach()==280 &&
		Ranks[1].Stats.Attack==Moon.Attack+2+1 && Ranks[0].Stats.Attack==Unled[0].Stats.Attack+1 &&
		Ranks[2].Stats.Attack==Unled[2].Stats.Attack+1 && Ranks.Last().Stats.Attack==Unled.Last().Stats.Attack &&
		Ranks[2].Stats.Empowered && !Ranks.Last().Stats.Empowered &&
		FMath::IsNearlyEqual(Ranks[1].Cooldown,Ranks[1].Stats.AttackSeconds()*.75f) &&
		Ranks.Last().Cooldown==Moon.AttackSeconds());
	const float OwnCharge=Ranks[1].Cooldown;
	TestTrue(TEXT("Delay does not reset an allied spell or stack"),Magic.Cast(0) && !Magic.Cast(0) &&
		Ranks[1].Cooldown==OwnCharge && FMath::IsNearlyEqual(Ranks.Last().Cooldown,Moon.AttackSeconds()+3));
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWCityConquestTest,"EntireWorld.Map.FrontierCityConquest",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
// EW: DP-FRONTIERTEST
bool FEWCityConquestTest::RunTest(const FString& Parameters)
{
	using O=FRealmObject;
	const FRealmPair Target{O::Actor(0),O::Town(1)};
	const auto Siege=[&](FRealm& M)
	{
		M.Leaders[0].At=M.Cities[1].At;
		M.RevealField();
		M.Interact(Target,ERealmIntent::Siege);
		M.Tick(3);
		return M.DayBattle && M.ConfirmDeployment();
	};
	auto M=RealmFixture();
	auto& H=M.Leaders[0];
	TestTrue(TEXT("One starting army, two distinct defending formations"),M.Guard(0)==H.Capacity() &&
		M.Works[1].Garrison.Groups()==4 && M.Works[2].Garrison.Groups()==3 && !M.Retreat());
	H.Army.Put(0,{0,2,20});
	if (!TestTrue(TEXT("First siege"),Siege(M))) return false;
	const auto EnemySpell=M.Engagement().Battle.Units.Last().Stats;
	M.Tick(4);
	TestTrue(TEXT("Withdrawal takes time and cannot restart"),M.Retreat() && !M.Retreat());
	M.Tick(2);
	TestTrue(TEXT("Still exposed"),M.Phase==ERoundStage::Fight && M.Engagement().RetreatLeft==1);
	M.Tick(2);
	TestTrue(TEXT("Return living units only, no rewards, one final spell"),M.Phase==ERoundStage::Report &&
		M.Engagement().Retreated && M.Engagement().Battle.AlliedLosses>0 && H.Total()>0 &&
		H.Total()+M.Engagement().Battle.AlliedLosses==20 && M.Guard(1)+M.Engagement().Battle.EnemyLosses==14 &&
		!M.Works[1].EverHeld && !M.Cities[1].Friendly && !H.Experience && !M.Engagement().Joined);
	M.ResumeDayBattle(); M.Tick(2);
	TestTrue(TEXT("Same day"),M.Round==1 && H.Total()==H.Army[0].Count);
	for (const int Groups:{1,8})
	{
		auto W=RealmFixture();
		auto& Hero=W.Leaders[0];
		for (int Slot=0;Slot<Groups;++Slot) Hero.Army.Put(Slot,{0,4,Groups==1 ? 18 : 2});
		if (!TestTrue(TEXT("Veterans can take the city"),Siege(W))) return false;
		W.Tick(61);
		const auto& L=W.Engagement();
		const int Joined=Groups==1 ? 3 : 0;
		TestTrue(TEXT("First conquest grants three, overflow stays in a garrison"),L.Won && W.Works[1].EverHeld &&
			L.Joined==Joined && L.Stationed==3-Joined && Hero.Total()==L.Survivors(true)+Joined &&
			W.Guard(1)==3-Joined && Hero.Total()<=Hero.Capacity() && W.HeroCount==2 && !W.MaxOrder(1));
		const auto& Stack=Joined ? Hero.Army[1] : W.Works[1].Garrison[0];
		const auto AllySpell=W.UnitStats(Stack.City,Stack.Tier,true);
		TestTrue(TEXT("The recruited caster retains the enemy spell"),Stack.City==1 && Stack.Tier==2 && Stack.Count==3 &&
			AllySpell.Skill==ECitySkill::Moonfall && AllySpell.IntervalMs==EnemySpell.IntervalMs);
		W.ResumeDayBattle(); W.Tick(2);
		TestTrue(TEXT("Recruit volunteers' unit on returning to the map"),W.MaxOrder(1)>0);
		W.Cities[1].Friendly=false;
		W.Works[1].Garrison={};
		W.Works[1].Garrison.Put(0,{1,2,1});
		TestTrue(TEXT("Losing a town locks recruitment"),!W.MaxOrder(1));
		if (!TestTrue(TEXT("Reconquest"),Siege(W))) return false;
		W.Tick(61);
		TestTrue(TEXT("No repeat volunteers"),W.Cities[1].Friendly && !W.Engagement().Joined &&
			!W.Engagement().Stationed && !W.Guard(1) && Hero.Total()==W.Engagement().Survivors(true));
	}
	auto Tight=RealmFixture();
	Tight.Leaders[0].Army.Put(0,{0,4,22});
	Tight.Works[1].Garrison={};
	Tight.Works[1].Garrison.Put(0,{1,2,1});
	if (!TestTrue(TEXT("Win with only one free command point"),Siege(Tight))) return false;
	Tight.Tick(61);
	TestTrue(TEXT("Partial overflow is not rounded up or lost"),Tight.Engagement().Joined==1 &&
		Tight.Engagement().Stationed==2 && Tight.Leaders[0].Total()==23 && Tight.Guard(1)==2);
	auto W=RealmFixture();
	W.Liberate(1);
	for (int Slot=4;Slot<8;++Slot) W.Works[1].Garrison.Put(Slot,{1,2,1});
	auto Support=RealmFixture();
	Support.Liberate(1);
	Support.Started=false;
	TestTrue(TEXT("Reinforcements can be the first order"),Support.Reinforce(0,1,5) && !Support.CanEndTurn());
	Support.Tick(12);
	TestTrue(TEXT("Arrival conserves both armies"),Support.Guard(0)==18 && Support.Guard(1)==19 && !Support.Expedition);
	TestTrue(TEXT("Support cannot erase troops from a full garrison"),!W.Reinforce(0,1,20) &&
		!W.Reinforce(0,0,1) && W.Guard(0)==23 && W.Guard(1)==18);
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWCityRaidTest,"EntireWorld.Map.FrontierCityRaid",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
// EW: DP-FRONTIERTEST
bool FEWCityRaidTest::RunTest(const FString& Parameters)
{
	auto Dawn=[](FRealm& W) { W.EndDay(); W.Tick(2); };
	auto W=RealmFixture();
	auto& H=W.Leaders[0];
	H.At=W.Cities[0].At;
	TestTrue(TEXT("Direct travel estimate stays within movement budget"),W.ArrivalDay(0,1)==2 &&
		W.ArrivalDay(0,0)==1 && W.ArrivalDay(0,INDEX_NONE)==INDEX_NONE);
	TestTrue(TEXT("Support preview cannot reveal the target before day four"),
		!W.TargetKnown() && W.NightFormation(0).Total()==0);
	const auto First=W.PreviewInvasion();
	TestTrue(TEXT("Alarm draws three real casters without spending any in preview"),W.RaidCity==1 &&
		First.EnemyTotal==6 && First.Units.Last().EnemyFamily==1 && First.Units.Last().Initial==3 &&
		First.Units.Last().Stats.Skill==ECitySkill::Moonfall && !W.Column.Count && W.Guard(1)==14);
	for (int I=0;I<3;++I) Dawn(W);
	TestTrue(TEXT("Last day to intercept"),W.Round==4 && W.Guard(1)==14 && W.RaidCount()==3 &&
		W.TargetKnown() && W.NightFormation(0).Total()==23);
	auto Early=W;
	Early.Liberate(1);
	Dawn(Early);
	const auto Replaced=Early.PreviewInvasion();
	TestTrue(TEXT("Capturing before muster prevents dispatch without cancelling the wave"),
		Early.RaidCount()==0 && Replaced.EnemyTotal==6 && Replaced.Units.Last().EnemyFamily<0 && Early.Guard(1)==14);
	Dawn(W);
	TestTrue(TEXT("Depart once from the native ranks"),W.Round==5 && W.Guard(1)==11 && W.Column.Count==3 &&
		W.Guard(1)+W.Column.Count==14 && W.Guard(2)==15);
	auto Late=W;
	Late.Liberate(1);
	Late.Cities[1].Population=4;
	Late.Cities[1].School=0;
	const auto Due=Late.PreviewInvasion();
	TestTrue(TEXT("Late capture cannot recall or upgrade the departed column"),Due.Units.Last().Tier==2 &&
		Due.Units.Last().Stats.Attack==First.Units.Last().Stats.Attack && Late.RaidCount()==3 && Due.EnemyTotal==6);
	Late.Liberate(2);
	const auto Final=Late.PreviewInvasion();
	TestTrue(TEXT("The last town does not cancel the departed troops or inflate headcount"),
		Final.EnemyTotal==6 && Final.Units.Num()==3 && Final.Units[0].Initial==2 &&
		Final.Units[1].Company==ECompany::Warlord && Final.Units[2].EnemyFamily==1 && Final.Units[2].Initial==3);
	Dawn(W); Dawn(W);
	H.Army.Put(7,{1,2,3});
	const auto Near=W.NightFormation(0);
	TestTrue(TEXT("No transfer while planning"),Near.Total()==26 && H.Total()==3 && W.Guard(0)==23 && W.Guard(1)==11);
	H.At=W.Cities[2].At;
	TestEqual(TEXT("Distant leader has only their own soldiers"),W.NightFormation(0).Total(),3);
	H.At=W.Cities[0].At;
	auto Full=W;
	for (int I=0;I<7;++I) Full.Leaders[0].Army.Put(I,{0,1,1});
	TestEqual(TEXT("No ninth slot"),Full.NightFormation(0).Total(),10);
	W.EndDay(); W.Tick(3);
	TestTrue(TEXT("Actual invasion matches forecast, reinforces exactly once"),W.Defense.Sent()==Near.Total() &&
		W.Defense.Battle.Units.Last().EnemyFamily==1 && W.Defense.Battle.Units.Last().Initial==3 &&
		W.Defense.Battle.SlotSize[7]==3 && W.Defense.TownSlots[0]==1 && !W.Defense.TownSlots[7]);
	if (!TestTrue(TEXT("No abandoning night defense"),W.ConfirmDeployment() && !W.Retreat())) return false;
	W.Tick(61);
	TestTrue(TEXT("Losses charged only to the source, original slots retained"),W.Defense.Won && H.Army[7].Count==H.Total() &&
		W.Guard(0)==W.Works[0].Garrison[0].Count && H.Total()+W.Guard(0)+W.Defense.Battle.AlliedLosses==26);
	W.NextWave(); W.Tick(2);
	TestTrue(TEXT("Growth exceeds old dispatch, rotate to the other city"),W.Round==8 && W.Guard(1)==15 &&
		W.RaidCity==2 && W.RaidCount()==4 && !W.Column.Count && W.PreviewInvasion().EnemyTotal==8);
	auto Thin=RealmFixture();
	Thin.Works[1].Garrison={};
	Thin.Works[1].Garrison.Put(3,{1,2,2});
	Thin.Works[1].Garrison.Put(6,{0,1,8});
	for (int I=0;I<4;++I) Dawn(Thin);
	TestTrue(TEXT("No ghost recruits and never empty a battered city"),Thin.Column.Count==1 &&
		Thin.Works[1].Garrison[3].Count==1 && Thin.Works[1].Garrison[6].Count==8);
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWCityBalanceTest,"EntireWorld.Map.FrontierCityBalance",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
// EW: DP-FRONTIERTEST
bool FEWCityBalanceTest::RunTest(const FString& Parameters)
{
	using O=FRealmObject;
	const auto Siege=[&](int City,int Day,int Guards,int Groups,bool Delay)
	{
		auto M=RealmFixture(City==1 ? 310 : 311);
		auto& H=M.Leaders[0];
		H.At=M.Cities[0].At;
		if (Guards)
		{
			TestTrue(TEXT("Affordable T2 opening"),M.Construct(0,1,0) && M.Construct(0,2,0) && M.Recruit(0,Guards));
			for (int I=0;I<Groups;++I)
				M.Interact({O::Town(0),O::Actor(0)},ERealmIntent::MoveStack,Guards/Groups+int(I<Guards%Groups),1,I);
		}
		const int Levy=H.Capacity()-Guards;
		const int Parts=Guards ? 1 : Groups;
		for (int I=0;I<Parts;++I)
			M.Interact({O::Town(0),O::Actor(0)},ERealmIntent::MoveStack,Levy/Parts+int(I<Levy%Parts),0,I+(Guards ? Groups : 0));
		TestEqual(TEXT("Exactly one opening army"),H.Total(),23);
		for (int I=1;I<Day;++I) { M.EndDay(); M.Tick(1); }
		const int Enemies=M.Guard(City);
		H.At=M.Cities[City].At;
		M.RevealField();
		M.Interact({O::Actor(0),O::Town(City)},ERealmIntent::Siege);
		M.Tick(3);
		if (!TestTrue(TEXT("Siege deploys"),M.ConfirmDeployment())) return 0;
		M.Tick(3);
		if (Delay) TestTrue(TEXT("Delay before impact"),M.Cast(0));
		M.Tick(61);
		const auto& L=M.Engagement();
		TestTrue(TEXT("Conservation before volunteers"),L.Survivors(true)+L.Battle.AlliedLosses==23 &&
			L.Survivors(false)+L.Battle.EnemyLosses==Enemies && L.Joined+L.Stationed==(L.Won ? 3 : 0));
		UE_LOG(LogTemp,Display,TEXT("CITY-TEST siege %d day %d guards %d groups %d delay %d enemies %d left %d vs %d"),
			City,Day,Guards,Groups,Delay,Enemies,L.Survivors(true),L.Survivors(false));
		return L.Won ? L.Survivors(true) : -L.Survivors(false);
	};
	const int Packed=Siege(1,3,0,1,false);
	const int Spread=Siege(1,3,0,2,false);
	const int Delayed=Siege(1,3,0,2,true);
	const int Early=Siege(2,4,18,3,true);
	const int Late=Siege(2,5,18,3,true);
	const int Settled=Siege(2,5,12,3,true);
	TestTrue(TEXT("Formation and hero timing matter against Moonfall"),Packed<0 && Spread>0 && Delayed>Spread);
	TestTrue(TEXT("Waiting for the column creates a window, recruiting still matters"),Early<0 && Late>0 && Settled<0);

	// Same 23 soldiers, T2, no commanders. Both sides use the actual placement and tick rules.
	auto W=RealmFixture();
	auto Duel=[&](int First,int Second,int Groups,int Rival,int Other,int RivalGroups,int Tier=2)
	{
		FBattlefront B;
		auto Add=[&](bool Ally,int Front,int Back,int Rows)
		{
			for (int I=0;I<Rows*2;++I)
			{
				const int City=I<Rows ? Front : Back;
				const int Size=I<Rows ? 12 : 11;
				const int N=Size/Rows+int(I%Rows<Size%Rows);
				const auto Stats=W.UnitStats(City,Tier,Ally);
				const auto P=FBattlefront::Formation(I,Rows*2,Ally,Stats.Range>150);
				B.Units.Add({Ally ? City : INDEX_NONE,Tier,I,ERaidKind::Unknown,Stats,float(P.X),N*Stats.Health,float(P.Y),N});
				if (!Ally) B.Units.Last().EnemyFamily=City;
			}
		};
		Add(true,First,Second,Groups);
		Add(false,Rival,Other,RivalGroups);
		B.PrepareRanks();
		return B.Step(60);
	};
	TestTrue(TEXT("A wider guard and caster formation beats the former unbeaten team"),
		Duel(1,2,2,0,1,4)==EPhase::Lost && Duel(2,1,2,0,1,3)==EPhase::Lost);
	for (auto& C:W.Cities) C.School=0;
	TestTrue(TEXT("With the same T3 school, guard and caster lines still counter stone and caster pairs"),
		Duel(1,2,2,0,1,3,3)==EPhase::Lost && Duel(2,1,2,0,1,3,3)==EPhase::Lost);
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
		M.Leaders[0].At=M.Cities[1].At;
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
	auto Unified=RealmFixture();
	Unified.Liberate(1); Unified.Liberate(2);
	const auto Wave=Unified.PreviewInvasion();
	const auto* Boss=Wave.Units.FindByPredicate([](const auto& U){ return U.Company==C::Warlord; });
	if (!TestNotNull(TEXT("Final wave contains the lord"),Boss)) return false;
	TestTrue(TEXT("The lord can survive the opening volley and punish tightly packed ranks"),
		Boss->Stats.Health==1200 && Boss->Stats.Attack==65);
	Field.Units.Add(*Boss);
	Field.Units.Last().X=695;
	Field.Units.Last().Y=0;
	Field.Step(.5f);
	TestTrue(TEXT("Visible windup before damage"),Field.Units.Last().ChargingSlam() && Field.Strikes.IsEmpty());
	Field.Step(1.1f);
	TestTrue(TEXT("Slam hits two nearby squads and spares the distant squad"),Field.Strikes.Num()==2 &&
		Field.Units[0].HP==55 && Field.Units[1].HP==55 && Field.Units[2].HP==120);
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWCityAcquisitionTest,"EntireWorld.Map.FrontierCityAcquisition",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWCityAcquisitionTest::RunTest(const FString& Parameters)
{
	// A new family deliberately occupies slot 1, not its family number, to catch ordering mistakes.
	using O=FRealmObject;
	for (int Family=3;Family<=6;++Family)
	{
		const int Tier=Family==6 ? 3 : 2;
		const int Guards=Family==3 ? 15 : Family==4 ? 16 : 12;
		const int Groups=Family==4 ? 4 : 3;
		const auto Skill=static_cast<ECitySkill>(Family+1);
		auto Base=RealmFixture();
		auto& City=Base.Cities[1];
		City.Family=Family;
		City.Population=Tier;
		City.School=Tier==3 ? 2 : INDEX_NONE;
		auto& Work=Base.Works[1];
		Work.Garrison={};
		Work.Built=(1<<(Tier*2-1))-1;
		for (int I=0;I<Groups;++I) Work.Garrison.Put(I,Base.NativeStack(1,Tier,Guards/Groups));
		Base.Round=4;
		Base.Leaders[0].At=City.At;
		Base.RevealField();
		auto Start=[&](FRealm& W,bool After,int Grade,int Troops,int Ranks)
		{
			auto& Leader=W.Leaders[0];
			if (Family==5)
				TestTrue(TEXT("Preview predicts that the ember will lapse without depleting the garrison"),
					FString(W.SiegeSpecialty(1)).Contains(TEXT("출병 후")) && W.Guard(1)==Guards);
			for (int I=0;I<Ranks;++I) Leader.Army.Put(I,{0,Grade,Troops/Ranks+int(I<Troops%Ranks)});
			if (After) { W.EndDay(); W.Tick(1); }
			if (W.Guard(1)!=Guards-(After ? 3 : 0)) return false;
			if (Family==5 && After)
				TestTrue(TEXT("The preview notices a dormant ember"),FString(W.SiegeSpecialty(1)).StartsWith(TEXT("불씨 꺼짐")));
			W.Interact({O::Actor(0),O::Town(1)},ERealmIntent::Siege);
			W.Tick(3);
			return W.DayBattle && W.ConfirmDeployment() && W.Engagement().Battle.Units.Last().Stats.Skill==Skill;
		};
		for (bool After:{false,true})
			for (int Ranks:{1,2,4})
			{
				auto W=Base;
				if (!TestTrue(TEXT("Both sides deploy the exact garrison on each side of departure"),Start(W,After,2,23,Ranks))) return false;
				if (Family==5)
					TestTrue(TEXT("Three departing defenders leave no unit large enough to carry an ember"),
						W.Engagement().Battle.Tactics.ContainsByPredicate([](const auto& T)
							{ return !T.Allied && T.Skill==ECitySkill::Rekindle; })==!After);
				W.Tick(2.55f); W.Cast(0); W.Tick(60);
				const auto& L=W.Engagement();
				if (Family==4 && !After)
					TestTrue(TEXT("Taking the tower before departure requires splitting the starting militia"),L.Won==(Ranks>1));
				TestTrue(TEXT("All ash returns are reconciled before counting the two armies"),
					L.Survivors(true)+L.Battle.AlliedLosses==23 && L.Survivors(false)+L.Battle.EnemyLosses==Guards-(After ? 3 : 0));
				UE_LOG(LogTemp,Display,TEXT("CITY-CAPITAL family %d after %d ranks %d survived %d enemy %d"),
					Family,After,Ranks,L.Survivors(true),L.Survivors(false));
			}
		auto W=Base;
		if (!TestTrue(TEXT("A real siege after the column leaves"),Start(W,true,4,18,3))) return false;
		W.Tick(2.55f); W.Cast(0); W.Tick(60);
		if (!TestTrue(TEXT("The conquered garrison's skill follows its three volunteers"),
			W.Engagement().Won && W.Engagement().Joined==3 && W.Leaders[0].Army[3].City==1 &&
			W.Leaders[0].Army[3].Tier==Tier && W.Leaders[0].Army[3].Count==3)) return false;
		W.ResumeDayBattle(); W.Tick(2);
		TestTrue(TEXT("The local city allows further recruitment"),W.MaxOrder(1)>0 && W.Recruit(1,1));
		for (int Day=5;Day<7;++Day) { W.EndDay(); W.Tick(1); }
		W.EndDay(); W.Tick(3);
		if (!TestTrue(TEXT("The new allies and the departed enemy column can meet"),W.Round==7 && W.ConfirmDeployment())) return false;
		const auto& Field=W.Defense.Battle;
		const auto* Allied=Field.Units.FindByPredicate([](const auto& U){return U.Origin==1;});
		const auto* Enemy=Field.Units.FindByPredicate([](const auto& U){return U.EnemyFamily==1;});
		TestTrue(TEXT("The same skill on both sides, both still using city slot 1"),
			Allied && Enemy && Allied->Stats.Skill==Skill && Enemy->Stats.Skill==Skill &&
			Allied->Count()==3 && Enemy->Count()==3 && Allied->Tier==Tier && Enemy->Tier==Tier);
	}
	return true;
}

#endif
