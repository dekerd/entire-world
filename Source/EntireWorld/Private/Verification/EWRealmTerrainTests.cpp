#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "EW/Frontier/EWFrontierBoard.h"
#include "Engine/GameInstance.h"
#include "EW/Run/EWRunStateSubsystem.h"
#include "EWFrontier.hpp"

using namespace EW::Frontier;

static AEWFrontierBoard* FindTerrainBoard()
{
	auto* Level=UWorld::FindWorldInPackage(LoadPackage(nullptr,TEXT("/Game/Levels/Frontier"),LOAD_None));
	if (!Level) return nullptr;
	AEWFrontierBoard* Board=nullptr;
	for (auto Actor:Level->PersistentLevel->Actors)
		if (auto* Found=Cast<AEWFrontierBoard>(Actor)) Board=Found;
	return Board;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmTerrainTest,"EntireWorld.Map.FrontierTerrain",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmTerrainTest::RunTest(const FString& Parameters)
{
	auto* Board=FindTerrainBoard();
	if (!TestNotNull(TEXT("Generated board"),Board)) return false;
	auto* Run=NewObject<UEWRunStateSubsystem>(NewObject<UGameInstance>());
	FSession Session;
	if (!Session.Start(Run,Board->Places,Board->Sites,310,{},ERules::Legions,ELevelSource::Generated)) return false;
	TSet<int> Directions;
	TSet<int> Sanctuary;
	int Linked=0,Independent=0,Reachable=0,Wild=0,Mines=0,Rock=0,Farms=0,Open=0;
	int West=0, Loops=0, NearMoon=0, BridgeWins=0, ShortDetours=0, LongDetours=0;
	for (int Seed:{310,0,1948,9,1,2,3,4,5,6,7,8,11,12,21,77,96,311,MAX_int32,MIN_int32})
	{
		if (!TestTrue(TEXT("Valid connected layout"),Session.Restart(Seed))) return false;
		const auto& Towns=Session.View().Towns();
		const auto& Camps=Session.View().Camps();
		if (!TestTrue(TEXT("Three starting towns and four landmarks"),Towns.Num()>=3 && Camps.Num()>=4)) return false;
		FRealm World(Towns,Camps,ERealmStart::NewGame,Seed);
		const FVector2D C[]={World.Cities[0].At,World.Cities[1].At,World.Cities[2].At};
		const double Moon=FRealmGlobe::Distance(C[0],C[1]), Stone=FRealmGlobe::Distance(C[0],C[2]);
		const auto Left=FRealmGlobe::Heading(C[0],C[1]), Right=FRealmGlobe::Heading(C[0],C[2]);
		West+=int(Left.X<0 || Right.X<0);
		Directions.Add(int(Left.X<0)*2+int(Right.X<0));
		Loops+=int(FRealmGlobe::Distance(C[1],C[2])<=FMatch::Reach);
		NearMoon+=int(Moon<Stone);
		const auto& Terrain=World.Terrain;
		Sanctuary.Add(World.Sites[2].At==World.Provinces.Landmarks[0] ? 1 : 2);
		const auto Ferry=Terrain.Banks();
		TestEqual(*FString::Printf(TEXT("Paired river banks on seed %d"),Seed),Ferry.Num(),2);
		bool Bridge=false;
		for (const auto& Road:World.Roads)
			for (const auto P:Road.Points)
				Bridge|=Terrain.Ground(P)==ERealmGround::Bridge;
		TestTrue(*FString::Printf(TEXT("Bridge on seed %d"),Seed),Bridge);
		for (const auto& Site:World.Sites)
			TestTrue(*FString::Printf(TEXT("Dry site on %d: %s"),Seed,*Site.Name),Terrain.Dry(Site.At,200));
		const auto& Leader=World.Leaders[0];
		World.Visit(0,0);
		World.Tick(4);
		const auto* Camp=World.Sites.FindByPredicate([](const auto& S){return S.Camp() && S.Guards==6;});
		if (!TestNotNull(TEXT("Starting camp"),Camp)) return false;
		const double Out=FRealmGlobe::Distance(Camp->At,Leader.At);
		TestTrue(TEXT("Starting camp outside town"),Out>850.);
		const auto Contact=FRealmGlobe::Along(Camp->At,Leader.At,490./Out);
		const double Trip=World.TravelCost(Leader.At,Contact)+World.TravelCost(Contact,World.Approach(0,Contact));
		TestTrue(*FString::Printf(TEXT("Opening camp return on seed %d: %.0f"),Seed,Trip),Trip<=Leader.Reach());
		const auto Wheat=World.ExplorePoint(FRealm::Landmarks,Leader.At);
		const double WheatOut=World.TravelCost(Leader.At,Wheat);
		const double WheatBack=World.TravelCost(Wheat,World.Approach(0,Wheat));
		if (Seed==310)
		{
			const auto CampGate=World.Approach(0,Contact);
			const auto After=World.ExplorePoint(FRealm::Landmarks,CampGate);
			const double Second=World.TravelCost(CampGate,After)+World.TravelCost(After,World.Approach(0,After));
			UE_LOG(LogTemp,Display,TEXT("Frontier wheat 310 gate %.0f %.0f field %.0f %.0f out %.2f back %.2f after camp %.2f"),
				Leader.At.X,Leader.At.Y,World.Sites[FRealm::Landmarks].At.X,World.Sites[FRealm::Landmarks].At.Y,
				WheatOut/480.,WheatBack/480.,Second/480.);
			TestTrue(TEXT("First day's wheat sortie"),WheatOut+WheatBack<=Leader.Reach());
			TestTrue(TEXT("Enough movement to visit both the camp and the wheat field"),Trip+Second<=Leader.Reach());
		}
		const double MoonCost=World.TravelCost(Leader.At,World.Approach(1,Leader.At));
		const double StoneCost=World.TravelCost(Leader.At,World.Approach(2,Leader.At));
		UE_LOG(LogTemp,Display,TEXT("Frontier costs %d moon %.1f stone %.1f return %.1f"),Seed,MoonCost,StoneCost,Trip);
		const auto At=World.Leaders[0].At;
		const auto Goal=World.Approach(1,At);
		auto Big=World,Small=World;
		Big.Travel(0,Goal);
		Small.Travel(0,Goal);
		const auto Preview=Terrain.Trace(At,Goal);
		const auto Marker=Preview.AtCost(Leader.Reach());
		Big.Tick(4);
		TestTrue(*FString::Printf(TEXT("Seed %d daily movement marker"),Seed),FRealmGlobe::Distance(Marker,Big.Leaders[0].At)<.05);
		for (int I=0;I<100;++I) Small.Tick(.04f);
		TestTrue(TEXT("Movement and cost survive frame splitting"),Small.Leaders[0].At.Equals(Big.Leaders[0].At,.01) &&
			Small.Leaders[0].Movement==Big.Leaders[0].Movement && Small.Leaders[0].Reach()==0);
		TestTrue(*FString::Printf(TEXT("Seed %d a day-long path is clipped to available effort (%.1f)"),Seed,Big.Leaders[0].Route.Cost()),
			FMath::Abs(Big.Leaders[0].Route.Cost()-Leader.Reach())<.001 &&
			FMath::Abs(Big.Leaders[0].Route.Cost()+Big.Leaders[0].Onward.Cost()-Preview.Cost())<.001 &&
			(Preview.Detour || FMath::Abs(World.TravelCost(At,Big.Leaders[0].At)-Leader.Reach())<30.));
		for (const auto& Road:World.Roads)
		{
			if (Road.A!=0) continue;
			const auto Target=World.Approach(Road.B,At);
			double BridgeCost=DBL_MAX;
			for (const auto P:Road.Points)
				if (Terrain.Ground(P)==ERealmGround::Bridge)
					BridgeCost=FMath::Min(BridgeCost,World.TravelCost(At,P)+World.TravelCost(P,World.Approach(Road.B,P)));
			if (BridgeCost==DBL_MAX) continue;
			const double Direct=World.TravelCost(At,Target);
			BridgeWins+=int(BridgeCost+FCommander::StepDistance*.5<Direct);
			UE_LOG(LogTemp,Display,TEXT("Frontier crossing %d city %d direct %.1f bridge %.1f"),Seed,Road.B,Direct,BridgeCost);
		}
		const int Tower=World.Sites.IndexOfByPredicate([](const auto& S){return S.Belfry();});
		if (!TestTrue(TEXT("A unique tower"),Tower!=INDEX_NONE)) return false;
		const auto Belfry=World.Sites[Tower].At;
		TestTrue(TEXT("Tower is a journey beyond the starting keep"),FRealmGlobe::Distance(C[0],Belfry)>3300.);
		const auto Den=World.Sites[FRealm::Den].At;
		FVector2D Nearest=At;
		double ToRoad=DBL_MAX;
		for (const auto& Road:World.Roads)
			for (const auto P:Road.Points)
			{
				const double Gap=FRealmGlobe::Distance(P,Den);
				if (Gap<ToRoad) { Nearest=P; ToRoad=Gap; }
			}
		FExploration Scouting{FRealmGlobe::Scale};
		Scouting.Reveal(World.ExplorePoint(Tower,At),2200);
		Linked+=int(Scouting.Known(Den));
		Scouting.Reveal(Nearest,2200);
		Independent+=int(FRealmGlobe::Distance(Den,Belfry)>5600.);
		Reachable+=int(Scouting.Known(Den));
		const auto DenGround=Terrain.Ground(Den);
		Wild+=int(DenGround==ERealmGround::Forest || DenGround==ERealmGround::Ridge);
		for (const auto& S:World.Sites)
		{
			const auto G=Terrain.Ground(S.At);
			if (S.Kind==EEstate::GoldMine || S.Kind==EEstate::Iron)
			{
				++Mines;
				Rock+=int(G==ERealmGround::Ridge);
			}
			if (S.Kind==EEstate::Wheat || S.Kind==EEstate::Pasture)
			{
				++Farms;
				Open+=int(G==ERealmGround::Plain || G==ERealmGround::Road);
			}
		}
		const auto Stop=World.ExplorePoint(Tower,At);
		const double Via=World.TravelCost(At,Stop);
		const double Extra=Via+FMath::Min(World.TravelCost(Stop,World.Approach(1,Stop))-MoonCost,
			World.TravelCost(Stop,World.Approach(2,Stop))-StoneCost);
		ShortDetours+=int(Extra<FCommander::StepDistance*2);
		LongDetours+=int(Extra>FCommander::StepDistance*6);
		UE_LOG(LogTemp,Display,TEXT("Frontier tower %d cost %.1f detour %.1f"),Seed,Via,Extra);
		for (int City:{1,2})
		{
			auto Moving=World;
			const int Day=Moving.ArrivalDay(0,City);
			for (int N=0;N<4 && !Moving.AtCity(City,Moving.Leaders[0].At);++N)
			{
				if (N) { Moving.EndDay(); Moving.Tick(2); }
				Moving.Travel(0,Moving.Approach(City,Moving.Leaders[0].At),City);
				Moving.Tick(4);
			}
			TestTrue(*FString::Printf(TEXT("Seed %d city %d direct arrival on day %d"),Seed,City,Day),
				Moving.Round==Day && Moving.AtCity(City,Moving.Leaders[0].At));
			if (Seed==310 && City==1)
			{
				TestTrue(TEXT("Reach Moonwell before dispatch"),Moving.Round<=4);
				const double Home=Moving.TravelCost(Moving.Leaders[0].At,Moving.Approach(0,Moving.Leaders[0].At));
				TestTrue(TEXT("Return by the seventh night after day-five siege"),
					Home<=2*FCommander::DailyMove*FCommander::StepDistance);
			}
		}
		UE_LOG(LogTemp,Display,TEXT("Frontier layout %d moon %.0f stone %.0f outer %.0f"),Seed,Moon,Stone,FRealmGlobe::Distance(C[1],C[2]));
	}
	UE_LOG(LogTemp,Display,TEXT("Frontier sample west %d directions %d loops %d nearer moon %d"),West,Directions.Num(),Loops,NearMoon);
	UE_LOG(LogTemp,Display,TEXT("Frontier strategic choices bridges %d short %d long %d"),BridgeWins,ShortDetours,LongDetours);
	UE_LOG(LogTemp,Display,TEXT("Frontier ecology dens in sight %d linked %d separate %d sheltered %d, ridge mines %d/%d, open farms %d/%d"),
		Reachable,Linked,Independent,Wild,Rock,Mines,Open,Farms);
	TestEqual(TEXT("A wolf den can be found by following a road or exploring the bell tower"),Reachable,20);
	TestTrue(TEXT("Some dens invite a chained expedition, others compete with the tower"),Linked>0 && Independent>0);
	TestTrue(TEXT("More than a third of mines are on a ridge"),Mines && Rock*3>Mines);
	TestTrue(TEXT("Most fields and pastures are open"),Farms && Open*2>Farms);
	TestTrue(TEXT("Most wolf dens have cover"),Wild>10);
	TestTrue(TEXT("Bridges sometimes beat the straight line"),BridgeWins>0);
	TestTrue(TEXT("Both small and costly tower detours"),ShortDetours>0 && LongDetours>0);
	TestEqual(TEXT("Both roads can hold the star sanctuary"),Sanctuary.Num(),2);
	TestEqual(TEXT("Both east, both west and both ways to split the front"),Directions.Num(),4);
	TestTrue(TEXT("Both open and triangular road networks"),Loops>0 && Loops<20);
	TestTrue(TEXT("Neither reward always costs less"),NearMoon>0 && NearMoon<20);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmProvinceTerrainTest,"EntireWorld.Map.FrontierProvinceTerrain",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmProvinceTerrainTest::RunTest(const FString& Parameters)
{
	auto* Board=FindTerrainBoard();
	if (!TestNotNull(TEXT("Frontier board"),Board)) return false;
	auto* Run=NewObject<UEWRunStateSubsystem>(NewObject<UGameInstance>());
	FSession Session;
	if (!Session.Start(Run,Board->Places,Board->Sites,310,{},ERules::Legions,ELevelSource::Generated)) return false;
	TSet<EProvince> Seen;
	int DeepTowers=0, Stretches=0, Crossings=0, Ferries=0, Posts=0, Hunts=0, WithGoal=0, WithChoice=0;
	for (int Seed:{310,0,1948,9,1,2,3,4,5,6,7,8,11,12,21,77,96,311,MAX_int32,MIN_int32})
	{
		if (!TestTrue(TEXT("Generate the next complete world"),Session.Restart(Seed))) return false;
		FRealm World(Session.View().Towns(),Session.View().Camps(),ERealmStart::NewGame,Seed);
		if (!TestEqual(TEXT("One capital and every region"),World.Cities.Num(),WorldCityCount)) return false;
		for (int A=0;A<World.Cities.Num();++A)
			for (int B=0;B<A;++B)
				if (FRealmGlobe::Distance(World.Cities[A].At,World.Cities[B].At)<7399.99)
				{
					AddError(FString::Printf(TEXT("Seed %d cities %d and %d too close"),Seed,A,B));
					return false;
				}
		if (Seed==311)
		{
			const auto Again=Atlas::Generate(Session.View().Towns(),Session.View().Camps(),Seed);
			TestTrue(TEXT("Seed 311 finishes every district and repeats the same layout"),
				Again.Places==World.Provinces.Places && Again.Routes==World.Provinces.Routes &&
				Again.Origins==World.Provinces.Origins && Again.Landmarks==World.Provinces.Landmarks);
		}
		const auto& Terrain=World.Terrain;
		TestEqual(*FString::Printf(TEXT("Ferry available on seed %d"),Seed),Terrain.Banks().Num(),2);
		const auto* Tower=World.Sites.FindByPredicate([](const auto& S){return S.Belfry();});
		if (!TestNotNull(TEXT("A regional tower"),Tower)) return false;
		DeepTowers+=int(World.EstateRegion(Tower->At)>=3);
		int Total[WorldCityCount]{};
		TSet<EEstate> Near[WorldCityCount];
		for (int I=0;I<World.Sites.Num();++I)
		{
			const auto& S=World.Sites[I];
			TestTrue(*FString::Printf(TEXT("Seed %d dry %s"),Seed,*S.Name),Terrain.Dry(S.At,200));
			if (S.Discovery==EDiscovery::Ferry)
			{
				bool Crosses=false;
				for (int K=1;K<10;++K)
					Crosses|=Terrain.Surface(FRealmGlobe::Along(S.At,S.Landing,K*.1)).Water>=0.f;
				TestTrue(*FString::Printf(TEXT("Seed %d ferry's exit is across the river"),Seed),Crosses && Terrain.Dry(S.Landing,200));
				for (const auto& Other:World.Sites)
					if (FRealmGlobe::Distance(S.Landing,Other.At)<999.9)
						AddError(FString::Printf(TEXT("Seed %d ferry exit blocked by %s"),Seed,*Other.Name));
				// How many pre-existing destinations can be visited using just the
				// four steps returned on landing? Exclude later journey rewards.
				int Choices=0;
				double Cheapest=DBL_MAX;
				auto Nearby=S.Landing;
				int NextSite=INDEX_NONE;
				auto Probe=World;
				auto& Hero=Probe.Leaders[0];
				Hero.At=S.At;
				Hero.Movement=0;
				Hero.StepProgress=0.;
				Probe.Territory.Reveal(S.At,900);
				const FRealmPair Pair{FRealmObject::Actor(0),FRealmObject::Site(I)};
				if (!TestTrue(TEXT("Board the ferry with no movement left"),
					Probe.Interact(Pair,ERealmIntent::Command)==ERealmEffect::Moving)) return false;
				Probe.Tick(1);
				if (!TestTrue(TEXT("Cross and reveal the far shore"),
					Probe.Interact(Pair,ERealmIntent::Choose,0)==ERealmEffect::Done &&
					Hero.At.Equals(S.Landing,.01) && Hero.Movement==4 && Probe.Territory.Known(S.Landing))) return false;
				for (int J=0;J<World.Sites.Num();++J)
				{
					const auto& Next=World.Sites[J];
					if (Next.OffersChoice() && Next.Discovery>=EDiscovery::Ferry) continue;
					if (!Probe.Available(J) || !Probe.Territory.Known(Next.At) || FRealmGlobe::Distance(S.Landing,Next.At)>Hero.Sight()) continue;
					const auto Stop=World.ExplorePoint(J,S.Landing);
					const double Price=World.TravelCost(S.Landing,Stop)/FCommander::StepDistance;
					if (Price>4.) continue;
					if (Price<Cheapest) { Cheapest=Price; Nearby=Stop; NextSite=J; }
					++Choices;
				}
				if (Choices)
				{
					const FRealmPair Go{FRealmObject::Actor(0),FRealmObject::Site(NextSite)};
					TestTrue(TEXT("The next visit is selectable"),Probe.Interact(Go,ERealmIntent::Command)==ERealmEffect::Moving);
					Probe.Tick(4.f);
					TestTrue(TEXT("Four steps actually reach the next destination"),FRealmGlobe::Distance(Hero.At,Nearby)<.01);
				}
				WithGoal+=int(Choices>0);
				WithChoice+=int(Choices>=2);
				UE_LOG(LogTemp,Display,TEXT("Frontier landing %d options %d nearest %.2f crossing %.2f"),
					Seed,Choices,Choices ? Cheapest : -1.,World.TravelCost(S.At,S.Landing)/FCommander::StepDistance);
				++Ferries;
			}
			if (S.Discovery==EDiscovery::Post && Terrain.Ground(S.At)==ERealmGround::Road) ++Posts;
			if (S.Discovery==EDiscovery::Hunt && Terrain.Ground(S.At)==ERealmGround::Forest) ++Hunts;
			if (S.Estate())
			{
				const int Id=World.EstateRegion(S.At);
				++Total[Id];
				if (FRealmGlobe::Distance(S.At,World.Cities[Id].At)<=3300.) Near[Id].Add(S.Kind);
			}
			for (int J=0;J<I;++J)
				if (FRealmGlobe::Distance(S.At,World.Sites[J].At)<=850.)
					AddError(FString::Printf(TEXT("Seed %d overlap %s (%d) and %s (%d)"),Seed,*S.Name,I,*World.Sites[J].Name,J));
		}
		TestTrue(*FString::Printf(TEXT("Seed %d has a ferry"),Seed),World.Sites.ContainsByPredicate(
			[](const auto& S){return S.Discovery==EDiscovery::Ferry;}));
		for (int I=0;I<World.Cities.Num();++I)
			TestTrue(*FString::Printf(TEXT("Seed %d city %d estates %d near %d"),Seed,I,Total[I],Near[I].Num()),Total[I]==8 && Near[I].Num()==6);

		int Links[ProvinceCount+1]{};
		TSet<int> All{0};
		for (int Pass=0;Pass<World.Cities.Num();++Pass)
		{
			const int Before=All.Num();
			for (const auto& Link:World.Roads)
			{
				if (All.Contains(Link.A)) All.Add(Link.B);
				else if (All.Contains(Link.B)) All.Add(Link.A);
			}
			if (Before==All.Num()) break;
		}
		TestEqual(TEXT("Every city is connected to the capital"),All.Num(),WorldCityCount);
		for (const auto& Link:World.Roads)
		{
			const int I=Link.A,J=Link.B;
			if (I==0 || World.Provinces.RegionOf(I)!=World.Provinces.RegionOf(J)) continue;
			const auto* Road=&Link;
			++Links[int(World.Provinces.RegionOf(I))];
			if (!TestTrue(TEXT("A road has a playable segment"),Road->Points.Num()>=2 &&
				FRealmGlobe::Distance(Road->Points[0],World.Cities[I].At)<.01 &&
				FRealmGlobe::Distance(Road->Points.Last(),World.Cities[J].At)<.01)) return false;
			const auto Kind=World.Provinces.RegionOf(I);
			Seen.Add(Kind);
			++Stretches;
			bool Signature=false;
			for (int K=1;K<Road->Points.Num();++K)
			{
				const auto P=Road->Points[K];
				if (FRealmGlobe::Distance(P,Road->Points[K-1])>320.)
					AddError(FString::Printf(TEXT("Seed %d discontinuity on road %d to %d"),Seed,I,J));
				if (Kind==EProvince::Ocean)
				{
					Signature|=Terrain.Ground(P)==ERealmGround::Bridge;
					continue;
				}
				if (Signature || K%3) continue;
				const auto D=FRealmGlobe::Heading(P,World.Cities[J].At);
				for (double Side:{-1620.,-900.,0.,900.,1620.})
				{
					const auto S=Terrain.Surface(P+FVector2D(-D.Y,D.X)*Side);
					if (Kind==EProvince::Peaks) Signature|=S.Cover<-.42f && S.Tone>.5f;
					else if (Kind==EProvince::Foundry) Signature|=S.Cover<-.42f && S.Tone<-.5f;
					else if (Kind==EProvince::Night || Kind==EProvince::Grove) Signature|=S.Cover>.42f && S.Tone<-.5f;
					else Signature|=FMath::Abs(S.Cover)<.42f && S.Tone>.15f;
				}
			}
			TestTrue(*FString::Printf(TEXT("Seed %d %s landscape on road %d to %d"),Seed,Atlas::Domain(Kind).Name,I,J),Signature);
			Crossings+=int(Kind==EProvince::Ocean && Signature);
		}
		for (int Id=1;Id<=ProvinceCount;++Id)
			TestTrue(*FString::Printf(TEXT("Seed %d contiguous %s"),Seed,Atlas::Domain(EProvince(Id)).Name),Links[Id]>=KeepsPerProvince-1);
	}
	UE_LOG(LogTemp,Display,TEXT("Frontier provinces %d regional roads %d ocean crossings %d"),Seen.Num(),Stretches,Crossings);
	UE_LOG(LogTemp,Display,TEXT("Frontier crossings %d ferries %d posts %d hunts"),Ferries,Posts,Hunts);
	UE_LOG(LogTemp,Display,TEXT("Frontier onward %d with a destination %d with a choice"),WithGoal,WithChoice);
	TestEqual(TEXT("A ferry across open water on every sampled map"),Ferries,20);
	TestEqual(TEXT("A roadside post on every sampled map"),Posts,20);
	TestEqual(TEXT("A hunt in forest cover on every sampled map"),Hunts,20);
	UE_LOG(LogTemp,Display,TEXT("Frontier deep towers %d"),DeepTowers);
	TestTrue(TEXT("Bell towers can appear both near the first front and inland"),DeepTowers>0 && DeepTowers<20);
	TestEqual(TEXT("All province landscapes sampled"),Seen.Num(),int(EProvince::Count)-1);
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmPassagesTest,"EntireWorld.Map.FrontierPassages",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmPassagesTest::RunTest(const FString& Parameters)
{
	using G=ERealmGround;
	using Geo=FRealmGlobe;
	auto* Board=FindTerrainBoard();
	if (!TestNotNull(TEXT("Passages use the real board"),Board)) return false;
	auto* Run=NewObject<UEWRunStateSubsystem>(NewObject<UGameInstance>());
	FSession Session;
	if (!Session.Start(Run,Board->Places,Board->Sites,310,{},ERules::Legions,ELevelSource::Generated)) return false;
	TSet<G> Checked,Surfaces;
	bool Wrapped=false;
	for (int Seed:{310,11,1948})
	{
		if (!Session.Restart(Seed)) return false;
		FRealm W(Session.View().Towns(),Session.View().Camps(),ERealmStart::NewGame,Seed);
		const auto& T=W.Terrain;
		for (const auto& Road:W.Roads)
			for (auto P:Road.Points) if (!T.Passable(P))
			{
				AddError(FString::Printf(TEXT("Blocked road %d–%d on seed %d"),Road.A,Road.B,Seed));
				return false;
			}
		for (int I=0;I<W.Sites.Num();++I)
		{
			const auto& S=W.Sites[I];
			const int City=W.EstateRegion(S.At);
			const auto From=W.Cities[City].At;
			const auto Entry=W.ExplorePoint(I,From);
			const auto Path=T.Trace(From,Entry);
			if (!TestTrue(*FString::Printf(TEXT("Can reach %s, seed %d"),*S.Name,Seed),
				T.Passable(S.At) && Path.Reachable && Geo::Distance(Entry,Path.End())<.01)) return false;
			if (S.Discovery==EDiscovery::Ferry || S.Wonder==EWonder::Ark)
				TestTrue(TEXT("Both ends of the crossing are safe"),T.Passable(S.Landing) && T.Trace(S.Landing,From).Reachable);
		}
		constexpr double Size=FRealmTerrain::TileSize;
		for (double X=-Geo::Circumference*.5+Size*.5;X<Geo::Circumference*.5;X+=Size*3)
			for (double Y=-Geo::Pole+Size*.5;Y<Geo::Pole;Y+=Size*3)
				Surfaces.Add(T.Ground({X,Y}));
		TestTrue(TEXT("Biomes have walkable scenery"),!T.Undergrowth().IsEmpty());
		for (auto P:T.Undergrowth())
			if (!T.Passable(P) || T.Ground(P)==G::Road || T.Ground(P)==G::Bridge)
			{
				AddError(TEXT("Underbrush obscures a barrier or a road"));
				return false;
			}
		for (auto P:T.Relief())
		{
			const G Kind=T.Ground(P);
			if (Checked.Contains(Kind)) continue;
			if (!TestFalse(TEXT("Relief represents an actual physical obstacle"),T.Passable(P))) return false;
			auto& H=W.Leaders[0];
			const auto Before=H.At;
			const auto Budget=H.Reach();
			const bool Invalid=W.Travel(0,P);
			TestEqual(TEXT("A blocked click never looks free"),W.TravelCost(Before,P),DBL_MAX);
			if (!TestTrue(TEXT("Blocked orders cannot move, consume points or trigger encounters"),
				!Invalid && H.At==Before && H.Reach()==Budget && !H.Remaining && W.EncounterSite<0 && !T.Trace(Before,P).Reachable)) return false;
			for (auto D:{FVector2D(Size,0),FVector2D(0,Size)})
			{
				auto A=P,B=P;
				for (int K=0;K<13 && !T.Passable(A);++K) A=Geo::Canonical(A-D);
				for (int K=0;K<13 && !T.Passable(B);++K) B=Geo::Canonical(B+D);
				if (!T.Passable(A) || !T.Passable(B)) continue;
				const auto Walk=T.Trace(A,B);
				if (!Walk.Detour) continue;
				if (!TestTrue(TEXT("Walk around a barrier to the requested destination"),
					Walk.Reachable && Walk.End().Equals(B,.01) && Walk.Cost()>Geo::Distance(A,B))) return false;
				for (double Cost=0;Cost<Walk.Cost();Cost+=7.)
					if (!T.Passable(Walk.AtCost(Cost))) { AddError(TEXT("Detour slipped through a corner")); return false; }
				const double First=Walk.Cost()*.37;
				auto Part=T.Trace(A,B,First);
				TestTrue(TEXT("The clipped route follows the forecast around bends"),
					Part.End().Equals(Walk.AtCost(First),.01) && FMath::Abs(Part.Cost()-First)<.01);
				auto Order=W;
				auto& Hero=Order.Leaders[0];
				Hero.At=A;
				Hero.Movement=1;
				if (!Order.Travel(0,B)) return false;
				Order.Tick(4);
				TestTrue(TEXT("A new order to the same goal continues the original detour"),
					Hero.At.Equals(Walk.AtCost(FCommander::StepDistance),.02) &&
					FMath::Abs(Order.RouteTo(0,B).Cost()-FMath::Max(0.,Walk.Cost()-FCommander::StepDistance))<.02);
				FRealmRoad Causeway{0,-1,{A,B}};
				Order.Terrain.OpenRoad(Causeway);
				const auto Shorter=Order.Terrain.Trace(A,B);
				TestTrue(TEXT("A newly opened causeway invalidates the old detour"),
					!Shorter.Detour && Shorter.Reachable && Shorter.Cost()<Walk.Cost() &&
					Order.Terrain.Revision()!=T.Revision());
				UE_LOG(LogTemp,Display,TEXT("PASSAGE seed %d terrain %d detour %.2f opened %.2f"),
					Seed,int(Kind),Walk.Cost()/FCommander::StepDistance,Shorter.Cost()/FCommander::StepDistance);
				Checked.Add(Kind);
				break;
			}
		}
		for (int I=-8;I<=8 && !Wrapped;++I)
		{
			const FVector2D A(Geo::Circumference*.5-350,I*650.),B(-A.X,A.Y);
			const auto Path=T.Trace(A,B);
			if (!Path.Reachable) continue;
			Wrapped=Path.Cost()<4000. && Path.End().Equals(B,.01);
		}
	}
	for (G Kind:{G::Cliff,G::Lava,G::Thorns,G::DeepWater})
		TestTrue(*FString::Printf(TEXT("Obstacle %d demonstrated in play"),int(Kind)),Checked.Contains(Kind));
	for (G Kind:{G::Snow,G::Sand,G::Ash,G::Marsh,G::Ridge,G::Forest,G::River})
		TestTrue(*FString::Printf(TEXT("Terrain %d costs movement"),int(Kind)),Surfaces.Contains(Kind) &&
			FRealmTerrain::Passable(Kind) && FRealmTerrain::Resistance(Kind)>1.);
	return TestTrue(TEXT("The edge is not a wall"),Wrapped);
}
#endif
