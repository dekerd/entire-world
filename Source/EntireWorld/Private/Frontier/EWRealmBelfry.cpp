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
	const auto Point=FindSite(Stream,0,false);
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
	H.Gain(Floor);
	if (Floor==BellTop) H.EchoBell=true;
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
