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
bool StartCampaign(FSession& Session)
{
	auto* Level=UWorld::FindWorldInPackage(LoadPackage(nullptr,TEXT("/Game/Levels/Frontier"),LOAD_None));
	if (!Level) return false;
	AEWFrontierBoard* Board=nullptr;
	for (auto Actor:Level->PersistentLevel->Actors)
		if (auto* Found=Cast<AEWFrontierBoard>(Actor)) Board=Found;
	if (!Board) return false;
	auto* Run=NewObject<UEWRunStateSubsystem>(NewObject<UGameInstance>());
	return Session.Start(Run,Board->Places,Board->Sites,310,{},ERules::Legions,ELevelSource::Generated);
}

// These limited theatres isolate the original third-week defense balance and
// two province synergy comparisons. The full production map is played below.
FRealm ControlCampaign(const FSession& Session,int32 Seed,bool Crown)
{
	const auto& Map=Session.View();
	Atlas::FPlan Plan;
	Plan.Origins={0,1,2};
	if (Crown)
	{
		for (int D=0;D<KeepsPerProvince;++D)
		{
			constexpr int West[]={1,3,4}, East[]={2,5,6};
			if (D>0)
			{
				Plan.Origins.Add(0);
				Plan.Origins.Add(0);
				Plan.Routes.Emplace(West[D-1],West[D]);
				Plan.Routes.Emplace(East[D-1],East[D]);
			}
			Plan.Origins[West[D]]=Atlas::Domain(EProvince::March).Families[D];
			Plan.Origins[East[D]]=Atlas::Domain(EProvince::Crown).Families[D];
		}
	}
	for (int I=0;I<Plan.Size();++I) Plan.Places.Add(Map.Towns()[I].At);
	for (int I=0;I<FRealm::Landmarks;++I) Plan.Landmarks.Add(Map.Camps()[I].At);
	if (FRealmGlobe::Distance(Plan.Places[1],Plan.Places[2])<=FMatch::Reach) Plan.Routes.Insert({1,2},0);
	return FRealm(MoveTemp(Plan),ERealmStart::NewGame,Seed);
}

