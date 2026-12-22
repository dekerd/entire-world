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
FRealm SchoolWorld(int32 Seed=310)
{
	TArray<FCity> Cities;
	Cities.SetNum(3);
	Cities[0].At={0,0};
	Cities[1].At={-8200,1000};
	Cities[2].At={8300,800};
	const TArray<FSite> Camps={{{4000,0},0,0},{{1200,900},0,0},{{6300,600},0,0},{{6000,2000},0,0}};
	return FRealm(Cities,Camps,ERealmStart::NewGame,Seed);
}

void SchoolDawn(FRealm& M)
{
	M.EndDay();
	M.Tick(2);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWEnvoysTest,"EntireWorld.Map.FrontierEnvoys",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWEnvoysTest::RunTest(const FString& Parameters)
{
	using D=FEnvoys::EDeal;
	int Visits[3]={};
	TSet<ECompany> Visited;
	for (int Seed=0;Seed<24;++Seed)
	{
		auto M=SchoolWorld(Seed);
		const auto& E=M.Envoys;
		const auto A=E.Route(0),B=E.Route(1);
		TestTrue(TEXT("Different schools, both units are missing from the local camp deck"),
			A.Company!=B.Company && !M.CampFor(A.Company) && !M.CampFor(B.Company) && A.School!=B.School);
		TestTrue(TEXT("Always one close and one long range offer"),M.CompanyInfo(A.Company).Grades[0].Range<=150 && M.CompanyInfo(B.Company).Grades[0].Range>150);
		TestTrue(TEXT("Cannot see the roll or claim before arrival"),
			!E.Visitor() && E.Chance(0)==50 && E.Chance(1)==50 && !M.TakeSupplies(1) && !M.HireEnvoy(0,1));
		TestFalse(TEXT("Invalid route"),M.GuideEnvoy(-1,1));
		auto Left=M,Right=M;
		TestTrue(TEXT("Pay once, non-repeatable"),Left.GuideEnvoy(0,1) && !Left.GuideEnvoy(1,1) &&
			Left.Wealth==M.Wealth-12 && Left.Envoys.Chance(0)==75 && Left.Envoys.Chance(1)==25);
		TestTrue(TEXT("The other road can also be guided"),Right.GuideEnvoy(1,1));
		for (auto W:{&M,&Left,&Right})
		{
			SchoolDawn(*W); SchoolDawn(*W);
			TestTrue(TEXT("Still hidden on day 3"),!W->Envoys.Visitor());
			SchoolDawn(*W);
			if (!TestTrue(TEXT("Day four is final, including on retries"),W->Round==4 && W->Envoys.Visitor() && !W->GuideEnvoy(1,1))) return false;
		}
		Visits[0]+=Right.Envoys.Chosen()==0;
		Visits[1]+=E.Chosen()==0;
		Visits[2]+=Left.Envoys.Chosen()==0;
		TestTrue(TEXT("Guiding a route never flips its own winning ticket"),Left.Envoys.Chosen()<=E.Chosen() && E.Chosen()<=Right.Envoys.Chosen());
		const auto Guest=*E.Visitor();
		Visited.Add(Guest.Company);
		auto Supplies=M;
		const int Before=Supplies.Tokens[Guest.School];
		TestTrue(TEXT("Supplies exactly once"),Supplies.TakeSupplies(1) && Supplies.Tokens[Guest.School]==Before+2 &&
			!Supplies.TakeSupplies(1) && !Supplies.HireEnvoy(0,1) && Supplies.Envoys.Deal==D::Supplies);
		TestTrue(TEXT("Automatic visits cannot bypass neutral, enemy or absent town restrictions"),
			!M.HireEnvoy(1,1) && !M.HireEnvoy(-1,1) && !M.HireEnvoy(0,2));
		const auto Gold=M.Wealth,People=M.Works[0].Residents;
		M.Works[0].Residents=102;
		TestFalse(TEXT("Keep the population floor"),M.HireEnvoy(0,1));
		M.Works[0].Residents=People;
		M.Wealth=1;
		TestFalse(TEXT("Gold gate"),M.HireEnvoy(0,1));
		M.Wealth=Gold;
		auto Full=M;
		for (int I=1;I<FRealmArmy::Size;++I) Full.Works[0].Garrison.Put(I,{0,1,1});
		TestTrue(TEXT("Failed placement leaves the choice open"),!Full.HireEnvoy(0,1) && Full.TakeSupplies(1));
		TestTrue(TEXT("Guest units are real local troops, never an infinite recruitment unlock"),
			M.HireEnvoy(0,1) && !M.TakeSupplies(1) && !M.HireEnvoy(0,1) && E.Deal==D::Enlisted && E.Host==0 &&
			M.Works[0].Garrison[1]==FRealmStack{0,1,3,Guest.Company} && M.Works[0].Residents==People-3 &&
			M.Wealth==Gold-3*M.UnitCost(Guest.Company) && !M.OffersUnit(0,Guest.Company));
		M.Round=7;
		M.Leaders[0].At=M.Cities[0].At;
		M.EndDay(); M.Tick(3);
		if (!M.ConfirmDeployment()) return false;
		M.Tick(61);
		if (!TestTrue(TEXT("Pass first night with garrison"),M.Defense.Won)) return false;
		M.NextWave(); M.Tick(3);
		TestTrue(TEXT("No repeats, stale actions rejected at week boundary"),M.Round==8 && E.Week==2 && E.Deal==D::Open && !E.Visitor() &&
			E.Route(0).Company!=Guest.Company && E.Route(1).Company!=Guest.Company &&
			E.Route(0).School!=Guest.School && E.Route(1).School!=Guest.School && !M.GuideEnvoy(0,1));
	}
	UE_LOG(LogTemp,Display,TEXT("Envoys: first road at 25/50/75 percent won %d/%d/%d of 24 seeds, %d companies"),Visits[0],Visits[1],Visits[2],Visited.Num());
	TestTrue(TEXT("All four ticket intervals represented"),Visits[0]>0 && Visits[0]<Visits[1] && Visits[1]<Visits[2] && Visits[2]<24);
	TestEqual(TEXT("Every camp unit can visit"),Visited.Num(),8);
	auto A=SchoolWorld(),B=SchoolWorld();
	SchoolDawn(A); SchoolDawn(A); SchoolDawn(A);
	for (int I=0;I<3;++I)
	{
		for (int J=0;J<5;++J) B.PreviewInvasion();
		SchoolDawn(B);
	}
	TestTrue(TEXT("Opening previews cannot reroll the same week"),A.Envoys.Route(0)==B.Envoys.Route(0) &&
		A.Envoys.Route(1)==B.Envoys.Route(1) && A.Envoys.Chosen()==B.Envoys.Chosen());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWDoctrineTest,"EntireWorld.Map.FrontierDoctrine",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWDoctrineTest::RunTest(const FString& Parameters)
{
	using C=ECompany;
	for (int Path=0;Path<4;++Path)
	{
		auto M=SchoolWorld();
		M.Wealth=900;
		M.Tokens[Path]=3;
		TestTrue(TEXT("City chooses one of the four schools"),M.Construct(0,1,Path) && M.Construct(0,2,Path) && M.Construct(0,3,Path) && M.Construct(0,4,Path));
		TestFalse(TEXT("Half-built academy cannot teach"),M.ChooseDoctrine(0,Path,true));
		SchoolDawn(M);
		const auto Academy=M.Graduate(0);
		if (!TestTrue(TEXT("Real city reaches tier three"),Academy==M.Academies[Path] && M.Recruit(0,4,1,Academy))) return false;
		TestFalse(TEXT("No double lesson before the final tier"),M.ChooseDoctrine(0,Path,M.BothLessons));
		TestTrue(TEXT("Only one switch each day"),M.ChooseDoctrine(0,Path,true) && !M.ChooseDoctrine(0,Path,false));
		SchoolDawn(M);
		TestTrue(TEXT("Change at next dawn"),M.ChooseDoctrine(0,Path,false));
		TestTrue(TEXT("Cannot rewrite own school or teach a foreign path"),!M.Reform(0,(Path+1)%4) && !M.ChooseDoctrine(0,(Path+1)%4,true));
		TestFalse(TEXT("No remote reform of hostile city"),M.Reform(2,Path));
		M.Liberate(2);
		const auto Prior=M.Wealth;
		const auto Stock=M.Tokens[Path];
		if (Path)
		{
			auto Blocked=M;
			Blocked.Tokens[Path]=0;
			TestTrue(TEXT("Unfunded reform preserves the old school"),!Blocked.Reform(2,Path) && Blocked.Graduate(2)==C::Astronomer && Blocked.Wealth==Prior);
			TestTrue(TEXT("One decision for an inherited academy"),M.Reform(2,Path) && M.Wealth==Prior-30 && M.Tokens[Path]==Stock-1 && M.Graduate(2)==Academy);
			M.Cities[2].Friendly=false;
			M.Liberate(2);
			TestFalse(TEXT("No reformation loop on recapture"),M.Reform(2,0));
		}
		else TestFalse(TEXT("Cannot pay for existing path"),M.Reform(2,0));
		const int Gold=M.Wealth;
		TestTrue(TEXT("Shared recruitment tuition"),M.UnitCost(Academy)==10 && M.Recruit(2,3,INDEX_NONE,Academy) && M.Wealth==Gold-30 && M.UnitCost(C::Regular)==6);
		FBattlefront B;
		B.Units.Add({0,3,4,ERaidKind::Unknown,M.UnitStats(0,3,true,Academy),200,M.UnitStats(0,3,true,Academy).Health*4,0,4});
		B.Units.Last().Company=Academy;
		B.Units.Add({2,3,1,ERaidKind::Unknown,{40,7,90,980},440,240,0,6});
		B.Units.Add({0,3,5,ERaidKind::Unknown,M.UnitStats(0,3,true,Academy),200,M.UnitStats(0,3,true,Academy).Health*3,185,3});
		B.Units.Last().Company=Academy;
		auto Links=M.SchoolLinks(B);
		if (!TestTrue(TEXT("Only one link per school city, largest teachers, exact radius"),Links.Num()==1 && Links[0].Mentor==4 && Links[0].Partner==1 && Links[0].Strength==4)) return false;
		B.Units[1].X=441;
		TestTrue(TEXT("Moving out of range cancels the bond"),M.SchoolLinks(B).IsEmpty());
		TestTrue(TEXT("Trade hall and school extension are both needed"),M.Construct(0,5,Path));
		SchoolDawn(M);
		TestTrue(TEXT("First fourth-tier building alone is insufficient"),M.SchoolLinks(B).IsEmpty() && M.Construct(0,6,Path));
		SchoolDawn(M);
		B.Units[1].X=520;
		Links=M.SchoolLinks(B);
		TestTrue(TEXT("Foreign unit is trained over a longer distance at T4"),Links.Num()==1 && Links[0].Strength==5);
		B.Units[1].Origin=0;
		TestTrue(TEXT("A local unit does not get the foreign reach"),M.SchoolLinks(B).IsEmpty());
		B.Units[1].Origin=2;
		M.Cities[0].Friendly=false;
		TestTrue(TEXT("Losing the teacher's city removes link and shared discount"),M.SchoolLinks(B).IsEmpty() && M.UnitCost(Academy)==12);
		M.Cities[0].Friendly=true;
		M.Cities[0].Population=5;
		Links=M.SchoolLinks(B);
		B.BindSchools(Links);
		TestTrue(TEXT("Legendary city teaches both arts"),B.Arts.Num()==2 && B.Arts[0].Art==ETactic(Path*2) && B.Arts[1].Art==ETactic(Path*2+1));
		if (!TestTrue(TEXT("Legendary towns can opt out of a dangerous combination"),M.ChooseDoctrine(0,Path,1))) return false;
		Links=M.SchoolLinks(B);
		TestTrue(TEXT("Only the chosen lesson fires"),Links.Num()==1 && !Links[0].Legendary && Links[0].Primary==ETactic(Path*2+1));
		TestFalse(TEXT("Combining lessons still consumes the daily switch"),M.ChooseDoctrine(0,Path,M.BothLessons));
		SchoolDawn(M);
		TestTrue(TEXT("Both lessons can be reactivated"),M.ChooseDoctrine(0,Path,M.BothLessons) && M.SchoolLinks(B)[0].Legendary);
		M.Liberate(1);
		M.Cities[1].Population=3;
		M.Cities[1].School=Path;
		M.Works[1].Built=(1<<5)-1;
		TestEqual(TEXT("Third academy reduces cost to eight gold"),M.UnitCost(Academy),8);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWSchoolBattleTest,"EntireWorld.Map.FrontierSchoolBattle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWSchoolBattleTest::RunTest(const FString& Parameters)
{
	using T=ETactic;
	using C=ECompany;
	auto Trial=[](T Technique,bool Two=false,bool Legend=false)
	{
		FBattlefront B;
		B.Units.Add({0,3,2,ERaidKind::Unknown,{60,1,460,1000},200,180,0,3,12});
		B.Units[0].Company=FRealm::Academies[int(Technique)/2];
		B.Units.Add({1,2,0,ERaidKind::Unknown,{50,10,450,1000},330,150,0,3});
		B.Units.Add({INDEX_NONE,1,1,ERaidKind::Infantry,{500,30,450,1000},530,500,0,1,10});
		if (Two) B.Units.Add({INDEX_NONE,1,3,ERaidKind::Infantry,{500,1,80,1000},200,500,235,1,10});
		B.PrepareRanks();
		const FSchoolLink Link[]={ {0,2,0,3,Technique,true,Legend} };
		B.BindSchools(Link);
		return B;
	};
	auto Far=Trial(T::Refraction,true);
	Far.Step(.05f);
	TestTrue(TEXT("Two targets transfer 60 percent without double-hitting first"),Far.Units[2].HP==470 && Far.Units[3].HP==482);
	auto Opening=Trial(T::Refraction,true);
	Opening.Units[1].Cooldown=12;
	Opening.Step(.05f);
	TestTrue(TEXT("Split targets at deployment open fire before the partner is ready"),Opening.Units[2].HP==500 && Opening.Units[3].HP==482);
	auto Converged=Trial(T::Refraction);
	Converged.Step(.05f);
	TestTrue(TEXT("No volley against a shared target"),Converged.Arts[0].Uses==0 && Converged.Units[2].HP==470);
	auto Near=Trial(T::Focus);
	Near.Step(.05f);
	TestTrue(TEXT("One target adds at most 9 per teacher"),Near.Units[2].HP==443 && Near.Arts[0].Uses==1);
	Near.Step(1.01f);
	TestTrue(TEXT("No recursion or repeated primary bonus"),Near.Units[2].HP==413 && Near.Arts[0].Uses==1);
	auto Idle=Trial(T::Focus,true);
	Idle.Step(.05f);
	TestTrue(TEXT("Different targets do not trigger focus"),Idle.Units[2].HP==470 && Idle.Arts[0].Uses==0);
	auto Cover=Trial(T::Aegis);
	Cover.Units[0].Y=-240;
	Cover.Units[2].Cooldown=0;
	Cover.Step(.05f);
	TestTrue(TEXT("Shield only absorbs actual damage"),Cover.Units[1].HP==150 && Cover.Units[1].Barrier==6 && Cover.Absorbed==30);
	Cover.Step(1.01f);
	TestTrue(TEXT("Shield consumed with overflow to health"),Cover.Units[1].HP==126 && Cover.Units[1].Barrier==0 && Cover.Absorbed==36);
	auto Chorus=Trial(T::Chorus);
	Chorus.Step(.05f);
	TestTrue(TEXT("No protection after first attack"),Chorus.Units[1].Barrier==0);
	Chorus.Step(1.01f);
	TestTrue(TEXT("Chorus once on second attack"),Chorus.Units[1].Barrier==18 && Chorus.Units[0].Barrier==18 && Chorus.Arts[0].Amount==36);
	auto Offering=Trial(T::Offering);
	Offering.AlliedLosses=2;
	Offering.Step(.05f);
	Offering.AlliedLosses=9;
	Offering.Step(2.01f);
	TestTrue(TEXT("Each soul counted once and capped at strength"),Offering.Arts[0].Amount==30 && Offering.Units[2].HP==380);
	auto Possess=Trial(T::Possession);
	Possess.EnemyLosses=10;
	Possess.Units[1].Cooldown=2;
	Possess.Step(.1f);
	TestTrue(TEXT("Enemy losses save at most 1.8 seconds"),Possess.Arts[0].Amount==1800 && FMath::IsNearlyEqual(Possess.Units[1].Cooldown,.1f,.001f));
	auto Gate=Trial(T::Passage,true);
	Gate.Units[2].X=1000;
	Gate.Units[3].X=760;
	Gate.Step(.7f);
	TestTrue(TEXT("No early portal"),!Gate.Units[0].Shifted);
	Gate.Step(.2f);
	TestTrue(TEXT("Teleport together, distinct landings"),Gate.Units[0].X>850 && Gate.Units[1].X>850 &&
		FVector2D::Distance(Gate.Units[0].At(),Gate.Units[1].At())>=107 && Gate.Arts[0].Amount==3);
	auto Trap=Trial(T::Ambush,true);
	Trap.Units[3].X=1180;
	Trap.Step(.9f);
	TestTrue(TEXT("Flank partner's target instead of the distant enemy"),Trap.Units[0].X<800 && Trap.Units[2].Cooldown>9.6f && Trap.Arts[0].Amount==600);
	auto NoTeacher=Trial(T::Offering);
	NoTeacher.Units.RemoveAt(0);
	NoTeacher.AlliedLosses=3;
	NoTeacher.Step(.05f);
	TestTrue(TEXT("Original slots never rebound to a surviving unit"),NoTeacher.Units[1].HP==470 && NoTeacher.Arts[0].Uses==0);
	auto Both=Trial(T::Aegis,false,true);
	Both.Step(1.1f);
	TestTrue(TEXT("Both legendary techniques work together"),Both.Arts.Num()==2 && Both.Units[1].Barrier==54);
	auto Same=Trial(T::Aegis,false,true);
	for (int I=0;I<22;++I) Same.Step(.05f);
	TestTrue(TEXT("Step partition leaves health and barriers intact"),Same.Units[1].Barrier==Both.Units[1].Barrier && Same.Units[2].HP==Both.Units[2].HP);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWSchoolTrialsTest,"EntireWorld.Map.FrontierSchoolTrials",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWSchoolTrialsTest::RunTest(const FString& Parameters)
{
	using C=ECompany;
	// Equal rosters and coordinates. Only the active lesson changes across each row.
	auto M=SchoolWorld();
	M.Liberate(1);
	M.Liberate(2);
	M.Cities[0].Population=4;
	M.Works[0].Built=(1<<7)-1;
	const auto Wave=M.PreviewInvasion();
	const auto* Lord=Wave.Units.FindByPredicate([](const auto& U){return U.Company==C::Warlord;});
	if (!TestNotNull(TEXT("Use the real lord's profile"),Lord)) return false;
	const auto& LordStats=Lord->Stats;
	int Fired[int(ETactic::Count)]={};
	for (int Path=0;Path<4;++Path)
	{
		M.Cities[0].School=Path;
		for (int Partner:{1,2})
		{
			// Before changing an entire school, try the same five troops at a higher tier,
			// a warden replacement, a tighter warden formation and the hero's one active order.
			for (int Formation=0;Formation<6;++Formation)
			for (int Foe=0;Foe<(Formation<2 ? 3 : 1);++Foe)
			{
				FBattlefront Setup;
				auto Add=[&](bool Allied,int City,int Slot,int Tier,int Count,float X,float Y,C Kind)
				{
					const auto Stats=Kind==C::Warlord ? LordStats : M.UnitStats(City,Tier,Allied,Kind);
					auto& U=Setup.Units.Add_GetRef({Allied ? City : INDEX_NONE,Tier,Slot,ERaidKind::Unknown,Stats,X,Count*Stats.Health,Y,Count});
					U.Company=Kind;
				};
				Add(true,0,0,3,4,215,-108,M.Graduate(0));
				Add(true,Partner,1,Partner==1 ? 2 : 3,5,356,44,C::Regular);
				const bool Iron=Formation>=3, Cover=Formation>=4;
				Add(true,0,2,Formation<2 ? 2 : 3,5,Cover ? 341 : Formation ? 507 : 260,
					Cover ? -111 : Formation ? 0 : 280,Iron ? C::Warden : C::Regular);
				switch (Foe)
				{
				case 0:
					Add(false,0,0,3,6,899,-207,C::Ranger);
					Add(false,0,1,3,6,899,125,C::Ranger);
					Add(false,0,2,2,5,1080,220,C::Shade);
					break;
				case 1:
					Add(false,2,0,3,9,932,0,C::Regular);
					Add(false,1,1,2,5,1055,0,C::Regular);
					break;
				case 2: Add(false,0,0,1,1,1049,-12,C::Warlord); break;
				}
				Setup.PrepareRanks();
				FString Results;
				for (int Lesson=-1;Lesson<2;++Lesson)
				{
					auto B=Setup;
					if (Lesson!=-1)
					{
						M.Works[0].Alternate=Lesson!=0;
						const auto Links=M.SchoolLinks(B);
						if (!TestTrue(TEXT("The instructor reaches the expected unit at its actual origin"),
							Links.Num()==1 && Links[0].Partner==(Cover ? 2 : 1) && Links[0].Strength==(Cover ? 4 : 5))) return false;
						B.BindSchools(Links);
					}
					if (Formation==5)
					{
						auto Command=M;
						Command.Phase=B.Stage=ERoundStage::Fight;
						Command.Defense.Leader=0;
						Command.Defense.Battle=MoveTemp(B);
						if (!TestTrue(TEXT("The hero changes only the opening delay"),Command.Cast(0))) return false;
						B=MoveTemp(Command.Defense.Battle);
					}
					const auto Result=B.Step(60);
					if (!TestTrue(TEXT("Battle concluded"),Result!=EPhase::Playing)) return false;
					int Alive=0,Remaining=0;
					for (const auto& U:B.Units)
						if (U.Friendly()) Alive+=U.Count();
						else Remaining+=U.HP;
					if (!TestTrue(TEXT("Losses equal the original headcount less survivors"),Alive+B.AlliedLosses==14)) return false;
					if (Formation<2 && Lesson!=-1 && B.Arts[0].Uses>0) ++Fired[int(B.Arts[0].Art)];
					Results+=FString::Printf(TEXT(" | %d/%d/%d/%d/%.2f"),Alive,Remaining,
						Lesson==-1 ? 0 : B.Arts[0].Amount,B.Absorbed,B.FightSeconds);
				}
				UE_LOG(LogTemp,Display,TEXT("School trial %d %d %d %d%s"),Path,Partner,Formation,Foe,*Results);
			}
		}
	}
	for (int I=0;I<int(ETactic::Count);++I)
	{
		UE_LOG(LogTemp,Display,TEXT("School trial fired %d=%d/12"),I,Fired[I]);
		TestTrue(*FString::Printf(TEXT("Lesson %d has a live use case"),I),Fired[I]>0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWSchoolGuestTest,"EntireWorld.Map.FrontierSchoolGuest",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWSchoolGuestTest::RunTest(const FString& Parameters)
{
	TSet<int> Offers;
	for (int Seed=0;Seed<24;++Seed)
	{
		auto M=SchoolWorld(Seed);
		for (int I=0;I<2;++I)
		{
			const auto& Offer=M.Envoys.Route(I);
			Offers.Add(int(M.Tactic(Offer.School,Offer.Alternate)));
		}
		SchoolDawn(M); SchoolDawn(M); SchoolDawn(M);
		const auto& Guest=*M.Envoys.Visitor();
		const auto Art=M.Tactic(Guest.School,Guest.Alternate);
		const auto Kind=Guest.Company;
		auto& Party=M.Leaders[0].Army;
		Party={};
		M.Works[0].Garrison={};
		if (!TestTrue(TEXT("Hire into a real free slot"),M.HireEnvoy(0,1))) return false;
		Party.Put(0,M.Works[0].Garrison[0]);
		M.Works[0].Garrison={};
		Party.Put(1,{0,1,5});
		M.Round=7;
		M.EndDay(); M.Tick(3);
		auto& B=M.Defense.Battle;
		const auto Links=M.SchoolLinks(B);
		if (!TestTrue(TEXT("A tier one city gets one visiting instructor for the advertised night"),
			Links.Num()==1 && Links[0].Visiting && Links[0].Primary==Art && !Links[0].Legendary &&
			Links[0].Strength==3 && Links[0].Mentor==0 && Links[0].Partner==1)) return false;
		auto One=B;
		One.Units[0].HP=One.Units[0].Stats.Health;
		TestTrue(TEXT("A single survivor cannot teach"),M.SchoolLinks(One).IsEmpty());
		auto Large=B;
		Large.Units[0].HP=10*Large.Units[0].Stats.Health;
		TestTrue(TEXT("Previous recruits cannot inflate a guest link"),M.SchoolLinks(Large).Num()==1 && M.SchoolLinks(Large)[0].Strength==3);
		auto Foreign=B;
		Foreign.Units[0].Origin=1;
		TestTrue(TEXT("A company from a different host is ineligible"),M.SchoolLinks(Foreign).IsEmpty());
		auto Day=M;
		Day.DayBattle.Emplace();
		TestTrue(TEXT("Ordinary expedition cannot spend the nightly lesson"),Day.SchoolLinks(B).IsEmpty());
		auto Later=M;
		Later.Round=14;
		TestTrue(TEXT("No standing unlock for the next defense"),Later.SchoolLinks(B).IsEmpty());
		if (!TestTrue(TEXT("Confirmed same links as preview"),M.ConfirmDeployment() && B.Arts.Num()==1 &&
			B.Arts[0].Art==Art && B.InSlot(true,0) && B.InSlot(true,0)->Company==Kind)) return false;
		if (Guest.School==3)
		{
			B.Step(.95f);
			TestTrue(TEXT("Ancient guest can open one gate"),B.Arts[0].Uses==1 && B.InSlot(true,0) && B.InSlot(true,0)->Shifted);
		}
	}
	TestEqual(TEXT("All eight visitor lessons are reachable"),Offers.Num(),8);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWSchoolExchangeTest,"EntireWorld.Map.FrontierSchoolExchange",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWSchoolExchangeTest::RunTest(const FString& Parameters)
{
	using C=ECompany;
	auto M=SchoolWorld();
	M.Liberate(1); M.Liberate(2);
	// A two-city expedition. The knight protects the blade, which carries the knight across the field.
	M.Cities[0].Population=4;
	M.Cities[0].School=1;
	M.Works[0].Built=(1<<7)-1;
	if (!TestTrue(TEXT("Conquered academy converted to the ancient path"),M.Reform(2,3))) return false;
	FBattlefront B;
	auto Add=[&](int City,int Slot,int Tier,C Kind,int X,int Y)
	{
		const auto Stats=M.UnitStats(City,Tier,true,Kind);
		auto& U=B.Units.Add_GetRef({City,Tier,Slot,ERaidKind::Unknown,Stats,float(X),Stats.Health*4,float(Y),4});
		U.Company=Kind;
	};
	Add(0,3,4,C::Vowguard,188,0);
	Add(2,4,3,C::Riftblade,338,0);
	B.Units.Add({INDEX_NONE,1,1,ERaidKind::Raiders,{800,1,85,1000},990,800,0,1});
	const auto Pair=M.SchoolLinks(B);
	if (!TestTrue(TEXT("Reciprocal links use each city's tier"),Pair.Num()==2 && Pair[0].Partner==4 && Pair[0].Strength==5 &&
		Pair[1].Partner==3 && Pair[1].Strength==4)) return false;
	auto Together=B;
	Together.PrepareRanks();
	Together.BindSchools(Pair);
	Together.Step(.9f);
	TestTrue(TEXT("A protected blade and its escort both crossed the line"),Together.Units[0].X>780 && Together.Units[1].X>780 &&
		Together.Units[1].Barrier>0 && Together.Arts[1].Uses==1);

	// Put an old, lower-tier unit between two instructors, and make both traditions target it.
	B.Units[0].X=112; B.Units[1].X=418;
	Add(1,1,2,C::Regular,254,0);
	const auto Triple=M.SchoolLinks(B);
	if (!TestTrue(TEXT("Two cities can train the same old moon caster"),Triple.Num()==2 && Triple[0].Partner==1 && Triple[1].Partner==1)) return false;
	B.PrepareRanks(); B.BindSchools(Triple);
	B.Step(.9f);
	const auto* Mage=B.InSlot(true,1);
	TestTrue(TEXT("A shared pupil travels with its shield and retains its slow charge"),
		Mage && Mage->X>780 && Mage->Barrier>0 && Mage->Stats.Skill==ECitySkill::Moonfall && Mage->Cooldown>4.f && Mage->Distance<300);
	// A shielded boar should not reflect health loss while it still has a barrier.
	FBattlefront Thorn;
	Thorn.Units.Add({0,3,1,ERaidKind::Unknown,{50,2,85,1000},300,50,0,1,10});
	Thorn.Units[0].Company=C::BriarBoar; Thorn.Units[0].Barrier=15;
	Thorn.Units.Add({INDEX_NONE,1,1,ERaidKind::Raiders,{100,10,100,1000},390,100,0,1});
	Thorn.PrepareRanks();
	Thorn.Step(.05f);
	TestTrue(TEXT("Reflection ignores absorbed damage"),Thorn.Absorbed==10 && Thorn.Units[1].HP==100);
	Thorn.Step(1.f);
	TestTrue(TEXT("Only five actual points are reflected at one fifth"),Thorn.Absorbed==15 && Thorn.Units[1].HP==99);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWSchoolLettersTest,"EntireWorld.Map.FrontierSchoolLetters",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWSchoolLettersTest::RunTest(const FString& Parameters)
{
	int Letters[3]={};
	for (int Seed=0;Seed<24;++Seed)
	{
		auto M=SchoolWorld(Seed);
		SchoolDawn(M); SchoolDawn(M); SchoolDawn(M);
		M.Liberate(1);
		M.Works[0].Garrison={};
		if (!M.HireEnvoy(0,1)) return false;
		const auto School=M.Envoys.Visitor()->School;
		M.Leaders[0].Army={};
		M.Leaders[0].Army.Put(0,M.Works[0].Garrison[0]);
		M.Leaders[0].Army.Put(1,{1,2,5});
		M.Works[0].Garrison={};
		M.Round=7; M.EndDay(); M.Tick(3);
		if (!M.ConfirmDeployment()) return false;
		const auto& Arts=M.Defense.Battle.Arts;
		if (!TestTrue(TEXT("Foreign guest link uses actual origin, not the slot or unit family"),
			Arts.Num()==1 && Arts[0].Link.Visiting && Arts[0].Link.Foreign)) return false;
		// First resolve the unmodified battle all the way to settlement.
		auto Live=M;
		Live.Tick(61);
		const auto& B=Live.Defense.Battle;
		const bool Active=Live.Defense.Won && B.Arts[0].Uses;
		const int Expected=Active ? (B.InSlot(true,0) && B.InSlot(true,1) ? 75 : 50) : 0;
		TestTrue(TEXT("Only a successful live lesson pays after a win"),Live.Phase==ERoundStage::Report &&
			Live.Envoys.ThanksChance==Expected && Live.Tokens[School]==M.Tokens[School]+int(Live.Envoys.ThanksReceived));
		// Isolate the same final roll for local/foreign pairs and for either survival outcome.
		auto Finish=[&](bool Both,bool Foreign,bool Used,bool Won)
		{
			auto Case=M;
			auto& Fight=Case.Defense.Battle;
			Fight.Arts[0].Link.Foreign=Foreign;
			Fight.Arts[0].Uses=Used ? 1 : 0;
			Fight.Units.RemoveAll([=](const auto& U){return U.Friendly()==!Won || (U.Friendly() && !Both && U.Slot==1);});
			Case.Tick(1);
			const int Odds=Won && Used ? 25+25*int(Both)+25*int(Foreign) : 0;
			const bool Gift=Case.Envoys.ThanksReceived;
			TestTrue(TEXT("Post-battle letter is credited exactly once to its advertised school"),
				Case.Envoys.ThanksChance==Odds && (!Gift || Odds>0) && Case.Tokens[School]==M.Tokens[School]+int(Gift));
			Case.Tick(1);
			TestEqual(TEXT("A report cannot pay twice"),Case.Tokens[School],M.Tokens[School]+int(Gift));
			return int(Gift);
		};
		const int Base=Finish(false,false,true,true), One=Finish(true,false,true,true), Two=Finish(true,true,true,true);
		TestTrue(TEXT("Keeping both alive and bringing a foreign recruit never hurt an existing ticket"),
			Base<=One && One<=Two && One==Finish(false,true,true,true));
		TestFalse(TEXT("No letter on defeat"),Finish(true,true,true,false)!=0);
		TestFalse(TEXT("No letter if guest never activated"),Finish(true,true,false,true)!=0);
		Letters[0]+=Base; Letters[1]+=One; Letters[2]+=Two;
	}
	TestTrue(TEXT("The guest reward has all four distinct outcomes"),Letters[0]>0 && Letters[0]<Letters[1] && Letters[1]<Letters[2] && Letters[2]<24);
	UE_LOG(LogTemp,Display,TEXT("Guest letters at 25/50/75 percent: %d/%d/%d of 24 seeds"),Letters[0],Letters[1],Letters[2]);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWSchoolAtlasTest,"EntireWorld.Map.FrontierSchoolAtlas",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWSchoolAtlasTest::RunTest(const FString& Parameters)
{
	auto* Level=UWorld::FindWorldInPackage(LoadPackage(nullptr,TEXT("/Game/Levels/Frontier"),LOAD_None));
	if (!TestNotNull(TEXT("World source for the seven-town exercise"),Level)) return false;
	AEWFrontierBoard* Board=nullptr;
	for (auto Actor:Level->PersistentLevel->Actors)
		if (auto* MatchBoard=Cast<AEWFrontierBoard>(Actor)) Board=MatchBoard;
	if (!TestNotNull(TEXT("Campaign board"),Board)) return false;
	auto* Run=NewObject<UEWRunStateSubsystem>(NewObject<UGameInstance>());
	FSession Session;
	if (!Session.Start(Run,Board->Places,Board->Sites,310,{},ERules::Legions,ELevelSource::Generated)) return false;
	for (auto Mode:{ERealmRegion::Crown,ERealmRegion::Atlas,ERealmRegion::World})
	{
		FRealm M(Session.View().Towns(),Session.View().Camps(),ERealmStart::NewGame,310,Mode);
		M.Wealth=850;
		constexpr int City=6;
		M.Liberate(City);
		M.Liberate(1);
		const int OriginalFamily=M.Cities[City].Family;
		const int Old=M.Cities[City].School;
		const int Target=(Old+1)%4;
		M.Tokens[Target]=1;
		if (Old>=0)
		{
			if (!TestTrue(TEXT("Seventh city inherits an existing academy"),M.Works[City].InheritedSchool && M.Reform(City,Target))) return false;
		}
		else
		{
			if (!TestTrue(TEXT("A tier-two conquest must build its own academy"),!M.Works[City].InheritedSchool && !M.Reform(City,Target) &&
				M.Construct(City,3,Target) && M.Construct(City,4,Target))) return false;
			SchoolDawn(M);
		}
		TestTrue(TEXT("Changing an academy preserves the local family and its power"),M.Cities[City].Family==OriginalFamily && M.Graduate(City)==M.Academies[Target] &&
			M.UnitStats(City,3,true).Skill==M.Cities[City].RealmProfile(3).Skill);
		if (!TestTrue(TEXT("The seventh city can train its new instructors"),M.Recruit(City,4,INDEX_NONE,M.Academies[Target]))) return false;
		FBattlefront Formation;
		auto Add=[&](int Id,int Slot,int X,ECompany Kind)
		{
			const auto Tier=M.Cities[Id].Population;
			const auto Stats=M.UnitStats(Id,Tier,true,Kind);
			Formation.Units.Add({Id,Tier,Slot,ERaidKind::Unknown,Stats,float(X),4*Stats.Health,0,4});
			Formation.Units.Last().Company=Kind;
		};
		Add(City,7,210,M.Academies[Target]); Add(1,5,418,ECompany::Regular);
		const auto Pair=M.SchoolLinks(Formation);
		TestTrue(TEXT("Teaching respects world slot, not atlas family"),Pair.Num()==1 && Pair[0].City==City &&
			Pair[0].Mentor==7 && Pair[0].Partner==5 && Pair[0].Foreign && Pair[0].School()==Target);
		for (int I=M.Round;I<4;++I) SchoolDawn(M);
		TestTrue(TEXT("Visiting companies can be received in a distant town"),M.HireEnvoy(City,1) && M.Envoys.Host==City);
	}
	// A barrier cannot consume a second life or cause a copied wound without a health loss.
	auto Impact=[](int Attack)
	{
		FBattlefront B;
		B.Units.Add({0,1,0,ERaidKind::Unknown,{10,1,80,1000},210,10,0,1,5});
		B.Units[0].Barrier=15;
		B.Units.Add({1,1,1,ERaidKind::Unknown,{100,1,80,1000},140,100,200,1,5});
		B.Units.Add({INDEX_NONE,1,0,ERaidKind::Infantry,{50,Attack,95,1000},300,50,0,1});
		B.Monsters.SecondLife=true;
		B.PrepareRanks();
		B.Monsters.Threads.Add({true,0,1,50});
		B.Step(.05f);
		return B;
	};
	auto Protected=Impact(15);
	TestTrue(TEXT("No chain or death when fully covered"),Protected.Monsters.SecondLife && Protected.Absorbed==15 &&
		Protected.Units[0].HP==10 && Protected.Units[1].HP==100);
	auto Broken=Impact(30);
	TestTrue(TEXT("Second life saves exactly one HP, not the barrier amount"),!Broken.Monsters.SecondLife &&
		Broken.Units[0].HP==1 && Broken.Units[0].Barrier==0 && Broken.Units[1].HP==95);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWSchoolFirstWeekTest,"EntireWorld.Map.FrontierSchoolFirstWeek",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWSchoolFirstWeekTest::RunTest(const FString& Parameters)
{
	// Four opening routes through the actual campaign, without assigning gold, units, tokens, turns or construction.
	for (int Path=0;Path<4;++Path)
	{
		auto M=SchoolWorld(310);
		if (!TestTrue(TEXT("The first hero can return to the starting city"),M.Visit(0,0))) return false;
		M.Tick(3);
		TestEqual(TEXT("Leon is home to lead the garrison"),M.Visitor(0,0),0);
		for (int Node:{1,2,3}) if (!M.Construct(0,Node,Path)) return false;
		if (Path==2)
		{
			TestTrue(TEXT("Shamanism starts short of a charm"),M.Tokens[2]==0 && !M.Construct(0,4,2));
			if (!M.GuideEnvoy(0,1)) return false;
			SchoolDawn(M); SchoolDawn(M); SchoolDawn(M);
			if (!TestTrue(TEXT("The guided visit on seed 310 delivers two charms"),M.TakeSupplies(1) && M.Tokens[2]==2)) return false;
		}
		if (!TestTrue(TEXT("Construction started with ordinary resources"),M.Construct(0,4,Path))) return false;
		SchoolDawn(M);
		const int PriceBefore=M.Wealth;
		const auto Kind=M.Graduate(0);
		if (!TestTrue(TEXT("Four paid instructors within the first week"),Kind==M.Academies[Path] &&
			M.Recruit(0,4,1,Kind) && M.Wealth==PriceBefore-48)) return false;
		if (Path!=2)
		{
			TestTrue(TEXT("Four instructors leave one gold on day two"),M.Round==2 && M.Wealth==1);
			SchoolDawn(M); SchoolDawn(M); SchoolDawn(M);
			if (!TestTrue(TEXT("A visitor can be hired in the new academy town on day five"),M.HireEnvoy(0,1))) return false;
		}
		if (Path==0 || Path==2) TestTrue(TEXT("The alternate lesson can be selected in time"),M.ChooseDoctrine(0,Path,1));
		SchoolDawn(M); SchoolDawn(M);
		if (!TestTrue(TEXT("Ready on day seven"),M.Round==7 && M.CanEndTurn())) return false;
		M.EndDay(); M.Tick(3);
		const auto Preview=M.SchoolLinks(M.Engagement().Battle);
		if (!TestTrue(TEXT("Both kinds of links are available on this opening"),Preview.Num()==(Path==2 ? 1 : 2) && M.ConfirmDeployment())) return false;
		M.Tick(61);
		const auto& B=M.Defense.Battle;
		TestTrue(TEXT("The home army wins, and all original and surviving recruits reconcile"),
			M.Defense.Won && M.Defense.Sent()==(Path==2 ? 27 : 30) && B.AlliedLosses+M.Defense.Survivors(true)==M.Defense.Sent());
		UE_LOG(LogTemp,Display,TEXT("School week %d: day %d gold %d sent %d returned %d instructors %d guest %d"),
			Path,M.Round,M.Wealth,M.Defense.Sent(),M.Defense.Survivors(true),B.Arts[0].Uses,B.Arts.Num()>1 ? B.Arts[1].Uses : -1);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWSchoolLinesTest,"EntireWorld.Map.FrontierSchoolLines",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWSchoolLinesTest::RunTest(const FString& Parameters)
{
	auto M=SchoolWorld();
	auto& Home=M.Cities[0];
	Home.Population=3;
	M.Works[0].Built=(1<<5)-1;
	TSet<FString> Examples;
	for (int Family=0;Family<Atlas::End;++Family)
	{
		Home.Family=Family;
		for (int Path=0;Path<4;++Path)
		{
			const auto& Idea=FRealm::LessonTip(Family,Path);
			TestTrue(TEXT("Each deployment example has a unique action"),Idea.Example && *Idea.Example && !Examples.Contains(FString(Idea.Example)));
			Examples.Add(Idea.Example);
			Home.School=Path;
			M.Works[0].Alternate=Idea.Alternate;
			const auto Kind=M.Graduate(0);
			if (!TestTrue(TEXT("Each path produces its own teacher"),Kind==M.Academies[Path])) return false;
			FBattlefront Front;
			const auto Teacher=M.UnitStats(0,3,true,Kind);
			const auto Student=M.UnitStats(0,3,true);
			Front.Units.Add({0,3,0,ERaidKind::Unknown,Teacher,180,4*Teacher.Health,0,4});
			Front.Units[0].Company=Kind;
			Front.Units.Add({0,3,1,ERaidKind::Unknown,Student,320,5*Student.Health,0,5});
			const auto Links=M.SchoolLinks(Front);
			if (!TestTrue(TEXT("Example can be deployed with the local line in slot 2"),
				Links.Num()==1 && Links[0].Mentor==0 && Links[0].Partner==1 && Links[0].Strength==4 &&
				Links[0].Primary==M.Tactic(Path,Idea.Alternate) && Student.Skill==Home.RealmProfile(3).Skill &&
				Student.Skill!=ECitySkill::None && !Home.RecruitName().IsEmpty())) return false;
		}
	}
	TestEqual(TEXT("One example per family and path"),Examples.Num(),Atlas::End*4);
	return true;
}
#endif
