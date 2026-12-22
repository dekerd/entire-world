#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
namespace
{
// Keep the enemy's formation intact as it supplies troops and grows.
bool IsRecruit(const FRealmStack& S,const FRealmStack& Key)
{
	return S.Count>0 && S.Fits(Key);
}

int NativeSlot(const FRealmArmy& Army,const FRealmStack& Key,bool Largest)
{
	int Best=INDEX_NONE;
	for (int I=0;I<FRealmArmy::Size;++I)
	{
		const auto& S=Army[I];
		if (!IsRecruit(S,Key)) continue;
		if (Best==INDEX_NONE || (Largest ? S.Count>Army[Best].Count : S.Count<Army[Best].Count)) Best=I;
	}
	return Best;
}

void DetachColumn(FRealmArmy& Army,const FRealmStack& Key,int Count)
{
	for (int I=0;I<Count;++I) Army.Take(NativeSlot(Army,Key,true),1);
}

bool HasEmberTarget(const FRealmArmy& Army)
{
	if (Army.Groups()<2) return false;
	for (const auto& S:Army.Stacks)
		if (S.Count>=FCityTactic::EmberMinimum) return true;
	return false;
}
}

FRealmArmy FRealm::SiegeGuard(int City,bool AfterDispatch) const
{
	auto Army=Works[City].Garrison;
	if (AfterDispatch && City==RaidCity && !Column.Count)
		DetachColumn(Army,NativeStack(City,Cities[City].Population,1),RaidCount());
	return Army;
}

const TCHAR* FRealm::SiegeSpecialty(int City,int Hero) const
{
	if (!Cities.IsValidIndex(City)) return TEXT("");
	const int Tier=Cities[City].Population;
	const auto Army=SiegePlan(Hero,City).Defenders;
	if (!Army.Total()) return TEXT("수비대 없음");
	if (Works[City].EverHeld && !Army.RegularsFrom(City)) return TEXT("다른 부대가 성을 지킵니다");
	const auto Profile=UnitStats(City,Tier,false);
	if (Profile.Skill!=ECitySkill::Rekindle) return Profile.Specialty();
	if (!HasEmberTarget(Army)) return TEXT("불씨 꺼짐  ·  불씨를 받을 부대가 없음  (최소 4명)");
	if (City==RaidCity && !Column.Count && RaidCount())
	{
		if (!HasEmberTarget(SiegePlan(Hero,City,true).Defenders)) return TEXT("불씨  ·  4명 이상인 부대가 전멸하면 일부 복귀  ·  출병 후에는 불씨 꺼짐");
	}
	return Profile.Specialty();
}

void FRealm::PlanRaid(int First)
{
	RaidCity=INDEX_NONE;
	Column={};
	for (int I=0;I<Cities.Num();++I)
	{
		const int Id=(First+I)%Cities.Num();
		if (Cities[Id].Friendly) continue;
		RaidCity=Id;
		break;
	}
}

namespace
{
int DayAtCost(int Round,const FCommander& H,double Effort)
{
	// A borrowed mount expires at dawn. Permanent equipment and today's partial step still count.
	const double Left=Effort-H.Reach();
	const double PerDay=(H.MaxMovement()-H.Riding)*FCommander::StepDistance;
	return Round+FMath::Max(0,FMath::CeilToInt((Left-.0001)/PerDay));
}
}

int FRealm::ArrivalDay(int Hero,int City) const
{
	if (!HasHero(Hero) || !Cities.IsValidIndex(City) || Leaders[Hero].Remaining) return INDEX_NONE;
	const auto& H=Leaders[Hero];
	const auto Route=RouteTo(Hero,Approach(City,H.At),City);
	return Route.Reachable ? DayAtCost(Round,H,Route.Cost()) : INDEX_NONE;
}

int FRealm::VisitDay(int Hero,int Site) const
{
	if (!HasHero(Hero) || !Available(Site) || !Territory.Known(Sites[Site].At) || Leaders[Hero].Remaining) return INDEX_NONE;
	const auto Route=RouteTo(Hero,VisitPoint(Hero,Site));
	return Route.Reachable ? DayAtCost(Round,Leaders[Hero],Route.Cost()) : INDEX_NONE;
}

