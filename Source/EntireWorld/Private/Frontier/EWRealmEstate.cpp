#include "EW/Frontier/EWRealm.h"
#include <algorithm>

namespace EW::Frontier
{
namespace
{
// Score a clearing once for every use. A road can reach an field, but a
// mine is most useful as a reason to send a settlement spur into the hills.
struct FGroundUse
{
	int Rock=0,Wood=0,Open=0,Water=0,Access=0;

	FGroundUse(const FRealm& World,FVector2D P)
	{
		using G=ERealmGround;
		const FVector2D Samples[]={P,P+FVector2D(420,0),P-FVector2D(420,0),P+FVector2D(0,420),P-FVector2D(0,420)};
		for (const auto Q:Samples)
		{
			const int Weight=Q==P ? 6 : 1;
			const auto Ground=World.Terrain.Ground(Q);
			Rock+=Weight*int(Ground==G::Ridge);
			Wood+=Weight*int(Ground==G::Forest);
			Open+=Weight*int(Ground==G::Plain || Ground==G::Road);
			Water+=int(!World.Terrain.Dry(Q,300));
		}
		double Gap=1500.;
		for (const auto& Road:World.Roads)
			for (const auto Q:Road.Points)
				Gap=FMath::Min(Gap,(FRealmGlobe::Near(Q,P.X)-P).Size());
		Access=10-FMath::RoundToInt(Gap/150.);
	}

	int Fit(EEstate Kind) const
	{
		using E=EEstate;
		switch (Kind)
		{
		case E::Wheat: return Open*6+Water*3+Access;
		case E::Pasture: return Open*4+Wood;
		case E::Village: return Access*3+Water*4+Open;
		case E::Mill: return Open*2+Water*6;
		case E::GoldMine: case E::Iron: return Rock*7-Access;
		case E::Forge: return Access*3+Rock;
		case E::Order: return Access*2+Rock*2;
		case E::Academy: return Access+Water*6;
		case E::Abbey: case E::Shrine: return Wood*4+Water;
		case E::Ruins: return Rock*3+Wood-Access;
		default: return 0;
		}
	}
};

// Keep the deal and the sight lines. Only trade positions inside the same
// town and the same ring. At most 6! pairings, with stable ties.
void MatchGround(FRealm& World,int First,int Count,FVector2D Outpost)
{
	const int Stride=World.Cities.Num();
	auto Site=[&](int I)->FRealmSite& { return World.Sites[First+I*Stride]; };
	int Fit[6][6]{};
	FVector2D Points[6];
	for (int J=0;J<Count;++J)
	{
		Points[J]=Site(J).At;
		const FGroundUse Use(World,Points[J]);
		for (int I=0;I<Count;++I) Fit[I][J]=Use.Fit(Site(I).Kind);
	}
	// Prefer a wheat field within the remaining first-day budget after
	// returning from the outpost. The nearest gate need not be the east one.
	if (First==FRealm::Landmarks)
	{
		const auto Start=World.Approach(0,World.Leaders[0].At);
		const auto Stop=World.Contact(Outpost,Start);
		const auto Back=World.Approach(0,Stop);
		const double Spent=World.TravelCost(Start,Stop)+World.TravelCost(Stop,Back);
		for (int J=0;J<Count;++J)
		{
			const auto Field=World.Contact(Points[J],Back);
			const double Trip=World.TravelCost(Back,Field)+World.TravelCost(Field,World.Approach(0,Field));
			if (Spent+Trip<=World.Leaders[0].Reach()) Fit[0][J]+=1024;
		}
	}
	int Order[]={0,1,2,3,4,5};
	int Best=MIN_int32;
	do
	{
		if (First==FRealm::Landmarks && FMath::Abs(Points[Order[0]].Y-World.Cities[0].At.Y)>=1200.) continue;
		int Score=0;
		for (int I=0;I<Count;++I) Score+=Fit[I][Order[I]];
		if (Score<=Best) continue;
		Best=Score;
		for (int I=0;I<Count;++I) Site(I).At=Points[Order[I]];
	}
	while (std::next_permutation(Order,Order+Count));
}
}

// Borders depend on geography alone, even while a castle is hidden or hostile.
int FRealm::EstateRegion(FVector2D At) const
{
	int Region=INDEX_NONE;
	double Best=DBL_MAX;
	for (int I=0;I<Cities.Num();++I)
	{
		const double D=FRealmGlobe::Distance(At,Cities[I].At);
		if (D<Best) { Best=D; Region=I; }
	}
	return Region;
}

void FRealm::BuildEstates(int32 Seed,FVector2D Outpost)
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
		{E::Abbey,FRealmFunds::Places[1],TEXT("턴당 기적 +1"),15,8},
		{E::Academy,FRealmFunds::Places[0],TEXT("턴당 연구 +1"),15,8},
		{E::Shrine,FRealmFunds::Places[2],TEXT("턴당 부적 +1"),15,10},
		{E::Ruins,FRealmFunds::Places[3],TEXT("턴당 유물 +1"),15,10}
	};
	// Deal equal kinds together across different towns. Six distinct sites
	// per town stay close, with two more per region beyond the initial fog.
	FRandomStream Deal(Seed ^ 0x4ea37);
	E Pairs[]={E::Village,E::Mill,E::GoldMine,E::Iron,E::Forge,E::Abbey};
	for (int I=UE_ARRAY_COUNT(Pairs)-1;I>0;--I) Swap(Pairs[I],Pairs[Deal.RandRange(0,I)]);
	E NearbyRare=E::Academy, DistantRare=E::Order;
	if (Deal.RandRange(0,1)) Swap(NearbyRare,DistantRare);
	const int Count=Cities.Num();
	TArray<E> Deck;
	Deck.Init(E::Wheat,Count);
	for (int I=0;I<Count;++I) Deck.Add(E::Pasture);
	for (int I=0;I<4*Count;++I) Deck.Add(Pairs[(I/2)%UE_ARRAY_COUNT(Pairs)]);
	const int NearCount=Deck.Num();
	const int RareIndex=Deal.RandRange(2*Count,NearCount-1);
	TArray<E> Outer={E::Wheat,Deck[RareIndex],DistantRare};
	Deck[RareIndex]=NearbyRare;
	while (Outer.Num()<Count) Outer.Add(Pairs[Outer.Num()%UE_ARRAY_COUNT(Pairs)]);
	for (int I=Outer.Num()-1;I>0;--I) Outer.Swap(I,Deal.RandRange(0,I));
	Deck.Append(Outer);
	TArray<E> Frontiers={E::Shrine,E::Ruins};
	while (Frontiers.Num()<Count) Frontiers.Add(Deal.RandRange(0,1) ? E::Shrine : E::Ruins);
	for (int I=Frontiers.Num()-1;I>0;--I) Frontiers.Swap(I,Deal.RandRange(0,I));
	Deck.Append(Frontiers);

	FRandomStream R(Seed ^ 0x754b1);
	const int First=Sites.Num();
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
			const auto P=FRealmGlobe::Canonical(Center+Offset);
			if (EstateRegion(P)!=Region || !Terrain.Dry(P,260)) continue;
			if (!Local && FRealmGlobe::Distance(Center,P)<=3300.) continue;
			double Space=FMath::Min3(1600.,SiteSpace(P,Local ? 300. : 2260.),FRealmGlobe::Distance(P,Outpost));
			if (Space<=Score) continue;
			// Prefer clearings off the road so the route remains legible.
			for (const auto& Road:Roads)
				for (const auto& Point:Road.Points)
					Space=FMath::Min(Space,1050.+FVector2D::Distance(P,FRealmGlobe::Near(Point,P.X)));
			if (Space>Score) { Best=P; Score=Space; }
			if (Space>=1600) break;
		}
		Sites.Add({Entry.Name,Entry.Benefit,Best,false,Entry.Kind,Entry.Settlers,Entry.Guards});
	}
	for (int Region=0;Region<Count;++Region)
	{
		MatchGround(*this,First+Region,6,Outpost);
		MatchGround(*this,First+NearCount+Region,2,Outpost);
	}
}

