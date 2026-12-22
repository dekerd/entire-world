#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
FRealmArmy FRealm::BellGuard(int Floor)
{
	FRealmArmy Guard;
	switch (Floor)
	{
	case 1:
		Guard.Put(0,{0,2,4,ECompany::Warden});
		Guard.Put(1,{0,2,4,ECompany::Ranger});
		break;
	case 2:
		Guard.Put(0,{0,3,5,ECompany::Lancer});
		Guard.Put(1,{0,3,4,ECompany::Frost});
		Guard.Put(2,{0,3,3,ECompany::Riftblade});
		break;
	case BellTop:
		Guard.Put(0,{0,3,6,ECompany::Vowguard});
		Guard.Put(1,{0,3,5,ECompany::Medium});
		Guard.Put(2,{0,3,5,ECompany::Astronomer});
		Guard.Put(3,{0,3,4,ECompany::Alchemist});
		break;
	}
	return Guard;
}

int FRealm::BellGold(int Floor)
{
	constexpr int Purse[]={0,40,100,180};
	return Floor>=0 && Floor<=BellTop ? Purse[Floor] : 0;
}

void FRealm::BuildBelfry(int32 Seed)
{
	FRandomStream Stream(Seed ^ 0x159b32);
	// Some towers are a short diversion en route to a siege. Others are a
	// separate expedition or a prize between the two outer castles.
	const int Mode=Stream.RandRange(0,2);
	const bool Beyond=Mode==2 && Roads.Num()>2 && Roads[2].Connects(1,2);
	const auto& Road=Roads[Beyond ? 2 : Stream.RandRange(0,1)];
	const auto Start=Cities[Road.A].At;
	const auto End=Cities[Road.B].At;
	const auto Origin=Road.A==0 ? Approach(0,Leaders[0].At) : Start;
	const double Direct=TravelCost(Origin,Approach(Road.B,Origin));
	const double Desired=FCommander::StepDistance*(Mode==0 ? 1. : Beyond ? 3. : 8.);
	FVector2D Point=FindSite(Stream,Road.A,false);
	double Best=-DBL_MAX;
	auto Consider=[&](FVector2D P)
	{
		if (!Terrain.Dry(P,260) || FGlobe::Distance(P,Cities[0].At)<3500.) return;
		const double Space=SiteSpace(P,1340.);
		if (Space<=900.) return;
		double Offset=DBL_MAX;
		for (const auto& Path:Roads)
			for (const auto Q:Path.Points)
				Offset=FMath::Min(Offset,(FGlobe::Near(Q,P.X)-P).Size());
		if (Offset<540.) return;
		const auto Stop=Contact(P,Origin);
		const double Extra=TravelCost(Origin,Stop)+TravelCost(Stop,Approach(Road.B,Stop))-Direct;
		const double Distance=FMath::Min(Offset,3000.);
		const auto Ground=Terrain.Ground(P);
		const double Score=FMath::Min(1500.,Space)-FMath::Abs(Extra-Desired)
			-.38*FMath::Abs(Distance-(Mode==1 ? 2030. : 1100.))
			+(Ground==ERealmGround::Ridge || Ground==ERealmGround::Forest ? 320. : 0.);
		if (Score>Best) { Best=Score; Point=P; }
	};
	Consider(Point);
	for (int I=0;I<56;++I)
	{
		const auto At=Road.At(Stream.FRandRange(.29f,.76f));
		const auto D=FGlobe::Heading(At,End);
		const double Side=Stream.FRandRange(810.f,Mode==1 ? 3980.f : 2440.f)*(I%2 ? 1. : -1.);
		Consider(FGlobe::Canonical(At+FVector2D(-D.Y,D.X)*Side));
	}
	auto& Tower=Sites.AddDefaulted_GetRef();
	Tower.Name=TEXT("검은 종탑");
	Tower.At=Point;
	Tower.BellFloor=1;
	Tower.Guardians=BellGuard(Tower.BellFloor);
	Tower.Guards=Tower.Guardians.Total();
}

bool FRealm::Ascend(int Hero,int Site)
{
	if (!DayBattle || Phase!=ERoundStage::Report || Transition.Active() || !Sites.IsValidIndex(Site) ||
		DayBattle->Leader!=Hero || DayBattle->Site!=Site || !DayBattle->Won || !Leaders[Hero].Total()) return false;
	auto& Tower=Sites[Site];
	if (!Tower.Belfry() || Tower.Taken || Tower.BellFloor>=BellTop) return false;
	// Reuse exactly the survivors of this visit. No map turn, city refill or cash-out between floors.
	Transition={INDEX_NONE,false,false,Hero};
	Transition.Site=Site;
	return true;
}

void FRealm::ClaimBelfry(const FDefense& Encounter)
{
	auto& Tower=Sites[Encounter.Site];
	if (Tower.Taken) return;
	Tower.Taken=true;
	const int Floor=Tower.BellFloor;
	Wealth+=BellGold(Floor);
	auto& H=Leaders[Encounter.Leader];
	H.Journal.Add({Encounter.Site,Round});
	H.Gain(Floor);
	if (Floor==BellTop) H.Receive(EHeroGear::EchoBell);
	if (Floor>=2) H.Growth.Add(EHeroSource::Belfry,H.Level);
	Tower.Benefit=Floor==BellTop ? TEXT("메아리 종 획득") : TEXT("전리품 회수");
}

void FRealm::SettleBelfry(const FDefense& Encounter)
{
	auto& Tower=Sites[Encounter.Site];
	if (Encounter.Won)
	{
		Tower.Guardians={};
		Tower.Guards=0;
		if (Tower.BellFloor==BellTop) ClaimBelfry(Encounter);
	}
	else
	{
		// Keep the lost floor available for the report until returning to the map.
		Tower.Reopens=Round+(DaysPerWeek-(Round-1)%DaysPerWeek);
	}
}
}
