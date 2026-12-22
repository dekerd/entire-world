#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
// Borders depend on geography alone, even while a castle is hidden or hostile.
int FRealm::EstateRegion(FVector2D At) const
{
	int Region=INDEX_NONE;
	double Best=DBL_MAX;
	for (int I=0;I<Cities.Num();++I)
	{
		const double D=FGlobe::Distance(At,Cities[I].At);
		if (D<Best) { Best=D; Region=I; }
	}
	return Region;
}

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
		{E::Academy,TEXT("연구소"),TEXT("턴당 연구 +1"),15,8},
		{E::Shrine,TEXT("당집"),TEXT("턴당 부적 +1"),15,10},
		{E::Ruins,TEXT("발굴지"),TEXT("턴당 유물 +1"),15,10}
	};
	// Deal equal kinds together across different towns. Six distinct sites
	// per town stay close, with two more per region beyond the initial fog.
	FRandomStream Deal(Seed ^ 0x4ea37);
	E Pairs[]={E::Village,E::Mill,E::GoldMine,E::Iron,E::Forge,E::Abbey};
	for (int I=UE_ARRAY_COUNT(Pairs)-1;I>0;--I) Swap(Pairs[I],Pairs[Deal.RandRange(0,I)]);
	E NearbyRare=E::Academy, DistantRare=E::Order;
	if (Deal.RandRange(0,1)) Swap(NearbyRare,DistantRare);
	TArray<E> Deck={E::Wheat,E::Wheat,E::Wheat,E::Pasture,E::Pasture,E::Pasture};
	for (E Kind:Pairs) { Deck.Add(Kind); Deck.Add(Kind); }
	const int RareIndex=Deal.RandRange(6,Deck.Num()-1);
	E Outer[]={E::Wheat,Deck[RareIndex],DistantRare};
	Deck[RareIndex]=NearbyRare;
	for (int I=UE_ARRAY_COUNT(Outer)-1;I>0;--I) Swap(Outer[I],Outer[Deal.RandRange(0,I)]);
	const int NearCount=Deck.Num();
	Deck.Append(Outer,UE_ARRAY_COUNT(Outer));
	E Frontiers[]={E::Shrine,E::Ruins,Deal.RandRange(0,1) ? E::Shrine : E::Ruins};
	for (int I=UE_ARRAY_COUNT(Frontiers)-1;I>0;--I) Swap(Frontiers[I],Frontiers[Deal.RandRange(0,I)]);
	Deck.Append(Frontiers,UE_ARRAY_COUNT(Frontiers));

	FRandomStream R(Seed ^ 0x754b1);
	for (int I=0;I<Deck.Num();++I)
	{
		const auto& Entry=Types[int(Deck[I])-1];
		check(Entry.Kind==Deck[I]);
		const int Region=I%Cities.Num();
		const auto Center=Cities[Region].At;
		const bool Local=I<NearCount;
		FVector2D Best=Center;
		double Score=-DBL_MAX;
		const double Rotation=R.FRand()*UE_DOUBLE_PI*2.;
		for (int Try=0;Try<96;++Try)
		{
			// Fit the projection between the top bar and the selected army.
			// Use spherical distances for movement and fog, including at the seam.
			const double Angle=Rotation+(Try%8+R.FRand())*UE_DOUBLE_PI/4.;
			const double Radius=Local ? R.FRandRange(1660.f,2820.f) : R.FRandRange(3800.f,5650.f);
			FVector2D Offset(FMath::Cos(Angle)*Radius,FMath::Sin(Angle)*Radius);
			if (Local)
			{
				Offset.Y*=.84;
				if ((FMath::Abs(Offset.X)<=875 && Offset.Y<930 && Offset.Y>-1580) ||
					Offset.Y>1370 || (I==0 && FMath::Abs(Offset.Y)>=1200)) continue;
			}
			const auto P=FGlobe::Canonical(Center+Offset);
			if (EstateRegion(P)!=Region) continue;
			double Space=FMath::Min(1600.,FGlobe::Pole-FMath::Abs(P.Y));
			for (const auto& City:Cities)
				Space=FMath::Min(Space,FGlobe::Distance(P,City.At)-(Local ? 300. : 2260.));
			for (const auto& S:Sites) Space=FMath::Min(Space,FGlobe::Distance(P,S.At));
			for (const auto& H:Leaders) Space=FMath::Min(Space,FGlobe::Distance(P,H.At));
			if (Space<=Score) continue;
			// Prefer clearings off the road so the route remains legible.
			for (const auto& Road:Roads)
				for (const auto& Point:Road.Points)
					Space=FMath::Min(Space,1050.+FVector2D::Distance(P,FGlobe::Near(Point,P.X)));
			if (Space>Score) { Best=P; Score=Space; }
			if (Space>=1600) break;
		}
		Sites.Add({Entry.Name,Entry.Benefit,Best,false,Entry.Kind,Entry.Settlers,Entry.Guards});
	}
}

bool FRealm::CanSettle(int Site,int City) const
{
	if (Title || Transition.Active() || Phase!=ERoundStage::Manage || EncounterHero>=0 ||
		!Sites.IsValidIndex(Site) || !Cities.IsValidIndex(City) || !Cities[City].Friendly) return false;
	const auto& S=Sites[Site];
	return S.Estate() && !S.Guards && S.City==INDEX_NONE && Territory.Known(S.At) && EstateRegion(S.At)==City &&
		Works[City].Residents-S.Settlers>=FCityWorks::CivilianFloor;
}

bool FRealm::Annex(int Site,int City)
{
	if (!CanSettle(Site,City)) return false;
	auto& S=Sites[Site];
	Works[City].Residents-=S.Settlers;
	S.City=City;
	if (IsBeast(S.Habitat())) S.Recruits=HabitatLimit;
	ConnectEstate(Site,City);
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
	if (Works[City].Has(EDistrict::Granary)) Y.Growth+=4+2*Y.Count(E::Wheat);
	if (Works[City].Has(EDistrict::Exchange)) Y.Gold+=4+2*Y.Total;
	return Y;
}

FUnitProfile FRealm::UnitStats(int City,int Tier,bool Friendly,ECompany Kind) const
{
	const auto& C=Cities[City];
	auto Stats=Kind==ECompany::Regular ? C.RealmProfile(Tier) : CompanyInfo(Kind).Grades[Tier-1];
	// Fold space without changing melee/ranged classification.
	if (Kind==ECompany::Regular && Tier>=3 && C.School==3) Stats.Range+=40;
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
