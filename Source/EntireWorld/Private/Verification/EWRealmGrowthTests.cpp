#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "EW/Frontier/EWFrontierBoard.h"

using namespace EW::Frontier;

namespace
{
FRealm GrowthFixture()
{
	TArray<FCity> Towns;
	Towns.SetNum(3);
	Towns[0].At={0,0};
	Towns[1].At={-8200,1000};
	Towns[2].At={8300,800};
	const TArray<FSite> Camps={{{4000,0},0,0},{{1200,900},0,0},{{6300,600},0,0},{{6000,2000},0,0}};
	return FRealm(Towns,Camps,ERealmStart::NewGame,310);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWCityBlueprintTest,"EntireWorld.Map.CityBlueprints",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
// EW: DP-FRONTIERTEST
bool FEWCityBlueprintTest::RunTest(const FString& Parameters)
{
	auto M=GrowthFixture();
	auto& Home=M.Works[0];
	auto& Moon=M.Works[1];
	TestTrue(TEXT("No celebrations for the starting settlement or pre-existing enemy buildings"),
		Home.Built==1 && Moon.Built==7 && Home.RevealBuilding()==INDEX_NONE && Moon.RevealBuilding()==INDEX_NONE);
	const int MoonBefore=Moon.Built;
	TestTrue(TEXT("Build with the enemy not yet conquered"),M.Construct(0,1,0) && M.Construct(0,2,0));
	TestTrue(TEXT("Both completions independently observable exactly once"),
		Home.RevealBuilding()==1 && Home.RevealBuilding()==2 && Home.RevealBuilding()==INDEX_NONE);
	TestTrue(TEXT("Initial structures are never copied from Branford"),
		Moon.Built==MoonBefore && Moon.Original(1) && !Home.Original(1) && M.Works[2].Built==31);
	M.Liberate(1);
	TestTrue(TEXT("Existing places remain, with separate names, queues and residents"),
		Moon.Original(2) && M.Project(1,1,0).Name==TEXT("마력우물") && M.Project(0,1,0).Name!=M.Project(1,1,0).Name);
	M.Wealth=500;
	TestTrue(TEXT("Different commissions on the same day"),M.Construct(0,4,0) && M.Construct(1,3,1));
	TestTrue(TEXT("Different construction time"),Home.Building==4 && !Home.Has(4) && Moon.Has(3) && !Moon.Has(4));
	M.EndDay(); M.Tick(1);
	TestTrue(TEXT("One sunrise, only Branford school completes, Moonwell keeps its own market"),
		Home.RevealBuilding()==4 && Moon.RevealBuilding()==3 && Home.Has(4) && !Home.Has(3) &&
		!Moon.Has(4) && M.Cities[0].School==0 && M.Cities[1].School<0);
	TestFalse(TEXT("Invalid nodes do not alias guilds"),M.Construct(0,FCityBlueprint::End,0) || Home.Has(-1));
	TSet<FString> Seats;
	for (int Family=0;Family<Atlas::End;++Family)
	{
		M.Cities[1].Family=Family;
		const auto& Plan=M.Blueprint(1);
		Seats.Add(Plan.Buildings[0]);
		TestTrue(TEXT("The map slot is not a family"),M.Project(1,0,0).Name==Plan.Buildings[0]);
		for (const auto& Guild:Plan.Choices)
			TestTrue(TEXT("Both civic paths have real requirements and skills"),
				Guild.Prerequisite>0 && Guild.Prerequisite<FCityBlueprint::Core && Guild.Craft!=EGuild::None);
		TestTrue(TEXT("Two distinct trades"),Plan.Choices[0].Craft!=Plan.Choices[1].Craft);
	}
	TestEqual(TEXT("One unique seat per family"),Seats.Num(),Atlas::End);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWCityPactTest,"EntireWorld.Map.CityPacts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
// EW: DP-FRONTIERTEST
bool FEWCityPactTest::RunTest(const FString& Parameters)
{
	auto M=GrowthFixture();
	M.Wealth=700;
	constexpr int Guild=FCityBlueprint::Guild;
	TestFalse(TEXT("No guild without its actual prerequisite"),M.Construct(0,Guild,0));
	TestTrue(TEXT("Farm opens settlers without a barracks"),M.Construct(0,1,0) && M.Construct(0,Guild,0));
	TestTrue(TEXT("No forced rank up or second guild"),M.Cities[0].Population==1 &&
		M.Yield(0).Growth==9 && M.Construct(0,2,0) && !M.Construct(0,Guild+1,0));
	TestFalse(TEXT("Cannot sign with enemy or self"),M.SignPact(0,1) || M.SignPact(0,0) || M.SignPact(0,-1));
	M.Liberate(1);
	const auto Before=M.UnitStats(0,2,true);
	const int Baseline=M.Yield(1).Growth;
	TestFalse(TEXT("Requires both completed guilds"),M.SignPact(0,1));
	TestTrue(TEXT("Local focus first"),M.Construct(1,Guild+1,0) && M.UnitStats(0,2,true).IntervalMs==Before.IntervalMs);
	TestTrue(TEXT("Guild pair shares two different effects"),M.SignPact(1,0) && !M.SignPact(1,0) &&
		M.Partner(0)==1 && M.Partner(1)==0 && M.UnitStats(0,2,true).IntervalMs<Before.IntervalMs &&
		M.Yield(1).Growth==Baseline+3 && M.Yield(0).Growth==9);
	M.Liberate(2);
	TestTrue(TEXT("Second partner denied"),M.Construct(2,Guild,0) && !M.SignPact(0,2) && !M.SignPact(2,1));
	TestTrue(TEXT("Unlink before changing trade, no swapping during the same day"),M.EndPact(1) &&
		!M.SignPact(0,2) && M.Yield(1).Growth==Baseline && M.UnitStats(0,2,true).IntervalMs==Before.IntervalMs);
	M.EndDay(); M.Tick(1);
	TestTrue(TEXT("New trade tomorrow, no overlapping benefits"),M.SignPact(0,2) &&
		M.UnitStats(0,2,true).Health==Before.Health+5 && M.UnitStats(0,2,true).IntervalMs==Before.IntervalMs);
	M.Cities[2].Friendly=false;
	TestTrue(TEXT("Loss of either town removes both borrowed skills"),M.Partner(0)==INDEX_NONE &&
		M.UnitStats(0,2,true).Health==Before.Health && M.Yield(0).Growth==9 && !M.UsesCraft(2,EGuild::Settlers));
	return true;
}

#endif
