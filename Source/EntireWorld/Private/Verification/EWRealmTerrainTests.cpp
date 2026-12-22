#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "EW/Frontier/EWFrontierBoard.h"
#include "../Frontier/EWLevelLayout.h"

using namespace EW::Frontier;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmTerrainTest,"EntireWorld.Map.FrontierTerrain",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEWRealmTerrainTest::RunTest(const FString& Parameters)
{
	auto* Level=UWorld::FindWorldInPackage(LoadPackage(nullptr,TEXT("/Game/Levels/Frontier"),LOAD_None));
	if (!TestNotNull(TEXT("Frontier level"),Level)) return false;
	AEWFrontierBoard* Board=nullptr;
	for (auto Actor:Level->PersistentLevel->Actors)
		if (auto* Found=Cast<AEWFrontierBoard>(Actor)) Board=Found;
	if (!TestNotNull(TEXT("Generated board"),Board)) return false;

	TSet<int> Directions;
	int West=0, Loops=0, NearMoon=0;
	for (int Seed:{310,0,1948,9,1,2,3,4,5,6,7,8,11,12,21,77,96,311,MAX_int32,MIN_int32})
	{
		const auto Layout=FLevelLayout::Build(Board->Places,Board->Sites,Seed,true);
		if (!TestTrue(TEXT("Valid connected layout"),Layout.IsSet())) return false;
		const auto& C=Layout->Cities;
		const double Moon=FGlobe::Distance(C[0],C[1]), Stone=FGlobe::Distance(C[0],C[2]);
		const auto Left=FGlobe::Heading(C[0],C[1]), Right=FGlobe::Heading(C[0],C[2]);
		West+=int(Left.X<0 || Right.X<0);
		Directions.Add(int(Left.X<0)*2+int(Right.X<0));
		Loops+=int(FGlobe::Distance(C[1],C[2])<=FMatch::Reach);
		NearMoon+=int(Moon<Stone);
		UE_LOG(LogTemp,Display,TEXT("Frontier layout %d moon %.0f stone %.0f outer %.0f"),Seed,Moon,Stone,FGlobe::Distance(C[1],C[2]));
	}
	UE_LOG(LogTemp,Display,TEXT("Frontier sample west %d directions %d loops %d nearer moon %d"),West,Directions.Num(),Loops,NearMoon);
	TestEqual(TEXT("Both east, both west and both ways to split the front"),Directions.Num(),4);
	TestTrue(TEXT("Both open and triangular road networks"),Loops>0 && Loops<20);
	TestTrue(TEXT("Neither reward always costs less"),NearMoon>0 && NearMoon<20);
	return true;
}
#endif