// The driver knows the destinations but never edits the map, rosters, funds, hero or clock.
struct FCampaignRoute
{
	using A=ERealmIntent;
	using E=ERealmEffect;
	using O=FRealmObject;
	FRealm& M;
	const O Hero=O::Actor(0), Home=O::Town(0);
	int Battles=0, Lost=0, LegStart=0;
	int Acquired=0, Without=INDEX_NONE, WithoutSkill=INDEX_NONE, Spread=INDEX_NONE;
	int WithoutUnion=INDEX_NONE;
	enum class EPlan { NoRecruits, NoAbility, MoveCasters, NoUnion };
	// Compare losses at identical deployment. The third replay varies positioning or the regional bonuses.
	int Replay(EPlan Variant) const
	{
		auto Copy=M;
		auto& B=Copy.Defense.Battle;
		if (Variant==EPlan::MoveCasters)
		{
			for (const auto& U:B.Units)
				if (U.Friendly() && U.Stats.Skill==ECitySkill::Moonfall)
				{
					const double Y=U.Y<0 ? -260. : 260.;
					if (!Copy.PlaceUnit(U.Slot,{100,Y})) Copy.PlaceUnit(U.Slot,{100,-Y});
				}
		}
		else if (Variant==EPlan::NoAbility)
		{
			for (auto& U:B.Units)
				if (U.Friendly() && U.Origin>0) U.Stats.Skill=ECitySkill::None;
		}
		else if (Variant==EPlan::NoRecruits)
			B.Units.RemoveAll([](const auto& U){return U.Friendly() && U.Origin>0;});
		if (!Copy.ConfirmDeployment()) return INDEX_NONE;
		if (Variant==EPlan::NoUnion) B.Monsters.Boons=0;
		Copy.Tick(2.55f);
		Copy.Interact({Hero,O::Front()},A::Invoke);
		Copy.Tick(60);
		return Copy.Defense.Won ? Copy.Defense.Survivors(true) : 0;
	}
	bool Fight()
	{
		M.Tick(3);
		if (M.FinalWave && !M.DayBattle)
		{
			for (const auto& U:M.Defense.Battle.Units) if (U.Friendly() && U.Origin>0) Acquired+=U.Count();
			Without=Replay(EPlan::NoRecruits);
			WithoutSkill=Replay(EPlan::NoAbility);
			Spread=Replay(EPlan::MoveCasters);
			WithoutUnion=Replay(EPlan::NoUnion);
		}
		if (!M.ConfirmDeployment()) return false;
		++Battles;
		M.Tick(2.55f);
		M.Interact({Hero,O::Front()},A::Invoke);
		M.Tick(60); M.Tick(1);
		if (M.Phase!=ERoundStage::Report || !M.Engagement().Won) return false;
		Lost+=M.Engagement().Battle.AlliedLosses-M.Engagement().Recovered;
		if (M.Ending!=ERealmEnding::None) return M.Ending==ERealmEnding::Victory;
		if (M.DayBattle) M.ResumeDayBattle();
		else M.NextWave();
		M.Tick(3);
		return M.Phase==ERoundStage::Manage;
	}
	bool Rest()
	{
		if (!M.CanEndTurn() || M.Round-LegStart>35 || M.Ending!=ERealmEnding::None) return false;
		const bool Battle=M.WaveTonight();
		const int Day=M.Round;
		M.EndDay();
		if (Battle) return Fight();
		M.Tick(1);
		return M.Round==Day+1;
	}
	bool Visit(int City)
	{
		if (M.Interact({Hero,O::Town(City)},A::Command)==E::None) return false;
		M.Tick(4);
		return M.Visitor(City,0)==0;
	}
	bool Conquer(int City)
	{
		const auto At=M.Cities[City].At;
		for (int Attempt=0;Attempt<10;++Attempt)
		{
			if (M.Territory.Known(At))
			{
				const FRealmPair Target{Hero,O::Town(City)};
				if (M.Interact(Target,A::Command)!=E::AssaultPreview) return false;
				M.Interact(Target,A::Siege);
			}
			else M.Interact({Hero,O::Field(At)},A::Command);
			M.Tick(4);
			if (M.Transition.Active() || M.Phase==ERoundStage::Draft) return Fight() && M.Cities[City].Friendly;
			if (!Rest()) return false;
		}
		return false;
	}
	bool Enlist(int City,int Count,int Slot,ECompany Kind=ECompany::Regular)
	{
		if (!M.Recruit(City,Count,INDEX_NONE,Kind)) return false;
		const auto Pair=FRealmPair{O::Town(City),Hero};
		return M.Interact(Pair,A::MoveStack,Count,M.Works[City].FlashSlot,Slot)==E::Done;
	}
	bool Expedition()
	{
		const int Camp=M.Sites.IndexOfByPredicate([](const auto& S){return S.Camp() && S.Guards==6;});
		if (Camp<0 || !Visit(0) || M.Interact({Home,Hero},A::MoveStack,23,0,0)!=E::Done) return false;
		const FRealmPair Site{Hero,O::Site(Camp)};
		if (M.Interact(Site,A::Command)!=E::Moving) return false;
		M.Tick(4);
		if (M.Interact(Site,A::Engage)!=E::Done || !Fight() || !Visit(0)) return false;
		if (M.Interact({Hero,Home},A::MoveStack,M.Leaders[0].Total(),0,0)!=E::Done) return false;
		for (int Node=1;Node<=4;++Node) if (!M.Construct(0,Node,0)) return false;
		if (!Rest() || M.Cities[0].Population!=3) return false;
		const auto Company=M.Sites[Camp].Company;
		if (!Enlist(0,3,1,Company)) return false;
		// Prepare the first defense without buying extra time or increasing the cap.
		while (M.Round<7) if (!Rest()) return false;
		if (!Enlist(0,12,0) || !Rest()) return false;
		while (M.Round<11) if (!Rest()) return false;
		const int Add=FMath::Min(7,M.Leaders[0].Capacity()-M.Leaders[0].Total());
		return Enlist(0,Add,0) && M.Leaders[0].Army[1].Company==Company;
	}
	bool Finish(int First,bool Divide)
	{
		if (Divide)
		{
			// Same army, two formations. All troop changes go through the normal split action.
			for (int Slot:{3,4})
				if (M.Interact({Hero,Hero},A::MoveStack,6,0,Slot)!=E::Done) return false;
		}
		if (!Conquer(First) || !Visit(First) || !M.Learn(First,0)) return false;
		const int Space=M.Leaders[0].Capacity()-M.Leaders[0].Total();
		const int Count=FMath::Min(Space,M.MaxOrder(First));
		if (Count>0 && !Enlist(First,Count,2)) return false;
		if (!Conquer(3-First)) return false;
		while (M.Ending==ERealmEnding::None) if (!Rest()) return false;
		return M.Ending==ERealmEnding::Victory && M.Owned()==3 && M.FinalWave;
	}
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmCrownTest,"EntireWorld.Map.FrontierCrown",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmCrownTest::RunTest(const FString& Parameters)
{
	constexpr int March=1<<int(EProvince::March), Crown=1<<int(EProvince::Crown);
	// An already wounded squad crosses half health. Only the crossing hit may be healed.
	auto Duel=[](int Mask)
	{
		FBattlefront B;
		FCity Home;
		Home.Family=0;
		const auto Unit=Home.RealmProfile(2);
		B.Units.Add({0,2,0,ERaidKind::Infantry,Unit,400,Unit.Health*2+1,0,4});
		B.Units.Add({INDEX_NONE,2,0,ERaidKind::Infantry,Unit,475,Unit.Health*4,0,4});
		B.Monsters.Boons=Mask;
		B.PrepareRanks();
		return B;
	};
	{
		auto Base=Duel(0), Both=Duel(March|Crown);
		const int Before=Base.Units[0].HP;
		Base.Step(.05f); Both.Step(.05f);
		const int Wound=Before-Base.Units[0].HP;
		if (!TestTrue(TEXT("Only the last wound is halved, both regions can act on the same exchange"),
			Wound>0 && Both.Monsters.Triggered==(March|Crown) && Both.Units[0].HP==Before-Wound/2 &&
			Base.Units[1].HP==Both.Units[1].HP)) return false;
		const int TargetHP=Both.Units[1].HP;
		Base.Step(.05f); Both.Step(.05f);
		TestTrue(TEXT("The king's order allows an immediate second hit against a target still in reach"),
			TargetHP==Base.Units[1].HP && Both.Units[1].HP<TargetHP && Both.Units[0].Cooldown>0);
		const int After=Both.Units[0].HP, Enemy=Both.Units[1].HP;
		Both.Units[1].Cooldown=0;
		const int NextHit=Both.Units[1].Count()*Both.Units[1].Stats.Attack;
		Both.Step(.05f);
		TestTrue(TEXT("Neither the bell nor the extra strike repeats"),
			Both.Units[0].HP==After-NextHit && Both.Units[1].HP==Enemy);
	}
	FSession Session;
	if (!TestTrue(TEXT("Generated campaign board for seven cities"),StartCampaign(Session))) return false;
	for (int Seed:{310,1948})
	{
		if (!Session.Restart(Seed)) return false;
		FRealm Start=ControlCampaign(Session,Seed,true);
		if (!TestTrue(TEXT("The four tower batteries start with four scribes each"),
			Start.Cities[5].Family==4 && Start.Guard(5)==16 && Start.Works[5].Garrison.Groups()==4)) return false;
		FCampaignRoute Intro{Start};
		if (!TestTrue(TEXT("Start with the normal camp and first defense"),Intro.Expedition())) continue;
		for (int Order=0;Order<3;++Order)
		{
			auto W=Start;
			FCampaignRoute Route{W};
			auto& H=W.Leaders[0];
			constexpr int Path[][6]={{1,3,4,2,5,6},{2,5,6,1,3,4},{1,2,5,6,3,4}};
			int BoonDay=0;
			auto MarchOn=[&]()
			{
				for (int City:Path[Order])
				{
					const auto Province=W.Provinces.RegionOf(City);
					const auto* Prize=W.ProvincePrize(City);
					TestTrue(TEXT("Only the final keep previews the union"),
						Prize==(W.Held(Province)==2 ? &Atlas::Domain(Province) : nullptr));
					const bool Taken=Route.Conquer(City);
					if (Taken) TestTrue(TEXT("Award matches the original preview"),
						W.ProvincePrize(City)==Prize && !!(W.UnionMask() & (1<<int(Province)))==!!Prize);
					UE_LOG(LogTemp,Display,TEXT("CITY-CROWN seed %d order %d city %d day %d taken %d troops %d garrison %d mask %d"),
						Seed,Order,City,W.Round,Taken,H.Total(),W.Guard(City),W.UnionMask());
					if (!Taken || !Route.Visit(City) || !W.Learn(City,0)) return false;
					if (!BoonDay && W.UnionMask())
					{
						TestTrue(TEXT("The first union belongs to the region completed first"),
							W.UnionMask()==(Order==0 ? March : Crown) && W.Owned()==(Order==2 ? 5 : 4));
						BoonDay=W.Round;
					}
					const int Tier=W.Cities[City].Population, Dest=H.Army.FindSlot(City,Tier);
					const int Count=FMath::Min(H.Capacity()-H.Total(),W.MaxOrder(City));
					if (Dest>=0 && Count>0 && !Route.Enlist(City,Count,Dest)) return false;
					if (H.Total()>H.Capacity()) return false;
				}
				while (W.Ending==ERealmEnding::None) if (!Route.Rest()) return false;
				return W.Ending==ERealmEnding::Victory && W.Owned()==7 && W.FinalWave;
			};
			const bool Won=MarchOn();
			UE_LOG(LogTemp,Display,TEXT("CITY-UNION seed %d order %d day %d first %d battles %d gold %d troops %d cities %d victory %d bonuses %d"),
				Seed,Order,W.Round,BoonDay,Intro.Battles+Route.Battles,W.Wealth,H.Total(),W.Owned(),Won,W.Defense.Battle.Monsters.Triggered);
			UE_LOG(LogTemp,Display,TEXT("CITY-THRONE seed %d order %d survivors %d noUnion %d plain %d noRecruits %d"),
				Seed,Order,W.Defense.Survivors(true),Route.WithoutUnion,Route.WithoutSkill,Route.Without);
			TestTrue(*FString::Printf(TEXT("Seed %d order %d unites all seven keeps before winning the final defense"),Seed,Order),
				Won && BoonDay>0 && W.Defense.Battle.Monsters.Boons==(March|Crown) &&
				Route.WithoutUnion>=0 && Route.WithoutSkill>=0 && Route.Without>=0);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmCampaignTest,"EntireWorld.Map.FrontierCampaign",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmCampaignTest::RunTest(const FString& Parameters)
{
	FSession Session;
	if (!TestTrue(TEXT("Generated campaign board"),StartCampaign(Session))) return false;
	// Compare two orders to the same gate after scouting. Each leg consumes actual movement.
	if (!Session.Restart(11)) return false;
	{
		using O=FRealmObject;
		FRealm Start(Session.View().Towns(),Session.View().Camps(),ERealmStart::NewGame,11);
		TestTrue(TEXT("No union prize on either opening attack"),!Start.ProvincePrize(1) && !Start.ProvincePrize(0));
		if (!Start.Visit(0,0)) return false;
		Start.Tick(4);
		if (Start.Interact({O::Town(0),O::Actor(0)},ERealmIntent::MoveStack,23,0,0)!=ERealmEffect::Done) return false;
		TestFalse(TEXT("A forecast does not reveal an unseen route"),Start.EarlierCrossing(0,1).IsSet());
		Start.Territory.Reveal(Start.Cities[1].At,600);
		auto Blind=Start;
		Blind.Territory=FExploration{FRealmGlobe::Scale};
		Blind.Territory.Reveal(Start.Cities[1].At,600);
		TestFalse(TEXT("Knowing only the gate cannot reveal a distant bridge"),Blind.EarlierCrossing(0,1).IsSet());
		for (const auto& Road:Start.Roads)
			for (const auto& P:Road.Points) if (Start.Terrain.Ground(P)==ERealmGround::Bridge) Start.Territory.Reveal(P,250);
		const int Direct=Start.ArrivalDay(0,1);
		const auto Via=Start.EarlierCrossing(0,1);
		if (!TestTrue(TEXT("A bridge on the scouted map saves a day"),Via.IsSet() && Via->Day<Direct)) return false;
		const auto At=Start.Leaders[0].At;
		const double Straight=Start.TravelCost(At,Start.Approach(1,At));
		const double Detour=Start.TravelCost(At,Via->At)+Start.TravelCost(Via->At,Start.Approach(1,Via->At));
		UE_LOG(LogTemp,Display,TEXT("CITY-ROUTE seed 11 direct %.3f day %d bridge %.3f day %d"),
			Straight/FCommander::StepDistance,Direct,Detour/FCommander::StepDistance,Via->Day);
		for (bool Crossing:{false,true})
		{
			auto W=Start;
			auto& H=W.Leaders[0];
			bool Reached=!Crossing;
			for (int Day=1;Day<=4;++Day)
			{
				if (!Reached)
				{
					if (W.Interact({O::Actor(0),O::Field(Via->At)},ERealmIntent::Command)!=ERealmEffect::Moving) return false;
					TestFalse(TEXT("A moving hero never shows a stale bridge option"),W.EarlierCrossing(0,1).IsSet());
					W.Tick(4);
					Reached=FRealmGlobe::Distance(H.At,Via->At)<1.;
				}
				if (Reached && H.Movement)
				{
					W.Interact({O::Actor(0),O::Town(1)},ERealmIntent::Siege);
					W.Tick(4);
					if (W.Transition.Active()) W.Tick(3);
					if (W.Phase==ERoundStage::Draft) break;
				}
				W.EndDay(); W.Tick(1);
			}
			TestTrue(TEXT("Arrival prediction agrees with the actual military order"),
				W.Phase==ERoundStage::Draft && W.DayBattle && W.Round==(Crossing ? Via->Day : Direct));
		}
		auto& Leader=Start.Leaders[0];
		Leader.Riding=3;
		Leader.RefreshMovement();
		TestFalse(TEXT("A temporary mount removes the full-day advantage"),Start.EarlierCrossing(0,1).IsSet());
		Leader.StepProgress=125.;
		Leader.Movement=12;
		const int AfterPartial=Start.ArrivalDay(0,1);
		TestTrue(TEXT("A mount expiring at dawn does not add another day's riding points"),AfterPartial==Direct);
		Leader.Movement=0;
		Leader.StepProgress=0;
		TestFalse(TEXT("No movement left today"),Start.EarlierCrossing(0,1).IsSet());
	}
	int ChangedBattle=0, ChangedLosses=0;
	for (int Seed:{310,0,1948,9})
	{
		if (!Session.Restart(Seed)) return false;
		FRealm World=ControlCampaign(Session,Seed,false);
		FCampaignRoute Route{World};
		const bool Opening=Route.Expedition();
		if (!TestTrue(*FString::Printf(TEXT("Seed %d camp contract and first defense"),Seed),Opening)) continue;
		const auto* Camp=World.Sites.FindByPredicate([](const auto& S){return S.Camp() && S.Taken;});
		// The four branches start from the same day, camp, roster and gold.
		for (int First:{1,2})
			for (bool Divide:{false,true})
			{
				auto Branch=World;
				FCampaignRoute Plan{Branch};
				const bool Won=Plan.Finish(First,Divide);
				UE_LOG(LogTemp,Display,TEXT("Realm campaign seed %d camp %s first %d split %d day %d battles %d gold %d troops %d cities %d victory %d"),
					Seed,Camp ? *Camp->Name : TEXT("-"),First,Divide,Branch.Round,Route.Battles+Plan.Battles,Branch.Wealth,
					Branch.Leaders[0].Total(),Branch.Owned(),Won);
				UE_LOG(LogTemp,Display,TEXT("Realm comparison seed %d first %d split %d acquired %d survivors %d without %d plain %d wings %d"),
					Seed,First,Divide,Plan.Acquired,Branch.Defense.Survivors(true),Plan.Without,Plan.WithoutSkill,Plan.Spread);
				if (Won) TestTrue(TEXT("Both controls reached the final encounter with captured troops available"),
					Plan.Acquired>0 && Plan.Without>=0 && Plan.WithoutSkill>=0 && Plan.Spread>=0);
				if (Won && Plan.Without==0) ++ChangedBattle;
				if (Won && Plan.WithoutSkill<Branch.Defense.Survivors(true)) ++ChangedLosses;
				if (First==1 && !Divide)
					TestTrue(*FString::Printf(TEXT("Seed %d moon first with a deep line"),Seed),Won);
				if (First==2 && Divide)
					TestTrue(*FString::Printf(TEXT("Seed %d mountain first with divided rows"),Seed),Won);
				TestTrue(TEXT("All plans obey command and victory conditions"),Branch.Leaders[0].Total()<=Branch.Leaders[0].Capacity() &&
					(!Won || (Branch.Owned()==3 && Branch.FinalWave)));
			}
	}
	TestTrue(TEXT("At least one final defense turns on the captured troops"),ChangedBattle>0);
	TestTrue(TEXT("Their special attacks also save lives with equal headcounts"),ChangedLosses>0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmWholeWorldTest,"EntireWorld.Map.FrontierWholeWorld",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmWholeWorldTest::RunTest(const FString& Parameters)
{
	FSession Session;
	if (!TestTrue(TEXT("Open the production campaign"),StartCampaign(Session))) return false;
	FRealm W(Session.View().Towns(),Session.View().Camps(),ERealmStart::NewGame,310);
	FCampaignRoute Route{W};
	auto& H=W.Leaders[0];
	if (!TestTrue(TEXT("One visible home, normal opening and defense"),W.Cities.Num()==WorldCityCount && Route.Expedition())) return false;
	using A=ERealmIntent;
	using O=FRealmObject;
	while (W.Owned()<W.Cities.Num())
	{
		int Next=INDEX_NONE;
		double Best=DBL_MAX;
		// The driver knows where to scout but uses the same march, siege,
		// rotation of veterans and replenishment orders as a human player.
		for (int I=1;I<W.Cities.Num();++I)
		{
			if (W.Cities[I].Friendly) continue;
			const double D=FRealmGlobe::Distance(H.At,W.Cities[I].At);
			if (D<Best) { Best=D; Next=I; }
		}
		const int Before=W.Owned();
		const bool Captured=Route.Conquer(Next);
		UE_LOG(LogTemp,Display,TEXT("WORLD keep %d family %d day %d troops %d held %d capture %d"),
			Next,W.Cities[Next].Family,W.Round,H.Total(),W.Owned(),Captured);
		if (!TestTrue(TEXT("Take one more city across the same map"),Captured && W.Owned()==Before+1 && Route.Visit(Next))) return false;
		const int Tier=W.Cities[Next].Population;
		int Slot=H.Army.FindSlot(Next,Tier);
		if (Slot<0)
		{
			Slot=0;
			for (int I=1;I<FRealmArmy::Size;++I)
				if (H.Army[I].Count<H.Army[Slot].Count) Slot=I;
			const auto& Stack=H.Army[Slot];
			const int Spare=W.Works[Next].Garrison.FindSlot(Stack.City,Stack.Tier,Stack.Company);
			if (!TestTrue(TEXT("Station a depleted squad before recruiting"),
				W.Interact({Route.Hero,O::Town(Next)},A::MoveStack,Stack.Count,Slot,Spare)==ERealmEffect::Done)) return false;
		}
		const int N=FMath::Min(H.Capacity()-H.Total(),W.MaxOrder(Next));
		if (N && !TestTrue(TEXT("Recruit local troops on arrival"),Route.Enlist(Next,N,Slot))) return false;
		if (W.Wealth>=FCityWorks::SpellGold) W.Learn(Next,0);
		TestTrue(TEXT("The army is within command capacity"),H.Total()<=H.Capacity());
		Route.LegStart=W.Round;
	}
	while (W.Ending==ERealmEnding::None)
		if (!TestTrue(TEXT("Hold the map until the final defense"),Route.Rest())) return false;
	UE_LOG(LogTemp,Display,TEXT("WORLD final day %d battles %d territories %d cities %d"),
		W.Round,Route.Battles,FMath::CountBits64(uint64(W.UnionMask())),W.Owned());
	return TestTrue(TEXT("Every province and the final defense on a single board"),
		W.Ending==ERealmEnding::Victory && W.FinalWave && W.Owned()==WorldCityCount &&
		FMath::CountBits64(uint64(W.UnionMask()))==ProvinceCount);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWReclaimRouteTest,"EntireWorld.Map.FrontierReclaimRoute",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWReclaimRouteTest::RunTest(const FString& Parameters)
{
	using O=FRealmObject;
	using A=ERealmIntent;
	using E=ERealmEffect;
	FSession Session;
	if (!TestTrue(TEXT("Generated campaign for the return to Branford"),StartCampaign(Session))) return false;
	FRealm W(Session.View().Towns(),Session.View().Camps(),ERealmStart::NewGame,310);
	FCampaignRoute Out{W};
	if (!TestTrue(TEXT("Take the town guard along and build a barracks at home"),Out.Visit(0) &&
		W.Interact({Out.Home,Out.Hero},A::MoveStack,12,0,0)==E::Done &&
		W.Interact({Out.Home,Out.Hero},A::MoveStack,11,0,1)==E::Done &&
		W.Construct(0,1,0) && W.Construct(0,2,0))) return false;
	for (int I=0;I<4;++I)
	{
		W.Interact({Out.Hero,O::Field(W.Cities[1].At)},A::Command);
		W.Tick(4);
		if (!TestTrue(TEXT("Complete a day's march before the first raid"),Out.Rest())) return false;
	}
	if (!TestTrue(TEXT("Take Moonspring after dispatch"),Out.Conquer(1) && W.Round==5 && W.HeroCount>1)) return false;
	while (W.Round<7) if (!Out.Rest()) return false;
	const int Population=W.Works[0].Residents;
	if (!TestTrue(TEXT("Commander in reserve loses the home city, but not the campaign"),W.Assign(1,0))) return false;
	W.EndDay();
	W.Tick(3);
	if (!W.ConfirmDeployment()) return false;
	W.Tick(61);
	if (!TestTrue(TEXT("Night defeat leaves an army to return with"),W.Defense.CityLost &&
		W.Ending==ERealmEnding::None && W.Guard(0)==6 && W.Works[0].Residents==Population-5 &&
		W.Works[0].Garrison[0].Tier==2 && W.Leaders[0].Total()>0)) return false;
	W.NextWave();
	W.Tick(2);
	const int ReturnDay=W.ArrivalDay(0,0);
	if (!TestTrue(TEXT("Rescue available before the barracks' troops leave"),W.Round==8 && W.RaidCity==0 &&
		ReturnDay>=8 && ReturnDay<12 && W.SiegePlan(0,0).StoodDown.Total()==5)) return false;
	for (bool Wait:{false,true})
	{
		auto M=W;
		FCampaignRoute Home{M};
		if (Wait)
			for (int I=0;I<4;++I) if (!Home.Rest()) return false;
		const int Leaving=M.Column.Count;
		const int Back=M.SiegePlan(0,0).StoodDown.Total();
		if (!TestTrue(TEXT("Real orders, battle and settlement restore the home city"),Home.Conquer(0) &&
			M.Round==ReturnDay+(Wait ? 4 : 0) && M.Guard(0)==Back && Back==(Wait ? 1 : 5) &&
			Leaving==(Wait ? 4 : 0) && M.MaxOrder(0)>0)) return false;
		const int Taken=M.Round;
		while (M.Round<14) if (!Home.Rest()) return false;
		if (!TestTrue(TEXT("The second defense respects the interception"),M.Assign(0,0) &&
			M.Column.Count==Leaving && M.Guard(0)==Back && M.PreviewInvasion().EnemyTotal==8)) return false;
		M.EndDay(); M.Tick(3);
		if (!TestTrue(TEXT("The counterattack reaches the actual second defense"),M.ConfirmDeployment())) return false;
		M.Tick(2.55f);
		M.Interact({Home.Hero,O::Front()},A::Invoke);
		M.Tick(61);
		UE_LOG(LogTemp,Display,TEXT("RECLAIM-ROUTE day=%d stationed=%d marched=%d week2Won=%d week2Survived=%d"),
			Taken,Back,Leaving,M.Defense.Won,M.Defense.Survivors(true));
		TestTrue(TEXT("No missing guards or fabricated soldiers"),M.Phase==ERoundStage::Report &&
			M.Defense.Survivors(true)+M.Defense.Battle.AlliedLosses==M.Defense.Sent() && M.Guard(0)==Back);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmHabitatRouteTest,"EntireWorld.Map.FrontierHabitat",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmHabitatRouteTest::RunTest(const FString& Parameters)
{
	using A=ERealmIntent;
	using E=ERealmEffect;
	using O=FRealmObject;
	FSession Session;
	if (!TestTrue(TEXT("Generated campaign board"),StartCampaign(Session))) return false;
	constexpr auto Beast=ECompany::BriarBoar;
	for (const int Seed:{310,0,1948,9})
	{
		if (!Session.Restart(Seed)) return false;
		FRealm W(Session.View().Towns(),Session.View().Camps(),ERealmStart::NewGame,Seed);
		FCampaignRoute Route{W};
		const int Id=W.Sites.IndexOfByPredicate([&](const auto& S)
		{
			return S.Habitat()==Beast && W.Territory.Known(S.At) && W.EstateRegion(S.At)==0;
		});
		if (!TestTrue(*FString::Printf(TEXT("Seed %d one town, one commander and a visible field"),Seed),
			Id>=0 && W.Owned()==1 && W.HeroCount==1 && !W.OffersUnit(0,Beast))) return false;
		const auto Field=O::Site(Id);
		const FRealmPair Target{Route.Hero,Field};
		const int Guard=W.Guard(0);
		if (!TestTrue(TEXT("Take a partial militia stack from the home garrison"),
			Route.Visit(0) && W.Interact({Route.Home,Route.Hero},A::MoveStack,18,0,0)==E::Done &&
			W.Guard(0)==Guard-18 && W.Interact(Target,A::Command)==E::Moving)) return false;
		W.Tick(4);
		if (!TestTrue(TEXT("Reach the field, defeat its guards and return to the map"),
			W.Interact(Target,A::Engage)==E::Done && Route.Fight() && !W.Sites[Id].Guards)) return false;
		const int Residents=W.Works[0].Residents;
		if (!TestTrue(TEXT("Migration unlocks local recruitment, victory alone cannot"),
			!W.OffersUnit(0,Beast) && W.Interact({Field,Route.Home},A::Settle)==E::Done &&
			W.Works[0].Residents==Residents-W.Sites[Id].Settlers && W.WeeklyStock(0,Beast)==3)) return false;
		if (!TestTrue(TEXT("Return within normal first-day movement"),Route.Visit(0) && W.Round==1)) return false;
		const int Gold=W.Wealth;
		if (!TestTrue(TEXT("Recruit the weekly allotment into the second slot"),
			Route.Enlist(0,3,1,Beast) && W.Wealth==Gold-3*W.UnitCost(Beast) &&
			!W.MaxOrder(0,-1,Beast) && W.Leaders[0].Army[1].Company==Beast && W.Guard(0)==Guard-18)) return false;
		const int Before=W.Leaders[0].Total();
		for (int Day=1;Day<7;++Day)
			if (!TestTrue(TEXT("Do not replenish the local supply before the next week"),
				Route.Rest() && W.Round==Day+1 && !W.WeeklyStock(0,Beast))) return false;
		// The garrison can fill an empty rank only if the commander is at the threatened town.
		const int Reserve=W.Guard(0);
		for (const bool Stay:{true,false})
		{
			auto Night=W;
			FCampaignRoute Defense{Night};
			if (!Stay)
			{
				if (!TestTrue(TEXT("Scout beyond town on day seven"),
					Night.Interact({Route.Hero,O::Field(Night.Sites[Id].At)},A::Command)==E::Moving)) return false;
				Night.Tick(4);
				if (!TestTrue(TEXT("Departed before nightfall"),Night.Visitor(0,0)<0)) return false;
			}
			Night.EndDay(); Night.Tick(3);
			const auto& Battle=Night.Defense.Battle;
			const int Sent=Night.Defense.Sent();
			if (!TestTrue(TEXT("Three beasts stay with their commander. Only local defense brings the reserve"),
				Night.Phase==ERoundStage::Draft && Battle.SlotCompany[1]==Beast && Battle.SlotSize[1]==3 &&
				!Night.Defense.TownSlots[1] && Sent==Before+(Stay ? Reserve : 0) &&
				(Stay ? Night.Defense.TownSlots[2]==1 && Battle.SlotSize[2]==Reserve : !Battle.SlotSize[2]))) return false;
			if (!TestTrue(TEXT("Win the first defense and refresh the habitat on day eight"),
				Defense.Fight() && Route.Battles+Defense.Battles==2 && Night.Round==8 && Night.WeeklyStock(0,Beast)==3)) return false;
			const int Returned=Night.Leaders[0].Total(), Remaining=Night.Guard(0);
			TestTrue(TEXT("Returning the borrowed stack never duplicates troops"),
				Returned+Remaining+Defense.Lost==Before+Reserve &&
				Returned<=Before && (Stay ? Remaining<=Reserve : Remaining==Reserve));
			UE_LOG(LogTemp,Display,TEXT("Realm habitat route seed %d home %d spent %d field losses %d defenders %d returned %d garrison %d next stock %d"),
				Seed,Stay,3*W.UnitCost(Beast),21-Before,Sent,Returned,Remaining,Night.WeeklyStock(0,Beast));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWCityMarchTest,"EntireWorld.Map.CityMarch",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWCityMarchTest::RunTest(const FString& Parameters)
{
	using A=ERealmIntent;
	using E=ERealmEffect;
	using O=FRealmObject;
	FSession Session;
	if (!TestTrue(TEXT("Open the campaign used by the title screen"),StartCampaign(Session))) return false;
	for (int Seed:{310,9})
	{
		if (!Session.Restart(Seed)) return false;
		FRealm World(Session.View().Towns(),Session.View().Camps(),ERealmStart::NewGame,Seed);
		FCampaignRoute Start{World};
		if (!TestEqual(TEXT("All towns present"),World.Cities.Num(),WorldCityCount)) return false;
		TSet<int> Families;
		TSet<FString> Capitals;
		for (int City=0;City<World.Cities.Num();++City)
		{
			const auto& C=World.Cities[City];
			const auto& Plan=World.Blueprint(City);
			Families.Add(C.Family);
			Capitals.Add(Plan.Buildings[0]);
			const auto& Work=World.Works[City];
			TestTrue(TEXT("The map slot and origin agree on each city's initial buildings"),
				&Plan==&FCityBlueprint::For(World.Provinces.OriginAt(City)) && !Work.Unseen &&
				Work.Inherited==Work.Built && Work.Built==(1<<(2*C.Population-1))-1);
			for (const auto& Path:Plan.Choices)
				TestFalse(TEXT("A guild is never built in another city at the start"),
					World.UsesCraft(City,Path.Craft));
		}
		TestEqual(TEXT("Every city owns its own seat"),Capitals.Num(),WorldCityCount);
		TestEqual(TEXT("All map families represented"),Families.Num(),WorldCityCount);
		const int Farm=World.Sites.IndexOfByPredicate([&World](const auto& S)
		{
			return S.Kind==EEstate::Wheat && World.Territory.Known(S.At) && World.EstateRegion(S.At)==0;
		});
		if (!TestTrue(TEXT("A farm can be reached from home"),World.Sites.IsValidIndex(Farm))) return false;
		const FRealmPair Target{Start.Hero,O::Site(Farm)};
		const int Take=World.Guard(0);
		if (!TestTrue(TEXT("An expedition can leave the castle without a guard"),Start.Visit(0) &&
			World.Interact({Start.Home,Start.Hero},A::MoveStack,Take,0,0)==E::Done && !World.Guard(0) &&
			World.Interact(Target,A::Command)==E::Moving)) return false;
		World.Tick(4);
		if (!TestTrue(TEXT("Liberate a neighbouring estate using the starting army"),
			World.Interact(Target,A::Engage)==E::Done && Start.Fight() && World.Visitor(0,0)<0 &&
			World.Interact({O::Site(Farm),Start.Home},A::Settle)==E::Done)) return false;
		int People[3]={}, Gold[3]={};
		for (int Choice=0;Choice<3;++Choice)
		{
			auto W=World;
			FCampaignRoute Route{W};
			const bool Tower=Choice==0, Muster=Choice==1;
			const auto Use=Tower ? EDevelopment::Watch : EDevelopment::Produce;
			const int Guild=FCityBlueprint::Guild+(Tower ? 1 : 0);
			if (!TestTrue(TEXT("Use the opening treasury for a guild and a crew, without gifts"),
				W.Construct(0,1,0) && W.Construct(0,2,0) && W.Construct(0,Guild,0) &&
				W.Develop(0,Farm,Use) && Route.Rest() && Route.Rest() && W.Round==W.RaidNight)) return false;
			const int Extra=W.RaidPreview().Shortfall();
			if (Muster && !TestTrue(TEXT("Reinforce after seeing the exact cost"),Extra>0 && W.MusterWatch(Extra))) return false;
			if (!TestTrue(TEXT("Day three can be defended with either local investment"),
				Route.Rest() && W.LastOutskirts.Result==(Tower || Muster ? EOutskirtsResult::Protected : EOutskirtsResult::Grain))) return false;
			if (!TestTrue(TEXT("Return to the first siege without teleporting"),Route.Visit(0))) return false;
			for (int Day=4;Day<7;++Day) if (!Route.Rest()) return false;
			People[Choice]=W.Works[0].Residents;
			Gold[Choice]=W.Wealth;
			const int Sent=W.NightFormation(0).Total();
			if (!TestTrue(TEXT("Each opening survives the first siege with the normal commander"),
				W.WaveTonight() && Route.Rest() && W.Round==8 && W.Cities[0].Friendly)) return false;
			UE_LOG(LogTemp,Display,TEXT("CITY-MARCH seed %d watch %d muster %d residents %d gold %d sent %d lost %d held %d"),
				Seed,Tower,Muster,People[Choice],Gold[Choice],Sent,Route.Lost,W.Owned());
		}
		TestTrue(TEXT("The farm pays in people. A paid guard remains an economic decision"),
			People[1]>People[0] && People[2]>People[0] && Gold[2]>Gold[1]);
	}
	return true;
}

#endif
