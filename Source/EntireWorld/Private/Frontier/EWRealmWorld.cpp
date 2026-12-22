#include "EW/Frontier/EWRealmAtlas.h"

namespace EW::Frontier::Atlas
{
namespace
{
using G=FRealmGlobe;
constexpr double Gap=7400.;
constexpr double Latitude=10900.;

// Preserve bearing and distance from Branford on the larger sphere.
FVector2D Transfer(FVector2D Home,FVector2D Point)
{
	const auto Mid=FGlobe::Near(FGlobe::Along(Home,Point,1./G::Scale),Home.X);
	return G::Canonical(Home+(Mid-Home)*G::Scale);
}

FVector2D Offset(FVector2D From,double Arc,double Bearing)
{
	const double Lat=From.Y/G::Radius;
	const double D=Arc/G::Radius;
	const double Y=FMath::Asin(FMath::Sin(Lat)*FMath::Cos(D)+FMath::Cos(Lat)*FMath::Sin(D)*FMath::Cos(Bearing));
	const double X=FMath::Atan2(FMath::Sin(Bearing)*FMath::Sin(D)*FMath::Cos(Lat),
		FMath::Cos(D)-FMath::Sin(Lat)*FMath::Sin(Y));
	return G::Canonical({From.X+G::Radius*X,Y*G::Radius});
}

// Grow a chain of three castles per province. Grow outward at the gateway,
// then prefer a nearby exit towards a different region at the far end.
struct FExpansion
{
	FPlan& Plan;
	FRandomStream Stream;
	TArray<int> Built{0,1,2};
	TArray<FVector2D> Reserve;

	// A complete fallback, independent of the random expansion. Every point
	// is at least 7,500 from every other (7,561 along either inner ring,
	// 8,045 along an outer one). The fixed opening can occupy or exclude
	// nearby positions. Rotate each row to retain the most usable points.
	void PrepareReserve()
	{
		constexpr int Rows[]={-3,-1,1,3};
		for (int Row:Rows)
		{
			const int N=FMath::Abs(Row)==1 ? 10 : 6;
			const double RingStep=G::Circumference/double(N);
			const double Start=RingStep*Stream.FRand();
			TArray<FVector2D> Best;
			for (int J=0;J<12;++J)
			{
				TArray<FVector2D> Open;
				for (int I=0;I<N;++I)
				{
					const auto Place=G::Canonical({Start+(I+J/12.)*RingStep,3750.*Row});
					bool Free=true;
					for (int K=0;K<3;++K) Free&=G::Distance(Place,Plan.Places[K])>=Gap;
					if (Free) Open.Add(Place);
				}
				if (Open.Num()>Best.Num()) Best=MoveTemp(Open);
			}
			Reserve.Append(Best);
		}
	}

	bool Joined(int A,int B) const
	{
		return Plan.Routes.Contains(FIntPoint(A,B)) || Plan.Routes.Contains(FIntPoint(B,A)) ||
			(A==0 && (B==1 || B==2)) || (B==0 && (A==1 || A==2));
	}

	void Join(int A,int B)
	{
		if (!Joined(A,B)) Plan.Routes.Emplace(A,B);
	}

