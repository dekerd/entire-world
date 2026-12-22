#include "EW/Frontier/EWRealm.h"
#include "EWLevelLayout.h"

namespace EW::Frontier
{
FVector2D FRealmRoad::At(double Progress) const
{
	const double Index=FMath::Clamp(Progress,0.,1.)*(Points.Num()-1);
	const int I=FMath::Min(FMath::FloorToInt(Index),Points.Num()-2);
	return FGlobe::Along(Points[I],Points[I+1],Index-I);
}

const FRealmRoad* FRealm::MarchRoad() const
{
	return Roads.FindByPredicate([this](const auto& Road){ return Road.Connects(Source,Destination); });
}

FVector2D FRealm::MarchPoint(double Ahead) const
{
	const double T=FMath::Clamp(1.-March/12.+Ahead,0.,1.);
	if (const auto* Road=MarchRoad()) return Road->At(Source==Road->A ? T : 1.-T);
	return FGlobe::Along(Cities[Source].At,Cities[Destination].At,T);
}

void FRealm::ConnectEstate(int Site,int City)
{
	const auto End=Sites[Site].At;
	const auto Castle=Cities[City].At;
	FVector2D Start=Castle;
	// Prefer a fork outside the castle. Only open a new exit on the
	// unserved side of town when branching would require doubling back.
	double Best=FGlobe::Distance(Castle,End)*1.15;
	for (const auto& Path:Roads)
	{
		if (Path.A!=City && Path.B!=City) continue;
		for (int I=0;I<Path.Points.Num();++I)
		{
			const auto P=Path.Points[Path.A==City ? I : Path.Points.Num()-1-I];
			if (EstateRegion(P)!=City) break;
			if (FGlobe::Distance(P,Castle)<550) continue;
			if (Path.B<0 && FGlobe::Distance(P,Path.Points.Last())<280) continue;
			const double D=FGlobe::Distance(P,End);
			if (D<Best) { Best=D; Start=P; }
		}
	}
	// Negative destinations keep spurs out of the castle-to-castle march graph.
	auto& Spur=Roads.AddDefaulted_GetRef();
	Spur.A=City;
	Spur.B=-1-Site;
	const double Length=FGlobe::Distance(Start,End);
	const int Steps=FMath::Max(4,FMath::CeilToInt(Length/85.));
	const double Bend=FMath::Min(225.,Length*.09)*(Site%2 ? 1 : -1);
	Spur.Points.Add(Start);
	for (int I=1;I<Steps;++I)
	{
		const double T=double(I)/Steps;
		const auto P=FGlobe::Along(Start,End,T);
		const auto D=FGlobe::Heading(P,End);
		const double Offset=Bend*FMath::Sin(UE_DOUBLE_PI*T)*(1.+.32*FMath::Cos(3*UE_DOUBLE_PI*T));
		const auto Q=FGlobe::Canonical(P+FVector2D(-D.Y,D.X)*Offset);
		Spur.Points.Add(EstateRegion(Q)==City ? Q : P);
	}
	Spur.Points.Add(End);
	Terrain.OpenRoad(Spur);
}

// EW: DP-RANDOMMAP
void FRealm::BuildRoads(int32 Seed)
{
	// The first two sites sit beside the two opening corridors. Keep the road
	// close enough to reveal each landmark without drawing through its stones.
	auto Connect=[&](int A,int B,int Landmark)
	{
		auto& Road=Roads.AddDefaulted_GetRef();
		Road.A=A;
		Road.B=B;
		const auto Start=Cities[A].At, End=Cities[B].At;
		FRandomStream Random(Seed ^ (A*17041+B*57859));
		const auto Mid=FGlobe::Along(Start,End,.5);
		const auto D=FGlobe::Heading(Mid,End);
		const FVector2D Normal(-D.Y,D.X);
		const double Side=Landmark<0 ? 0. : FVector2D::DotProduct(FGlobe::Near(Sites[Landmark].At,Mid.X)-Mid,Normal);
		const double Sign=Side>=0 ? 1. : -1.;
		const double Bend=Random.FRandRange(480.f,790.f);
		const double Offset=Landmark<0 ? Sign*Bend : FMath::Clamp(Side-Sign*540.,-560.,560.);
		// Smooth lateral offsets on a great-circle spine keep the endpoints
		// anchored at the castles even when the short way crosses longitude 180.
		const double Knots[]={0.,0.,-Sign*Bend*.64,-Sign*Bend,
			Offset*.5-Sign*Random.FRandRange(40.f,320.f),Offset,
			Offset*.5+Sign*Random.FRandRange(130.f,520.f),Sign*Bend*.87,
			Sign*Random.FRandRange(-190.f,330.f),0.,0.};
		const int Steps=FMath::Max(96,8*FMath::CeilToInt(FGlobe::Distance(Start,End)/900.));
		for (int I=0;I<Steps;++I)
		{
			const double T=double(I)/Steps;
			const int K=1+(I*8)/Steps;
			const double S=FMath::CubicInterp(Knots[K],(Knots[K+1]-Knots[K-1])*.5,
				Knots[K+1],(Knots[K+2]-Knots[K])*.5,T*8-(K-1));
			const auto Base=FGlobe::Along(Start,End,T);
			const auto Tangent=FGlobe::Heading(Base,End);
			Road.Points.Add(FGlobe::Canonical(Base+FVector2D(-Tangent.Y,Tangent.X)*S));
		}
		Road.Points.Add(End);
	};
	// A construction discount or the first relic may justify taking the longer front.
	FRandomStream Prize(Seed^0x2da4833);
	const bool Reverse=Prize.RandRange(0,1)!=0;
	if (Reverse) Swap(Sites[0].At,Sites[2].At);
	Connect(0,1,Reverse ? 0 : 2);
	Connect(0,2,Reverse ? 2 : 0);
	// Nearby outer castles form a loop. A far pair stays connected via the capital.
	if (FGlobe::Distance(Cities[1].At,Cities[2].At)<=FMatch::Reach) Connect(1,2,INDEX_NONE);
	if (Cities.Num()==FCity::Families)
	{
		for (const auto& Region:FLevelLayout::Regions)
		{
			Connect(Region[0],Region[1],INDEX_NONE);
			Connect(Region[1],Region[2],INDEX_NONE);
		}
		const int A=FLevelLayout::Regions[0][2], B=FLevelLayout::Regions[1][2];
		if (FGlobe::Distance(Cities[A].At,Cities[B].At)<=FMatch::Reach) Connect(A,B,INDEX_NONE);
	}
	TArray<FVector2D> Land;
	for (const auto& Site:Sites) Land.Add(Site.At);
	Terrain=FRealmTerrain::Build(Seed,Cities,Land,Roads,&Provinces);
}

// Let a player discover the den by following a road or by scouting the
// tower. Some maps offer both rewards on one outing, others split them.
void FRealm::PlaceDen(int32 Seed)
{
	const auto* Tower=Sites.FindByPredicate([](const auto& S){ return S.Belfry(); });
	if (!Tower) return;
	FRandomStream Track(Seed^0x186fd23);
	const bool Together=Track.RandRange(0,2)==0;
	const int Close=FGlobe::Distance(Tower->At,Roads[0].At(.5))<FGlobe::Distance(Tower->At,Roads[1].At(.5)) ? 0 : 1;
	const int Route=Roads.Num()>2 && Track.RandRange(0,2)==0 ? Track.RandRange(2,Roads.Num()-1) : 1-Close;
	const double Rotation=Track.FRandRange(0.f,6.28f);
	auto Choice=Sites[Den].At;
	double Best=-DBL_MAX;
	auto Consider=[&](FVector2D Center,int I,bool Link)
	{
		const double A=Rotation+I*2.39996323;
		const double D=Track.FRandRange(980.f,Link ? 1620.f : 2050.f);
		const auto P=FGlobe::Canonical(Center+FVector2D(FMath::Cos(A),FMath::Sin(A))*D);
		if (!Terrain.Dry(P,255) || FGlobe::Distance(P,Cities[0].At)<3450.) return;
		const auto Ground=Terrain.Ground(P);
		if (Ground==ERealmGround::Road) return;
		for (const auto& Road:Roads)
			for (const auto Q:Road.Points)
				if ((FGlobe::Near(Q,P.X)-P).SizeSquared()<FMath::Square(540.)) return;
		const auto Room=SiteSpace(P,1170.);
		if (Room<=910.) return;
		const double Gap=FGlobe::Distance(P,Tower->At);
		const double Cover=Ground==ERealmGround::Forest ? 680. : Ground==ERealmGround::Ridge ? 430. : 0.;
		const double Score=FMath::Min(Room,1450.)+Cover+(Link ? 1800. : FMath::Min(Gap,7300.)*.12);
		if (Score>Best) { Best=Score; Choice=P; }
	};
	if (Together)
		for (int I=0;I<32;++I) Consider(Tower->At,I,true);
	for (int Pass=0;Pass<Roads.Num();++Pass)
	{
		const auto& Path=Roads[(Route+Pass)%Roads.Num()].Points;
		for (int I=0;I<48;++I)
			Consider(Path[Track.RandRange(Path.Num()/3,Path.Num()*3/4)],I,false);
		if (Best>-DBL_MAX) break;
	}
	Sites[Den].At=Choice;
}

// The ferry returns four steps. Even a tired party can spend them on a
// follow-up encounter, preferably with a choice of fighting or resupplying.
TArray<FVector2D> FRealm::FerryBanks() const
{
	auto Clear=[this](FVector2D P){ return SiteSpace(P,620.)>=1000.; };
	auto Options=[this](FVector2D A,FVector2D B)
	{
		if (FGlobe::Distance(Cities[0].At,A)>=FGlobe::Distance(Cities[0].At,B)) Swap(A,B);
		const double Budget=4.*FCommander::StepDistance;
		const double Sight=Leaders[0].Sight()-FExploration::Cell*1.5;
		int Count=0;
		bool Battle=false,Peace=false;
		double Savings=0.;
		for (int I=0;I<Sites.Num();++I)
		{
			const auto& S=Sites[I];
			if (!Available(I) || FGlobe::Distance(B,S.At)>Sight) continue;
			const double Cost=TravelCost(B,ExplorePoint(I,B));
			if (Cost>Budget) continue;
			++Count;
			if (S.Guards || I==Den) Battle=true;
			else Peace=true;
			const double Walk=TravelCost(A,ExplorePoint(I,A));
			Savings=FMath::Max(Savings,(Walk-Cost)/FCommander::StepDistance);
		}
		return 7.*FMath::Min(2,Count)+3.*int(Battle && Peace)+.3*FMath::Min(Savings,7.);
	};
	return Terrain.Banks(Clear,Options);
}
}
