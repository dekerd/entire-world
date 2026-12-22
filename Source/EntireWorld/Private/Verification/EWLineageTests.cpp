#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "EW/Frontier/EWFrontierBoard.h"

using namespace EW::Frontier;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWLineageTest,"EntireWorld.Map.LegendLines",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWLineageTest::RunTest(const FString& Parameters)
{
	using namespace Lineage;
	TSet<FString> Names,Landmarks,Abilities,Combos;
	for (int Family=0;Family<Atlas::End;++Family)
	{
		const int Start=Names.Num();
		TestTrue(TEXT("The city asks a question"),*Question(Family)!=0);
		for (int Tier=1;Tier<=2;++Tier)
		{
			const FString Native=Name(Family,Tier,-1);
			Names.Add(Native);
			TestTrue(TEXT("Native unit and attack"),!Native.IsEmpty() && !Skill(Family,Tier,-1).IsEmpty() && !Effect(Family,Tier,-1).IsEmpty());
			for (int S : DisplayOrder)
			{
				TestEqual(TEXT("Both native forms stay unaligned"),Bound(Tier,S),-1);
				TestEqual(TEXT("Building a shrine does not rename a recruit"),Name(Family,Tier,S),Native);
				TestEqual(TEXT("A school does not change a native skill"),Skill(Family,Tier,S),Skill(Family,Tier,-1));
			}
		}
		for (int S : DisplayOrder)
		{
			const auto* Branch=Path(Family,S);
			if (!TestNotNull(TEXT("Each school is selectable"),Branch)) return false;
			TestTrue(TEXT("Every branch has a story, condition and an ark"),*Branch->Story && *Condition(Branch->When) && *Branch->Ark);
			Landmarks.Add(Landmark(Family,S));
			Abilities.Add(Skill(Family,3,S));
			FString Sequence=Condition(Branch->When);
			FString Previous;
			TSet<FString> Unique;
			for (int Tier=3;Tier<=5;++Tier)
			{
				const FString UnitName=Name(Family,Tier,S);
				const FString New=Step(Family,Tier,S);
				const FString Full=Effect(Family,Tier,S);
				TestTrue(TEXT("No generic name after the fork"),!UnitName.IsEmpty() && !Skill(Family,Tier,S).IsEmpty());
				TestTrue(TEXT("Each upgrade adds to the previous effect"),!New.IsEmpty() && (Tier==3 || Full.StartsWith(Previous)) && Full.EndsWith(New));
				Names.Add(UnitName);
				Unique.Add(New);
				Sequence+=New;
				Previous=Full;
			}
			TestEqual(TEXT("Three distinct unlocks"),Unique.Num(),3);
			Combos.Add(Sequence);
		}
		TestEqual(Atlas::Origin(Family).Name,Names.Num()-Start,14);
	}
	TestEqual(TEXT("Unique landmark per ending"),Landmarks.Num(),4*Atlas::End);
	TestEqual(TEXT("Unique skill per branch"),Abilities.Num(),4*Atlas::End);
	TestEqual(TEXT("No duplicated battle sequence"),Combos.Num(),4*Atlas::End);
	TestTrue(TEXT("No fifth path or generic legendary"),Path(-1,0)==nullptr && Path(0,4)==nullptr && Name(0,5,-1).IsEmpty() && Landmark(0,-1).IsEmpty());
	TestEqual(TEXT("Faith keeps the story of the empty shield"),Name(0,5,1),FString(TEXT("태양 성기사")));
	TestEqual(TEXT("Ancient flight follows the horizon"),Name(12,5,3),FString(TEXT("천해곤붕")));
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWInheritanceTest,"EntireWorld.Map.LegendInheritance",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWInheritanceTest::RunTest(const FString& Parameters)
{
	TArray<FCity> Towns;
	Towns.SetNum(3);
	Towns[0].At={0,0}; Towns[1].At={-8200,1000}; Towns[2].At={8300,800};
	const TArray<FSite> Camps={{{4000,0},0,0},{{1200,900},0,0},{{6300,600},0,0},{{6000,2000},0,0}};
	FRealm W(Towns,Camps,ERealmStart::NewGame,310);
	auto& C=W.Cities[0];
	auto& G=W.Works[0];
	auto& Army=G.Garrison;
	TestTrue(TEXT("Only the native second form is free of school requirements at an anvil"),
		W.NextTier(Army[0],true).Tier==2 && W.NextTier(Army[0],true).School<0 &&
		!W.NextTier({0,2,4},true).Count && !W.NextTier({0,1,4,ECompany::Ranger},true).Count);
	const auto Veteran=W.Works[2].Garrison[0];
	TestTrue(TEXT("Foreign guards use the doctrine of the keep, not of the viewer"),Veteran.Tier==3 && Veteran.School==0 &&
		!W.CanAdopt(2,1) && !W.CanAdopt(0,1));
	W.Liberate(2);
	auto& Occupied=W.Works[2];
	Occupied.Offered=true;
	for (int Site : {4,6,8})
	{
		Occupied.Building=Site;
		TestFalse(TEXT("No change during school construction"),W.Adopt(2,1));
	}
	Occupied.Building=-1;
	Occupied.Built|=1<<8;
	TestFalse(TEXT("The ark permanently locks its school"),W.Adopt(2,1));
	Occupied.Built&=~(1<<8);
	const int Before=Occupied.Built;
	TestTrue(TEXT("One choice for inherited academies without rewriting prior ranks"),W.Adopt(2,1) && !W.Adopt(2,2) &&
		Occupied.Built==Before && Occupied.Offered && Occupied.Garrison[0]==Veteran && W.NativeStack(2,3,1).School==1 &&
		W.Recruit(2,1) && Occupied.Garrison[3].School==1);
	W.Cities[2].Friendly=false;
	W.Liberate(2);
	TestTrue(TEXT("Losing and taking a town cannot reroll the academy"),!W.Adopt(2,2) && Occupied.Garrison[0]==Veteran);
	const auto* Shrine=W.ShrineFor(1);
	if (!TestTrue(TEXT("A shrine previews a specific path before its town adopts one"),Shrine &&
		Shrine->Guardians[1].School==0 && Shrine->Guardians[0].School<0 && W.Cities[1].School<0)) return false;
	for (int School : Lineage::DisplayOrder)
	{
		W.Wealth=100;
		C.Population=3;
		C.School=School;
		G.Built=15; G.Offered=false;
		Army={};
		Army.Put(0,W.NativeStack(0,2,4));
		const int Residents=G.Residents;
		TestTrue(TEXT("A school under construction grants no branch"),!W.PromotionCost(0,0) && !W.NextTier(Army[0],true).Count);
		G.Built|=1<<4;
		TestTrue(TEXT("A changed stack cancels the quote"),!W.Promote(0,0,Army[0].WithCount(3)) && W.Wealth==100);
		TestTrue(TEXT("Native 2 to bound 3"),W.PromotionCost(0,0)==12 && W.Promote(0,0,Army[0]) &&
			Army[0].School==School && Army[0].Tier==3 && Army[0].Count==4 && W.Wealth==88 && G.Residents==Residents);
		TestTrue(TEXT("Trained new soldiers have the identical path"),W.Recruit(0,1) && Army[0].Count==5 && Army.Groups()==1);
		const auto Born=Army[0];
		const auto Stats=W.UnitStats(0,3,true,Born.Company,Born.School);
		C.School=(School+1)%4;
		const auto Rival=W.NativeStack(0,3,2);
		const auto Later=W.UnitStats(0,3,true,Born.Company,Born.School);
		TestTrue(TEXT("Origin cannot rewrite a veteran"),Later.School==School && Later.Health==Stats.Health && Later.Attack==Stats.Attack &&
			Later.IntervalMs==Stats.IntervalMs && Later.Range==Stats.Range && W.UnitName(0,3,Born.Company,Born.School)!=W.UnitName(0,3,Rival.Company,Rival.School));
		TestTrue(TEXT("Different schools cannot stack"),!Army.Accepts(0,0,3,Rival.Company,Rival.School) && Army.FindSlot(Rival)==1);
		Army.Put(1,Rival);
		const auto Part=Army.Pick(6);
		Army.Subtract(Part);
		Swap(Army[0],Army[1]); // the destination slots changed while the column was on the road
		TestTrue(TEXT("Expedition takes and returns two paths separately"),Part[0]==Born && Part[1].School==Rival.School &&
			Army.Receive(Part) && Army.Groups()==2 && Army[1]==Born && Army[0]==Rival);
		const auto Old=Army[1];
		const auto Split=Army.Take(1,2);
		TestTrue(TEXT("Split retains school"),Split.School==School && Army[1].School==School);
		Army.Put(1,Split);
		G.Built=127; C.Population=4;
		TestTrue(TEXT("Cannot replace an old branch by promotion"),!W.Promote(0,1,Old) && !W.NextTier(Army[1],true).Count);
		C.School=School;
		TestTrue(TEXT("Tier four continues the original path"),W.Promote(0,1,Old) && Army[1].Tier==4 && Army[1].School==School);
		const auto Fourth=Army[1];
		C.Population=5;
		for (const int Hold : {7,8,9})
		{
			G.Built=511 & ~(1<<Hold);
			G.Offered=Hold!=9;
			TestTrue(TEXT("Neither recruiting, promotion nor the anvil bypass the local ark"),
				!W.Recruit(0,1) && !W.NextTier(Fourth,true).Count && !W.Promote(0,1,Fourth) && Army[1]==Fourth);
		}
		G.Built=511; G.Offered=true;
		W.Wealth=24;
		TestTrue(TEXT("An exhausted treasury cannot partially upgrade the group"),!W.Promote(0,1,Fourth) && W.Wealth==24 && Army[1]==Fourth);
		W.Wealth=25;
		TestTrue(TEXT("The local ark completes this school alone"),W.NextTier(Fourth,true).School==School && W.Promote(0,1,Fourth) &&
			W.Wealth==0 && Army[1].School==School && Army[1].Tier==5 && Army[1].Count==5 && !W.NextTier(Army[1],true).Count);
	}
	return true;
}

namespace
{
struct FLineageScene
{
	FBattlefront Fight;
	bool Home;
	int Next[2]={};
	explicit FLineageScene(bool Allied):Home(Allied){}
	int Spawn(bool Local,int Family,int School,int Tier,int Count,float X,float Y=0.f)
	{
		FCity Town;
		Town.Family=Family;
		Town.School=School;
		const auto Stats=Family<0 ? FUnitProfile{1000,20,90,1500} : Town.RealmProfile(Tier);
		const bool Left=Local==Home;
		const int Slot=Next[int(Left)]++;
		Fight.Units.Add({Left ? 0 : INDEX_NONE,Tier,Slot,ERaidKind::Infantry,Stats,
			Home ? X : FBattlefront::Length-X,Stats.Health*Count,Y,Count});
		if (Family<0) Fight.Units.Last().Cooldown=20;
		return Fight.Units.Num()-1;
	}
	void Begin()
	{
		Fight.PrepareRanks();
		Fight.Step(.05f);
	}
	FFrontUnit& operator[](int I){return Fight.Units[I];}
};
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWBranchFightTest,"EntireWorld.Map.LegendBranches",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWBranchFightTest::RunTest(const FString& Parameters)
{
	for (bool Allied:{true,false})
	{
		for (int Tier=3;Tier<=5;++Tier)
		{
			FLineageScene Angle(Allied);
			Angle.Spawn(true,0,0,Tier,3,400);
			Angle.Spawn(false,-1,-1,1,1,483);
			Angle.Spawn(false,-1,-1,1,1,670);
			Angle[1].Cooldown=0;
			const int Base=Angle[0].Stats.Attack*3;
			Angle.Begin();
			TestTrue(TEXT("A magic shield marks the attacker after the first hit"),Angle[1].Branch.Marked &&
				Angle.Fight.Lineages.Fired(0,0,Allied) && !Angle.Fight.Lineages.Fired(0,0,!Allied));
			TestEqual(TEXT("Only the second step arms a reflection"),Angle[0].Branch.Reflect,Tier>=4);
			TestEqual(TEXT("The legendary ray pierces the rear rank"),1000-Angle[2].HP,Tier==5 ? (Base*9+5)/10 : 0);
			Angle[0].Cooldown=Angle[1].Cooldown=0;
			Angle.Fight.Step(.05f);
			TestTrue(TEXT("A mark and reflection are consumed once on a later attack"),!Angle[1].Branch.Marked && !Angle[0].Branch.Reflect &&
				1000-Angle[1].HP==Base+(Base*14+5)/10+(Tier>=4 ? 10 : 0) && Angle.Fight.Lineages.Events.Num()==1);

			FLineageScene Faith(Allied);
			Faith.Spawn(true,0,1,Tier,4,400);
			Faith.Spawn(true,-1,-1,1,1,620);
			Faith.Spawn(false,-1,-1,1,1,704);
			Faith[1].HP=70;
			Faith[2].Cooldown=0;
			Faith[2].Stats.Attack=Tier==5 ? 200 : 64;
			const int Shield=(Faith[0].Stats.Attack*4*85+50)/100;
			Faith.Begin();
			if (!TestEqual(TEXT("A living recruit at each tier"),Faith.Fight.Units.Num(),3)) return false;
			TestEqual(TEXT("T3 intercepts damage, T5 stops an annihilation at one HP"),Faith[1].HP,Tier==5 ? 1 : 6+Shield);
			TestEqual(TEXT("Only T4+ exchanges positions"),FMath::Abs(Faith[0].X-Faith[2].X)<130.f,Tier>=4);
			if (Tier==5)
			{
				Faith[2].Stats.Range=600;
				Faith[2].Stats.Attack=3000;
				Faith[2].Cooldown=0;
				Faith.Fight.Step(.05f);
				TestEqual(TEXT("The vow cannot prevent two losses"),Faith.Fight.Units.Num(),2);
			}
		}

		FLineageScene Debt(Allied);
		Debt.Spawn(true,0,2,5,3,395);
		Debt.Spawn(true,-1,-1,1,2,630);
		Debt.Spawn(false,-1,-1,1,1,708);
		Debt[1].HP=1001;
		Debt[2].Cooldown=0;
		Debt.Begin();
		TestTrue(TEXT("An ally's first death calls the mourning knight against the killer"),
			Debt[1].Count()==1 && Debt[2].Branch.Cursed && Debt[2].HP<1000 && Debt.Fight.Lineages.Fired(0,2,Allied));

		FLineageScene Gate(Allied);
		Gate.Spawn(true,0,3,5,3,305);
		Gate.Spawn(false,-1,-1,1,2,418);
		Gate.Spawn(false,-1,-1,1,2,1000);
		Gate[2].Stats.Range=360;
		Gate.Begin();
		TestTrue(TEXT("An ancient gate repels the vanguard and pulls in the distant archer"),
			FMath::Abs(Gate[1].X-Gate[0].X)>270 && FMath::Abs(Gate[2].X-Gate[0].X)<430);
		TestTrue(TEXT("A reach of 148 lets the gate strike first and reset the elapsed attack"),
			Gate[0].Stats.Range==148 && Gate[0].Branch.Attacks==1 && Gate[0].Cooldown==0 && !Gate[0].Branch.Reload);

		FLineageScene WaitingGate(Allied);
		WaitingGate.Spawn(true,0,3,5,3,305);
		WaitingGate.Spawn(false,-1,-1,1,2,470);
		WaitingGate.Begin();
		TestTrue(TEXT("Between weapon reach and the 175 gate radius the reset is kept for the next blow"),
			WaitingGate[0].Branch.Attacks==0 && WaitingGate[0].Branch.Reload &&
			FMath::Abs(WaitingGate[1].X-WaitingGate[0].X)>330);

		FLineageScene Pair(Allied);
		Pair.Spawn(true,0,3,3,6,350,-100);
		Pair.Spawn(true,0,3,5,2,350,100);
		Pair.Spawn(false,-1,-1,1,2,440);
		Pair.Begin();
		const auto* Best=Pair.Fight.Lineages.Best(Allied);
		TestTrue(TEXT("Dividing a branch does not grant extra activations"),Pair.Fight.Lineages.Events.Num()==1 &&
			Best && Best->Tier==5 && Best->Slot==1 && !Pair.Fight.Lineages.Best(!Allied));

		FLineageScene Whale(Allied);
		Whale.Spawn(true,11,2,5,4,600);
		Whale.Spawn(false,-1,-1,1,4,730);
		Whale.Spawn(false,-1,-1,1,4,850,80);
		Whale.Begin();
		TestTrue(TEXT("One intruder is insufficient"),Whale.Fight.Lineages.Events.IsEmpty() && !Whale[0].UsedTrait);
		Whale[2].X=Allied ? 695.f : FBattlefront::Length-695.f;
		Whale[2].Y=122;
		Whale.Fight.Step(.05f);
		TestTrue(TEXT("The second victim closes the mouth, then wakes the shamanic island"),Whale[0].UsedTrait &&
			Whale.Fight.Lineages.Fired(11,2,Allied) && Whale[1].Chilled>0 && Whale[2].Chilled>0);
	}
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWForestTest,"EntireWorld.Map.LegendForest",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWForestTest::RunTest(const FString& Parameters)
{
	for (bool Allied:{true,false})
	{
		for (bool Master:{false,true})
		{
			FLineageScene Team(Allied);
			Team.Spawn(true,19,-1,2,2,455);
			Team.Spawn(true,20,-1,2,3,386,-115);
			Team.Spawn(true,21,-1,2,3,805,95);
			Team.Spawn(false,-1,-1,1,2,1050);
			Team[0].Stats.Empowered=Team[2].Stats.Empowered=Master;
			Team[1].HP-=10;
			Team.Fight.PrepareRanks();
			Team[3].X=Allied ? 625.f : FBattlefront::Length-625.f;
			Team[3].Distance=425;
			Team[3].Cooldown=2.f;
			Team.Fight.Step(.05f);
			const float Destination=Master ? 1035.f : 885.f;
			TestTrue(TEXT("Hooves return an approaching stack along its own route"),
				FMath::Abs((Allied ? Team[3].X : FBattlefront::Length-Team[3].X)-Destination)<10.f);
			TestTrue(TEXT("Pollen reaches a wounded shooter outside the seed circle"),
				Team.Fight.Monsters.Seeds.IsEmpty() && Team[1].HP==Team[1].Initial*Team[1].Stats.Health);
			TestTrue(TEXT("A crossing in one step counts, on both sides of the field"),
				Team.Fight.Monsters.Mouths[int(Allied)]==1 && FMath::IsNearlyEqual(Team[3].Cooldown,Master ? 3.35f : 2.75f,.01f));
			Team[3].X=Allied ? 750.f : FBattlefront::Length-750.f;
			Team.Fight.Step(.05f);
			TestTrue(TEXT("An enemy cannot be bitten a second time by the same door"),Team.Fight.Monsters.Mouths[int(Allied)]==1);

			FLineageScene Garden(Allied);
			Garden.Spawn(true,20,-1,1,3,400);
			Garden.Spawn(true,-1,-1,1,2,245,120);
			Garden.Spawn(false,-1,-1,1,2,650);
			Garden[1].HP-=24;
			Garden.Begin();
			TestTrue(TEXT("A seed waits for a wounded friend"),Garden.Fight.Monsters.Seeds.Num()==1 && Garden[1].HP==1976);
			Garden[1].X=Allied ? 590.f : FBattlefront::Length-590.f;
			Garden.Fight.Step(.1f);
			TestTrue(TEXT("Only one harvest at a seed"),Garden.Fight.Monsters.Seeds.IsEmpty() && Garden[1].HP==1985);
		}
		FLineageScene Trap(Allied);
		Trap.Spawn(true,21,2,3,3,600);
		Trap.Spawn(true,21,2,3,3,598,110);
		for (int J=0;J<4;++J) Trap.Spawn(false,-1,-1,1,2,710,-120.f+76.f*J);
		Trap.Begin();
		TestTrue(TEXT("Three mouths shared across all split stacks and one school rite"),
			Trap.Fight.Monsters.Mouths[int(Allied)]==3 && Trap.Fight.Lineages.Fired(21,2,Allied) &&
			Trap.Fight.Lineages.Events.Num()==1 && Trap[5].Cooldown<20.f);
	}
	for (bool United:{false,true})
	{
		FLineageScene Track(true);
		Track.Spawn(true,19,-1,1,3,420);
		Track.Spawn(false,-1,-1,1,2,950);
		Track[0].HP-=8;
		if (United) Track.Fight.Monsters.Boons=1<<int(EProvince::Grove);
		Track.Fight.PrepareRanks();
		Track.Fight.Step(2.f);
		TestEqual(TEXT("The first displacement reserves a trail in the united province only"),Track.Fight.Monsters.Trail.IsSet(),United);
		Track.Fight.Step(1.6f);
		TestTrue(TEXT("Retracing the route heals exactly once and delays the returning enemy"),
			!Track.Fight.Monsters.Trail && Track[0].HP==(United ? 69 : 61) && (Track[1].Cooldown>17.f)==United);
		Track[0].HP-=5;
		const int Once=Track[0].HP;
		Track.Fight.Step(.5f);
		TestEqual(TEXT("Repeated crossings never reopen the boon"),Track[0].HP,Once);
	}
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWLineageTimingTest,"EntireWorld.Map.LegendTiming",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWLineageTimingTest::RunTest(const FString& Parameters)
{
	for (const bool Allied:{true,false})
	{
		const auto X=[Allied](float Value){return Allied ? Value : FBattlefront::Length-Value;};
		for (int Grade:{3,4})
		{
			FLineageScene Reunion(Allied);
			Reunion.Spawn(true,11,1,Grade,3,350);
			Reunion.Spawn(true,11,2,Grade,3,468);
			Reunion.Spawn(false,-1,-1,1,1,550);
			Reunion.Spawn(false,-1,-1,1,1,570,126);
			const int Full=Reunion[1].HP;
			Reunion[2].Cooldown=0;
			Reunion.Begin();
			TestTrue(TEXT("A veteran whale protects the anchorfish while the other path closes the trap"),
				Reunion.Fight.Lineages.Fired(11,1,Allied) && Reunion.Fight.Lineages.Fired(11,2,Allied) &&
				Reunion.Fight.Lineages.Events.Num()==2 && Reunion[1].Branch.Shield>0 && Reunion[2].HP<1000);
			TestEqual(TEXT("The family trap and the fourth-rank shaman slow are different abilities"),
				Reunion[2].Chilled>0.f,Grade==4);
			TestTrue(TEXT("Healing and a shield on the same blow cannot create additional soldiers"),
				Reunion[1].HP==Full && Reunion[1].Count()==3 && Reunion.Fight.AlliedLosses==0 && Reunion.Fight.EnemyLosses==0);
		}

		FLineageScene Tide(Allied);
		Tide.Spawn(true,11,3,5,2,350);
		Tide.Spawn(false,-1,-1,1,2,495);
		Tide.Spawn(false,-1,-1,1,2,867);
		Tide.Begin();
		if (!TestTrue(TEXT("An open gate pulls two targets together before scheduling low tide"),
			Tide.Fight.Lineages.Timers.Num()==1 && Tide.Fight.Lineages.Timers[0].Kind==Lineage::EAction::Ebb &&
			FMath::Abs(Tide[2].X-Tide[1].X)<125)) return false;
		Tide.Fight.Step(.9f);
		const float Before=X(Tide[2].X);
		TestTrue(TEXT("The flood waits at a fixed point for a full second"),Tide.Fight.Lineages.Timers.Num()==1);
		Tide.Fight.Step(.15f);
		TestTrue(TEXT("Low tide washes the caught unit away exactly once"),
			Tide.Fight.Lineages.Timers.IsEmpty() && X(Tide[2].X)>Before+150);

		for (const int Grade:{3,4})
		{
			FLineageScene Walk(Allied);
			Walk.Spawn(true,19,3,Grade,2,420);
			Walk.Spawn(false,-1,-1,1,2,1110);
			Walk.Fight.PrepareRanks();
			Walk[1].X=X(635);
			Walk[1].Distance=475;
			Walk[1].Cooldown=3;
			Walk.Fight.Step(.05f);
			TestTrue(TEXT("Backtrack delays the walker but never teleports twice on one frame"),
				Walk[1].Cooldown>4 && X(Walk[1].X)>880 && X(Walk[1].X)<900 && Walk.Fight.Lineages.Timers.Num()==Grade-3);
			Walk.Fight.Step(1.6f);
			TestTrue(TEXT("Only the fourth rank sends the returning foe back a second time"),
				Walk.Fight.Lineages.Timers.IsEmpty() && (Grade==4 ? X(Walk[1].X)>1030 : X(Walk[1].X)<785));
		}
	}
	return true;
}

#endif