	bool Grow(int Id,int Previous,bool Exit)
	{
		auto& P=Plan.Places;
		int Anchor=INDEX_NONE;
		double Best=-DBL_MAX;
		auto Try=[&](int From,FVector2D Point)
		{
			if (Reserve.IsEmpty() && FMath::Abs(Point.Y)>Latitude) return;
			double Other=DBL_MAX;
			for (int City:Built)
			{
				const double D=G::Distance(P[City],Point);
				if (D<Gap) return;
				if (City!=From) Other=FMath::Min(Other,D);
			}
			const double Range=G::Distance(Point,P[0]);
			const double Link=G::Distance(P[From],Point);
			const double Out=Previous>=0 ? G::Distance(Point,P[Previous]) : Link;
			// Where the first two fronts are far apart, put the third keep
			// between their approaches. Both routes then have a way forwards.
			double Detour=0.;
			if (Plan.RegionOf(Id)==EProvince::March && !Joined(1,2))
			{
				const double West=G::Distance(Point,P[1]),East=G::Distance(Point,P[2]);
				Detour=8.*FMath::Max(0.,FMath::Max(West,East)-12200.)+.23*(West+East);
			}
			const double Score=Stream.FRandRange(0.f,2400.f)+.25*FMath::Min(27500.,Range)-Detour
				-3.*FMath::Max(0.,Link-FMatch::Reach)-1.7*FMath::Max(0.,Out-FMatch::Reach)
				-(From==0 ? 1600. : 0.)-(Exit ? .48*FMath::Abs(Other-9700.) : -.28*FMath::Min(15000.,Other));
			if (Score<=Best) return;
			P[Id]=Point;
			Best=Score;
			Anchor=From;
		};
		auto Fan=[&](int From)
		{
			if (!Reserve.IsEmpty())
			{
				for (auto Point:Reserve) Try(From,Point);
				return;
			}
			const double Phase=Stream.FRand()*UE_DOUBLE_PI*2;
			for (int K=0;K<32;++K)
			{
				const double Angle=Phase+K*2.399963229728653;
				Try(From,Offset(P[From],Stream.FRandRange(7900.f,10500.f),Angle));
			}
		};
		if (Previous!=INDEX_NONE)
		{
			Fan(Previous);
			if (Anchor==INDEX_NONE)
				for (int From:Built)
					if (From!=Previous && Plan.RegionOf(From)==Plan.RegionOf(Id)) Fan(From);
		}
		if (Anchor==INDEX_NONE) for (int From:Built) Fan(From);
		// An enclosed keep may have no room beside its gate. The open
		// frontier is still connected even if this edge needs an extra stop.
		if (Anchor==INDEX_NONE)
			for (double Y=-Latitude;Y<=Latitude;Y+=900.)
				for (double X=-G::Circumference*.5;X<G::Circumference*.5;X+=900.)
				{
					int From=0;
					for (int I:Built)
						if (G::Distance(P[I],{X,Y})<G::Distance(P[From],{X,Y})) From=I;
					Try(From,{X,Y});
				}
		if (Anchor==INDEX_NONE) return false;
		Join(Anchor,Id);
		if (Previous!=INDEX_NONE && Plan.RegionOf(Anchor)!=Plan.RegionOf(Id))
		{
			// The new keep had to be founded from outside its own district.
			// Connect its nearest sibling, preserving a playable local loop.
			int Sibling=Previous;
			for (int City:Built)
				if (Plan.RegionOf(City)==Plan.RegionOf(Id) && G::Distance(P[Id],P[City])<G::Distance(P[Id],P[Sibling])) Sibling=City;
			Join(Sibling,Id);
		}
		Built.Add(Id);
		return true;
	}

