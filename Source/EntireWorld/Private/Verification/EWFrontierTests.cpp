#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "Engine/GameInstance.h"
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
	TestEqual(TEXT("Hero and column meshes"),Board->Figures.Num(),2);
	TestEqual(TEXT("Hero and column animation"),Board->Animations.Num(),3);
	TestEqual(TEXT("HUD portraits"),Board->Portraits.Num(),5);
	auto* Run = NewObject<UEWRunStateSubsystem>(NewObject<UGameInstance>());
	TArray<FString> Writes;
	FSession Session;
	const FMatch& M = Session.View();
	auto RouteState = [&] {
		const auto& City = M.Towns()[M.Chosen()];
		return FString::Printf(TEXT("%d,%d,%d,%d,%d,%d,%d"),M.Chosen(),M.Marches().IsEmpty() ? -1 : M.Marches()[0].To,City.Guard,
			M.Marches().Num(),M.Stock(),M.Owned(),int32(M.Phase()));
	};
	auto Dispatch = [&](const TCHAR* Case, int32 Target, int32 Count) {
		Writes.Reset();
		const FString Before = RouteState();
		const bool Applied = Session.Dispatch(Target,Count);
		const FString After = RouteState();
		TestEqual(TEXT("Exactly one write attempt"), Writes.Num(), 1);
		UE_LOG(LogTemp,Display,TEXT("EW_SCENARIO %s %s %s %s %s %s"), Case, Applied ? TEXT("Routed") : TEXT("Refused"),
			*FString::Join(Writes,TEXT(",")), Applied ? TEXT("+") : TEXT("-"), *Before,*After);
		return Applied;
	};
	auto Reset = [&](){ return Session.Start(Run,Board->Places,Board->Sites,94,
		[&](const char* Operation){ Writes.Add(UTF8_TO_TCHAR(Operation)); }); };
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
	TestTrue(TEXT("Only home at start"),M.Owned()==1 && M.Map().Known(M.Towns()[0].At));
	for (int I=1; I<M.Towns().Num(); ++I) TestFalse(TEXT("Unknown enemy cities"),M.Map().Known(M.Towns()[I].At));
	for (const auto& Site : M.Camps()) TestFalse(TEXT("No revealed camps"),M.Map().Known(Site.At));
	TestFalse(TEXT("No blind orders"),Dispatch(TEXT("unexplored"),1,8));
	TestFalse(TEXT("No token"),Session.Submit(EOrder::School,1));
	TestEqual(TEXT("Atomic payment"),M.Stock(),150);
	TestTrue(TEXT("Grow"),Session.Submit(EOrder::Grow));
	TestTrue(TEXT("Faster production"),M.Period(0)<3.1f);
	Session.Submit(EOrder::Pace,0);
	Session.Advance(10);
	TestEqual(TEXT("Paused"),M.Time(),0.f);
	Session.Submit(EOrder::Pace,1);
	Session.Submit(EOrder::Travel,-1,M.Towns()[1].At);
	Session.Advance(3);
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
		M.Marches().Num()==1 && M.Marches()[0].Halted && M.Location(M.Marches()[0]).Equals(Position,0.01));
	TestTrue(TEXT("Resume marching column"),Session.Submit(EOrder::Resume,March));
	Session.Advance(5);
	TestFalse(TEXT("Cannot stop an arrived group"),Session.Submit(EOrder::Hold,March));
	TestTrue(TEXT("In-flight units secure first city"),M.Towns()[1].Friendly && M.Owned()==2);
	TestTrue(TEXT("New production stays home"),M.Towns()[0].Guard>BeforeMarch-8 && M.Marches().IsEmpty());
	TestTrue(TEXT("Only capture lays the road"),M.BuiltRoads().Num()==1 && M.BuiltRoads()[0]==FIntPoint(0,1));
	TestEqual(TEXT("Pressure grows"),M.Incoming(),14);
	TestTrue(TEXT("Manual reinforcement"),Session.Dispatch(1,1));
	Session.Submit(EOrder::Travel,-1,M.Camps()[0].At);
	Session.Advance(2.7f);
	TestEqual(TEXT("Automatic encounter"),M.Leader().Fighting,0);
	const float Clock = M.UntilWave();
	Session.Advance(1);
	TestTrue(TEXT("World clock continues"),M.UntilWave()<Clock);
	Session.Advance(2);
	const int32 Kind = M.Camps()[0].Resource;
	TestTrue(TEXT("Gear and token"),M.Leader().Gear==1 && M.Stock(Kind)==2);
	TestTrue(TEXT("Choose doctrine"),Session.Submit(EOrder::School,Kind));
	TestTrue(TEXT("Local doctrine"),M.Stock(Kind)==1 && M.Towns()[1].School==-1);
	Session.Submit(EOrder::Travel,-1,M.Camps().Last().At);
	Session.Advance(16);
	TestTrue(TEXT("Discovery persists after retreat"),M.Map().Known(M.Camps().Last().At) && M.Map().Known(M.Towns()[3].At));
	TestFalse(TEXT("No skipping front"),Dispatch(TEXT("disconnected"),3,1));
	TestTrue(TEXT("Defeat and return"),M.Leader().Recovery>0 && M.Leader().Retinue==0 && M.Leader().Gear==0);
	const FSite* Lost = M.Camps().FindByPredicate([](const FSite& S){return S.LostGear==1;});
	if (!TestNotNull(TEXT("Recoverable gear"),Lost)) return false;
	Session.Advance(6);
	Session.Submit(EOrder::Travel,-1,Lost->At);
	for (int I=0; I<150 && M.Leader().Gear==0; ++I) Session.Advance(.1f);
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
	Session.Advance(3);
	TestTrue(TEXT("One commanded assault"),Session.Dispatch(1,8));
	Session.Advance(17);
	TestTrue(TEXT("No departing reinforcements or relays"),M.Towns()[1].Friendly && M.Towns()[0].Guard>8 &&
		M.Towns()[1].Guard>3 && M.Marches().IsEmpty());
	Session.Restart(94);
	Session.Submit(EOrder::Travel,-1,M.Towns()[2].At);
	Session.Advance(3);
	Session.Submit(EOrder::Travel,-1,M.Towns()[0].At-FVector2D(0,1300));
	Session.Advance(M.UntilWave()+.1f);
	if (!TestEqual(TEXT("One enemy march"),M.Marches().Num(),1)) return false;
	TestFalse(TEXT("Cannot stop enemies"),Session.Submit(EOrder::Hold,M.Marches()[0].Id));
	TestTrue(TEXT("Countermarch"),Session.Dispatch(2,13));
	Session.Advance(.6f);
	if (!TestEqual(TEXT("Both forces on road"),M.Marches().Num(),2)) return false;
	TestTrue(TEXT("Stop to intercept"),Session.Submit(EOrder::Hold,M.Marches()[1].Id));
	Session.Advance(7);
	TestTrue(TEXT("Stopped soldiers fight"),M.Marches().Num()==1 && M.Marches()[0].Halted && M.Marches()[0].Troops==1);
	Session.Restart(94);
	// A new node attaches to the nearest previously discovered component.
	auto ScoutOrder = [&](int First) {
		Session.Restart(94);
		for (int City : {First,3})
		{
			Session.Submit(EOrder::Travel,-1,M.Towns()[City].At);
			Session.Advance(4.5f);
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
			if (Waypoint<6) Session.Submit(EOrder::Travel,-1,M.Towns()[Scout[Waypoint]].At);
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
			if (Next[City]>=0 && M.Towns()[City].Guard>2)
				Session.Dispatch(Next[City],M.Towns()[City].Guard-2);
		}
		Session.Advance(1);
	}
	TestTrue(TEXT("All seven cities can be secured"),M.Phase()==EPhase::Won && M.Owned()==7);
	return true;
}
#endif
