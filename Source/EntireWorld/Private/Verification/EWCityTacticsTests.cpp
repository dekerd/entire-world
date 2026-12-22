#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "EW/Frontier/EWFrontierBoard.h"

using namespace EW::Frontier;

namespace CityTacticSpec
{
FFrontUnit& Add(FBattlefront& Field,bool Allied,int Slot,int Family,int Number,float X,float Y,bool Empowered=false)
{
	FCity Town;
	Town.Family=Family;
	auto Profile=Town.RealmProfile(2);
	Profile.Empowered=Empowered;
	const int Origin=Family%3;
	Field.Units.Add({Allied ? Origin : INDEX_NONE,2,Slot,ERaidKind::Infantry,Profile,X,Profile.Health*Number,Y,Number});
	auto& U=Field.Units.Last();
	if (!Allied) U.EnemyFamily=Origin;
	return U;
}

bool Marked(const FBattlefront& Field,ECitySkill Skill)
{
	return Field.Strikes.ContainsByPredicate([Skill](const auto& S){ return S.Skill==Skill; });
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWCityTacticsTest,"EntireWorld.Map.FrontierCityTactics",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWCityTacticsTest::RunTest(const FString& Parameters)
{
	using S=ECitySkill;
	using namespace CityTacticSpec;
	FBattlefront Summary;
	TestTrue(TEXT("No invented battle outcome"),Summary.BattleHighlight(false).IsEmpty());
	Add(Summary,true,0,1,4,315,0);
	Add(Summary,false,0,1,4,555,0);
	Add(Summary,false,1,2,10,578,133);
	Summary.PrepareRanks();
	for (auto& U:Summary.Units) U.Cooldown=0;
	Summary.Step(.05f);
	TestTrue(TEXT("Each army's largest real spell is retained independently"),
		Summary.FriendlyFeat.Targets==2 && Summary.EnemyFeat.Targets==1 &&
		Summary.BattleHighlight(false).Contains(TEXT("2개 부대")) && Summary.BattleHighlight(true).Contains(TEXT("적의 달빛")));
	Summary.Step(1.f);
	TestTrue(TEXT("The record outlives transient projectiles"),Summary.Strikes.IsEmpty() && Summary.FriendlyFeat.Targets==2);
	Summary.MonsterHighlight=TEXT("히드라의 추가 타격");
	TestEqual(TEXT("One monster feat can occupy the same single line"),Summary.BattleHighlight(false),Summary.MonsterHighlight);
	for (int Family=3;Family<=6;++Family)
	{
		FCity Town;
		Town.Family=Family;
		for (int Tier=1;Tier<=FCity::Tiers;++Tier)
		{
			const auto Profile=Town.RealmProfile(Tier);
			TestTrue(TEXT("All five local tiers retain one named city skill"),
				int(Profile.Skill)==Family+1 && FCString::Strlen(Profile.Specialty())>0);
			TestTrue(TEXT("Other modes retain their original rules"),Town.Profile(Tier,-1,1).Skill==S::None);
		}
	}

	for (bool Allied:{true,false})
	{
		auto Interrupt=[&](bool Block,bool Empower)
		{
			FBattlefront B;
			Add(B,Allied,0,3,5,320,-190,Empower);
			Add(B,!Allied,0,1,6,1180,0);
			if (Block) Add(B,!Allied,1,0,4,1130,-240);
			B.PrepareRanks();
			B.Step(1.6f);
			TestTrue(TEXT("A melee guard can close the marked wing"),B.Tactics.Num()==1 && B.Tactics[0].Done==Block);
			B.Units[0].X=600; B.Units[0].Y=0;
			B.Units[1].X=693; B.Units[1].Y=0; B.Units[1].Cooldown=3;
			B.Step(.05f);
			const float Added=B.Units[1].Cooldown-2.95f;
			B.Step(.7f);
			TestTrue(TEXT("A second strike does not delay again"),FMath::IsNearlyEqual(B.Units[1].Cooldown,2.25f+Added,.01f));
			return Added;
		};
		TestTrue(TEXT("Open wing delays once, blocked wing does not"),FMath::IsNearlyZero(Interrupt(true,false),.01f) &&
			FMath::IsNearlyEqual(Interrupt(false,false),1.f,.01f) && FMath::IsNearlyEqual(Interrupt(false,true),2.f,.01f));
	}

	// Trigger the two-second trace in a point-blank volley, then isolate it from the normal cooldowns.
	auto Trace=[&](bool Empower,int Scribes,bool Evade,bool Kill)
	{
		FBattlefront B;
		Add(B,true,0,4,Scribes,320,0,Empower);
		Add(B,true,3,1,4,440,0);
		Add(B,false,0,2,16,705,0);
		Add(B,false,2,2,16,705,145);
		B.PrepareRanks();
		for (auto& U:B.Units) U.Cooldown=60;
		B.Units[1].Cooldown=0;
		B.Step(.05f);
		if (!TestTrue(TEXT("Moon strike marks its original position"),B.Tactics.Num()==1 && B.Tactics[0].Triggered &&
			B.Tactics[0].Point.Equals({705,0},.01) && B.Tactics[0].Radius==FUnitProfile::MoonRadius)) return -1;
		const int Volley=B.Strikes[0].Damage;
		B.Step(1.9f);
		TestFalse(TEXT("No early echo"),Marked(B,S::Echo));
		for (auto& U:B.Units) if (!U.Friendly()) { U.X=Evade ? 1070 : 705; U.Y=U.Slot ? 145.f : 0.f; }
		if (Kill) B.Units.RemoveAt(0);
		B.Step(.15f);
		int Damage=0,Hits=0;
		for (const auto& Attack:B.Strikes)
			if (Attack.Skill==S::Echo) { Damage+=Attack.Damage; ++Hits; }
		TestEqual(TEXT("Echo hits once per unit in the old circle if the scribe is alive"),Hits,Evade || Kill ? 0 : 2);
		B.Step(2.2f);
		TestFalse(TEXT("No chain of echoes"),Marked(B,S::Echo));
		return Damage>0 ? 100*Damage/(2*Volley) : 0;
	};
	TestTrue(TEXT("Half-strength Moonfall with matching groups"),FMath::Abs(Trace(false,4,false,false)-50)<=1);
	TestTrue(TEXT("Empowered trace uses three quarters"),FMath::Abs(Trace(true,4,false,false)-75)<=1);
	TestTrue(TEXT("One scribe cannot copy four soldiers"),Trace(false,1,false,false)<=14);
	TestTrue(TEXT("Movement and killing the scribe both work"),!Trace(false,4,true,false) && !Trace(false,4,false,true));

	FBattlefront Twins;
	Add(Twins,true,1,4,2,335,-130);
	Add(Twins,true,3,1,5,335,0);
	Add(Twins,true,5,4,2,335,130);
	const auto Pairs=Twins.PlanTactics();
	TestTrue(TEXT("Multiple scribes cannot record the same shot"),Pairs.Num()==1 && Pairs[0].Target==3);
	Twins.Units.RemoveAt(1);
	TestTrue(TEXT("A pure tower garrison can still record ordinary bolts"),Twins.PlanTactics().Num()==2);

	auto Raise=[&](bool Allied,int Count,bool Empower,bool Interrupted)
	{
		FBattlefront B;
		Add(B,Allied,5,5,4,260,0,Empower);
		Add(B,Allied,2,2,Count,470,0);
		Add(B,!Allied,2,4,1,720,0);
		if (Interrupted) Add(B,Allied,6,0,3,110,-170);
		B.PrepareRanks();
		for (auto& U:B.Units) U.Cooldown=60;
		B.Units[2].Stats.Attack=2000;
		B.Units[2].Stats.IntervalMs=30000;
		B.Units[2].Cooldown=0;
		B.Step(.05f);
		TestTrue(TEXT("The entire stack fell and the other army kept its own slot"),B.UnitAtSlot(Allied,2)<0 &&
			B.UnitAtSlot(!Allied,2)>=0 && (Allied ? B.AlliedLosses : B.EnemyLosses)==Count);
		if (Interrupted) B.Units.RemoveAt(B.UnitAtSlot(Allied,5));
		B.Step(Empower ? 1.9f : 2.9f);
		TestTrue(TEXT("No premature resurrection"),B.UnitAtSlot(Allied,2)<0);
		B.Step(.15f);
		const int Index=B.UnitAtSlot(Allied,2);
		const int Saved=Index==INDEX_NONE ? 0 : B.Units[Index].Count();
		TestEqual(TEXT("No duplicated casualty credit"),Allied ? B.AlliedLosses : B.EnemyLosses,Count-Saved);
		if (Allied) TestEqual(TEXT("Home town books the actual loss"),B.Fallen[2],Count-Saved);
		if (Saved>0) TestTrue(TEXT("Same troop, same slot, no fresh opening strike"),
			B.Units[Index].Stats.Skill==S::Crush && B.Units[Index].HasStruck && Marked(B,S::Rekindle) &&
			B.BattleHighlight(!Allied).Contains(TEXT("복귀")));
		return Saved;
	};
	TestEqual(TEXT("No ashes below four"),Raise(true,3,false,false),0);
	TestEqual(TEXT("Four return one soldier after three seconds"),Raise(true,4,false,false),1);
	TestEqual(TEXT("Empowered mark returns two after two seconds"),Raise(false,8,true,false),2);
	TestEqual(TEXT("No more than three return"),Raise(true,23,false,false),3);
	TestEqual(TEXT("Kill the smith to extinguish the mark"),Raise(true,12,false,true),0);

	auto Turn=[&](bool Allied,bool Isolate,bool Empower,bool Delay,bool Boss)
	{
		FBattlefront B;
		Add(B,Allied,1,6,4,330,0,Empower);
		Add(B,!Allied,0,0,8,690,0);
		Add(B,!Allied,2,2,4,800,0);
		B.Units[1].Stats.Range=Isolate ? 82 : 200;
		B.Units[1].Stats.Attack=13;
		B.Units[1].Stats.Skill=S::Crush;
		if (Boss) B.Units[1].Company=ECompany::Warlord;
		B.PrepareRanks();
		const int Health=B.Units[2].HP;
		B.Units[0].Cooldown=Delay ? 3 : 0;
		B.Units[1].Cooldown=Empower ? 1.5f : 2.f;
		B.Units[2].Cooldown=60;
		B.Step(Empower ? 1.4f : 1.9f);
		TestFalse(TEXT("Visible channel before a turn"),Marked(B,S::Sway));
		// Keep the last two formations near one another only in the vulnerable case.
		B.Units[1].X=670; B.Units[2].X=Isolate ? 950 : 790;
		B.Units[1].Y=B.Units[2].Y=0;
		B.Step(.15f);
		const int Damage=Health-B.Units[2].HP;
		if (Damage>0) TestTrue(TEXT("Sway redirects only an ordinary front rank and never transfers allegiance"),
			B.Units[1].Friendly()!=Allied && B.Units[2].Friendly()!=Allied && Marked(B,S::Sway) && Damage==13*6);
		B.Step(1.1f);
		TestFalse(TEXT("A single turn does not repeat"),Marked(B,S::Sway));
		return Damage;
	};
	TestTrue(TEXT("Either army can turn a heavy attacker"),Turn(true,false,false,false,false)>0 && Turn(false,false,true,false,false)>0);
	TestEqual(TEXT("Isolating the attacker denies friendly fire"),Turn(true,true,false,false,false),0);
	TestEqual(TEXT("The command can postpone a gaze"),Turn(true,false,false,true,false),0);
	TestEqual(TEXT("No control over the boss"),Turn(true,false,false,false,true),0);
	return true;
}
#endif