TOptional<FRealmCrossing> FRealm::EarlierCrossing(int Hero,int City) const
{
	if (!CanAssault(Hero,City)) return {};
	const auto& H=Leaders[Hero];
	if (H.Remaining || H.Movement==0) return {};
	const auto DirectRoute=RouteTo(Hero,Approach(City,H.At),City);
	if (!DirectRoute.Reachable) return {};
	double Best=DirectRoute.Cost();
	const int Direct=DayAtCost(Round,H,Best);
	if (Direct<=Round) return {};
	TOptional<FRealmCrossing> Route;
	for (const auto& Road:Roads)
		for (const auto& P:Road.Points)
		{
			// Do not reveal a bridge from a forecast, or suggest a detour that saves only part of a day.
			if (!Territory.Known(P) || Terrain.Ground(P)!=ERealmGround::Bridge || FRealmGlobe::Distance(H.At,P)<1.) continue;
			// Distances are lower bounds for both legs. Do not search remote bridges.
			if (FRealmGlobe::Distance(H.At,P)+FRealmGlobe::Distance(P,Cities[City].At)-CityReach>=Best) continue;
			const bool ForestPath=H.Gift(EWonder::Lantern);
			const double ToBridge=TravelCost(H.At,P,ForestPath);
			if (ToBridge>=Best) continue;
			const double Total=ToBridge+TravelCost(P,Approach(City,P),ForestPath);
			if (Total>=Best) continue;
			const int Arrival=DayAtCost(Round,H,Total);
			if (Arrival>=Direct) continue;
			Route=FRealmCrossing{P,Arrival};
			Best=Total;
		}
	return Route;
}

int FRealm::RaidCount() const
{
	if (TurnsToWave()<=3) return Column.Count;
	if (RaidCity<0 || Cities[RaidCity].Friendly) return 0;
	const auto Native=NativeStack(RaidCity,Cities[RaidCity].Population,1);
	int Available=0;
	for (const auto& S:Works[RaidCity].Garrison.Stacks)
		if (IsRecruit(S,Native)) Available+=S.Count;
	// Never empty a keep, even after a costly siege. One marching stack takes one field slot.
	return FMath::Clamp(Available-1,0,FMath::Min(2+Week(),FUnitProfile::FrontRank));
}

void FRealm::SendRaid()
{
	const int Count=RaidCount();
	if (!Count) return;
	const int Tier=Cities[RaidCity].Population;
	Column=NativeStack(RaidCity,Tier,Count);
	ColumnStats=UnitStats(RaidCity,Tier,false,Column.Company,Column.School);
	DetachColumn(Works[RaidCity].Garrison,Column,Count);
}

void FRealm::ResupplyRaid()
{
	if (RaidCity<0 || Cities[RaidCity].Friendly) return;
	auto& Army=Works[RaidCity].Garrison;
	const int Tier=Cities[RaidCity].Population;
	const auto Recruit=NativeStack(RaidCity,Tier,1);
	const int Ranks=Atlas::Origin(Cities[RaidCity].Family).Groups;
	for (int I=0;I<=Column.Count;++I)
	{
		int Slot=NativeSlot(Army,Recruit,false);
		if (Army.Groups()<Ranks)
		{
			for (int J=0;J<FRealmArmy::Size;++J)
				if (!Army[J].Count) { Slot=J; break; }
		}
		if (Slot==INDEX_NONE) Slot=Army.FindSlot(Recruit);
		if (Slot==INDEX_NONE) break;
		Army.Put(Slot,Recruit);
	}
}

FBattlefront FRealm::PreviewInvasion() const
{
	FBattlefront Wave;
	const int Total=6+2*(Week()-1);
	const int Count=RaidCount();
	Wave.EnemyTotal=Total-Count;
	Wave.Breakers=Total/10;
	SpawnVanguard(Wave,Count ? 1 : 0);
	if (Count)
	{
		const int Tier=Column.Count ? Column.Tier : Cities[RaidCity].Population;
		const auto Stats=Column.Count ? ColumnStats : UnitStats(RaidCity,Tier,false);
		const int Slot=Wave.Units.Num();
		const auto P=FBattlefront::Formation(Slot,Slot+1,false,Stats.Range>150);
		Wave.Units.Add({INDEX_NONE,Tier,Slot,ERaidKind::Infantry,Stats,float(P.X),Count*Stats.Health,float(P.Y),Count});
		Wave.Units.Last().EnemyFamily=RaidCity;
	}
	Wave.EnemyTotal=Total;
	Wave.Stage=ERoundStage::Draft;
	return Wave;
}
}
