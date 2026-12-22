#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
// EW: DP-RANDOMMAP
void FRealm::BuildLanterns(int32 Seed)
{
	using Geo=FRealmGlobe;
	using K=EWonder;
	constexpr auto Grove=EProvince::Grove;
	constexpr double Step=FCommander::StepDistance;
	constexpr double Budget=FCommander::DailyMove*Step;
	FRandomStream R(Seed^0x6c186d0);
	struct FPair { FVector2D A,B; double Order; };
	TArray<FVector2D> Clearings;
	TArray<FPair> Pairs;
	// Look for two places separated by a turn in the path. Pick them after
	// the final collision map so the shortest day never requires a rare item.
	auto Inspect=[&](FVector2D P)
	{
		P=Geo::Canonical(P);
		if (!Terrain.Passable(P) || !Terrain.Dry(P,240) || Terrain.Ground(P)==ERealmGround::Road ||
			Provinces.RegionOf(EstateRegion(P))!=Grove || SiteSpace(P,990.)<1080.) return;
		for (const auto& Q:Clearings) if (Geo::Distance(P,Q)<480.) return;
		for (const auto& Q:Clearings)
		{
			const double D=Geo::Distance(P,Q);
			if (D<2350. || D>4750.) continue;
			int Walls=0;
			for (int I=2;I<11;++I) Walls+=int(!Terrain.Passable(Geo::Along(P,Q,I/12.)));
			const double Want=Walls ? 3100. : 3850.;
			const double Weight=FMath::Abs(D-Want)+R.FRandRange(0.f,460.f)
				+(Walls ? 60.*Walls : 1550.)-(Terrain.Ground(Q)==ERealmGround::Forest ? 180. : 0.);
			Pairs.Add({P,Q,Weight});
		}
		Clearings.Add(P);
	};
	for (int Depth=0;Depth<KeepsPerProvince;++Depth)
	{
		const auto Base=Cities[Provinces.Slot(Grove,Depth)].At;
		const double Stretch=1./FMath::Max(.5,FMath::Cos(Base.Y/Geo::Radius));
		const double Heading=R.FRand()*UE_DOUBLE_PI*2;
		for (int I=0;I<52;++I)
		{
			const double A=Heading+I*2.399963229728653;
			Inspect(Base+FVector2D(FMath::Cos(A)*Stretch,FMath::Sin(A))*R.FRandRange(2350.f,4850.f));
		}
	}
	// A pair is usable in either direction. Leave enough movement to reach
	// the far gate even when the hero starts just outside the near one.
	FVector2D Orange=FVector2D::ZeroVector,Blue=Orange;
	double Best=-DBL_MAX;
	auto Evaluate=[&]()
	{
		Pairs.Sort([](const auto& A,const auto& B){return A.Order<B.Order;});
		int Kept=0;
		for (const auto& Pair:Pairs)
		{
			const auto First=Terrain.Trace(Pair.A,Pair.B);
			if (!First.Reachable || First.Cost()>Budget-240.) continue;
			const auto Back=Terrain.Trace(Pair.B,Pair.A);
			if (!Back.Reachable || Back.Cost()>Budget-240.) continue;
			const double Cost=FMath::Min(First.Cost(),Back.Cost());
			const double Score=(First.Detour && Back.Detour ? 2850. : 0.)
				-FMath::Abs(Cost-9.4*Step)+R.FRandRange(0.f,210.f);
			if (Score>Best) { Best=Score; Orange=Pair.A; Blue=Pair.B; }
			if (++Kept>=6 || Score>2780.) break;
		}
	};
	Evaluate();
	if (Best==-DBL_MAX)
	{
		// A lake can divide a district. Sample along each approach instead.
		for (const auto& Road:Roads)
		{
			if (Provinces.RegionOf(Road.A)!=Grove && Provinces.RegionOf(Road.B)!=Grove) continue;
			for (int I=2;I<Road.Points.Num();I+=5)
				for (int Side:{-1,1})
				{
					const auto P=Road.Points[I];
					const auto D=Geo::Heading(Road.Points[I-2],P);
					Inspect(P+FVector2D(-D.Y,D.X)*(Side*540.));
				}
		}
		Evaluate();
	}
	check(Best>-DBL_MAX);
	for (int I:{0,1})
	{
		auto& S=Sites.AddDefaulted_GetRef();
		S.Wonder=K::Lantern;
		S.Stone=I;
		S.At=I ? Blue : Orange;
		S.Name=I ? TEXT("푸른 잎문") : TEXT("노을 잎문");
		S.Benefit=WonderInfo(K::Lantern).Prize;
		S.Twin=Sites.Num()-1+(I ? -1 : 1);
	}
}
}
