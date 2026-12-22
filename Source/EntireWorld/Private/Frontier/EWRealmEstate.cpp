#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
void FRealm::BuildEstates(int32 Seed)
{
	using E=EEstate;
	struct FEntry { E Kind; const TCHAR* Name; const TCHAR* Benefit; int Settlers, Guards; };
	static constexpr FEntry Types[]={
		{E::Wheat,TEXT("밀밭"),TEXT("턴당 인구 +2명"),5,4},
		{E::Village,TEXT("농촌 마을"),TEXT("턴당 인구 +4명"),10,6},
		{E::Pasture,TEXT("목장"),TEXT("4단계 이상 공격 속도 +10%"),10,7},
		{E::Mill,TEXT("풍차"),TEXT("농업 인구 증가량 +50%"),15,8},
		{E::GoldMine,TEXT("금광"),TEXT("턴당 골드 +5"),15,9},
		{E::Iron,TEXT("철광산"),TEXT("근접 유닛 체력 +5"),15,8},
		{E::Forge,TEXT("대장간"),TEXT("유닛 공격력 +1"),20,10},
		{E::Order,TEXT("기사단 성채"),TEXT("4단계 이상 공격력 +3"),30,15},
		{E::Abbey,TEXT("수도원"),TEXT("턴당 기적 +1"),15,8},
		{E::Academy,TEXT("연구소"),TEXT("턴당 연구 +1"),15,8}
	};
	// Keep the first field within sight. Shuffle the remaining sites across
	// the three regions independently of the campaign map's random stream.
	FRandomStream R(Seed ^ 0x4ea37);
	int Deck[]={0,1,2,3,4,5,6,7,8,9,0,0,0,1,2,2,3,4,5,6,8};
	for (int I=UE_ARRAY_COUNT(Deck)-1;I>1;--I) Swap(Deck[I],Deck[R.RandRange(1,I)]);
	for (int I=0;I<int(UE_ARRAY_COUNT(Deck));++I)
	{
		const auto& Entry=Types[Deck[I]];
		const auto Center=Cities[I%Cities.Num()].At;
		FVector2D Best=Center;
		double Score=-1;
		const int Side=R.RandRange(0,1);
		for (int Try=0;Try<100;++Try)
		{
			const double Angle=I ? R.FRandRange(0.f,2.f*PI) : R.FRandRange(-.53f,.53f)+((Try+Side)%2 ? UE_DOUBLE_PI : 0.);
			const double Radius=I ? R.FRandRange(2050.f,5700.f) : R.FRandRange(1870.f,2240.f);
			const auto P=FGlobe::Canonical(Center+FVector2D(FMath::Cos(Angle),FMath::Sin(Angle))*Radius);
			double Space=FGlobe::Pole-FMath::Abs(P.Y);
			for (const auto& City:Cities) Space=FMath::Min(Space,FGlobe::Distance(P,City.At)-450.);
			for (const auto& S:Sites) Space=FMath::Min(Space,FGlobe::Distance(P,S.At));
			for (const auto& H:Leaders) Space=FMath::Min(Space,FGlobe::Distance(P,H.At));
			if (Space>Score) { Best=P; Score=Space; }
			if (Space>=1500) break;
		}
		Sites.Add({Entry.Name,Entry.Benefit,Best,false,Entry.Kind,Entry.Settlers,Entry.Guards});
	}
}

bool FRealm::CanSettle(int Site,int City) const
{
	if (Title || Transition.Active() || Phase!=ERoundStage::Manage || EncounterHero>=0 ||
		!Sites.IsValidIndex(Site) || !Cities.IsValidIndex(City) || !Cities[City].Friendly) return false;
	const auto& S=Sites[Site];
	return S.Estate() && !S.Guards && S.City==INDEX_NONE && Territory.Known(S.At) &&
		Works[City].Residents-S.Settlers>=FCityWorks::CivilianFloor;
}

bool FRealm::Annex(int Site,int City)
{
	if (!CanSettle(Site,City)) return false;
	auto& S=Sites[Site];
	Works[City].Residents-=S.Settlers;
	S.City=City;
	// Negative destinations keep spurs out of the castle-to-castle march graph.
	auto& Road=Roads.AddDefaulted_GetRef();
	Road.A=City;
	Road.B=-1-Site;
	const auto Start=Cities[City].At;
	const double Bend=FMath::Min(540.,FGlobe::Distance(Start,S.At)*.11)*(Site%2 ? 1 : -1);
	const int Steps=FMath::Max(24,FMath::CeilToInt(FGlobe::Distance(Start,S.At)/95.));
	for (int I=0;I<Steps;++I)
	{
		const double T=double(I)/Steps;
		const auto P=FGlobe::Along(Start,S.At,T);
		const auto D=FGlobe::Heading(P,S.At);
		const double Offset=Bend*FMath::Sin(UE_DOUBLE_PI*T)*(1.+.45*FMath::Cos(3*UE_DOUBLE_PI*T));
		Road.Points.Add(FGlobe::Canonical(P+FVector2D(-D.Y,D.X)*Offset));
	}
	Road.Points.Add(S.At);
	Started=true;
	return true;
}

FEstateYield FRealm::Yield(int City) const
{
	using E=EEstate;
	FEstateYield Y;
	for (const auto& Site:Sites)
		if (Site.City==City && Site.Estate()) { ++Y.Counts[int(Site.Kind)]; ++Y.Total; }
	const int Agriculture=2*Y.Count(E::Wheat)+4*Y.Count(E::Village);
	Y.Growth=(Works[City].Rate()+Agriculture*(2+Y.Count(E::Mill))/2)*(Y.Granary() ? 2 : 1);
	Y.Gold=Works[City].Income()+5*Y.Count(E::GoldMine);
	return Y;
}

FUnitProfile FRealm::UnitStats(int City,int Tier,bool Friendly) const
{
	const auto& C=Cities[City];
	auto Stats=C.Profile(Tier,Tier>=3 ? C.School : -1,1);
	if (C.Friendly!=Friendly) return Stats;
	const auto Y=Yield(City);
	Stats.Attack+=Y.Count(EEstate::Forge);
	if (Tier>=4)
	{
		Stats.Attack+=3*Y.Count(EEstate::Order);
		Stats.IntervalMs=Stats.IntervalMs*100/(100+10*Y.Count(EEstate::Pasture));
		if (Y.Cavalry()) Stats.Health+=Stats.Health/2;
	}
	if (Stats.Range<=150)
	{
		Stats.Health+=5*Y.Count(EEstate::Iron);
		if (Y.Arsenal()) Stats.Attack=(Stats.Attack*13+5)/10;
	}
	return Stats;
}
}