	// Each province gets another exit. Avoid two adjacent roads going
	// through the same gate when the other side of a region is open.
	void ExitRoad(EProvince Area)
	{
		double Best=DBL_MAX;
		FIntPoint Choice(INDEX_NONE,INDEX_NONE);
		for (int I:Built)
		{
			if (Plan.RegionOf(I)!=Area) continue;
			for (int J:Built)
			{
				if (J==0 || Plan.RegionOf(J)==Area || Joined(I,J)) continue;
				const auto A=Plan.Places[I],B=Plan.Places[J];
				const double D=G::Distance(A,B);
				if (D>15800. || FMath::Abs(G::Along(A,B,.5).Y)>12800.) continue;
				const double Score=D+Stream.FRandRange(0.f,3100.f)+(I==Plan.Slot(Area,0) ? 2000. : 0.);
				if (Score<Best) { Best=Score; Choice={I,J}; }
			}
		}
		if (Choice.X>=0) Join(Choice.X,Choice.Y);
	}
};
}

FPlan Generate(TConstArrayView<FCity> Towns,TConstArrayView<FSite> Camps,int32 Seed)
{
	FPlan Plan;
	check(Towns.Num()>=3 && Camps.Num()>=4);
	const auto Home=Towns[0].At;
#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
	// The isolated economy and encounter tests supply three hand-placed
	// castles, without a session or a generated world.
	if (Towns.Num()==3)
	{
		for (int I=0;I<3;++I) { Plan.Origins.Add(I); Plan.Places.Add(Towns[I].At); }
		for (int I=0;I<4;++I) Plan.Landmarks.Add(Camps[I].At);
		if (G::Distance(Plan.Places[1],Plan.Places[2])<=FMatch::Reach) Plan.Routes.Emplace(1,2);
		return Plan;
	}
#endif
	FRandomStream Deal(Seed^0x371a267);
	TArray<EProvince> Order;
	for (int I=1;I<=ProvinceCount;++I)
		if (Domain(EProvince(I)).Families[0]>=First) Order.Add(EProvince(I));
	for (int I=Order.Num()-1;I>0;--I) Order.Swap(I,Deal.RandRange(0,I));
	for (int I=0;I<First;++I) Plan.Origins.Add(I);
	for (auto Province:Order)
		Plan.Origins.Append(Domain(Province).Families,KeepsPerProvince);
	check(Plan.Size()==WorldCityCount);
	Plan.Places.SetNum(WorldCityCount);
	Plan.Places[0]=Home;
	for (int I:{1,2}) Plan.Places[I]=Transfer(Home,Towns[I].At);
	if (G::Distance(Plan.Places[1],Plan.Places[2])<=FMatch::Reach) Plan.Routes.Emplace(1,2);
	const int Approach=Deal.RandRange(1,2);
	const int OpeningRoads=Plan.Routes.Num();
	Order.Insert(EProvince::Crown,Deal.RandRange(0,Order.Num()));
	auto Expand=[&](int32 LayoutSeed,bool Reserve)
	{
		// On a crowded map, rebuild only the frontier. The three opening
		// castles, their original link, family order and landmark deal stay put.
		Plan.Routes.SetNum(OpeningRoads);
		FExpansion Map{Plan,FRandomStream(LayoutSeed)};
		if (Reserve) Map.PrepareReserve();
		const int March=Plan.Slot(EProvince::March,2);
		if (!Map.Grow(March,Approach,true)) return false;
		for (int I:{1,2})
			if (!Map.Joined(1,2) || G::Distance(Plan.Places[March],Plan.Places[I])<12500.) Map.Join(I,March);
		for (auto Area:Order)
		{
			int Previous=INDEX_NONE;
			for (int Depth=0;Depth<KeepsPerProvince;++Depth)
			{
				const int Id=Plan.Slot(Area,Depth);
				if (!Map.Grow(Id,Previous,Depth==KeepsPerProvince-1)) return false;
				Previous=Id;
			}
		}
		for (auto Area:Order) Map.ExitRoad(Area);
		return true;
	};
	const int32 Growth=Seed^0x183b721;
	bool Complete=Expand(Growth,false);
	FRandomStream Retry(Growth);
	for (int Attempt=1;!Complete && Attempt<4;++Attempt)
		Complete=Expand(int32(Retry.GetUnsignedInt()),false);
	if (!Complete) verify(Expand(Growth,true));

	for (int I=0;I<2;++I) Plan.Landmarks.Add(Transfer(Home,Camps[I].At));
	// Put the quarry and the provisional den beside a road outside the
	// original approach. Avoid reserving a site on a third city's doorstep.
	for (const auto Edge:Plan.Routes)
	{
		if (Plan.Landmarks.Num()==4) break;
		const auto A=Plan.Places[Edge.X],B=Plan.Places[Edge.Y];
		const auto D=G::Heading(A,B);
		for (double Side:{550.,-550.,0.})
		{
			const auto Q=G::Canonical(G::Along(A,B,.5)+FVector2D(-D.Y,D.X)*Side);
			if (Plan.Places.ContainsByPredicate([&](auto C){return G::Distance(C,Q)<3000.;}) ||
				Plan.Landmarks.ContainsByPredicate([&](auto L){return G::Distance(L,Q)<1800.;})) continue;
			Plan.Landmarks.Add(Q);
			break;
		}
	}
	check(Plan.Landmarks.Num()==4);
	return Plan;
}
}