bool FRealm::CanSettle(int Site,int City) const
{
	if (Title || Transition.Active() || Phase!=ERoundStage::Manage || EncounterHero>=0 ||
		!Sites.IsValidIndex(Site) || !Cities.IsValidIndex(City) || !Cities[City].Friendly) return false;
	const auto& S=Sites[Site];
	return S.Estate() && !S.Guards && S.City==INDEX_NONE && Territory.Known(S.At) && EstateRegion(S.At)==City &&
		Works[City].Available()>=S.Settlers;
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

FEstateYield FRealm::Yield(int City,int Settling) const
{
	using E=EEstate;
	FEstateYield Y;
	for (const auto& Site:Sites)
		if (Site.City==City && Site.Estate()) { ++Y.Counts[int(Site.Kind)]; ++Y.Total; }
	int Departures=0;
	if (Settling>=0 && CanSettle(Settling,City))
	{
		const auto& S=Sites[Settling];
		++Y.Counts[int(S.Kind)];
		++Y.Total;
		Departures=S.Settlers;
	}
	const int Agriculture=2*Y.Count(E::Wheat)+4*Y.Count(E::Village);
	Y.Growth=(Works[City].Rate()+Agriculture*(2+Y.Count(E::Mill))/2)*(Y.Granary() ? 2 : 1);
	Y.Harvest=Y.Growth-Works[City].Rate();
	Y.Gold=Works[City].Income(Departures)+5*Y.Count(E::GoldMine);
	if (Works[City].Has(EDistrict::Granary)) Y.Growth+=4+2*Y.Count(E::Wheat);
	if (Works[City].Has(EDistrict::Exchange)) Y.Gold+=4+2*Y.Total;
	if (UsesCraft(City,EGuild::Settlers)) Y.Growth+=3;
	if (UsesCraft(City,EGuild::Exchange)) Y.Gold+=2*FMath::Min(3,Y.Total);
	if (UsesCraft(City,EGuild::Caravan)) Y.Gold+=4;
	CollectFields(City,Y);
	return Y;
}

FUnitProfile FRealm::UnitStats(int City,int Tier,bool Friendly,ECompany Kind,int School) const
{
	const auto& C=Cities[City];
	auto Stats=Kind==ECompany::Regular ? C.RealmProfile(Tier,School) : CompanyInfo(Kind).Grades[Tier-1];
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
	if (Kind==ECompany::Regular)
	{
		if (Tier<=2 && UsesCraft(City,EGuild::Militia)) Stats.Health+=4;
		if (Tier>=3 && UsesCraft(City,EGuild::Runes)) Stats.Attack+=2;
		if (UsesCraft(City,EGuild::Focus)) Stats.ScaleInterval(90);
	}
	if (IsBeast(Kind) && UsesCraft(City,EGuild::Wild)) { Stats.Health+=6; ++Stats.Attack; }
	if (Stats.Range<=150)
	{
		if (UsesCraft(City,EGuild::Armor)) Stats.Health+=5;
		if (UsesCraft(City,EGuild::Hunt)) Stats.ScaleInterval(88);
	}
	else if (UsesCraft(City,EGuild::Scouts)) Stats.Range+=45;
	if (UsesCraft(City,EGuild::Alloy)) ++Stats.Attack;
	return Stats;
}
}
