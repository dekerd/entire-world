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
		TSet<FString> Arks;
		for (int School=0;School<Lineage::Schools;++School)
		{
			const auto Ark=M.Project(1,8,School);
			TestTrue(TEXT("Belief and city both determine the final monument"),
				!Ark.Name.IsEmpty() && Ark.Name==Lineage::Landmark(Family,School) && Ark.School==School);
			Arks.Add(Ark.Name);
		}
		TestEqual(TEXT("The four schools lead to distinct monuments"),Arks.Num(),Lineage::Schools);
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


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWCityFieldsTest,"EntireWorld.Map.CityFields",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
// EW: DP-FRONTIERTEST
bool FEWCityFieldsTest::RunTest(const FString& Parameters)
{
	using Use=EDevelopment;
	auto M=GrowthFixture();
	auto& W=M.Works[0];
	M.Wealth=500;
	const int Farm=M.Sites.IndexOfByPredicate([&M](const auto& S){return S.Kind==EEstate::Wheat && M.EstateRegion(S.At)==0;});
	if (!TestTrue(TEXT("The first farm and assigned jurisdiction exist"),M.Sites.IsValidIndex(Farm))) return false;
	auto& Wheat=M.Sites[Farm];
	Wheat.Guards=0;
	M.Territory.Reveal(Wheat.At,120);
	TestFalse(TEXT("An idle unclaimed field is not a free construction site"),M.Develop(0,Farm,Use::Produce));
	TestTrue(TEXT("An outlying field accepts a real crew on the first day"),M.Develop(0,INDEX_NONE,Use::Produce));
	TestTrue(TEXT("Workers in one town share the same population floor"),M.Wealth==490 && W.Residents==120 && W.Available()==15 &&
		M.MaxOrder(0)==15 && !M.Recruit(0,16) && !M.Develop(0,INDEX_NONE,Use::Watch));
	W.Residents=109;
	TestTrue(TEXT("Workers cannot also settle the neighbouring estate"),!M.CanSettle(Farm,0));
	W.Residents=120;
	TestTrue(TEXT("A city building and an outdoor job progress independently"),
		M.Construct(0,1,0) && W.Crew.Days==2 && W.Has(1) && M.Yield(0).Growth==6);
	M.EndDay(); M.Tick(1);
	TestTrue(TEXT("No early harvest or release"),W.Crew.Days==1 && W.Available()==21 && W.Outskirts.Level==0);
	M.EndDay(); M.Tick(1);
	TestTrue(TEXT("First development completed, workers and harvest visible"),
		!W.Crew.Active() && W.Available()==32 && W.Outskirts.Level==1 && M.Yield(0).Growth==8);
	TestFalse(TEXT("Land use is committed and a market is needed for the upgrade"),
		M.Develop(0,INDEX_NONE,Use::Watch) || M.Develop(0,INDEX_NONE,Use::Produce));
	TestTrue(TEXT("Market opens the advanced improvement"),M.Construct(0,2,0) && M.Construct(0,3,0) &&
		M.Develop(0,INDEX_NONE,Use::Produce) && W.Crew.People==8);
	M.Liberate(1);
	TestTrue(TEXT("The next city has a separate crew and a distinct output"),
		M.Develop(1,INDEX_NONE,Use::Produce) && M.Improvement(1,INDEX_NONE,Use::Produce,1).Income==2);
	M.EndDay(); M.Tick(1);
	M.EndDay(); M.Tick(1);
	TestTrue(TEXT("Final output replaces the first level instead of duplicating it"),
		M.Yield(0).Growth==10 && M.Yield(1).Gold==M.Works[1].Income()+2 &&
		W.Outskirts.Level==2 && !M.Develop(0,INDEX_NONE,Use::Produce));
	const auto Target=FRealmObject::Town(0);
	const auto Estate=FRealmObject::Site(Farm);
	TestTrue(TEXT("Annex and improve in place"),M.Interact({Estate,Target},ERealmIntent::Settle)==ERealmEffect::Done &&
		M.Develop(0,Farm,Use::Watch) && !M.Develop(1,Farm,Use::Produce));
	const int RoadCount=M.Roads.Num();
	M.EndDay(); M.Tick(1);
	TestTrue(TEXT("No road duplication or loss of the initial farm bonus"),
		M.Yield(0).Protection==1 && M.Yield(0).Growth==12 && M.Roads.Num()==RoadCount);
	const FRealmSite SameKind=M.Sites[Farm];
	const int Twin=M.Sites.Add(SameKind);
	M.Sites[Twin].Development={};
	TestTrue(TEXT("Same estate type, different decision"),M.Develop(0,Twin,Use::Produce) && M.Sites[Farm].Development.Use==Use::Watch);
	TestFalse(TEXT("Invalid requests never spend another crew"),M.Develop(1,-2,Use::Watch) || M.Develop(-1,Farm,Use::Watch) ||
		M.Develop(1,INDEX_NONE,Use::None) || M.Develop(1,Twin,Use::Watch));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWOutskirtsTest,"EntireWorld.Map.OutskirtsRaid",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
// EW: DP-FRONTIERTEST
bool FEWOutskirtsTest::RunTest(const FString& Parameters)
{
	using Result=EOutskirtsResult;
	const auto Day=[](FRealm& M){M.EndDay(); M.Tick(1);};
	auto First=GrowthFixture();
	First.Works[0].Garrison={};
	TestTrue(TEXT("First day has no surprise attack"),First.RaidPreview().Result==Result::None);
	Day(First);
	const int Source=First.RaidCity, Guard=First.Guard(Source);
	TestTrue(TEXT("Day two predicts a specific cost and source"),First.RaidPreview().City==Source &&
		First.RaidPreview().Result==Result::Cargo && First.RaidPreview().Lost==6 && First.RaidPreview().Strength==3);
	auto Ignored=First;
	Day(Ignored);
	const int Before=Ignored.Wealth+Ignored.Income();
	Day(Ignored);
	TestTrue(TEXT("Nonlethal raid happens once, without taking a city or double-charging the enemy"),
		Ignored.Round==4 && Ignored.Wealth==Before-6 && Ignored.Guard(Source)==Guard && Ignored.Cities[0].Friendly &&
		Ignored.LastOutskirts.Result==Result::Cargo && Ignored.RaidPreview().Result==Result::None);
	const int Next=Ignored.Wealth+Ignored.Income();
	Day(Ignored);
	TestTrue(TEXT("Only the main column leaves its source on day five"),
		Ignored.Wealth==Next && Ignored.Guard(Source)==Guard-3 && Ignored.Column.Count==3);
	auto Tower=First;
	TestTrue(TEXT("The warning is early enough to build a lookout"),Tower.Develop(0,INDEX_NONE,EDevelopment::Watch));
	TestTrue(TEXT("A day-two watchtower is already included in the forecast"),
		Tower.RaidPreview().Result==Result::Protected && Tower.RaidPreview().WatchReady && !Tower.Yield(0).Protection);
	Day(Tower);
	TestTrue(TEXT("Lookout protects an empty castle without a hero"),Tower.RaidPreview().Result==Result::Protected);
	Day(Tower);
	TestTrue(TEXT("Protection verified when the raid actually arrives"),Tower.LastOutskirts.Result==Result::Protected);
	auto Workers=First;
	TestTrue(TEXT("An unfinished project is at risk"),Workers.Develop(0,INDEX_NONE,EDevelopment::Produce));
	TestTrue(TEXT("Work begun on day two will still be exposed that night"),
		Workers.RaidPreview().Result==Result::Delayed && !Workers.RaidPreview().WatchReady);
	Day(Workers);
	Day(Workers);
	TestTrue(TEXT("Labor is delayed, not erased or charged twice"),Workers.LastOutskirts.Result==Result::Delayed &&
		Workers.Works[0].Crew.Days==1 && !Workers.Works[0].Outskirts.Level);
	Day(Workers);
	TestTrue(TEXT("The project resumes the day after the raid"),Workers.Works[0].Outskirts.Level==1);
	auto Grain=GrowthFixture();
	Grain.Works[0].Garrison={};
	TestTrue(TEXT("Cultivate first"),Grain.Develop(0,INDEX_NONE,EDevelopment::Produce));
	Day(Grain);
	TestTrue(TEXT("The forecast predicts an exposed harvest without completing it in advance"),
		Grain.RaidPreview().Result==Result::Grain && Grain.RaidPreview().Lost==2 &&
		!Grain.Works[0].Outskirts.Level && Grain.Works[0].Crew.Days==1);
	Day(Grain);
	const int People=Grain.Works[0].Residents;
	Day(Grain);
	TestTrue(TEXT("Only excess production is lost"),Grain.LastOutskirts.Result==Result::Grain &&
		Grain.Works[0].Residents==People+3 && Grain.Works[0].Outskirts.Level==1);
	auto Conquered=First;
	Conquered.Liberate(Source);
	Day(Conquered); Day(Conquered);
	TestTrue(TEXT("Defeating the source cancels the raid"),Conquered.LastOutskirts.Result==Result::Conquered);
	auto Defended=First;
	TestTrue(TEXT("The shortfall uses real recruits and rejects a stale quote"),Defended.Recruit(0,1) &&
		Defended.RaidPreview().Shortfall()==2 && !Defended.MusterWatch(3));
	const int Money=Defended.Wealth, Locals=Defended.Works[0].Residents;
	TestTrue(TEXT("Recruit the exact shortfall once"),Defended.MusterWatch(2) && Defended.Guard(0)==3 &&
		Defended.Wealth==Money-2*Defended.UnitCost(ECompany::Regular) && Defended.Works[0].Residents==Locals-2 &&
		!Defended.MusterWatch(2) && !Defended.MusterWatch(0));
	TestFalse(TEXT("No recruitment on a safe, quiet, poor or already guarded night"),
		Tower.MusterWatch(3) || Ignored.MusterWatch(3) || Conquered.MusterWatch(3));
	auto Poor=First;
	Poor.Wealth=Poor.UnitCost(ECompany::Regular);
	TestTrue(TEXT("The alert does not silently buy a partial guard"),!Poor.MusterWatch(3) && !Poor.Guard(0));
	Day(Defended); Day(Defended);
	TestTrue(TEXT("The garrison is retained"),Defended.LastOutskirts.Result==Result::Protected && Defended.Guard(0)==3);
	Day(Defended); Day(Defended); Day(Defended);
	TestTrue(TEXT("First real siege is still on day seven"),Defended.WaveTonight() && Defended.PreviewInvasion().EnemyTotal==6);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWCityWatchTest,"EntireWorld.Map.CityWatch",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
// EW: DP-FRONTIERTEST
bool FEWCityWatchTest::RunTest(const FString& Parameters)
{
	auto M=GrowthFixture();
	M.Wealth=500;
	auto& Home=M.Works[0];
	Home.Garrison={};
	M.Leaders[0].At=M.Cities[0].At;
	M.Works[1].Garrison={};
	M.Liberate(1);
	constexpr int Guild=FCityBlueprint::Guild;
	if (!TestTrue(TEXT("A small garrison borrows a guild and raises a watchtower"),
		M.Construct(0,1,0) && M.Construct(0,Guild,0) && M.Construct(1,Guild+1,0) && M.SignPact(0,1) &&
		M.Develop(0,INDEX_NONE,EDevelopment::Watch) && M.Recruit(0,1))) return false;
	const int Farm=M.Sites.IndexOfByPredicate([&M](const auto& S){return S.Kind==EEstate::Wheat && M.EstateRegion(S.At)==0;});
	if (!TestTrue(TEXT("Find the farm for the second job"),M.Sites.IsValidIndex(Farm))) return false;
	M.Sites[Farm].Guards=0;
	M.Territory.Reveal(M.Sites[Farm].At,120);
	for (int I=1;I<FRealm::DaysPerWeek;++I) { M.EndDay(); M.Tick(1); }
	TestTrue(TEXT("Even a small garrison survives the reconnaissance"),M.Cities[0].Friendly &&
		M.Yield(0).Protection==1 && M.Guard(0)==1 && M.WaveTonight());
	if (!TestTrue(TEXT("The new shift is busy when the siege begins"),
		M.Interact({FRealmObject::Site(Farm),FRealmObject::Town(0)},ERealmIntent::Settle)==ERealmEffect::Done &&
		M.Develop(0,Farm,EDevelopment::Produce))) return false;
	const int Days=Home.Crew.Days;
	const int HP=M.UnitStats(0,1,true).Health;
	M.EndDay(); M.Tick(3);
	const auto* Unit=M.Defense.Battle.Units.FindByPredicate([](const auto& U){return U.Friendly();});
	TestTrue(TEXT("The fortification is paid into the combat health pool once"),
		Unit && Unit->Stats.Health==HP+1 && Unit->HP==Unit->Stats.Health && M.UnitStats(0,1,true).Health==HP);
	if (!TestTrue(TEXT("Actual night defense starts"),M.ConfirmDeployment())) return false;
	M.Tick(61); M.Tick(1);
	if (!TestTrue(TEXT("The first real siege can still take the castle"),
		M.Phase==ERoundStage::Report && M.Defense.CityLost && !M.Cities[0].Friendly)) return false;
	TestTrue(TEXT("Losing the town dissolves both directions of the pact"),
		M.Partner(1)==INDEX_NONE && !M.UsesCraft(1,EGuild::Settlers) && !Home.Unseen);
	M.NextWave(); M.Tick(3);
	TestTrue(TEXT("Occupied farmland does not progress while the residents are away"),
		Home.Crew.Days==Days && !M.Sites[Farm].Development.Level && !M.Develop(0,Farm,EDevelopment::Watch));
	M.Liberate(0);
	TestTrue(TEXT("Liberation brings back local buildings, never an old pact"),
		Home.Has(Guild) && M.Partner(0)==INDEX_NONE && !M.UsesCraft(0,EGuild::Focus) && M.Yield(0).Protection==1);
	for (int I=0;I<Days;++I) { M.EndDay(); M.Tick(1); }
	TestTrue(TEXT("Work resumes after recovery without duplicate jobs or reserved workers"),
		!Home.Crew.Active() && M.Sites[Farm].Development.Level==1 && Home.Available()==Home.Residents-FCityWorks::CivilianFloor);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWCityResidentTest,"EntireWorld.Map.CityResident",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
// EW: DP-FRONTIERTEST
bool FEWCityResidentTest::RunTest(const FString& Parameters)
{
	auto M=GrowthFixture();
	auto& W=M.Works[0];
	M.Leaders[0].At=M.Cities[0].At;
	if (!TestTrue(TEXT("Build the settlers guild and begin cultivating the outskirts"),
		M.Construct(0,1,0) && M.Construct(0,FCityBlueprint::Guild,0) &&
		M.Develop(0,INDEX_NONE,EDevelopment::Produce))) return false;
	TestFalse(TEXT("No resident fighter before the first crop"),M.CanCallResident(0));
	for (int Step=1;Step<FRealm::DaysPerWeek;++Step) { M.EndDay(); M.Tick(1); }
	const int Residents=W.Residents;
	const int ArmyCount=M.Guard(0);
	int Reserve[FRealmArmy::Size]{};
	const auto Defense=M.NightFormation(0,Reserve);
	if (!TestTrue(TEXT("A single local resident takes the first free rank after the garrison"),
		Defense.Total()==ArmyCount+1 && Defense[1].Count==1 && Defense[1].Tier==1 && Reserve[0]==1 &&
		Reserve[1]==FDefense::ResidentRank)) return false;
	TestTrue(TEXT("Opening the preview twice never spends a resident"),
		M.NightFormation(0).Total()==Defense.Total() && W.Residents==Residents && !M.Leaders[0].Total());
	auto Away=M;
	Away.Leaders[0].At=Away.Cities[1].At;
	TestEqual(TEXT("Residents stay home when the commander is away"),Away.NightFormation(0).Total(),0);
	auto Full=M;
	for (int I=0;I<FRealmArmy::Size-1;++I) Full.Leaders[0].Army.Put(I,{0,1,1});
	TestEqual(TEXT("The professional garrison takes priority over volunteers"),
		Full.NightFormation(0).Total(),Full.Leaders[0].Total()+Full.Guard(0));
	auto Floor=M;
	Floor.Works[0].Residents=FCityWorks::CivilianFloor;
	TestEqual(TEXT("No fighter below the population floor"),Floor.NightFormation(0).Total(),ArmyCount);
	M.EndDay(); M.Tick(3);
	if (!TestTrue(TEXT("The actual muster matches the preview"),
		M.Defense.Sent()==Defense.Total() && M.Defense.TownSlots[1]==FDefense::ResidentRank && M.ConfirmDeployment())) return false;
	M.Tick(61); M.Tick(1);
	int Survivors=0;
	for (const auto& Unit:M.Defense.Battle.Units) if (Unit.Friendly() && Unit.Slot==1) Survivors+=Unit.Count();
	TestTrue(TEXT("A survivor returns to civilian life. A casualty costs exactly one resident."),
		M.Defense.Won && W.Residents==Residents-1+Survivors && !M.Leaders[0].Total() &&
		M.Guard(0)+Survivors+M.Defense.Battle.AlliedLosses==Defense.Total());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWCitySupplyTest,"EntireWorld.Map.CitySupply",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
// EW: DP-FRONTIERTEST
bool FEWCitySupplyTest::RunTest(const FString& Parameters)
{
	using Command=ERealmIntent;
	using Result=ERealmEffect;
	using Town=FRealmObject;
	auto M=GrowthFixture();
	const int Harbor=M.Provinces.Slot(EProvince::Ocean,0);
	if (!TestTrue(TEXT("Choose the actual slot of the otters in the shuffled province"),
		M.Cities.IsValidIndex(Harbor) && M.Cities[Harbor].Family==10)) return false;
	M.Liberate(Harbor);
	auto& Source=M.Works[Harbor].Garrison;
	auto& Home=M.Works[0].Garrison;
	Source=Home={};
	Source.Put(0,{Harbor,3,3,ECompany::Regular,0});
	Source.Put(2,M.NativeStack(Harbor,2,3));
	Source.Put(3,M.NativeStack(Harbor,2,1));
	Home.Put(0,M.NativeStack(Harbor,2,4));
	Home.Put(1,{Harbor,3,3,ECompany::Regular,1});
	const FRealmPair Route{Town::Town(Harbor),Town::Town(0)};
	const auto Old=M.PlanReinforcement(Harbor,0,2);
	const auto Same=M.PlanReinforcement(Harbor,0,2,2);
	TestTrue(TEXT("Automatic keeps tier priority, selecting the smaller group preserves its lineage"),
		Old && Old->Outbound[0].Count==2 && Old->AfterArrival[2].School==0 &&
		Same && Same->Outbound[2].Count==2 && Same->AfterArrival[0].Count==6);
	TestTrue(TEXT("Different school, invalid slot, overdraw and ambiguous destination do not mutate armies"),
		!M.Reinforce(Harbor,0,2,0,1) && !M.Reinforce(Harbor,0,2,2,1) &&
		!M.Reinforce(Harbor,0,2,2,8) && !M.Reinforce(Harbor,0,1,8,0) &&
		!M.Reinforce(Harbor,0,1,-2,0) && !M.Reinforce(Harbor,0,4,2,0) &&
		!M.Reinforce(Harbor,0,2,INDEX_NONE,0) && !M.Reinforce(Harbor,0,0,2,3) &&
		Source.Total()==7 && Home.Total()==7 && !M.Expedition && M.ArrivalSlot==INDEX_NONE);
	HUD::FRealmPanel Panel;
	Panel.City=Harbor;
	Panel.SendFrom=3;
	Panel.DispatchAmount(M,10,true);
	TestEqual(TEXT("Single unit has no quantity choice"),Panel.Troops,1);
	Panel.SendFrom=2;
	Panel.DispatchAmount(M,-20);
	TestEqual(TEXT("Wheel cannot select zero"),Panel.Troops,1);
	Panel.DispatchAmount(M,20);
	TestEqual(TEXT("Wheel stops at the selected stack"),Panel.Troops,3);
	Panel.DispatchAmount(M,2,true); Panel.DispatchAmount(M,2,true);
	TestEqual(TEXT("Repeated preset is exact"),Panel.Troops,2);

	for (const bool Merge:{true,false})
	{
		auto W=M;
		const int Drop=Merge ? 0 : FRealmArmy::Size-1;
		const auto Preview=W.PlanReinforcement(Harbor,0,2,2,Drop);
		const auto& Fort=W.Works[0].Garrison;
		if (!TestTrue(TEXT("Commit the displayed route once through actual town commands"),Preview &&
			W.Interact(Route,Command::SendStack,2,2,Drop)==Result::Done &&
			W.Interact(Route,Command::SendStack,1,2,Drop)==Result::None)) return false;
		W.Tick(11.f);
		TestTrue(TEXT("Arrival stays reserved from recruitment and other orders"),W.Expedition==2 &&
			W.ArrivalSlot==Drop && W.Marching[2].Count==2 && !W.MaxOrder(0) && !W.CanEndTurn() &&
			W.Works[Harbor].Garrison[2].Count==1 && W.Works[Harbor].Garrison[0].Count==3 && Fort[0].Count==4);
		const int Hunt=W.Sites.AddDefaulted();
		W.Sites[Hunt].Discovery=EDiscovery::Hunt;
		W.Sites[Hunt].At=W.Cities[0].At;
		TestEqual(TEXT("A hunt cannot take the reserved slot"),W.JourneyChoice(0,Hunt).City,Harbor);
		W.Tick(1.f);
		for (int I=0;I<FRealmArmy::Size;++I)
			TestTrue(TEXT("Arrival equals the preview in every slot"),Fort[I]==Preview->AfterArrival[I]);
		if (!TestTrue(TEXT("Merge or split the same six otters, never duplicating reinforcements"),
			!W.Expedition && W.ArrivalSlot==INDEX_NONE && !W.Marching.Total() && Fort.Total()==9 &&
			Fort[0].Count==(Merge ? 6 : 4) && Fort[7].Count==(Merge ? 0 : 2))) return false;
		TestEqual(TEXT("Hunting available here after arrival"),W.JourneyChoice(0,Hunt).City,0);

		// Use the arrived otters against the same five raiders. Only their largest stack holds the rope.
		FBattlefront Battle;
		for (int I:{0,7}) if (Fort[I].Count)
		{
			const auto& S=Fort[I];
			const auto Stats=W.UnitStats(S.City,S.Tier,true,S.Company,S.School);
			Battle.Units.Add({S.City,S.Tier,I,ERaidKind::Raiders,Stats,300.f,S.Count*Stats.Health,I==0 ? 0.f : 170.f,S.Count});
		}
		Battle.Units.Add({INDEX_NONE,1,0,ERaidKind::Raiders,{100,5,80,1500},1100.f,500,0.f,5});
		Battle.Units.Last().Cooldown=20;
		Battle.FightSeconds=1.5f;
		Battle.PrepareRanks();
		Battle.Step(.05f);
		const auto& Holder=Battle.Units[0];
		const auto& Enemy=Battle.Units.Last();
		UE_LOG(LogTemp,Display,TEXT("CITY-DISPATCH otters %d+%d vs 5; holder %.0f enemy %.0f"),Fort[0].Count,Fort[7].Count,Holder.X,Enemy.X);
		TestTrue(TEXT("Six pull five, but four are pulled even when two more wait alongside"),
			Merge ? Enemy.X<800 && Holder.X<380 : Holder.X>600 && Enemy.X>1000);
	}
	return true;
}

#endif
