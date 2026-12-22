#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
// EW: DP-RANDOMMAP
void FRealm::BuildWonders(int32 Seed)
{
	using Geo=FRealmGlobe;
	using K=EWonder;
	using G=ERealmGround;
	FRandomStream R(Seed^0x4bf812);
	auto Place=[&](K Kind,FVector2D Point,int Stone=0)
	{
		const auto& Spec=WonderInfo(Kind);
		auto& S=Sites.AddDefaulted_GetRef();
		S.Wonder=Kind;
		S.Stone=Stone;
		S.Name=Stone==1 ? TEXT("새벽별 바위") : Stone==2 ? TEXT("저녁별 바위") : Spec.Name;
		S.Benefit=Spec.Prize;
		S.At=Point;
		S.Guardians=WonderGuard(Kind,1);
		S.Guards=S.Guardians.Total();
		return Sites.Num()-1;
	};
	auto Clear=[&](FVector2D P)
	{
		return FMath::Abs(P.Y)<Geo::Pole-2250. && Terrain.Dry(P,235) &&
			Terrain.Ground(P)!=G::Road && SiteSpace(P,990.)>=1090.;
	};
	auto Wild=[&](int City,K Kind)
	{
		const auto Base=Cities[City].At;
		const bool Local=Kind==K::Hart;
		double Best=-DBL_MAX;
		FVector2D Pick=Base;
		const double Heading=R.FRand()*2*UE_DOUBLE_PI;
		auto Consider=[&](FVector2D P)
		{
			if (EstateRegion(P)!=City || !Clear(P)) return;
			const auto Tile=Terrain.Ground(P);
			const double Range=Geo::Distance(P,Base);
			if (Local && (Range<3340. || Range>5600.)) return;
			const bool Fits=Kind==K::Nest ? Tile==G::Ridge : Kind==K::Hart || Kind==K::Observatory ? Tile==G::Forest : Tile==G::Plain;
			const double Score=(Fits ? 1850. : 0.)+R.FRandRange(0.f,240.f)-
				FMath::Abs(Range-(Local ? 4060. : 3540.));
			if (Score>Best) { Best=Score; Pick=P; }
		};
		for (int I=0;I<96;++I)
		{
			const double Angle=Heading+I*2.399963229728653;
			const double Length=R.FRandRange(Local ? 3400.f : 2400.f,Local ? 5200.f : 4800.f);
			const double Stretch=1./FMath::Max(.52,FMath::Cos(Base.Y/Geo::Radius));
			Consider(Geo::Canonical(Base+FVector2D(FMath::Cos(Angle)*Stretch,FMath::Sin(Angle))*Length));
		}
		if (Best==-DBL_MAX)
			for (double Y=-5400.;Y<=5400.;Y+=315.) for (double X=-7200.;X<=7200.;X+=315.)
				Consider(Geo::Canonical(Base+FVector2D(X,Y)));
		check(Best>-DBL_MAX);
		return Pick;
	};
	// A forest the player can locate from the first morning. It is not a
	// compulsory fight on the route to either opening siege.
	const auto Glade=Wild(0,K::Hart);
	Place(K::Hart,Glade);

	// Look along a new direct link from a mountain town. It must create an
	// exit that the original road graph did not offer. Prefer cuts in rock.
	FIntPoint Ends(INDEX_NONE,INDEX_NONE);
	double BestGate=-DBL_MAX;
	FVector2D Door=FVector2D::ZeroVector;
	for (int Depth=0;Depth<KeepsPerProvince;++Depth)
	{
		const int A=Provinces.Slot(EProvince::Peaks,Depth);
		for (int B=1;B<Cities.Num();++B)
		{
			if (A==B || Roads.ContainsByPredicate([&](const auto& Road){return Road.Connects(A,B);})) continue;
			const auto Start=Cities[A].At,End=Cities[B].At;
			const double Length=Geo::Distance(Start,End);
			if (Length>21100. || FMath::Abs(Geo::Along(Start,End,.5).Y)>14400.) continue;
			for (double Range:{2950.,3520.,4040.,4670.,5300.})
			{
				if (Length-Range<2550.) continue;
				const auto P=Geo::Along(Start,End,Range/Length);
				if (EstateRegion(P)!=A || !Clear(P)) continue;
				const bool Across=Provinces.RegionOf(A)!=Provinces.RegionOf(B);
				const double Score=(Across ? 1600. : 0.)+(Terrain.Ground(P)==G::Ridge ? 950. : 0.)+
					R.FRandRange(0.f,600.f)-.23*FMath::Abs(Length-11400.);
				if (Score>BestGate) { BestGate=Score; Door=P; Ends={A,B}; }
			}
		}
	}
	if (Ends.X==INDEX_NONE)
	{
		// A tight cluster can leave only a curved pass around the occupied slope.
		Ends.X=Provinces.Slot(EProvince::Peaks,0);
		Door=Wild(Ends.X,K::Gate);
		double Best=DBL_MAX;
		for (int B=1;B<Cities.Num();++B)
		{
			if (B==Ends.X || Roads.ContainsByPredicate([&](const auto& Road){return Road.Connects(Ends.X,B);})) continue;
			const double D=Geo::Distance(Cities[B].At,Door);
			if (D<Best) { Best=D; Ends.Y=B; }
		}
	}
	const int Gate=Place(K::Gate,Door);
	Sites[Gate].Ends=Ends;

	// Two dry banks of the same sea inlet, on distinct sides of a bridge.
	// The opposite camp is also reserved, even though it has no standing icon.
	FVector2D Port=FVector2D::ZeroVector,Landing=FVector2D::ZeroVector;
	double BestSea=-DBL_MAX;
	for (const auto& Path:Roads)
	{
		if (Provinces.RegionOf(Path.A)!=EProvince::Ocean || Provinces.RegionOf(Path.B)!=EProvince::Ocean) continue;
		for (int I=1;I<Path.Points.Num();++I)
		{
			const auto P=Path.Points[I];
			if (Terrain.Ground(P)!=G::Bridge) continue;
			const auto Axis=Geo::Heading(P,Cities[Path.B].At);
			const auto Side=FVector2D(-Axis.Y,Axis.X);
			for (int Sign:{-1,1})
			{
				for (double D=990.;D<=2960.;D+=340.)
				{
					const auto Mid=Geo::Canonical(P+Side*(Sign*D));
					if (Terrain.Surface(Mid).Water<20) continue;
					FVector2D A=Mid,B=Mid;
					auto Shore=[&](double Dir,FVector2D& Out)
					{
						for (double Span=550.;Span<=3190.;Span+=285.)
						{
							const auto Q=Geo::Canonical(Mid+Axis*(Span*Dir));
							if (Provinces.RegionOf(EstateRegion(Q))==EProvince::Ocean && Clear(Q)) { Out=Q; return true; }
						}
						return false;
					};
					if (!Shore(-1.,A) || !Shore(1.,B)) continue;
					const double Span=Geo::Distance(A,B);
					if (Span<1260.) continue;
					const double Score=FMath::Min(Span,3750.)+D*.3+R.FRandRange(0.f,160.f);
					if (Score>BestSea) { BestSea=Score; Port=A; Landing=B; }
				}
			}
			// Scan this crossing once.
			while (I+1<Path.Points.Num() && Terrain.Ground(Path.Points[I+1])==G::Bridge) ++I;
		}
	}
	if (BestSea==-DBL_MAX)
	{
		Port=Wild(Provinces.Slot(EProvince::Ocean,0),K::Ark);
		Landing=Wild(Provinces.Slot(EProvince::Ocean,2),K::Ark);
	}
	if (Geo::Distance(Port,Cities[0].At)>Geo::Distance(Landing,Cities[0].At)) Swap(Port,Landing);
	const int Ark=Place(K::Ark,Port);
	Sites[Ark].Landing=Landing;
	Place(K::Nest,Wild(Provinces.Slot(EProvince::Foundry,R.RandRange(1,2)),K::Nest));
	Place(K::Crown,Wild(Provinces.Slot(EProvince::Crown,2),K::Crown));
	// The observatory and its two stones may be visited in any order.
	for (int I=0;I<KeepsPerProvince;++I)
		Place(K::Observatory,Wild(Provinces.Slot(EProvince::Night,I),K::Observatory),I);
	Terrain.FrameWonders(Cities,Sites);
}

void FRealm::Unbar(const FRealmSite& Gate)
{
	const auto Ends=Gate.Ends;
	if (Roads.ContainsByPredicate([&](const auto& R){return R.Connects(Ends.X,Ends.Y);})) return;
	auto& Pass=Roads.AddDefaulted_GetRef();
	Pass.A=Ends.X;
	Pass.B=Ends.Y;
	auto Link=[&](FVector2D A,FVector2D B)
	{
		const int N=FMath::Max(1,FMath::CeilToInt(FRealmGlobe::Distance(A,B)/75.));
		for (int I=0;I<N;++I) Pass.Points.Add(FRealmGlobe::Along(A,B,double(I)/N));
	};
	Link(Cities[Ends.X].At,Gate.At);
	Link(Gate.At,Cities[Ends.Y].At);
	Pass.Points.Add(Cities[Ends.Y].At);
	Terrain.OpenRoad(Pass);
	for (int I=0;I<Pass.Points.Num();I+=8) Territory.Reveal(Pass.Points[I],610);
	Territory.Reveal(Pass.Points.Last(),720);
}
}
