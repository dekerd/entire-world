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
		return FString::Printf(TEXT("%d,%d,%d,%d,%d,%d,%d"),M.Chosen(),City.Route,City.Guard,
			M.Marches().Num(),M.Stock(),M.Owned(),int32(M.Phase()));
	};
	auto Dispatch = [&](const TCHAR* Case, int32 Target) {
		Writes.Reset();
		const FString Before = RouteState();
		const bool Applied = Session.Submit(EOrder::Dispatch,Target);
		const FString After = RouteState();
		TestEqual(TEXT("Exactly one write attempt"), Writes.Num(), 1);
		UE_LOG(LogTemp,Display,TEXT("EW_SCENARIO %s %s %s %s %s %s"), Case, Applied ? TEXT("Routed") : TEXT("Refused"),
			*FString::Join(Writes,TEXT(",")), Applied ? TEXT("+") : TEXT("-"), *Before,*After);
		return Applied;
	};
	auto Reset = [&](){ return Session.Start(Run,Board->Places,Board->Routes,Board->Sites,94,
		[&](const char* Operation){ Writes.Add(UTF8_TO_TCHAR(Operation)); }); };
	if (!TestTrue(TEXT("Connected graph"),Reset())) return false;
	TestFalse(TEXT("Broken graph"),Session.Start(Run,Board->Places,{},Board->Sites,94));
	TestFalse(TEXT("City outside contract"),Session.Submit(EOrder::Pick,7));
	TestFalse(TEXT("Unrecognized doctrine"),Session.Submit(EOrder::School,4));
	TestFalse(TEXT("Invalid rate"),Session.Submit(EOrder::Pace,3));
	TestEqual(TEXT("Rejected commands preserve ownership"),Session.Status().occupied,1);
	Session.Advance(20);
	TestEqual(TEXT("Ready waits for input"),M.Time(),0.f);
	TestFalse(TEXT("No skipping front"),Dispatch(TEXT("disconnected"),6));
	TestFalse(TEXT("No token"),Session.Submit(EOrder::School,1));
	TestEqual(TEXT("Atomic payment"),M.Stock(),150);
	TestTrue(TEXT("Grow"),Session.Submit(EOrder::Grow));
	TestTrue(TEXT("Faster production"),M.Period(0)<3.1f);
	Session.Submit(EOrder::Pace,0);
	Session.Advance(10);
	TestEqual(TEXT("Paused"),M.Time(),0.f);
	Session.Submit(EOrder::Pace,1);
	TestTrue(TEXT("Neighbor can receive troops"),Dispatch(TEXT("adjacent"),1));
	TestEqual(TEXT("Reserve"),M.Towns()[0].Guard,2);
	Session.Submit(EOrder::Hold);
	Session.Advance(7);
	TestTrue(TEXT("In-flight units secure first city"),M.Towns()[1].Friendly && M.Owned()==2);
	TestTrue(TEXT("New production stays home"),M.Towns()[0].Guard>2 && M.Marches().IsEmpty());
	TestEqual(TEXT("Pressure grows"),M.Incoming(),14);
	Session.Submit(EOrder::Dispatch,1);
	Session.Submit(EOrder::Pick,1);
	TestFalse(TEXT("Never relay in circles"),Dispatch(TEXT("cycle"),0));
	Session.Submit(EOrder::Pick,0);
	Session.Submit(EOrder::Hold);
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
	// Exercise the full capture loop through player commands, including friendly supply lines.
	for (int I=0; I<360 && M.Phase()!=EPhase::Won && M.Phase()!=EPhase::Lost; ++I)
	{
		for (int City=0; City<6; ++City)
		{
			if (!M.Towns()[City].Friendly) continue;
			Session.Submit(EOrder::Pick,City);
			if (M.Stock()>=M.Price(EOrder::Grow) && M.Towns()[City].Population<5) Session.Submit(EOrder::Grow);
			const int Next[] = {M.Towns()[1].Friendly ? 2 : 1,3,5,4,6,6};
			if (M.Towns()[City].Route!=Next[City]) Session.Submit(EOrder::Dispatch,Next[City]);
		}
		Session.Advance(1);
	}
	TestTrue(TEXT("All seven cities can be secured"),M.Phase()==EPhase::Won && M.Owned()==7);
	return true;
}
#endif
