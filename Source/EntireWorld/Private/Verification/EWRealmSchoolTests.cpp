#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "EW/Frontier/EWRealm.h"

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
#endif
