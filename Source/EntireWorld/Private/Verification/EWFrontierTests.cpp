#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "EW/Frontier/EWFrontierBoard.h"
#include "EWFrontier.hpp"
#include "EW/Run/EWRunStateSubsystem.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWFrontierTest,"EntireWorld.Map.Frontier",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWFrontierTest::RunTest(const FString& Parameters)
{
	using namespace EW::Frontier;
	UPackage* Package = LoadPackage(nullptr,TEXT("/Game/Levels/Frontier"),LOAD_None);
	if (!TestNotNull(TEXT("Frontier asset"),Package)) return false;
	auto* LevelWorld = UWorld::FindWorldInPackage(Package);
	if (!TestNotNull(TEXT("Frontier world"),LevelWorld)) return false;
	TestTrue(TEXT("Mode override"),LevelWorld->GetWorldSettings()->DefaultGameMode == AEWFrontierMode::StaticClass());
	AEWFrontierBoard* Board = nullptr;
	for (auto Actor : LevelWorld->PersistentLevel->Actors)
		if (auto* Found = Cast<AEWFrontierBoard>(Actor)) Board = Found;
	if (!TestNotNull(TEXT("Campaign board"),Board)) return false;
	TSet<int32> FacingCities;
	for (auto Actor : LevelWorld->PersistentLevel->Actors)
	{
		const auto* Scenery = Cast<AStaticMeshActor>(Actor);
		if (!Scenery) continue;
		const UStaticMesh* Mesh = Scenery->GetStaticMeshComponent()->GetStaticMesh();
		if (!Mesh || !Board->CityFacing.Contains(Mesh->GetFName())) continue;
		for (int I=0; I<Board->Places.Num(); ++I)
			if (FVector::Dist2D(Actor->GetActorLocation(),AEWFrontierBoard::Ground(Board->Places[I]))<1.)
				FacingCities.Add(I);
	}
	TestEqual(TEXT("Every city mesh has a facing for the campaign camera"),FacingCities.Num(),Board->Places.Num());
	TestEqual(TEXT("Hero and column meshes"),Board->Figures.Num(),2);
	TestEqual(TEXT("Hero and column animation"),Board->Animations.Num(),3);
	TestEqual(TEXT("HUD portraits"),Board->Portraits.Num(),5);
	auto* Run = NewObject<UEWRunStateSubsystem>(NewObject<UGameInstance>());
	TArray<FString> Writes;
	FSession Session;
	const FMatch& M = Session.View();
	auto Friendlies = [&] { return M.Marches().FilterByPredicate([](const FColumn& G){return G.Friendly;}); };
	auto RouteState = [&] {
		const auto& City = M.Towns()[M.Chosen()];
		return FString::Printf(TEXT("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d"),M.Chosen(),M.Marches().IsEmpty() ? -1 : M.Marches()[0].To,City.Guard,
			M.Marches().Num(),M.Stock(),M.Owned(),int32(M.Phase()),City.Wounds,
			City.Repeat.IsSet() ? City.Repeat->Destination : INDEX_NONE,City.Repeat.IsSet() ? City.Repeat->Count : 0);
	};
	auto Dispatch = [&](const TCHAR* Case, int32 Target, int32 Count) {
		Writes.Reset();
		const FString Before = RouteState();
		const int32 Guard=M.Towns()[M.Chosen()].Guard;
		const bool Applied = Session.Dispatch(Target,Count);
		const FString After = RouteState();
		const FString Expected=Applied ? TEXT("Reserve,SetRoute") :
			Count>Guard ? TEXT("Reserve") : TEXT("Reserve,SetRoute,Restore");
		TestEqual(TEXT("Dispatch uses the expected owners"),FString::Join(Writes,TEXT(",")),Expected);
		if (!Applied) TestEqual(TEXT("Refusal preserves garrison, wounds, orders and phase"),After,Before);
		const bool Reserved=Writes.Contains(TEXT("SetRoute"));
		const bool Restored=Writes.Contains(TEXT("Restore"));
		FString Results=Reserved ? TEXT("+") : TEXT("-");
		if (Reserved) Results+=Applied ? TEXT("+") : TEXT("-");
		if (Restored) Results+=After==Before ? TEXT("+") : TEXT("-");
		UE_LOG(LogTemp,Display,TEXT("EW_SCENARIO %s %s %s %s %s %s"), Case, Applied ? TEXT("Routed") : TEXT("Refused"),
			*FString::Join(Writes,TEXT(",")), *Results, *Before,*After);
		return Applied;
	};
	if (!TestTrue(TEXT("Battlefront starts"),Session.Start(Run,Board->Places,Board->Sites,42,{},ERules::Battlefront))) return false;
	TestTrue(TEXT("Both maps share one ready clock"),M.FrontEnabled() && M.Front().Position==50 && M.Legions());
	Session.Advance(10);
	TestTrue(TEXT("No drift before orders"),M.Front().Position==50);
	Session.Submit(EOrder::Pace,1);
	Session.Advance(5);
	const auto& Front=M.Front();
	TestTrue(TEXT("Only management runs during the opening"),Front.Units.IsEmpty() && M.Managing() && M.Towns()[0].Guard>15);
	Session.Advance(56);
	const auto Header=Session.FrontStatus();
	TestTrue(TEXT("Battlefront pressure reports the current round and draft"),
		Header.stage==int32(ERoundStage::Draft) && Header.round==M.Wave() && Header.position.value()==Front.Position &&
		Header.remaining.value()==M.UntilWave() && Header.speed.value()==M.Speed() && !Header.paused);
	const float ManagedTime=M.Time();
	const int FullGuard=M.Towns()[0].Guard;
	const int SavedGold=M.Stock();
	TestTrue(TEXT("Deadline locks the roster"),Front.Stage==ERoundStage::Draft && Front.Levy[0]==FullGuard && Front.EnemyTotal==10);
	TestFalse(TEXT("No hostile draft"),Session.Submit(EOrder::LevyLess,1));
	TestFalse(TEXT("Cannot exceed the garrison"),Session.Submit(EOrder::LevyMore,0));
	TestTrue(TEXT("Leave a defender"),Session.Submit(EOrder::LevyLess,0));
	Session.Advance(8);
	TestTrue(TEXT("Draft freezes time and only previews withdrawals"),M.Time()==ManagedTime && M.Towns()[0].Guard==FullGuard);
	for (int I=1;I<8;++I) TestTrue(TEXT("Split one town into up to eight stacks"),Session.Submit(EOrder::SplitRank,0));
	TestFalse(TEXT("Cannot occupy a ninth slot"),Session.Submit(EOrder::SplitRank,0));
	for (int I=8;I>3;--I) TestTrue(TEXT("Merge companies before deploying"),Session.Submit(EOrder::MergeRank,0));
	TestTrue(TEXT("Deploy once"),Session.Submit(EOrder::RoundNext) && M.Towns()[0].Guard==1 && Front.Units.Num()==6);
	TestTrue(TEXT("All levied recruits stacked exactly once"),Front.Used()==3 && Front.SlotSize[0]+Front.SlotSize[1]+Front.SlotSize[2]==FullGuard-1);
	TestFalse(TEXT("No regroup in combat"),Session.Submit(EOrder::SplitRank,0));
	TestFalse(TEXT("No duplicate deployment"),Session.Submit(EOrder::RoundNext));
	TestFalse(TEXT("No economy during combat"),Session.Submit(EOrder::Grow));
	auto Split=Front;
	// At the opening distance it takes 3.4s to meet. Compare after the third volley.
	for (int I=0;I<60;++I) Split.Step(.1f);
	Session.Advance(6);
	const auto CombatHeader=Session.FrontStatus();
	TestTrue(TEXT("Pressure follows the live battle"),CombatHeader.stage==int32(ERoundStage::Fight) &&
		CombatHeader.elapsed.value()==Front.FightSeconds && CombatHeader.position.value()==Front.Position);
	TestTrue(TEXT("Identical combat at different frame rates"),Front.Position==Split.Position &&
		Front.Units.Num()==Split.Units.Num() && Front.EnemyLosses==Split.EnemyLosses);
	TestTrue(TEXT("Both ranks exchange real damage"),Front.AlliedLosses>0 && Front.EnemyLosses>0 &&
		Front.Units.ContainsByPredicate([](const auto& U){return U.Friendly() && U.HP<U.Initial*U.Stats.Health;}));
	Session.Submit(EOrder::Pace,0);
	const float HeldTime=Front.FightSeconds;
	Session.Advance(8);
	TestTrue(TEXT("Pause freezes both clocks"),Front.FightSeconds==HeldTime && M.Time()==ManagedTime);
	Session.Submit(EOrder::Pace,1);
	Session.Advance(100);
	TestTrue(TEXT("Victory returns survivors across all stacks"),Front.Stage==ERoundStage::Report && Front.AlliedLosses>0 &&
		M.Towns()[0].Guard==FullGuard-Front.AlliedLosses && M.Stock()==SavedGold && M.Time()==ManagedTime);
	TestTrue(TEXT("New management round"),Session.Submit(EOrder::RoundNext) && M.Managing() && M.Wave()==2 &&
		M.Incoming()==15 && M.UntilWave()>59);
	TestTrue(TEXT("Finish management early"),Session.Submit(EOrder::RoundNext));
	while (Front.Levy[0]>0 && Session.Submit(EOrder::LevyLess,0)) {}
	TestFalse(TEXT("Do not accidentally deploy an empty selection"),Session.Submit(EOrder::RoundNext));
	Session.Submit(EOrder::LevyMore,0);
	Session.Submit(EOrder::RoundNext);
	TestTrue(TEXT("Second wave deploys breakers"),Front.Units.ContainsByPredicate([](const auto& U){ return U.Kind==ERaidKind::Breakers; }));
	Session.Advance(90);
	TestTrue(TEXT("Failed defense ends campaign"),M.Phase()==EPhase::Lost && Front.Position==0);
	TestTrue(TEXT("Restart resets the round"),Session.Restart(42) && Front.Position==50 && M.Phase()==EPhase::Ready &&
		Front.Units.IsEmpty() && Front.AlliedLosses==0 && Front.Strikes.IsEmpty() && M.Wave()==1 && M.Managing());
	FBattlefront Duel;
	Duel.Units.Add({0,1,0,ERaidKind::Unknown,M.Towns()[0].Recruits(),500,1});
	Duel.Units.Add({INDEX_NONE,1,0,ERaidKind::Infantry,{22,3,82,1000},580,1});
	Duel.Step(1);
	TestTrue(TEXT("Simultaneous lethal strikes clear both combatants"),Duel.AlliedLosses==1 && Duel.EnemyLosses==1 && Duel.Units.IsEmpty());
	Duel=FBattlefront{};
	Duel.Units.Add({1,1,0,ERaidKind::Unknown,M.Towns()[1].Recruits(),500,22});
	Duel.Units.Add({INDEX_NONE,1,0,ERaidKind::Infantry,{22,3,82,1000},780,22});
	Duel.Step(.1f);
	TestTrue(TEXT("Ranged unit hits before melee closes"),Duel.Units[0].HP==22 && Duel.Units[1].HP==18 && Duel.Units[1].X<780);
	FBattlefront Stacks;
	Stacks.Units.Add({0,1,0,ERaidKind::Unknown,{10,2,82,1000},500,30,0,3});
	Stacks.Units.Add({INDEX_NONE,1,0,ERaidKind::Infantry,{100,10,82,1000},580,100});
	Stacks.Step(.1f);
	TestTrue(TEXT("Three soldiers attack, one casualty"),Stacks.Units[1].HP==94 && Stacks.Units[0].Count()==2 && Stacks.Fallen[0]==1);
	Stacks.Step(1.f);
	TestTrue(TEXT("Two surviving soldiers deal four damage"),Stacks.Units[1].HP==90 && Stacks.Units[0].Count()==1);
	FBattlefront Approach;
	Approach.Units.Add({0,1,0,ERaidKind::Unknown,{22,3,82,1000},310,22,-260});
	Approach.Units.Add({INDEX_NONE,1,0,ERaidKind::Infantry,{22,3,82,1000},900,22,220});
	Approach.Step(1);
	TestTrue(TEXT("Off-axis targets close the gap across the ground"),Approach.Units[0].Y>-260 && Approach.Units[1].Y<220);
	TestTrue(TEXT("Path past rocks resolves"),Approach.Step(40)!=EPhase::Playing);
	// Procedural maps pass through the same session and restart actions as play.
	if (!TestTrue(TEXT("Seeded campaign"),Session.Start(Run,Board->Places,Board->Sites,310,{},ERules::Legions,ELevelSource::Generated))) return false;
	auto Snapshot=[&] {
		TArray<FVector> Result;
		for (const auto& C : M.Towns()) Result.Emplace(C.At,C.Family);
		for (const auto& S : M.Camps()) Result.Emplace(S.At,S.Resource);
		return Result;
	};
	const auto Original=Snapshot();
	const FRealm Opening(M.Towns(),M.Camps(),ERealmStart::NewGame,310);
	// Measure the actual generated towns, camps and discovery mask, not just
	// distances from an isolated capital on a flat map.
	for (int Seed=0;Seed<128;++Seed)
	{
		if (!TestTrue(TEXT("Estate layout seed"),Session.Restart(Seed))) return false;
		const FRealm World(M.Towns(),M.Camps(),ERealmStart::NewGame,Seed);
		const auto& Wheat=World.Sites[FRealm::Landmarks];
		TestTrue(*FString::Printf(TEXT("Seed %d wheat visible from home"),Seed),
			Wheat.Kind==EEstate::Wheat && World.EstateRegion(Wheat.At)==0 && World.Territory.Known(Wheat.At));
		const auto* Early=World.Sites.FindByPredicate([](const auto& S){ return S.Camp() && S.Guards==6; });
		if (!TestTrue(TEXT("Opening lone camp is in sight"),Early && World.Territory.Known(Early->At))) return false;
		const auto Gate=World.Approach(0,World.Leaders[0].At), Stop=World.Contact(Early->At,Gate);
		TestTrue(*FString::Printf(TEXT("Seed %d first camp round trip"),Seed),
			World.TravelCost(Gate,Stop)+World.TravelCost(Stop,World.Approach(0,Stop))<=World.Leaders[0].Reach());
		TestTrue(*FString::Printf(TEXT("Seed %d safe banks"),Seed),World.Terrain.Banks().Num()==2);
		for (const auto& Town:World.Cities)
		{
			TSet<EEstate> Nearby;
			int Count=0, RegionCount=0;
			for (int I=FRealm::Landmarks;I<World.Sites.Num();++I)
			{
				const auto& Site=World.Sites[I];
				if (!Site.Estate()) continue;
				const int Region=World.EstateRegion(Site.At);
				if (&Town==&World.Cities[Region]) ++RegionCount;
				if (FRealmGlobe::Distance(Site.At,Town.At)>3300) continue;
				TestTrue(TEXT("Nearby estate belongs to nearest castle"),&Town==&World.Cities[Region]);
				Nearby.Add(Site.Kind);
				++Count;
				const auto Delta=FRealmGlobe::Near(Site.At,Town.At.X)-Town.At;
				TestTrue(TEXT("Fits above hero roster and clear of nameplate"),
					Delta.Y>=-2370 && Delta.Y<1400 && (FMath::Abs(Delta.X)>850 || Delta.Y>900 || Delta.Y<-1540));
				if (Town.Friendly) TestTrue(TEXT("Opening fog reveals nearby estates"),World.Territory.Known(Site.At));
			}
			TestEqual(TEXT("Eight estates in each catchment"),RegionCount,8);
			TestTrue(*FString::Printf(TEXT("Seed %d, %s has six distinct nearby estates (%d / %d)"),
				Seed,*Town.Name,Nearby.Num(),Count),Count==6 && Nearby.Num()==6);
		}
		for (int I=FRealm::Landmarks;I<World.Sites.Num();++I)
			for (int J=0;J<I;++J)
				if (FRealmGlobe::Distance(World.Sites[I].At,World.Sites[J].At)<=850)
					return TestTrue(*FString::Printf(TEXT("Seed %d, overlapping sites %d and %d"),Seed,I,J),false);
	}
	for (int Seed : {0,311,1948,MAX_int32,310})
	{
		if (!TestTrue(TEXT("Generate fresh layout"),Session.Restart(Seed))) return false;
		const FRealm World(M.Towns(),M.Camps(),ERealmStart::NewGame,Seed);
		for (int I=FRealm::Landmarks;I<World.Sites.Num();++I)
		{
			const auto& S=World.Sites[I];
			if (Seed==310) TestTrue(TEXT("Estate seed replay"),S.Kind==Opening.Sites[I].Kind && S.At==Opening.Sites[I].At);
			if (I==FRealm::Landmarks) TestTrue(TEXT("First field visible"),World.Territory.Known(S.At) &&
				FMath::Abs(S.At.Y-World.Cities[0].At.Y)<1200);
			if (!S.Estate()) continue;
			TestTrue(TEXT("Every estate begins guarded"),S.Guards>0 && S.Settlers>0 && S.City==INDEX_NONE);
			for (int J=0;J<I;++J) TestTrue(TEXT("Distinct sites"),FRealmGlobe::Distance(World.Sites[J].At,S.At)>850.);
		}
		if (!TestTrue(TEXT("Both opening castles connected"),World.Roads.Num()>=2)) return false;
		for (int I=0;I<World.Roads.Num();++I)
		{
			const auto& Road=World.Roads[I];
			const auto Start=World.Cities[Road.A].At, End=World.Cities[Road.B].At;
			TestTrue(TEXT("Road ends at both castles"),Road.At(0).Equals(Start,.01) && Road.At(1).Equals(End,.01));
			TestTrue(TEXT("Winding route"),FRealmGlobe::Distance(Road.At(.25),FRealmGlobe::Along(Start,End,.25))>100);
			bool Continuous=true;
			for (int J=1;J<Road.Points.Num();++J)
				Continuous&=FRealmGlobe::Distance(Road.Points[J-1],Road.Points[J])<320;
			TestTrue(TEXT("No breaks or long jumps"),Continuous);
			if (I<2)
			{
				const double Offset=FRealmGlobe::Distance(Road.At(.5),World.Provinces.Landmarks[I]);
				TestTrue(TEXT("Road passes within sight of a landmark"),Offset>220 && Offset<850);
				if (Seed==310) TestTrue(TEXT("Deterministic road geometry"),Road.Points==Opening.Roads[I].Points);
			}
		}
		TestTrue(TEXT("Seed replay or changed city and camp layout"),M.SeedValue()==Seed && M.Generated() &&
			(Seed==310 ? Snapshot()==Original : Snapshot()[1]!=Original[1] && Snapshot().Last()!=Original.Last()));
		TestTrue(TEXT("Branford alone, no pre-discovered roads"),M.Owned()==1 && M.Towns()[0].At==Board->Places[0] &&
			M.Links().IsEmpty() && M.BuiltRoads().IsEmpty() && M.Time()==0);
		TSet<int> Reachable{0}, Resources;
		for (int I=0; I<M.Towns().Num(); ++I)
		{
			const auto P=M.Towns()[I].At;
			TestTrue(TEXT("Only capital visible"),M.Map().Known(P)==(I==0));
			for (int J=0; J<I; ++J)
				TestTrue(TEXT("Spacing across seam"),FGlobe::Distance(P,M.Towns()[J].At)>=7400.);
		}
		for (int Pass=0; Pass<M.Towns().Num(); ++Pass)
			for (int I=0; I<M.Towns().Num(); ++I) if (Reachable.Contains(I))
				for (int J=0; J<M.Towns().Num(); ++J)
					if (FGlobe::Distance(M.Towns()[I].At,M.Towns()[J].At)<=FMatch::Reach) Reachable.Add(J);
		TestEqual(TEXT("All towns reachable"),Reachable.Num(),FCity::Families);
		for (int I=0; I<M.Camps().Num(); ++I)
		{
			const auto& Site=M.Camps()[I];
			Resources.Add(Site.Resource);
			TestFalse(TEXT("Camp starts hidden"),M.Map().Known(Site.At));
			for (const auto& C : M.Towns()) TestTrue(TEXT("Camp clear of gates"),FGlobe::Distance(C.At,Site.At)>=3000);
			for (int J=0; J<I; ++J) TestTrue(TEXT("Camp separation"),FGlobe::Distance(Site.At,M.Camps()[J].At)>=1800);
		}
		TestEqual(TEXT("All schools have a resource"),Resources.Num(),4);
		for (int I : {1,2})
		{
			TestTrue(TEXT("Two opening routes"),FGlobe::Distance(M.Towns()[0].At,M.Towns()[I].At)<=FMatch::Reach);
			TestTrue(TEXT("Early encounter off route"),M.Camps()[I-1].Danger==2 &&
				FGlobe::Distance(M.Camps()[I-1].At,FGlobe::Along(M.Towns()[0].At,M.Towns()[I].At,.5))<600);
		}
	}
	auto Colliding=Board->Places;
	Colliding[1]=Colliding[0]+FVector2D(500,0);
	TestFalse(TEXT("Reject crowded prototype"),Session.Start(Run,Colliding,Board->Sites,1,{},ERules::Legions,ELevelSource::Generated));
	TestTrue(TEXT("Rejected map leaves campaign intact"),Snapshot()==Original && M.SeedValue()==310);
	// Play the opening routes on the shipped level, including the western crossing.
	for (int Destination : {1,2,6})
	{
		if (!TestTrue(TEXT("Legion campaign on Frontier"),Session.Start(Run,Board->Places,Board->Sites,94))) return false;
		const FVector2D City = M.Towns()[Destination].At;
		const FVector2D Start = M.Leader().At;
		TestTrue(TEXT("Unseen city at departure"),!M.Map().Known(City));
		TestTrue(TEXT("Scout toward city"),Session.Submit(EOrder::Travel,-1,City));
		for (int I=0; I<100; ++I) Session.Advance(.05f);
		TestFalse(TEXT("Five seconds of exploration before a city"),M.Map().Known(City));
		if (Destination!=6)
			TestTrue(TEXT("A camp is visible off each eastern route"),M.Camps().ContainsByPredicate(
				[&](const FSite& Site){return M.Map().Known(Site.At) && !Site.Taken;}));
		for (int I=0; I<200 && !M.Map().Known(City); ++I) Session.Advance(.05f);
		TestTrue(TEXT("Scouting opens a front before contact"),M.Adjacent(0,Destination) && M.Encounter().Stage==EStage::World);
		UE_LOG(LogTemp,Display,TEXT("Frontier route 0-%d: %.0f from hero, discovered at %.2fs"),Destination,FGlobe::Distance(Start,City),M.Time());
	}
	auto Reset = [&](){ return Session.Start(Run,Board->Places,Board->Sites,94,
		[&](const char* Operation){ Writes.Add(UTF8_TO_TCHAR(Operation)); }, ERules::Roads); };
	if (!TestTrue(TEXT("Connected graph"),Reset())) return false;
	auto Isolated = Board->Places;
	Isolated.Last() = {50000,50000};
	TestFalse(TEXT("Broken graph"),Session.Start(Run,Isolated,Board->Sites,94));
	TestTrue(TEXT("No connection before discovery"),M.Links().IsEmpty() && M.BuiltRoads().IsEmpty());
	TestFalse(TEXT("City outside contract"),Session.Submit(EOrder::Pick,7));
	TestFalse(TEXT("Unrecognized doctrine"),Session.Submit(EOrder::School,4));
	TestFalse(TEXT("Invalid rate"),Session.Submit(EOrder::Pace,3));
	TestEqual(TEXT("Rejected commands preserve ownership"),Session.Status().occupied,1);
	Session.Advance(20);
	TestEqual(TEXT("Ready waits for input"),M.Time(),0.f);
	for (int A=0; A<M.Towns().Num(); ++A)
		for (int B=0; B<A; ++B)
			TestTrue(TEXT("Separated city footprints including the seam"),FGlobe::Distance(M.Towns()[A].At,M.Towns()[B].At)>7400.);
	auto Until = [&](auto Condition, float Timeout)
	{
		for (int N=0; N<FMath::CeilToInt(Timeout*20) && !Condition(); ++N) Session.Advance(.05f);
		return Condition();
	};
	Writes.Reset();
	const auto InitialCity=Session.Garrison();
	const auto InitialWave=Session.Forecast();
	TestTrue(TEXT("CityPanel shows the selected garrison"),InitialCity.city.value()==0 && InitialCity.guard==M.Towns()[0].Guard &&
		InitialCity.moving==0 && InitialCity.halted==0);
	TestTrue(TEXT("WaveForecast hides both cities until intel is available"),InitialWave.total==M.Incoming() &&
		InitialWave.target==INDEX_NONE && InitialWave.origin==INDEX_NONE && InitialWave.troops==0);
	TestEqual(TEXT("Minimap centered on the capital"),Session.HomeLongitude(),M.Towns()[0].At.X);
	TestTrue(TEXT("HUD observation is read-only and does not start time"),Writes.IsEmpty() && M.Phase()==EPhase::Ready);
	TestTrue(TEXT("Only home at start"),M.Owned()==1 && M.Map().Known(M.Towns()[0].At));
	for (int I=1; I<M.Towns().Num(); ++I) TestFalse(TEXT("Unknown enemy cities"),M.Map().Known(M.Towns()[I].At));
	for (const auto& Site : M.Camps()) TestFalse(TEXT("No revealed camps"),M.Map().Known(Site.At));
	TestFalse(TEXT("Fog cannot bypass reach"),Dispatch(TEXT("beyond_reach"),3,8));
	TestFalse(TEXT("Cannot muster beyond reach"),Session.SetRepeat(3,2));
	TestFalse(TEXT("Cannot march to the origin"),Session.Dispatch(0,1));
	const FVector2D HomeHero = M.Leader().At;
	const int Garrison = M.Towns()[0].Guard;
	if (!TestTrue(TEXT("March into unexplored territory"),Dispatch(TEXT("unexplored"),1,8) && M.Marches().Num()==1)) return false;
	TestTrue(TEXT("Orders reveal no city or road"),M.Towns()[0].Guard==Garrison-8 && !M.Map().Known(M.Towns()[1].At) &&
		M.Links().IsEmpty() && M.BuiltRoads().IsEmpty());
	const int Expedition = M.Marches()[0].Id;
	Writes.Reset();
	Session.Advance(.04f);
	TestEqual(TEXT("One slice visits all seven state owners in gameplay order"),FString::Join(Writes,TEXT(",")),
		FString(TEXT("Advance,StepHero,Muster,Reinforce,Move,Resolve,Explore,Connect,Scout")));
	Session.Advance(1.96f);
	TestTrue(TEXT("Halt in fog"),Session.Submit(EOrder::Hold,Expedition));
	TestTrue(TEXT("CityPanel moves all eight soldiers to halted"),Session.Garrison().moving==0 && Session.Garrison().halted==8);
	const auto HaltedAt = M.Location(M.Marches()[0]);
	Session.Advance(2);
	TestTrue(TEXT("Scouts stop revealing ground when halted"),M.Location(M.Marches()[0]).Equals(HaltedAt,1.) &&
		!M.Map().Known(M.Towns()[1].At) && M.Links().IsEmpty());
	TestTrue(TEXT("Resume in fog"),Session.Submit(EOrder::Resume,Expedition));
	TestTrue(TEXT("CityPanel shows resumed soldiers"),Session.Garrison().moving==8 && Session.Garrison().halted==0);
	TestTrue(TEXT("Troops reveal the destination before siege"),Until([&]{return M.Map().Known(M.Towns()[1].At);},8) &&
		M.Leader().At.Equals(HomeHero,1.) && M.Adjacent(0,1) && M.BuiltRoads().IsEmpty() && !M.Towns()[1].Besieged);
	TestTrue(TEXT("Reset for automatic scouting"),Reset());
	TestTrue(TEXT("Repeat across the seam waits for recruits"),Session.SetRepeat(6,16) && M.Marches().IsEmpty());
	Session.Advance(1.1f);
	TestTrue(TEXT("Automatic scouting launches exactly the requested group"),M.Marches().Num()==1 &&
		M.Marches()[0].To==6 && M.Marches()[0].Troops==16 && M.Links().IsEmpty() && !M.Map().Known(M.Towns()[6].At));
	TestTrue(TEXT("The repeat order survives discovery"),Until([&]{return M.Adjacent(0,6);},11) &&
		M.Towns()[0].Repeat.IsSet() && M.Towns()[0].Repeat->Destination==6 && M.BuiltRoads().IsEmpty());
	TestTrue(TEXT("Reset for hero scouting"),Reset());
	TestFalse(TEXT("No token"),Session.Submit(EOrder::School,1));
	TestEqual(TEXT("Atomic payment"),M.Stock(),150);
	const float BaseRate = M.RecruitsPerSecond(0);
	TestTrue(TEXT("Grow"),Session.Submit(EOrder::Grow));
	TestTrue(TEXT("Faster production"),M.RecruitsPerSecond(0)>BaseRate);
	Session.Submit(EOrder::Pace,0);
	Session.Advance(10);
	TestEqual(TEXT("Paused"),M.Time(),0.f);
	Session.Submit(EOrder::Pace,1);
	Session.Submit(EOrder::Travel,-1,M.Towns()[1].At);
	Session.Advance(5);
	TestTrue(TEXT("Hero reveals adjacent city"),M.Map().Known(M.Towns()[1].At));
	TestTrue(TEXT("Scouting creates a front only"),M.Links().Num()==1 && M.Adjacent(0,1) && M.BuiltRoads().IsEmpty());
	TestTrue(TEXT("No troop leaves while scouting"),M.Marches().IsEmpty() && M.Towns()[0].Guard>=15);
	TestFalse(TEXT("Cannot send more than the garrison"),Dispatch(TEXT("insufficient"),1,1000));
	TestFalse(TEXT("Empty group"),Session.Dispatch(1,0));
	const int BeforeMarch = M.Towns()[0].Guard;
	TestTrue(TEXT("Neighbor can receive troops"),Dispatch(TEXT("adjacent"),1,8));
	TestEqual(TEXT("Exact reserve"),M.Towns()[0].Guard,BeforeMarch-8);
	if (!TestTrue(TEXT("One march only"),M.Marches().Num()==1 && M.Marches()[0].Troops==8)) return false;
	Session.Advance(1);
	const int March = M.Marches()[0].Id;
	TestTrue(TEXT("Halt marching column"),Session.Submit(EOrder::Hold,March));
	const auto Position = M.Location(M.Marches()[0]);
	const float BeforeStop = M.Time();
	Session.Advance(2);
	TestTrue(TEXT("Stop holds position while time advances"),M.Time()>BeforeStop &&
		Friendlies().Num()==1 && M.Marches()[0].Halted && M.Location(M.Marches()[0]).Equals(Position,0.01));
	TestTrue(TEXT("Resume marching column"),Session.Submit(EOrder::Resume,March));
	if (!TestTrue(TEXT("First enemy soldier meets the column before siege"),Until([&]{
		return M.Marches().Num()>=2 && M.Marches()[0].Combat==FColumn::ECombat::Field &&
			M.Marches()[1].Combat==FColumn::ECombat::Field && !M.Towns()[1].Besieged;},6))) return false;
	const auto& Lead = M.Marches()[0];
	TestTrue(TEXT("Battle in the open, away from both keeps"),Lead.Progress>.2f && Lead.Progress<.8f &&
		M.Marches()[1].Troops==1 && M.Marches()[1].WaveNumber==0);
	if (!TestTrue(TEXT("Breaking through the patrol reaches the outer wall"),Until([&]{return M.Towns()[1].Besieged;},10))) return false;
	const auto& Siege = M.Towns()[1];
	if (!TestTrue(TEXT("Arrival starts a siege without changing ownership"),Siege.Besieged && !Siege.Friendly &&
		Siege.Guard==5 && Siege.Health==Siege.MaxHealth() && M.BuiltRoads().IsEmpty())) return false;
	const int AssaultHP = M.Marches()[0].Health();
	Session.Advance(1);
	TestTrue(TEXT("Both ranks exchange a first volley"),Siege.Guard==3 && M.Marches()[0].Health()==AssaultHP-20 && Siege.Health==Siege.MaxHealth());
	Until([&]{return Siege.Guard==0;},5);
	TestTrue(TEXT("No instant capture after the last defender"),!Siege.Guard && !Siege.Friendly && Siege.Health==Siege.MaxHealth());
	Until([&]{return Siege.Health<Siege.MaxHealth();},3);
	const int Damaged = Siege.Health;
	TestTrue(TEXT("Occupied only at zero HP"),Damaged>0 && Damaged<Siege.MaxHealth() && !Siege.Friendly && M.BuiltRoads().IsEmpty());
	Session.Submit(EOrder::Pace,0);
	Session.Advance(4);
	TestEqual(TEXT("Pause freezes castle damage"),Siege.Health,Damaged);
	Session.Submit(EOrder::Pace,1);
	Until([&]{return Siege.Friendly;},7);
	TestTrue(TEXT("New garrison repairs half of the captured keep"),Siege.Health==Siege.MaxHealth()/2);
	TestFalse(TEXT("Cannot stop an arrived group"),Session.Submit(EOrder::Hold,March));
	TestTrue(TEXT("In-flight units secure first city"),M.Towns()[1].Friendly && M.Owned()==2);
	TestTrue(TEXT("New production stays home"),M.Towns()[0].Guard>BeforeMarch-8 && M.Marches().IsEmpty());
	TestTrue(TEXT("Only capture lays the road"),M.BuiltRoads().Num()==1 && M.BuiltRoads()[0]==FIntPoint(0,1));
	TestEqual(TEXT("Capturing the assembly point disrupts half the wave"),M.Disrupted(),6);
	TestEqual(TEXT("Survivors regroup without adding occupation pressure"),M.Incoming(),6);
	TestTrue(TEXT("Manual reinforcement"),Session.Dispatch(1,1));
	Session.Submit(EOrder::Travel,-1,M.Camps()[0].At);
	Until([&]{return M.Leader().Fighting==0;},7);
	TestEqual(TEXT("Automatic encounter"),M.Leader().Fighting,0);
	const float Clock = M.UntilWave();
	Session.Advance(1);
	TestTrue(TEXT("World clock continues"),M.UntilWave()<Clock);
	Session.Advance(2);
	const int32 Kind = M.Camps()[0].Resource;
	TestTrue(TEXT("Gear and token"),M.Leader().Gear==1 && M.Stock(Kind)==2);
	TestTrue(TEXT("Choose doctrine"),Session.Submit(EOrder::School,Kind));
	TestTrue(TEXT("Local doctrine"),M.Stock(Kind)==1 && M.Towns()[1].School==-1);
	Session.Submit(EOrder::Travel,-1,M.Towns()[3].At);
	Session.Advance(10);
	// The first wave may reach the hero at the gate before the next expedition.
	Until([&]{return !M.Leader().Busy();},10);
	TestTrue(TEXT("Expedition to the last camp"),Session.Submit(EOrder::Travel,-1,M.Camps().Last().At));
	Until([&]{return M.Leader().Recovery>0;},20);
	TestTrue(TEXT("Discovery persists after retreat"),M.Map().Known(M.Camps().Last().At) && M.Map().Known(M.Towns()[3].At));
	TestTrue(TEXT("Refusal exercises the wounded last defender"),M.Towns()[M.Chosen()].Wounds>0);
	TestFalse(TEXT("No skipping front"),Dispatch(TEXT("disconnected"),3,M.Towns()[M.Chosen()].Guard));
	TestTrue(TEXT("Defeat and return"),M.Leader().Recovery>0 && M.Leader().Retinue==0 && M.Leader().Gear==0);
	const FSite* Lost = M.Camps().FindByPredicate([](const FSite& S){return S.LostGear==1;});
	if (!TestNotNull(TEXT("Recoverable gear"),Lost)) return false;
	Session.Advance(6);
	Session.Submit(EOrder::Travel,-1,Lost->At);
	for (int I=0; I<230 && M.Leader().Gear==0; ++I) Session.Advance(.1f);
	TestTrue(TEXT("Gear returned exactly once"),M.Leader().Gear==1 && Lost->LostGear==0);

	Reset();
	TestTrue(TEXT("Wave window"),M.UntilWave()>=28 && M.UntilWave()<=40);
	Session.Submit(EOrder::Pace,2);
	Session.Advance(1);
	TestTrue(TEXT("Double speed"),FMath::IsNearlyEqual(M.Time(),2.f,.001f));
	Session.Advance(160);
	TestTrue(TEXT("Undefended campaign ends"),M.Phase()==EPhase::Lost);
	TestFalse(TEXT("End prevents orders"),Session.Submit(EOrder::Grow));
	TestTrue(TEXT("Screen restart"),Session.Restart(94));
	TestTrue(TEXT("New campaign"),M.Stock()==150 && M.Owned()==1 && M.Leader().Gear==0 && M.Wave()==1);
	TestFalse(TEXT("Restart clears discoveries"),M.Map().Known(M.Towns()[1].At));
	TestTrue(TEXT("Restart clears roads"),M.BuiltRoads().IsEmpty() && M.Links().IsEmpty());
	Session.Submit(EOrder::Travel,-1,M.Towns()[1].At);
	Session.Advance(5);
	TestTrue(TEXT("Scout reveals the assembly but not the troop class"),M.Assembly(1)==12 &&
		M.MainReport().IsSet() && M.MainReport()->From==1 && M.MainReport()->Kind==ERaidKind::Unknown);
	TestEqual(TEXT("Five seconds of recruits wait in the garrison"),M.Towns()[0].Guard,20);
	TestFalse(TEXT("Empty batch refused"),Session.SetRepeat(1,0));
	TestFalse(TEXT("No repeat beyond reach"),Session.SetRepeat(3,2));
	TestTrue(TEXT("Wait for more than the current garrison"),Session.SetRepeat(1,22) &&
		Session.Status().batch==22 && Session.Status().garrison==20);
	Session.Advance(1.05f);
	TestTrue(TEXT("No premature order"),M.Towns()[0].Guard==21 && Friendlies().IsEmpty());
	Session.Submit(EOrder::Pace,0);
	Session.Advance(5);
	TestTrue(TEXT("Pause freezes repeat orders"),M.Towns()[0].Guard==21 && Friendlies().IsEmpty());
	Session.Submit(EOrder::Pace,1);
	Session.Advance(1);
	TestTrue(TEXT("Entire batch leaves together"),M.Towns()[0].Guard==0 && Friendlies().Num()==1 &&
		Friendlies()[0].To==1 && Friendlies()[0].Troops==22);
	TestTrue(TEXT("Replace with small batches"),Session.SetRepeat(1,3));
	Session.Advance(3);
	TestTrue(TEXT("Surplus stays at home"),M.Towns()[0].Guard==1 && Friendlies().Num()==2 && Friendlies()[1].Troops==3);
	Session.Advance(2);
	TestTrue(TEXT("Same order repeats"),M.Towns()[0].Guard==0 && Friendlies().Num()==3 && Friendlies()[2].Troops==3);
	TestTrue(TEXT("Cancel auto dispatch"),Session.Submit(EOrder::StopRepeat) && !M.Towns()[0].Repeat.IsSet());
	Session.Advance(3);
	TestTrue(TEXT("No dispatch after cancel"),M.Towns()[0].Guard==3 && Friendlies().Num()==3);
	Session.Restart(94);
	TestTrue(TEXT("No early disclosure"),!M.MainReport().IsSet() && M.Assembly(1)==INDEX_NONE);
	TestTrue(TEXT("Build a shared watch"),Session.Submit(EOrder::Watch) && Session.Status().watch && M.Stock()==100);
	TestFalse(TEXT("No double purchase"),Session.Submit(EOrder::Watch));
	Session.Advance(M.UntilWave()-18.f);
	TestTrue(TEXT("Watch warns early without revealing origin"),M.Target()==0 && M.MainReport()->From==INDEX_NONE);
	const auto Warning=Session.Forecast();
	TestTrue(TEXT("Map and countdown share a redacted forecast"),Warning.watch && Warning.target==0 &&
		Warning.origin==INDEX_NONE && Warning.troops==M.MainReport()->Troops);
	Session.Restart(94);
	TestFalse(TEXT("Watch reset"),M.HasWatch());
	Session.Submit(EOrder::Travel,-1,M.Towns()[1].At);
	Session.Advance(5);
	Session.Submit(EOrder::Travel,-1,M.Towns()[2].At);
	Session.Advance(7);
	TestTrue(TEXT("New direction replaces old order"),Session.SetRepeat(1,50) && Session.SetRepeat(2,55) &&
		M.Towns()[0].Repeat->Destination==2 && Session.Status().batch==55 && Session.Submit(EOrder::StopRepeat));
	TestTrue(TEXT("Scouted forces share a fixed budget"),M.Assembly(1)+M.Assembly(2)==12 && M.Incoming()==12);
	const auto Report=M.MainReport();
	if (!TestTrue(TEXT("Scouts locate main front"),Report.IsSet())) return false;
	Session.Submit(EOrder::Travel,-1,M.Towns()[0].At-FVector2D(0,1300));
	Session.Advance(M.UntilWave()+.1f);
	auto Launched = [&](int City) {
		return M.Marches().FilterByPredicate([&](const FColumn& G){return G.WaveNumber==1 &&
			G.From==City && G.To==0 && !G.Friendly && G.Troops==1;}).Num();
	};
	TestTrue(TEXT("All fronts start with a single soldier"),Launched(1)==1 && Launched(2)==1);
	const int Main=Report->From, Other=Main==1 ? 2 : 1;
	Session.Advance(.8f);
	TestTrue(TEXT("Main front reinforced first"),Launched(Main)==2 && Launched(Other)==1);
	Session.Advance(4.3f);
	TestTrue(TEXT("Whole wave arrives in staggered 7 and 5 streams"),Launched(Main)==7 && Launched(Other)==5);
	TestTrue(TEXT("Next wave grows on schedule"),M.Wave()==2 && M.Incoming()==16 && !M.Disrupted());
	Session.Restart(94);
	Session.Submit(EOrder::Travel,-1,M.Towns()[1].At);
	Session.Advance(5);
	TestTrue(TEXT("One commanded assault"),Session.Dispatch(1,8));
	if (!TestTrue(TEXT("Single assault breaks through before first wave"),
		Until([&]{return M.Towns()[1].Friendly;},M.UntilWave()) && M.Wave()==1)) return false;
	const int Survivors = M.Towns()[1].Guard;
	Session.Advance(1.05f);
	TestTrue(TEXT("Both cities keep recruits and the captured base stops sending soldiers"),
		M.Towns()[0].Guard>8 && M.Towns()[1].Guard==Survivors+1 && M.Marches().IsEmpty());
	Session.Restart(94);
	Session.Submit(EOrder::Travel,-1,M.Towns()[2].At);
	Session.Advance(5);
	Session.Submit(EOrder::Travel,-1,M.Towns()[0].At-FVector2D(0,1300));
	const int BeforeRepeat = M.Towns()[0].Guard;
	TestTrue(TEXT("Immediate single batch with surplus"),Session.SetRepeat(2,1) && Friendlies().Num()==1 &&
		M.Towns()[0].Guard==BeforeRepeat-1 && !Session.SetRepeat(2,1));
	if (!TestTrue(TEXT("Soldiers meet before the scheduled invasion"),Until([&]{
		return M.Marches().ContainsByPredicate([](const FColumn& G){return G.Friendly && G.Combat==FColumn::ECombat::Field;});
	},12))) return false;
	const auto* Enemy=M.Marches().FindByPredicate([](const FColumn& G){return !G.Friendly && G.Attacking();});
	if (!TestNotNull(TEXT("Enemy fights on road"),Enemy)) return false;
	TestFalse(TEXT("Cannot stop enemies"),Session.Submit(EOrder::Hold,Enemy->Id));
	const auto Meeting = M.Location(*Enemy);
	const int HP = Enemy->Health(), Id = Enemy->Id;
	TestTrue(TEXT("Engagement is well clear of the gates"),Enemy->Progress>.2f && Enemy->Progress<.8f &&
		M.Wave()==1 && M.UntilWave()>0 && !M.Towns()[2].Besieged && !M.Towns()[0].Besieged);
	Session.Advance(1);
	const auto* Wounded=M.Marches().FindByPredicate([&](const FColumn& G){return G.Id==Id;});
	TestTrue(TEXT("Field combat holds the line and chips health"),Wounded && M.Location(*Wounded).Equals(Meeting,.01) &&
		Wounded->Health()==HP-4);
	TestTrue(TEXT("Reinforcements follow both sides"),Friendlies().Num()>=2 && M.Marches().Num()-Friendlies().Num()>=2);
	Session.Restart(94);
	Session.Submit(EOrder::Travel,-1,M.Towns()[2].At);
	Session.Advance(5);
	TestTrue(TEXT("Countermarch"),Session.Dispatch(2,13));
	Session.Advance(3);
	const int Post = Friendlies()[0].Id;
	TestTrue(TEXT("Stop to intercept"),Session.Submit(EOrder::Hold,Post));
	const auto PostLocation = M.Location(Friendlies()[0]);
	TestTrue(TEXT("Stopped soldiers engage"),Until([&]{return Friendlies().Num()==1 && Friendlies()[0].Attacking();},10));
	Session.Advance(5);
	TestTrue(TEXT("Stopped survivors remain at their post"),Friendlies().Num()==1 && Friendlies()[0].Halted &&
		Friendlies()[0].Health()<130 && M.Location(Friendlies()[0]).Equals(PostLocation,.01));
	Session.Restart(94);
	TestTrue(TEXT("Fortification increases current and maximum health"),Session.Submit(EOrder::Wall) &&
		M.Towns()[0].Health==85 && M.Towns()[0].MaxHealth()==85);
	Session.Submit(EOrder::Travel,-1,M.Towns()[2].At);
	Session.Advance(5);
	Session.Submit(EOrder::Travel,-1,FGlobe::Along(M.Towns()[2].At,M.Towns()[0].At,.5));
	Until([&]{return M.Leader().Duel>=0;},10);
	const auto DuelId = M.Leader().Duel;
	if (!TestTrue(TEXT("Hero intercepts a fresh soldier"),M.Marches().ContainsByPredicate([&](const FColumn& G){
		return G.Id==DuelId && G.Health()==G.MaxHealth() && G.Combat==FColumn::ECombat::Hero;
	}))) return false;
	TestFalse(TEXT("Cannot flee while trading blows"),Session.Submit(EOrder::Travel,-1,M.Towns()[0].At));
	Session.Advance(1);
	TestTrue(TEXT("Hero defeats one soldier and others are still marching"),M.Leader().XP==1 &&
		M.Leader().Duel==INDEX_NONE && !M.Marches().IsEmpty() && !M.Marches().ContainsByPredicate([&](const FColumn& G){return G.Id==DuelId;}));
	// Reinforcements already in contact keep the same fight alive.
	if (!TestTrue(TEXT("Hero holds off the first wave"),Until([&]{
		return M.Marches().ContainsByPredicate([&](const FColumn& G){return G.WaveNumber==1 && G.Id==M.Leader().Duel;});
	},M.UntilWave()+10))) return false;
	const int FirstOpponent = M.Leader().Duel, BeforeDuel = M.Leader().XP;
	Session.Advance(1);
	TestTrue(TEXT("Another attacker keeps the hero engaged and wounded"),M.Leader().Duel>=0 &&
		M.Leader().Duel!=FirstOpponent && M.Leader().Wounds>=4 && M.Leader().XP==BeforeDuel);
	TestTrue(TEXT("Massed attacks defeat the hero and release surviving soldiers"),
		Until([&]{return M.Leader().Recovery>0;},14) && M.Leader().Duel==INDEX_NONE &&
		M.Marches().ContainsByPredicate([](const FColumn& G){return !G.Friendly && G.WaveNumber==1 && G.Troops>0;}));
	Session.Restart(94);
	// The projected map has one physical surface across the date line.
	const double Half = FGlobe::Circumference*.5;
	const FVector2D West(-Half+100,0), East(Half-100,0);
	TestTrue(TEXT("Equator crosses the seam in 200 units"),FMath::IsNearlyEqual(FGlobe::Distance(West,East),200.,.001));
	TestTrue(TEXT("Reverse arc agrees"),FGlobe::Along(West,East,.25).Equals(FGlobe::Along(East,West,.75),.001));
	TestTrue(TEXT("Longitude shrinks at sixty degrees"),FGlobe::Distance({0,Half/3},{200,Half/3})<101.);
	TestTrue(TEXT("Great circle bends poleward"),FGlobe::Along({-1200,1200},{1200,1200},.5).Y>1200);
	TestTrue(TEXT("Full revolutions"),FGlobe::Canonical({East.X+3*FGlobe::Circumference,0}).Equals(East,.001));
	TestTrue(TEXT("Antipodes stay finite"),!FGlobe::Along({0,0},{Half,0},.5).ContainsNaN());
	FExploration Vision;
	Vision.Reveal(West,700);
	TestTrue(TEXT("Fog reveals the far edge only"),Vision.Known(East) && !Vision.Known({0,0}));
	Session.Submit(EOrder::Travel,-1,FVector2D(M.Towns()[6].At.X-FGlobe::Circumference,M.Towns()[6].At.Y));
	Session.Advance(8);
	TestTrue(TEXT("Hero crosses west into east"),M.Leader().At.Equals(M.Towns()[6].At,1) && M.Adjacent(0,6));
	TestFalse(TEXT("No reveal across center"),M.Map().Known(M.Towns()[3].At));
	TestTrue(TEXT("Seam expedition"),Session.Dispatch(6,12));
	Session.Advance(6);
	if (!TestEqual(TEXT("One seam march"),Friendlies().Num(),1)) return false;
	TestTrue(TEXT("Column crossed west, not center"),M.Location(Friendlies()[0]).X>8000);
	TestTrue(TEXT("Defenders intercept across the seam"),Until([&]{
		return M.Marches().ContainsByPredicate([](const FColumn& G){return G.Friendly && G.Combat==FColumn::ECombat::Field;});
	},5));
	TestTrue(TEXT("Siege across seam"),Until([&]{return M.Towns()[6].Besieged && M.Towns()[6].Guard<24;},10) &&
		M.Towns()[6].Guard==22);
	Until([&]{return Friendlies().IsEmpty();},10);
	TestTrue(TEXT("Failed assault leaves the castle intact"),!M.Towns()[6].Friendly && M.Towns()[6].Guard>0 &&
		M.Towns()[6].Health==M.Towns()[6].MaxHealth() && Friendlies().IsEmpty());
	Session.Submit(EOrder::Travel,-1,M.Towns()[0].At);
	Session.Advance(7);
	TestTrue(TEXT("Hero crosses east into west"),M.Leader().At.Equals(M.Towns()[0].At,1));
	Session.Restart(94);
	// A new node attaches to the nearest previously discovered component.
	auto ScoutOrder = [&](int First) {
		Session.Restart(94);
		for (int City : {First,3})
		{
			Session.Submit(EOrder::Travel,-1,M.Towns()[City].At);
			Session.Advance(7);
		}
	};
	ScoutOrder(1);
	TestTrue(TEXT("Northern discovery links through the north"),M.Adjacent(1,3) && !M.Adjacent(2,3));
	ScoutOrder(2);
	TestTrue(TEXT("Southern discovery links through the south"),M.Adjacent(2,3) && !M.Adjacent(1,3));
	Session.Restart(94);
	// Exercise the full capture loop through player commands, including friendly supply lines.
	const int Scout[] = {1,4,6,5,2,3};
	int Waypoint = 0;
	Session.Submit(EOrder::Travel,-1,M.Towns()[Scout[Waypoint]].At);
	for (int I=0; I<360 && M.Phase()!=EPhase::Won && M.Phase()!=EPhase::Lost; ++I)
	{
		if (Waypoint<6 && M.Map().Known(M.Towns()[Scout[Waypoint]].At))
		{
			++Waypoint;
			// Return to guard the capital once the full ring is visible.
			Session.Submit(EOrder::Travel,-1,M.Towns()[Waypoint<6 ? Scout[Waypoint] : 0].At);
		}
		TArray<int32> Next;
		Next.Init(INDEX_NONE,M.Towns().Num());
		TArray<int32> Queue;
		for (int City=0; City<M.Towns().Num(); ++City)
			if (!M.Towns()[City].Friendly && M.Map().Known(M.Towns()[City].At)) Queue.Add(City);
		for (int Q=0; Q<Queue.Num(); ++Q)
			for (int City=0; City<M.Towns().Num(); ++City)
				if (M.Towns()[City].Friendly && Next[City]<0 && M.Adjacent(City,Queue[Q]))
				{
					Next[City]=Queue[Q];
					Queue.Add(City);
				}
		for (int City=0; City<M.Towns().Num(); ++City)
		{
			if (!M.Towns()[City].Friendly) continue;
			Session.Submit(EOrder::Pick,City);
			if (M.Stock()>=M.Price(EOrder::Grow) && M.Towns()[City].Population<5) Session.Submit(EOrder::Grow);
			// The western front can now reach the capital on the first wave.
			int Reserve = 2;
			if (M.Target()==City && M.UntilWave()<15) Reserve = M.Incoming();
			for (const auto& Group : M.Marches())
				if (!Group.Friendly && Group.To==City) Reserve = FMath::Max(Reserve,Group.Troops);
			if (Next[City]>=0 && M.Towns()[City].Guard>Reserve)
				Session.Dispatch(Next[City],M.Towns()[City].Guard-Reserve);
		}
		Session.Advance(1);
	}
	if (M.Phase()!=EPhase::Won)
	{
		AddInfo(FString::Printf(TEXT("Scout waypoint %d, time %.1f, cities %d"),Waypoint,M.Time(),M.Owned()));
		for (int I=0; I<M.Towns().Num(); ++I)
		{
			FString Links;
			for (int J=0; J<M.Towns().Num(); ++J) if (M.Adjacent(I,J)) Links+=FString::FromInt(J);
			AddInfo(FString::Printf(TEXT("City %d guard %d friendly %d known %d links %s"),I,M.Towns()[I].Guard,int(M.Towns()[I].Friendly),int(M.Map().Known(M.Towns()[I].At)),*Links));
		}
	}
	TestTrue(TEXT("All seven cities can be secured"),M.Phase()==EPhase::Won && M.Owned()==7);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWLegionTest,"EntireWorld.Map.FrontierLegions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEWLegionTest::RunTest(const FString& Parameters)
{
	using namespace EW::Frontier;
	const TArray<FVector2D> Towns{{0,0},{3300,0},{-3800,0},{7000,0},{-7000,0},{3300,3000},{0,-3100}};
	const TArray<FVector2D> Sites{{1700,0},{-1900,0},{0,2300},{5400,0}};
	auto* Run=NewObject<UEWRunStateSubsystem>(NewObject<UGameInstance>());
	FSession S;
	const auto& M=S.View();
	const auto& A=M.Encounter();
	if (!TestTrue(TEXT("Default legions"),S.Start(Run,Towns,Sites,42) && M.Legions())) return false;
	TSet<FString> UnitNames;
	for (const auto& City : M.Towns())
	{
		FUnitProfile Previous{};
		for (int T=1;T<=FCity::Tiers;++T)
		{
			const auto& Name=City.Unit(T).Name;
			const auto P=City.Profile(T,-1,1);
			TestTrue(TEXT("Distinct unit identity"),!Name.IsEmpty() && !UnitNames.Contains(Name));
			UnitNames.Add(Name);
			TestTrue(TEXT("Increasing attack and HP, valid reach and interval"),
				P.Health>Previous.Health && P.Attack>Previous.Attack && P.Range>0 && P.IntervalMs>0);
			Previous=P;
		}
	}
	TestEqual(TEXT("Seven cities with five tiers"),UnitNames.Num(),35);
	TestTrue(TEXT("Growth and recruitment"),S.Submit(EOrder::Grow) && S.Exchange({0,0,true},2));
	TestTrue(TEXT("Existing and new tiers stay separate"),M.Leader().Formation.Groups[0].Tier==1 &&
		M.Leader().Formation.Groups[1].Tier==2 && M.Leader().Formation.Total(true)==8 &&
		M.Towns()[0].RecruitName()==TEXT("경비병"));
	S.Submit(EOrder::Travel,-1,Sites[0]);
	S.Advance(5);
	TestTrue(TEXT("Both tiers fight with their own stats"),A.Units.ContainsByPredicate([](const FFighter& U){
		return U.Origin==0 && U.Tier==1 && U.Name==TEXT("민병대") && U.Attack==3 && U.Vitality==22;
	}) && A.Units.ContainsByPredicate([](const FFighter& U){
		return U.Origin==0 && U.Tier==2 && U.Name==TEXT("경비병") && U.Attack==5 && U.Vitality==40;
	}));
	S.Tactical(EOrder::Engage);
	S.Advance(130);
	if (!TestTrue(TEXT("Finish mixed tier encounter"),S.Tactical(EOrder::ContinueWorld) && S.Restart(42))) return false;
	FCity Wall;
	TestTrue(TEXT("No phantom defenders"),Wall.GuardStacks().IsEmpty());
	Wall.Guard=10;
	auto StackCounts=Wall.GuardStacks();
	TestTrue(TEXT("Ten guards form two stacks"),StackCounts.Num()==2 && StackCounts[0]==5 && StackCounts[1]==5);
	Wall.Guard=25;
	StackCounts=Wall.GuardStacks();
	TestTrue(TEXT("Full garrison keeps remainder"),StackCounts.Num()==3 && StackCounts[0]==9 && StackCounts[1]==8 && StackCounts[2]==8);
	const int InitialGold=M.Stock();
	TestFalse(TEXT("Hostile or missing unit"),S.Submit(EOrder::UpgradeUnit,1) || S.Submit(EOrder::UpgradeUnit,-1));
	TestTrue(TEXT("Upgrade type without consuming troops or leadership"),S.Submit(EOrder::UpgradeUnit,0) &&
		M.Stock()==InitialGold-60 && M.Towns()[0].UnitRank==2 && M.Towns()[0].Recruits().Attack==5 &&
		M.Towns()[0].Recruits().Health==28 && M.Towns()[0].Guard==15 && M.Leader().Formation.Total(true)==4);
	TestTrue(TEXT("Insufficient gold preserves training"),!S.Submit(EOrder::UpgradeUnit,0) &&
		M.Stock()==InitialGold-60 && M.Towns()[0].UnitRank==2);
	Run->AddResource(EEWResourceType::Gold,600);
	for (int Rank=3;Rank<=5;++Rank) TestTrue(TEXT("Training rank"),S.Submit(EOrder::UpgradeUnit,0));
	TestTrue(TEXT("Cap is free of side effects"),!S.Submit(EOrder::UpgradeUnit,0) &&
		M.Stock()==InitialGold && M.Towns()[0].UnitRank==5);
	S.Submit(EOrder::Travel,-1,Sites[0]);
	S.Advance(5);
	TestTrue(TEXT("Existing company enters battle upgraded"),A.Active() && A.Units.ContainsByPredicate([](const FFighter& U){
		return U.Ally && !U.Hero && U.Attack==11 && U.Vitality==46;
	}) && !S.Submit(EOrder::UpgradeUnit,0));
	S.Tactical(EOrder::Engage);
	S.Advance(130);
	TestTrue(TEXT("Training resets"),S.Tactical(EOrder::ContinueWorld) && S.Restart(42) && M.Towns()[0].UnitRank==1);
	TestTrue(TEXT("Capital recruit period"),FMath::IsNearlyEqual(S.Garrison().recruitPeriod.value(),4.5,1.e-5));
	S.Submit(EOrder::Pace,1);
	S.Advance(4.4f);
	TestTrue(TEXT("No premature recruit"),M.Towns()[0].Guard==15 && S.Garrison().remaining.value()<.11);
	S.Advance(.1f);
	TestEqual(TEXT("First recruit at 4.5s"),M.Towns()[0].Guard,16);
	S.Advance(22.5f);
	TestEqual(TEXT("Six new recruits before the earliest wave"),M.Towns()[0].Guard,21);
	S.Advance(2.25f);
	const float Credit=M.Towns()[0].RecruitCredit;
	TestTrue(TEXT("Growth preserves partial recruitment"),S.Submit(EOrder::Grow) &&
		FMath::IsNearlyEqual(Credit,.5f,.0001f) && M.Towns()[0].RecruitCredit==Credit &&
		S.Garrison().recruitPeriod.value()<4.5);
	TestTrue(TEXT("Distinct city units"),M.Towns()[0].Recruits().Range<M.Towns()[1].Recruits().Range &&
		M.Towns()[2].Recruits().Health>M.Towns()[1].Recruits().Health &&
		M.Towns()[3].Recruits().IntervalMs<M.Towns()[5].Recruits().IntervalMs);
	S.Restart(42);
	TestFalse(TEXT("No road dispatch"),S.Dispatch(1,1) || S.SetRepeat(1,1));
	TestTrue(TEXT("Enlist"),S.Exchange({0,0,true},12));
	TestFalse(TEXT("Over capacity or guard"),S.Exchange({0,0,true},9) || S.Exchange({0,0,true},4));
	TestTrue(TEXT("Conservation"),M.Leader().Retinue==16 && M.Towns()[0].Guard==3);
	TestTrue(TEXT("Split and merge"),S.Submit(EOrder::Regroup,0) && M.Leader().Formation.Groups[1].Count==8 &&
		S.Submit(EOrder::Regroup,1) && M.Leader().Formation.Groups[0].Count==16);
	TestTrue(TEXT("Return soldiers"),S.Exchange({0,0,true},-2));
	TestTrue(TEXT("One starting hero"),!M.Deputy() && !S.Submit(EOrder::Lead,1) &&
		!S.Exchange({1,0,true},1) && !S.Visit({1,0,true}) && M.Leader().Id==0);
	S.Submit(EOrder::Travel,-1,Sites[0]);
	S.Advance(5);
	if (!TestTrue(TEXT("Camp"),A.Kind==EClash::Camp && A.Stage==EStage::Formation)) return false;
	const auto Now=M.Time(), Wave=M.UntilWave();
	const auto Pos=M.Leader().At;
	const int Gold=M.Stock(), Guard=M.Towns()[0].Guard;
	S.Advance(4);
	TestTrue(TEXT("Formation clock"),A.Elapsed==0 && M.Time()==Now && A.Initial==14);
	const FVector2D Point{148.375,421.75};
	TestFalse(TEXT("No enemy deployment"),S.Tactical(EOrder::Arrange,0,{443,133}));
	TestTrue(TEXT("Saved deployment"),S.Tactical(EOrder::Arrange,0,Point) &&
		S.Tactical(EOrder::Engage) && M.Leader().Formation.Commander==Point);
	TestFalse(TEXT("No world input"),S.Submit(EOrder::Pace,0) || S.Submit(EOrder::Lead,1) ||
		S.Exchange({0,0,true},1) || S.Restart(5) || S.Tactical(EOrder::Arrange,0,{201,401}));
	TestTrue(TEXT("Haste"),S.Tactical(EOrder::Magic,1,Point));
	const int Mana=A.Mana;
	TestFalse(TEXT("Invalid target or cooldown"),S.Tactical(EOrder::Magic,1,Point) || S.Tactical(EOrder::Magic,2,{0,0}));
	TestEqual(TEXT("No double charge"),A.Mana,Mana);
	S.Advance(.3f);
	TestTrue(TEXT("Continuous movement"),(A.Units[0].At-Point).Size()>1 && (A.Units[0].At-Point).Size()<62);
	TestTrue(TEXT("Continuous clock and cooldown"),A.Elapsed>.25 && A.Cooldown[1]<7 && A.Stage==EStage::Live);
	TestTrue(TEXT("Instant and delayed damage"),S.Tactical(EOrder::Magic,0,{460,202}) && S.Tactical(EOrder::Magic,3,{460,202}));
	TestFalse(TEXT("Insufficient mana"),S.Tactical(EOrder::Magic,2,Point));
	S.Advance(130);
	TestTrue(TEXT("Won"),A.Stage==EStage::Result && A.Won);
	S.Advance(10);
	TestTrue(TEXT("Freeze"),M.Time()==Now && M.UntilWave()==Wave && M.Leader().At==Pos &&
		M.Stock()==Gold && M.Towns()[0].Guard==Guard && !M.Camps()[0].Taken);
	const int Alive=A.Survivors(true);
	TestTrue(TEXT("Unique settlement"),S.Tactical(EOrder::ContinueWorld) && !S.Tactical(EOrder::ContinueWorld));
	TestTrue(TEXT("Loot, XP, survivors"),M.Leader().XP==2 && M.Leader().Retinue==Alive &&
		M.Leader().Gear==1 && M.Camps()[0].Taken);
	S.Submit(EOrder::Travel,-1,Towns[1]);
	S.Advance(5);
	if (!TestTrue(TEXT("Siege"),A.Kind==EClash::Siege && S.Tactical(EOrder::Engage))) return false;
	const auto Recruits=M.Towns()[1].Recruits();
	TestTrue(TEXT("City preview matches actual garrison"),A.Units.ContainsByPredicate([&](const FFighter& U){
		return !U.Ally && !U.Tower && U.Name==M.Towns()[1].RecruitName() && U.Attack==Recruits.Attack &&
			U.Vitality==Recruits.Health && U.Range==Recruits.Range && U.Interval==Recruits.AttackSeconds();
	}));
	S.Tactical(EOrder::Magic,3,{460,60});
	S.Advance(130);
	TestTrue(TEXT("Conquest and leadership"),A.Won && S.Tactical(EOrder::ContinueWorld) &&
		M.Towns()[1].Friendly && M.Owned()==2 && M.Leader().Level()==2 && M.Leader().Capacity()>24);
	TestTrue(TEXT("First conquest unlocks a second hero at home"),M.Deputy() && S.Submit(EOrder::Lead,1) &&
		M.Leader().Id==1 && M.Leader().Retinue==0 && S.Submit(EOrder::Pick,0) &&
		S.Exchange({1,0,true},1) && S.Submit(EOrder::Lead,0) && M.Deputy()->Retinue==1);
	const int HomeGuard=M.Towns()[0].Guard;
	const auto Goal=M.Leader().Goal;
	TestTrue(TEXT("Wrong actor, stale allegiance and missing target never redirect an order"),
		!S.Exchange({1,0,true},-1) && !S.Visit({1,0,true}) && !S.Visit({0,1,false}) && !S.Visit({0,99,true}) &&
		M.Leader().Id==0 && M.Deputy()->Retinue==1 && M.Towns()[0].Guard==HomeGuard && M.Leader().Goal==Goal);
	TestTrue(TEXT("A visit targets the specified city without changing the city selection"),
		S.Visit({0,1,true}) && M.Chosen()==0 && M.Leader().Goal.Equals(Towns[1],.01));
	for (bool Intercept : {false,true})
	{
		S.Restart(42);
		TestTrue(TEXT("Restart restores one hero"),!M.Deputy());
		S.Submit(EOrder::Travel,-1,Intercept ? FVector2D(0,-1550) : Towns[0]);
		S.Advance(M.UntilWave()+.1f);
		TestTrue(TEXT("One wave commander"),M.Marches().Num()==1 && M.Marches()[0].Troops==12);
		S.Advance(15);
		if (!TestTrue(TEXT("Wave encounter"),A.Stage==EStage::Formation)) return false;
		TestTrue(TEXT("One leader or garrison only"),Intercept ? A.Kind==EClash::Field && A.Initial==4 :
			A.Kind==EClash::Defense && !A.Commanding() && A.Initial==M.Towns()[0].Guard);
		S.Tactical(EOrder::Engage);
		if (!Intercept) TestFalse(TEXT("Garrison cannot cast"),S.Tactical(EOrder::Magic,0,{460,66}));
		S.Advance(130);
		TestTrue(TEXT("Battle terminates"),A.Stage==EStage::Result);
		const bool Defeat=!A.Won;
		S.Tactical(EOrder::ContinueWorld);
		if (Intercept && Defeat) TestTrue(TEXT("Recovery"),M.Leader().Recovery>0 && !M.Leader().Retinue);
	}
	// Precision at an arbitrary radius boundary, simultaneous damage, and loss of command.
	FEncounter Duel;
	Duel.Stage=EStage::Formation;
	Duel.Mana=90;
	Duel.Units.Add({TEXT("Leader"),true,true,false,-1,{460,430},5,5,1,80,1.f});
	Duel.Units.Add({TEXT("Guard"),true,false,false,0,{610,430},80,20,5,200,1.f});
	Duel.Units.Add({TEXT("Hunter"),false,false,false,0,{460,360},120,20,6,100,1.f});
	Duel.Begin();
	TestTrue(TEXT("Free targeting"),Duel.Spell(0,{344.001,360}) && Duel.Survivors(false)==5);
	TestTrue(TEXT("Stack health loss"),Duel.Units[2].HP==88);
	FEncounter Replay=Duel;
	Duel.Tick(.5f);
	for (int I=0; I<4; ++I) Replay.Tick(.125f);
	TestTrue(TEXT("Deterministic combat"),Duel.Units[2].HP==Replay.Units[2].HP && Duel.Units[2].At==Replay.Units[2].At);
	TestTrue(TEXT("Hero down does not stop soldiers"),!Duel.Commanding() && Duel.Stage==EStage::Live && !Duel.Spell(2,{610,430}));
	TestTrue(TEXT("Simultaneous attacks include the falling hero"),Duel.Units[2].HP==63);
	Duel.Tick(1.f);
	TestTrue(TEXT("Loss of aura"),Duel.Units[2].HP==43);
	FEncounter Impact;
	Impact.Stage=EStage::Formation;
	Impact.Mana=100;
	Impact.Units.Add({TEXT("Hero"),true,true,false,-1,{460,450},50,50,2,160,.9f});
	Impact.Units.Add({TEXT("Runner"),false,false,false,0,{460,110},100,20,2,82,.5f});
	Impact.Begin();
	TestTrue(TEXT("Delayed meteor"),Impact.Spell(3,{460,110}));
	Impact.Tick(1.3f);
	TestTrue(TEXT("Moving units can evade"),Impact.MeteorTime<=0 && Impact.Units[1].HP>5 && Impact.Units[1].At.Y>248);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWFrontierRealmTest,"EntireWorld.Map.FrontierRealm",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWFrontierRealmTest::RunTest(const FString& Parameters)
{
	using namespace EW::Frontier;
	TArray<FCity> Cities;
	Cities.SetNum(3);
	Cities[0].At={0,0};
	Cities[1].At={-8200,1000};
	Cities[2].At={8300,800};
	TArray<FSite> Camps={{{4000,0},0,0},{{1200,900},0,0},{{6300,600},0,0},{{6000,2000},0,0}};
	FRealm M(Cities,Camps);
	using Obj=FRealmObject;
	using Intent=ERealmIntent;
	using Effect=ERealmEffect;
	const auto Home=Obj::Town(0), Leon=Obj::Actor(0), Keep=Obj::Town(2), Deputy=Obj::Actor(1);
	auto Move=[&](Obj Source,int From,Obj Target,int To,int N)
	{
		return M.Interact({Source,Target},Intent::MoveStack,N,From,To)==Effect::Done;
	};
	{
		FRealm Land(Cities,Camps);
		constexpr int Id=FRealm::Landmarks;
		auto& Field=Land.Sites[Id];
		const auto Point=Obj::Site(Id);
		const int Roads=Land.Roads.Num();
		TestTrue(TEXT("First field visible and deterministic"),Field.At==M.Sites[Id].At &&
			Field.Kind==EEstate::Wheat && Land.Territory.Known(Field.At));
		TestTrue(TEXT("A guarded field cannot be settled"),Land.Interact({Point,Home},Intent::Settle)==Effect::None);
		Land.Leaders[0].Army.Put(0,{0,1,23});
		TestTrue(TEXT("Travel to field"),Land.Interact({Leon,Point},Intent::Command)==Effect::Moving);
		Land.Tick(9);
		TestTrue(TEXT("Withdraw does not clear the garrison"),Land.EncounterSite==Id &&
			Land.Interact({Leon,Point},Intent::Withdraw)==Effect::Done && Field.Guards && Land.Explore(0,Id));
		Land.Tick(9);
		const int Movement=Land.Leaders[0].Movement;
		FRealm Loss=Land;
		Loss.Leaders[0].Army[0].Count=1;
		TestTrue(TEXT("Begin encounter with small party"),Loss.Interact({Leon,Point},Intent::Engage)==Effect::Done);
		Loss.Tick(3); Loss.ConfirmDeployment(); Loss.Tick(61); Loss.Tick(1);
		TestTrue(TEXT("Lost skirmish leaves guards, city and weekly defense intact"),Loss.Phase==ERoundStage::Report &&
			!Loss.Engagement().Won && Loss.Sites[Id].Guards>0 && !Loss.Leaders[0].Total() &&
			Loss.Cities[0].Friendly && Loss.Guard(0)==Land.Guard(0) && !Loss.Defense.Sent());
		Loss.ResumeDayBattle(); Loss.Tick(2);
		TestTrue(TEXT("Defeat returns to same turn"),Loss.CanEndTurn() && Loss.Round==1 && Loss.Available(Id));
		TestTrue(TEXT("Engage only starts a transition"),Land.Interact({Leon,Point},Intent::Engage)==Effect::Done &&
			Land.Transition.Site==Id && Field.Guards>0 && !Land.DayBattle);
		Land.Tick(3); Land.Tick(90);
		TestTrue(TEXT("Wait for player deployment"),Land.Phase==ERoundStage::Draft && Land.Engagement().Site==Id &&
			!Land.Engagement().Battle.FightSeconds && Land.PlaceUnit(0,{350,0}) && Land.ConfirmDeployment());
		Land.Tick(.3f);
		TestTrue(TEXT("Party moves in real time and can cast once"),Land.Phase==ERoundStage::Fight &&
			Land.Engagement().Battle.FightSeconds>0 && Land.Engagement().Battle.Units[0].X>350 &&
			Land.Cast(0) && !Land.Cast(0) && Field.Guards>0);
		Land.Tick(61); Land.Tick(1);
		TestTrue(TEXT("Explicit report before return"),Land.Phase==ERoundStage::Report && Land.Engagement().Won &&
			!Land.CanSettle(Id,0) && !Land.Defense.Sent());
		Land.ResumeDayBattle(); Land.Tick(2);
		TestTrue(TEXT("Liberation pays once but gives no production before settlement"),Land.Wealth==168 &&
			Land.Round==1 && Land.Leaders[0].Movement==Movement &&
			!Field.Guards && Field.City==-1 && !Land.Yield(0).Total && !Land.Explore(0,Id));
		Land.Works[0].Residents=104;
		TestTrue(TEXT("Must keep 100 residents"),!Land.CanSettle(Id,0) && !Land.CanSettle(Id,2));
		Land.Works[0].Residents=105;
		TestTrue(TEXT("Settle once and link to the local network"),Land.Interact({Point,Home},Intent::Settle)==Effect::Done &&
			Land.Interact({Point,Home},Intent::Settle)==Effect::None && Land.Works[0].Residents==100 && Land.MaxOrder(0)==0 &&
			Land.Yield(0).Growth==Land.Works[0].Rate()+2 && Land.Roads.Num()==Roads+1 &&
			Land.Roads.Last().A==0 && Land.Roads.Last().Points.Last()==Field.At);
		{
			FRealm Split=Land;
			auto& Remote=Split.Sites[Id+2];
			Remote.Guards=0;
			Split.Territory.Reveal(Remote.At,900);
			Split.Works[0].Residents=300;
			const auto Plot=Obj::Site(Id+2);
			TestTrue(TEXT("Remote liberation cannot annex to capital or hostile castle"),
				Split.EstateRegion(Remote.At)==2 && !Split.CanSettle(Id+2,2) &&
				Split.Interact({Plot,Home},Intent::Settle)==Effect::None &&
				Split.Works[0].Residents==300 && Split.Roads.Num()==Roads+1 && Remote.City==INDEX_NONE);
			Split.Liberate(2);
			Split.Works[2].Residents=150;
			TestTrue(TEXT("Captured castle alone supplies its own estates"),!Split.CanSettle(Id+2,0) &&
				Split.Interact({Plot,Obj::Town(2)},Intent::Settle)==Effect::Done &&
				Remote.City==2 && Split.Yield(2).Total==1 && Split.Yield(0).Total==1);
			Split.Sites[Id].Kind=EEstate::Iron;
			Remote.Kind=EEstate::Forge;
			TestTrue(TEXT("No cross-city synergy"),!Split.Yield(0).Arsenal() && !Split.Yield(2).Arsenal());
		}
		{
			FRealm Fork=M;
			Fork.Works[0].Residents=200;
			const auto Junction=Fork.Roads[0].At(.29);
			auto Link=[&](int I,FVector2D At)
			{
				Fork.Sites[I].At=At;
				Fork.Sites[I].Guards=0;
				Fork.Territory.Reveal(At,900);
				return Fork.Interact({Obj::Site(I),Home},Intent::Settle)==Effect::Done;
			};
			const auto End=Junction+FVector2D(0,1550);
			TestTrue(TEXT("Short spur from a local trunk"),Link(Id,End) &&
				Fork.Roads[0].Points.Contains(Fork.Roads.Last().Points[0]) &&
				FRealmGlobe::Distance(Fork.Roads.Last().Points[0],End)<1650);
			const auto Spur=Fork.Roads.Last();
			TestTrue(TEXT("Second site can fork from first spur"),Link(Id+3,Spur.At(.6)+FVector2D(450,0)) &&
				Spur.Points.Contains(Fork.Roads.Last().Points[0]));
		}
		// Stress stacking independently of the number of plots dealt to one region.
		Land.Works[0].Residents=1000;
		for (int I=Id+1;I<Land.Sites.Num();++I)
		{
			auto& Site=Land.Sites[I];
			if (!Site.Estate()) continue;
			Site.Guards=0;
			Site.At=FVector2D(3400+I*10,500);
			if (!Land.Territory.Known(Site.At)) TestFalse(TEXT("No blind annexation"),Land.CanSettle(I,0));
			Land.Territory.Reveal(Site.At,900);
			TestTrue(TEXT("No estate slot limit"),Land.Interact({Obj::Site(I),Home},Intent::Settle)==Effect::Done);
		}
		const auto Y=Land.Yield(0);
		const auto Knights=Land.UnitStats(0,4,true);
		TestTrue(TEXT("Stacked local sets"),Y.Total==24 && Y.Granary() && Y.Cavalry() && Y.Arsenal() &&
			Y.Growth==(Land.Works[0].Rate()+32)*2 && Y.Gold==Land.Works[0].Income()+10 &&
			Knights.Attack>M.UnitStats(0,4,true).Attack && !Land.Yield(1).Total);
		const int People=Land.Works[0].Residents;
		Land.EndDay(); Land.Tick(2);
		TestTrue(TEXT("Daily settlement income"),Land.Wealth==168+Y.Gold && Land.Works[0].Residents==People+Y.Growth &&
			Land.Tokens[1]==3 && Land.Tokens[0]==3 && Y.Count(EEstate::Shrine)>0 && Y.Count(EEstate::Ruins)>0 &&
			Land.Tokens[2]==Y.Count(EEstate::Shrine) && Land.Tokens[3]==3+Y.Count(EEstate::Ruins));
		Land.Cities[0].Friendly=false;
		TestTrue(TEXT("Enemy inherits estates, former owner loses income and combat bonuses"),!Land.Income() &&
			Land.UnitStats(0,4,false).Attack==Knights.Attack && Land.UnitStats(0,4,true).Attack==M.UnitStats(0,4,true).Attack);
		Land.Liberate(0);
		TestTrue(TEXT("Recapture restores benefits without repaying"),Land.Yield(0).Total==Y.Total && Land.UnitStats(0,4,true).Attack==Knights.Attack);
	}
	auto AcrossSeam=Cities;
	AcrossSeam[0].At={FRealmGlobe::Circumference*.5-2000,500};
	AcrossSeam[1].At={-FRealmGlobe::Circumference*.5+6000,300};
	const FRealm Seam(AcrossSeam,Camps);
	TestTrue(TEXT("Opening road takes the short arc across longitude 180"),FMath::Abs(Seam.Roads[0].At(.5).X)>FRealmGlobe::Circumference*.5-4800);
	const FRealmPair Hire{Home,Deputy};
	TestTrue(TEXT("Only our town can hire an available hero"),M.Interact({Keep,Deputy},Intent::Hire)==Effect::None &&
		M.Interact({Home,Leon},Intent::Hire)==Effect::None && M.Interact({Home,Obj::Actor(88)},Intent::Hire)==Effect::None);
	M.Wealth=FRealm::HireGold-1;
	TestTrue(TEXT("Insufficient gold keeps the candidate"),M.Interact(Hire,Intent::Hire)==Effect::None &&
		M.Wealth==FRealm::HireGold-1 && M.Candidate()==1);
	M.Wealth=2*FRealm::HireGold;
	TestTrue(TEXT("Recruit at town and equip in the same turn"),M.Interact(Hire,Intent::Hire)==Effect::Done &&
		M.HeroCount==2 && M.Visitor(0,1)==1 && M.Leaders[1].Total()==0 && Move(Home,0,Deputy,4,10) && M.Assign(1,0));
	const auto RecruitedAt=M.Leaders[1].At;
	M.Liberate(1);
	TestTrue(TEXT("No second payment or duplicate join on conquest"),M.Interact(Hire,Intent::Hire)==Effect::None &&
		M.Candidate()==INDEX_NONE && M.Wealth==FRealm::HireGold && M.HeroCount==2 &&
		M.Leaders[1].At==RecruitedAt && M.Leaders[1].Army[4].Count==10);
	M=FRealm(Cities,Camps);
	M.Sites[3].At={4000,1000};
	M.Terrain.OpenRoad({0,-4,{Cities[0].At,M.Sites[3].At}});
	TestTrue(TEXT("Only the capital and one hero explore on a new map"),M.Round==1 && M.Owned()==1 &&
		M.HeroCount==1 && !M.Territory.Known(Cities[2].At) && !M.Travel(1,{0,0}) && !M.Assign(1,0));
	M.Leaders[0].At=Cities[0].At;
	TestTrue(TEXT("First tier, locked second spell"),M.Cities[0].Population==1 && M.Learn(0,0) &&
		!M.Learn(0,0,1) && !M.Learn(0,0) && M.Wealth==132);
	TestTrue(TEXT("Take troops before exploring"),Move(Home,0,Leon,6,20) && M.Explore(0,FRealm::Den));
	M.Tick(18);
	TestTrue(TEXT("No loot on arrival or withdrawal"),M.EncounterHero==0 && !M.Leaders[0].Fang &&
		!M.Sites[3].Taken && !M.ResolveEncounter(1,true) && M.ResolveEncounter(0,false) && M.Wolves==6 && M.Explore(0,3));
	M.Tick(1);
	TestTrue(TEXT("Den uses the same deployment"),M.ResolveEncounter(0,true) && M.Transition.Site==FRealm::Den);
	M.Tick(3);
	TestTrue(TEXT("No wolf loot before battle"),M.Phase==ERoundStage::Draft && M.Wolves==6 && !M.Leaders[0].Fang && M.ConfirmDeployment());
	M.Tick(61); M.Tick(1); M.ResumeDayBattle(); M.Tick(2);
	TestTrue(TEXT("Win once with the selected party"),M.Round==1 && M.Phase==ERoundStage::Manage && M.Wolves==0 && M.Sites[3].Taken &&
		M.Leaders[0].Fang && M.Leaders[0].Level==2 && M.Leaders[0].Army[6].Count>0 && M.Tokens[2]==1 &&
		!M.ResolveEncounter(0,true) && !M.Explore(0,3));
	M=FRealm(Cities,Camps);
	M.Started=true;
	M.Territory.Reveal(Cities[1].At,1100);
	TestTrue(TEXT("Town orders cannot capture an enemy by headcount"),!M.Reinforce(0,1,16) &&
		M.Interact({Home,Obj::Town(1)},Intent::Siege,16)==Effect::None && M.Guard(0)==23 && M.Guard(1)==14);
	M.Liberate(1);
	TestTrue(TEXT("Send support to liberated ally"),M.Interact({Home,Obj::Town(1)},Intent::Command)==Effect::Reinforce &&
		M.Interact({Home,Obj::Town(1)},Intent::Reinforce,16)==Effect::Done && !M.MaxOrder(1));
	M.Tick(6);
	TestTrue(TEXT("Expedition follows the road"),M.MarchRoad() && M.MarchPoint().Equals(M.Roads[0].At(.5),.01));
	TestTrue(TEXT("March advances on the world"),M.Owned()==2 && M.Guard(0)==7 && M.Guard(1)==14 && FRealmGlobe::Distance(M.MarchPoint(),Cities[1].At)>3000);
	M.Tick(6);
	TestTrue(TEXT("First liberation recruits a second commander"),M.HeroCount==2 && M.Cities[1].Friendly && M.Owned()==2 && M.Guard(1)==30 && M.Visitor(1,1)==1);
	M=FRealm(Cities,Camps);
	M.Started=true;
	M.Leaders[0].At=Cities[0].At;
	M.Tick(1800);
	TestTrue(TEXT("Built town hall cannot be billed again"),M.BuildBlock(0,0,0)==TEXT("건설했음") && !M.Construct(0,0,0));
	TestTrue(TEXT("Day needs explicit end, no passive income"),M.CanEndTurn() && M.Wealth==162 && M.Round==1 && M.Works[0].Residents==120);
	for (int Day=1;Day<7;++Day)
	{
		const auto Balance=M.Wealth;
		const int Residents=M.Works[0].Residents;
		TestTrue(TEXT("No early wave"),!M.WaveTonight() && M.TurnsToWave()==8-Day && M.Week()==1);
		M.EndDay();
		M.Tick(.12f);
		M.EndDay();
		TestTrue(TEXT("Dawn blocks repeat orders before settlement"),M.Transition.Sunrise && !M.CanEndTurn() &&
			M.Round==Day && M.Wealth==Balance && !M.Recruit(0,1) && !M.Travel(0,{1500,0}));
		M.Tick(.23f);
		const int Paid=M.Wealth;
		M.EndDay();
		M.Tick(1);
		TestTrue(TEXT("Dawn pays exactly once"),Paid==Balance+Residents/10 && M.Wealth==Paid);
		TestTrue(TEXT("Ordinary day goes directly to dawn"),M.Phase==ERoundStage::Manage && M.Round==Day+1 &&
			!M.Transition.Active() && M.Wealth>Balance && M.Works[0].Residents==Residents+3 && M.Defense.Battle.Units.IsEmpty());
	}
	TestTrue(TEXT("First assault falls on day seven"),M.WaveTonight() && M.TurnsToWave()==1);
	M.Leaders[0].At=Cities[1].At;
	M.EndDay();
	TestTrue(TEXT("No change to orders at night"),!M.CanEndTurn() && !Move(Home,0,Leon,0,10) && !M.Recruit(0,1));
	M.Tick(3);
	M.ConfirmDeployment();
	M.Tick(61);
	TestTrue(TEXT("A distant commander without troops cannot defend the last city"),M.Ending==ERealmEnding::Defeat && !M.Owned() &&
		!M.Defense.Won && M.Defense.CityLost && M.Guard(0)==23 && !M.Defense.Sent());
	M=FRealm(Cities,Camps);
	auto& Hero=M.Leaders[0];
	Hero.At={0,0};
	// On a cleared road the full physical distance still equals twelve steps.
	M.Terrain.OpenRoad({0,2,{Hero.At,{9000,0}}});
	M.Round=7;
	TestTrue(TEXT("Orders on a wave day"),M.Construct(0,1,0) && Move(Home,0,Leon,7,23) && M.Travel(0,{9000,0}) && !M.CanEndTurn());
	TestTrue(TEXT("A full day of movement takes three seconds"),FMath::IsNearlyEqual(Hero.Duration,3.f));
	M.Tick(3);
	TestTrue(TEXT("Movement exhausted, farm already finished"),!Hero.Movement && !M.Visit(0,0) && M.Works[0].Has(1) &&
		M.Works[0].Building==INDEX_NONE && !M.Works[0].BuildLeft && M.Round==7 && M.Works[0].Residents==120 &&
		M.Wealth==142 && M.Works[0].Rate()==6 && M.MaxOrder(0)>0 &&
		FMath::IsNearlyEqual(FRealmGlobe::Distance(Hero.At,Cities[0].At),FCommander::StepDistance*FCommander::DailyMove,.05));
	for (int Week=1;Week<=12;++Week)
	{
		FRealm Sample(Cities,Camps);
		Sample.Round=7*Week;
		const auto Wave=Sample.PreviewInvasion();
		Sample.Cities[1].Friendly=true;
		Sample.Cities[2].Population=5;
		Sample.Works[2].Garrison[0]={2,5,120};
		const auto Changed=Sample.PreviewInvasion();
		int Count=0;
		if (!TestEqual(TEXT("Cities never change wave size"),Changed.Units.Num(),Wave.Units.Num())) return false;
		for (int K=0;K<Wave.Units.Num();++K)
		{
			const auto& U=Wave.Units[K];
			const auto& Other=Changed.Units[K];
			const bool Heavy=U.Kind==ERaidKind::Breakers;
			const auto Base=U.Company!=ECompany::Regular ? Sample.CompanyInfo(U.Company).Grades[0] :
				Heavy ? FUnitProfile{32,6,88,1150} : FUnitProfile{22,3,82,1000};
			Count+=U.Initial;
			TestTrue(TEXT("Night troops keep their base stats"),U.EnemyFamily<0 && Other.EnemyFamily<0 &&
				U.Kind==Other.Kind && U.Initial==Other.Initial && U.HP==Other.HP &&
				U.Company==Other.Company && U.Stats.Health==Base.Health && U.Stats.Attack==Base.Attack && U.Stats.Range==Base.Range);
		}
		TestTrue(TEXT("Linear weekly headcount"),Count==6+2*(Week-1) && Count==Wave.EnemyTotal && Wave.Breakers==Count/10);
	}
	// Measure the same starting militia against successive nights without spells or reinforcements.
	FRealm Opening(Cities,Camps);
	Opening.Leaders[0].At=Cities[0].At;
	if (!TestTrue(TEXT("Opening party"),Opening.Interact({Home,Leon},Intent::MoveStack,23,0,0)==Effect::Done)) return false;
	for (int Night=1;Night<=5;++Night)
	{
		for (int Day=1;Day<7;++Day) { Opening.EndDay(); Opening.Tick(1); }
		TestTrue(TEXT("Wave days are seven days apart"),Opening.Round==Night*7 && Opening.WaveTonight());
		Opening.EndDay();
		Opening.Tick(3);
		Opening.ConfirmDeployment();
		Opening.Tick(61);
		const auto& Defense=Opening.Defense;
		UE_LOG(LogTemp,Display,TEXT("Realm opening day %d sent %d vs %d returned %d"),Opening.Round,Defense.Sent(),
			Defense.Battle.EnemyTotal,Defense.Survivors(true));
		if (Night==1) TestTrue(TEXT("Starting militia survives the opening caster raid"),Defense.Won);
		if (Night==2) TestFalse(TEXT("One depleted stack is vulnerable to a second-week stone raid"),Defense.Won);
		if (!Defense.Won) break;
		Opening.NextWave();
		Opening.Tick(2);
	}
	const int GuardBefore=M.Guard(1);
	const auto Preview=M.PreviewInvasion();
	TestTrue(TEXT("Reading the roster is free"),Preview.EnemyTotal==6 && M.PreviewInvasion().Units.Num()==2 && M.Guard(1)==GuardBefore);
	M.EndDay();
	M.Tick(3);
	M.Tick(120);
	const auto& Deployed=M.Defense.Battle;
	TestTrue(TEXT("Deployment waits for explicit confirmation"),M.Phase==ERoundStage::Draft &&
		!Deployed.FightSeconds && !M.Cast(0) && M.Guard(1)==GuardBefore && M.Guard(2)==15 && !M.CanEndTurn());
	if (!TestEqual(TEXT("One party plus previewed invaders"),Deployed.Units.Num(),1+Preview.Units.Num())) return false;
	for (int K=0;K<Preview.Units.Num();++K)
	{
		const auto& Expected=Preview.Units[K];
		const auto& Actual=Deployed.Units[K+1];
		TestTrue(TEXT("Preview matches actual enemy"),!Actual.Friendly() && Expected.Kind==Actual.Kind &&
			Expected.EnemyFamily==Actual.EnemyFamily && Expected.Tier==Actual.Tier && Expected.Initial==Actual.Initial && Expected.HP==Actual.HP);
	}
	TestTrue(TEXT("Move a stack without changing its slot"),M.PlaceUnit(7,{320,40}) && !M.PlaceUnit(0,{300,0}) &&
		!M.PlaceUnit(7,{990,0}) && !M.PlaceUnit(7,FBattlefront::Boulder(-1)) && Deployed.Units[0].At().Equals({320,40}));
	TestTrue(TEXT("Lock formation once"),M.ConfirmDeployment() && !M.ConfirmDeployment() && !M.PlaceUnit(7,{100,10}) &&
		Deployed.Units[0].At().Equals({320,40}));
	TestTrue(TEXT("Only chosen hero fights, even when away"),M.Defense.Sent()==23 && M.Defense.Battle.SlotSize[7]==23 && M.Cast(0));
	M.Tick(61);
	TestTrue(TEXT("First night survives, casualties return to original slots"),M.Defense.Won && M.Guard(0)==0 &&
		Hero.Army[7].Count+M.Defense.Battle.AlliedLosses==23 && Hero.Total()==M.Defense.Survivors(true));
	M.NextWave();
	M.Tick(2);
	TestTrue(TEXT("Next dawn pays and builds once"),M.Round==8 && Hero.Movement==12 && !Hero.Rested &&
		M.Works[0].Has(1) && M.Wealth==154 && M.Works[0].Residents>120);
	TestTrue(TEXT("Return home"),M.Visit(0,0));
	M.Tick(30);
	TestTrue(TEXT("City refresh on arrival"),M.Visitor(0,0)==0 && Hero.Movement==12 && Hero.Rested);
	M.Travel(0,{1800,0}); M.Tick(10); M.Visit(0,0); M.Tick(10);
	TestTrue(TEXT("Repeat entry cannot give unlimited movement"),Hero.Movement<11 && Hero.Movement>0);

	// The start turn counts once without paying taxes or growing the population.
	M=FRealm(Cities,Camps,ERealmStart::Developed);
	M.Wealth=500;
	M.Leaders[0].At=Cities[0].At;
	TestTrue(TEXT("School preview distinguishes shared and specific buildings"),
		M.BuildBlock(0,1,0)==TEXT("건설했음") && M.BuildBlock(0,4,1)==TEXT("건설했음") && M.BuildBlock(0,4,0)!=TEXT("건설했음"));
	TestTrue(TEXT("Two-turn project spends one turn immediately"),M.Construct(0,7,1) &&
		M.Works[0].BuildLeft==1 && !M.Works[0].Has(7) && !M.MaxOrder(0) && Move(Home,0,Leon,2,29));
	M.EndDay();
	M.Tick(1);
	TestTrue(TEXT("Project finishes next morning"),M.Works[0].BuildLeft==0 && M.Works[0].Building==INDEX_NONE && M.MaxOrder(0)>0);
	TestTrue(TEXT("Additional tier needs both buildings"),M.Works[0].Has(7) && M.Cities[0].Population==4 && M.Works[0].Rate()==12);
	M.Works[0].Offered=true;
	TestTrue(TEXT("Three-turn project has two turns remaining"),M.Construct(0,8,1) && M.Works[0].BuildLeft==2 && !M.Recruit(0,1));
	M.EndDay();
	M.Tick(1);
	TestTrue(TEXT("Still building on second turn"),M.Works[0].BuildLeft==1 && !M.Works[0].Has(8) && !M.Recruit(0,1));
	M.EndDay();
	M.Tick(1);
	TestTrue(TEXT("Finished on third turn"),M.Works[0].Has(8) && M.Works[0].BuildLeft==0 && M.Round==7);
	TestTrue(TEXT("New recruits keep a separate rank"),M.Cities[0].Population==5 && M.Recruit(0,1) &&
		M.Works[0].Garrison[0].Tier==4 && M.Works[0].Garrison[1].Tier==5);
	for (int I=1;I<8;++I) M.Works[0].Garrison[I]={2,3,2};
	TestTrue(TEXT("Full city rejects recruitment if no group can merge"),M.MaxOrder(0)==0 && !M.Recruit(0,1));

	FBattlefront Mutual;
	Mutual.Units.Add({0,1,0,ERaidKind::Unknown,{1,1,150,1000},600,1});
	Mutual.Units.Add({INDEX_NONE,1,0,ERaidKind::Infantry,{1,1,150,1000},700,1});
	TestTrue(TEXT("Mutual elimination is not a victory"),Mutual.Step(.1f)==EPhase::Lost &&
		Mutual.Units.IsEmpty() && Mutual.AlliedLosses==1 && Mutual.EnemyLosses==1);
	M=FRealm(Cities,Camps,ERealmStart::Developed);
	M.Started=true;
	M.Liberate(1);
	M.Leaders[0].At=Cities[0].At;
	TestTrue(TEXT("Fill the defense party"),Move(Home,0,Leon,4,30));
	TestTrue(TEXT("Conquest still needs the last defense"),M.Ending==ERealmEnding::None);
	for (int Day=4;Day<7;++Day) { M.EndDay(); M.Tick(1); }
	TestTrue(TEXT("Even the final defense waits for the weekly date"),M.Round==7 && M.Phase==ERoundStage::Manage);
	M.EndDay();
	M.Tick(3);
	M.ConfirmDeployment();
	M.Cast(0);
	M.Tick(61);
	M.NextWave();
	TestTrue(TEXT("Final victory cannot resume a wave"),M.Ending==ERealmEnding::Victory && M.Phase==ERoundStage::Report && M.Defense.Won && !M.Defense.CityLost);
	M=FRealm(Cities,Camps,ERealmStart::Developed);
	TestTrue(TEXT("Population cap, enemy and invalid orders"),M.MaxOrder(0)==20 && !M.Recruit(0,21) &&
		!M.Recruit(1,1) && !M.Recruit(0,0) && M.Wealth==162);
	TestTrue(TEXT("Immediate hire in requested slot"),M.Recruit(0,6,5) && M.Wealth==126 &&
		M.Works[0].Residents==114 && M.Guard(0)==52 && M.Works[0].Garrison[5].Count==6);
	TestTrue(TEXT("Split and merge in one city"),Move(Home,5,Home,4,3) && Move(Home,4,Home,0,3) && M.Guard(0)==52);
	TestTrue(TEXT("Independent recruitment, no remote transfer"),M.Recruit(2,4) && M.Wealth==102 &&
		M.Guard(2)==36 && !Move(Home,0,Keep,1,1) && !Move(Home,0,Leon,0,1));
	TestTrue(TEXT("Construction blocks recruiting locally"),M.Construct(0,7,1) && !M.Construct(0,8,1) &&
		!M.Recruit(0,1) && !M.MaxOrder(0) && M.MaxOrder(2)>0);
	M=FRealm(Cities,Camps,ERealmStart::Developed);
	TestTrue(TEXT("Merge by origin and tier, civilian floor"),M.Recruit(0,2) && M.Recruit(0,M.MaxOrder(0)) &&
		M.Works[0].Garrison[0].Count==66 && M.Guard(0)==66 && M.Works[0].Residents==FCityWorks::CivilianFloor &&
		M.Wealth==42 && !M.MaxOrder(0) && !M.Recruit(0,1));
	M=FRealm(Cities,Camps,ERealmStart::Developed);
	M.Wealth=11;
	TestTrue(TEXT("Shared gold cap rechecked"),M.MaxOrder(0)==1 && M.Recruit(2,1) && !M.Recruit(0,1) && M.Wealth==5);
	TestTrue(TEXT("Pickup limited by leadership"),M.MaxPickup(0,0)==30 && !M.MaxPickup(1,0) && M.MaxPickup(2,1)==28);
	M.Leaders[1].At=Cities[0].At;
	TestTrue(TEXT("Wrong visitor cannot collect"),M.Visitor(0,0)==1 && !Move(Home,0,Leon,0,1));
	M.Visit(0,0); M.Tick(10);
	TestTrue(TEXT("Selection stays with requested visitor"),M.Visitor(0,0)==0 && M.Visitor(0,1)==1);
	TestTrue(TEXT("Split and merge across hero slots"),Move(Home,0,Leon,1,21) && Move(Leon,1,Leon,7,6) &&
		!Move(Home,0,Leon,1,10) && Move(Home,0,Leon,1,9) && !M.MaxPickup(0,0) && M.Guard(0)==16 && !M.Leaders[1].Total());
	M.Leaders[0].At=Cities[2].At;
	TestTrue(TEXT("Station elsewhere without changing unit identity"),Move(Leon,7,Keep,5,6) && M.Works[2].Garrison[5].City==0 &&
		Move(Keep,0,Keep,5,33) && M.Works[2].Garrison[0].Tier==4 && M.Guard(2)==39);
	TestTrue(TEXT("Swap respects leadership and is atomic"),!Move(Keep,5,Leon,1,33) && Move(Keep,5,Keep,6,3) &&
		!Move(Keep,6,Leon,1,1) && Move(Keep,6,Leon,1,3) && M.Leaders[0].Army[1].City==2 && M.Guard(2)==60);
	M=FRealm(Cities,Camps,ERealmStart::Developed);
	const FRealmPair Raid{Obj::Actor(0),Obj::Town(1)};
	for (int D=0;D<8;++D)
	{
		const double Angle=D*UE_DOUBLE_PI/4;
		const FVector2D From(1600*FMath::Cos(Angle),1600*FMath::Sin(Angle));
		const auto Contact=M.Approach(0,From);
		M.Leaders[0].At=Contact;
		TestTrue(TEXT("Radial contact on shortest arc"),M.Visitor(0,0)==0 && !M.AtCity(0,From) &&
			FMath::IsNearlyEqual(FRealmGlobe::Distance(From,Contact)+FRealmGlobe::Distance(Contact,Cities[0].At),FRealmGlobe::Distance(From,Cities[0].At),.01) &&
			FMath::IsNearlyEqual(FRealmGlobe::Distance(Contact,Cities[0].At),FRealm::CityReach,.01) && M.Approach(0,Contact)==Contact);
	}
	M.Cities[0].At={FRealmGlobe::Circumference*.5-100,1400};
	const auto Across=M.Approach(0,{-FRealmGlobe::Circumference*.5+1500,1400});
	TestTrue(TEXT("Seam approach"),M.AtCity(0,Across) && Across.X<0 && FRealmGlobe::Distance(Across,{-FRealmGlobe::Circumference*.5+1500,1400})<1000);
	M=FRealm(Cities,Camps,ERealmStart::Developed);
	M.Territory.Reveal(Cities[1].At,1100);
	TestTrue(TEXT("Empty party previews, never attacks"),M.Interact(Raid,Intent::Command)==Effect::AssaultPreview && !M.Leaders[0].Remaining);
	M.Leaders[0].At={0,-600};
	TestTrue(TEXT("Distinct stacks for siege"),Move(Home,0,Leon,3,12) && Move(Home,0,Leon,7,15));
	TestTrue(TEXT("Preview never moves"),M.Interact(Raid,Intent::Select)==Effect::SelectTown && M.Interact(Raid,Intent::Command)==Effect::AssaultPreview && M.Leaders[0].Assault<0);
	M.Leaders[0].At=Cities[1].At+FVector2D(1700,0);
	TestTrue(TEXT("Orders prevent duplicate attacks"),M.Interact(Raid,Intent::Siege)==Effect::Moving && !M.Reinforce(0,1,5));
	TestTrue(TEXT("Redirect cancels siege"),M.Travel(0,{0,900}) && M.Leaders[0].Assault<0);
	TestTrue(TEXT("Hero can launch from preview"),M.Interact(Raid,Intent::Siege)==Effect::Moving);
	M.Tick(30);
	const double TimeLeft=M.Leaders[0].Movement;
	TestTrue(TEXT("Only arrival starts the offensive sweep"),!M.DayBattle && M.Transition.Attacker==0 && M.Transition.City==1 && !M.Transition.Returning);
	M.Tick(.7f);
	if (!TestTrue(TEXT("Siege deployed behind cover"),M.DayBattle.IsSet() && M.Phase==ERoundStage::Draft)) return false;
	TestTrue(TEXT("No spell before reveal"),!M.Cast(0));
	M.Tick(2);
	TestTrue(TEXT("Siege opens on frame zero"),!M.Transition.Active() && !M.DayBattle->Battle.FightSeconds && M.Leaders[0].Movement==TimeLeft);
	TestTrue(TEXT("Exactly this party and garrison"),M.DayBattle->Leader==0 && M.DayBattle->Sent()==27 &&
		M.DayBattle->Survivors(false)==14 && M.DayBattle->Battle.SlotSize[3]==12 && M.DayBattle->Battle.SlotSize[7]==15 &&
		M.DayBattle->Battle.SlotSize[0]==0 && M.Guard(0)==19 && M.Guard(2)==32 && !M.Defense.Sent());
	TestTrue(TEXT("Siege deployment rejects overlap"),!M.PlaceUnit(3,M.DayBattle->Battle.Units[1].At()) &&
		M.PlaceUnit(3,{360,-100}) && M.ConfirmDeployment());
	TestTrue(TEXT("Independent hero spell"),M.Interact({Obj::Actor(0),Obj::Front()},Intent::Invoke)==Effect::Done && !M.Cast(0) && !M.Defense.SpellUsed);
	M.Tick(65);
	TestTrue(TEXT("Capture preserves commander survivors and pauses wave"),M.Phase==ERoundStage::Report && M.Cities[1].Friendly &&
		M.Guard(1)==0 && M.DayBattle->Joined==3 && M.Leaders[0].Army[0].City==1 && M.Leaders[0].Total()+M.DayBattle->Battle.AlliedLosses==30 && M.Leaders[0].Movement==TimeLeft &&
		M.Leaders[0].Army[3].Count+M.Leaders[0].Army[7].Count+M.DayBattle->Joined==M.Leaders[0].Total());
	M.ResumeDayBattle();
	TestTrue(TEXT("Return keeps victorious pair"),M.DayBattle.IsSet() && M.Transition.Attacker==0 && M.Transition.Returning && !M.Transition.Lost);
	M.Tick(1);
	TestTrue(TEXT("Movement preserved during siege return"),!M.Transition.Active() && M.Leaders[0].Movement==TimeLeft);
	TestTrue(TEXT("Resume same wave as visitor"),!M.DayBattle && M.Phase==ERoundStage::Manage && M.Round==4 && M.Visitor(1,0)==0 && !M.Defense.Sent());
	M=FRealm(Cities,Camps,ERealmStart::Developed);
	M.Territory.Reveal(Cities[1].At,1100);
	M.Leaders[0].Army[4]={0,1,1};
	M.Leaders[0].At=Cities[1].At+FVector2D(0,-580);
	M.Interact(Raid,Intent::Siege);
	M.Tick(3);
	M.ConfirmDeployment();
	M.Tick(65);
	TestTrue(TEXT("Defeat keeps survivors in enemy city"),M.Phase==ERoundStage::Report && !M.Cities[1].Friendly &&
		M.Guard(1)>0 && M.Guard(1)==M.Works[1].Garrison[0].Count && !M.Leaders[0].Total());
	M.ResumeDayBattle();
	TestTrue(TEXT("Return marks failed assault"),M.Transition.Offensive() && M.Transition.Lost && M.Transition.Returning);
	M.Tick(1);
	M.Tick(.05f);
	TestTrue(TEXT("Return to same day"),!M.DayBattle && !M.Transition.Active() && M.CanEndTurn());
	M=FRealm(Cities,Camps,ERealmStart::Developed);
	const FRealmPair Visit{Obj::Actor(1),Obj::Town(2)};
	TestTrue(TEXT("No actor means no dispatch"),M.Interact({Obj::Site(0),Obj::Town(2)},Intent::Command)==Effect::None);
	TestTrue(TEXT("Unknown targets unavailable"),M.Interact({Obj::Actor(1),Obj::Town(1)},Intent::Select)==Effect::None);
	TestTrue(TEXT("Right-click visits the selected pair"),M.Interact(Visit,Intent::Command)==Effect::Visiting);
	M.Tick(10);
	TestTrue(TEXT("Split across exact slots"),Move(Keep,0,Deputy,6,7) && Move(Keep,0,Deputy,3,5) &&
		M.Leaders[1].Army[6].Count==7 && M.Leaders[1].Army[3].Count==5 && !M.Leaders[1].Army[0].Count);
	TestTrue(TEXT("Reject overflow, remote return and invalid indices"),!Move(Keep,0,Deputy,1,17) &&
		!Move(Deputy,3,Home,0,1) && !Move(Keep,0,Deputy,8,1) && !Move(Deputy,6,Keep,0,8));
	M.Sites[0].At=Cities[2].At+FVector2D(1600,0);
	M.Territory.Reveal(M.Sites[0].At,1100);
	const FRealmPair SitePair{Obj::Actor(1),Obj::Site(0)};
	TestTrue(TEXT("Left click only inspects"),M.Interact(SitePair,Intent::Select)==Effect::Inspect && M.Leaders[1].Site<0);
	TestTrue(TEXT("Dispatch uses selected actor"),M.Interact(SitePair,Intent::Command)==Effect::Moving && M.Leaders[1].Site==0 && M.Leaders[0].Site<0);
	M.Tick(30);
	TestTrue(TEXT("Secured site only inspects"),M.Sites[0].Taken && M.Interact(SitePair,Intent::Command)==Effect::None &&
		M.Interact(SitePair,Intent::Select)==Effect::Inspect);
	M=FRealm(Cities,Camps,ERealmStart::Developed);
	{
		FRealm Partial(Cities,Camps);
		auto& Runner=Partial.Leaders[0];
		Runner.At={0,0};
		Partial.Works[0].Residents=119;
		TestTrue(TEXT("Only complete groups of ten pay gold"),Partial.Income()==11);
		Partial.Travel(0,{200,0}); Partial.Tick(1);
		TestTrue(TEXT("Short move carries progress"),Runner.Movement==12 && FMath::IsNearlyEqual(Runner.Reach(),5560.,.01));
		Partial.Travel(0,{480,0}); Partial.Tick(1);
		TestTrue(TEXT("Splitting a step consumes one point"),Runner.Movement==11 && Runner.StepProgress<.01);
		Partial.EndDay(); Partial.Tick(1);
		TestTrue(TEXT("Income uses pre-growth residents"),Partial.Wealth==173 && Partial.Income()==12 &&
			Runner.Movement==12 && Runner.StepProgress==0);
	}
	const auto Start=M.Leaders[0].At;
	TestTrue(TEXT("Free movement begins"),M.Travel(0,{3500,0}));
	M.Tick(.25f);
	TestTrue(TEXT("One movement point in a quarter second"),M.Leaders[0].Movement==11 && M.Leaders[0].StepProgress<.01);
	TestTrue(TEXT("Continuous progress without moving other leader"),M.Leaders[0].At.X>Start.X &&
		M.Leaders[0].At.X<3500 && M.Leaders[1].Remaining==0);
	TestTrue(TEXT("Redirect in flight"),M.Travel(0,{-1200,1000}));
	M.Tick(8);
	TestTrue(TEXT("Arrive at redirected goal"),M.Leaders[0].At.Equals({-1200,1000},1.));
	M=FRealm(Cities,Camps,ERealmStart::Developed);
	M.Started=true;
	M.Sites[2].At={2200,0};
	TestTrue(TEXT("One explorer per shrine"),M.Explore(0,2) && !M.Explore(1,2));
	M.Tick(18);
	TestTrue(TEXT("Carry the chalice before offering"),M.Leaders[0].Carries(0) && M.Offer(0) && !M.CanOffer(0));
	M.Tick(30);
	TestTrue(TEXT("Consume once at Branford"),M.CanOffer(0) && M.Offer(0) && M.Works[0].Offered && M.Cities[0].Population==4 && !M.Offer(0));
	M=FRealm(Cities,Camps,ERealmStart::Developed);
	M.Started=true;
	TestTrue(TEXT("Send two explorers"),M.Explore(0,0) && M.Explore(1,1));
	M.Tick(12);
	TestFalse(TEXT("Undiscovered cities cannot be attacked"),M.Reinforce(2,1,20));
	M.Territory.Reveal(M.Cities[1].At,1100);
	TestTrue(TEXT("Area discounts"),M.Project(0,7,1).Gold==42 && M.Project(0,7,1).Turns==2 &&
		M.Project(0,8,1).Turns==2 && M.Project(0,1,1).Turns==1);
	TestTrue(TEXT("One school per city"),!M.Construct(2,5,1) && M.Construct(2,5,0));
	M.Liberate(1);
	TestTrue(TEXT("No overbooking"),!M.Reinforce(2,1,33) && M.Reinforce(2,1,23) && !M.CanEndTurn());
	M.Tick(12);
	TestTrue(TEXT("Support retains both origins"),M.Cities[1].Friendly && M.Guard(1)==37 && M.Works[1].Garrison[1].City==2);
	TestTrue(TEXT("Choose only deputy"),M.Assign(1,0) && M.Defender==1);
	for (int Day=4;Day<7;++Day) { M.EndDay(); M.Tick(1); }
	M.EndDay();
	TestTrue(TEXT("End turn signals target"),M.Transition.Active() && M.Transition.City==M.Defense.Gate);
	M.Tick(.15f);
	M.EndDay();
	TestTrue(TEXT("Repeated orders do not restart the curtain"),M.Transition.Elapsed>.1f &&
		M.Interact(Visit,Intent::Command)==Effect::None);
	M.Tick(1.5f);
	TestTrue(TEXT("Wave waits while the city is announced"),M.Phase==ERoundStage::Draft && M.Transition.Active() && !M.ConfirmDeployment() &&
		!M.Defense.Battle.FightSeconds && !M.Cast(0));
	M.Tick(1);
	TestTrue(TEXT("Wave opens with no time lost"),!M.Transition.Active() && !M.Defense.Battle.FightSeconds);
	TestTrue(TEXT("Commander away from target has no garrison support"),M.Defense.Leader==1 && !M.Defense.Sent() && M.ConfirmDeployment());
	M.Tick(65);
	TestTrue(TEXT("Loss flips target and keeps tier and troops"),!M.Defense.Won && !M.Cities[0].Friendly &&
		M.Guard(0)==46 && M.Cities[0].Population==4 && M.Cities[2].Friendly && M.Ending==ERealmEnding::None);
	M.NextWave();
	M.Tick(1);
	TestTrue(TEXT("Defense retargets a friendly city"),M.Cities[M.Defense.Gate].Friendly && M.Round==8 && M.CanEndTurn() && M.TurnsToWave()==7);
	return true;
}
#endif
