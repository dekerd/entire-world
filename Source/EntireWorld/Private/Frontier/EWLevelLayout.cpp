#include "EWLevelLayout.h"
#include <algorithm>
#include "EW/Frontier/EWCampaign.h"

namespace EW::Frontier
{
namespace
{
constexpr double Spacing=7400.;
constexpr double LatitudeLimit=6200.;

// Pair the four remaining seats with the two gateways. Prefer short
// contiguous paths to deep territory over crossings back through the capital.
void AssignRegions(TArray<FVector2D>& Cities)
{
	constexpr int N=FCity::Families;
	static_assert(N==7);
	double Distance[N][N]{};
	for (int I=0;I<N;++I)
		for (int J=I+1;J<N;++J)
		{
			const double Arc=FGlobe::Distance(Cities[I],Cities[J]);
			const double Latitude=FMath::Abs(FGlobe::Along(Cities[I],Cities[J],.5).Y);
			Distance[I][J]=Distance[J][I]=Arc+3.*FMath::Max(0.,Arc-FMatch::Reach)+4.*FMath::Max(0.,Latitude-7100.);
		}
	int Order[]={0,1,2,3,4,5,6};
	double Best=DBL_MAX;
	const auto Original=Cities;
	do
	{
		double Score=0.;
		for (const auto& Region:FLevelLayout::Regions)
		{
			const int A=Region[0], B=Order[Region[1]], C=Order[Region[2]];
			const double First=Distance[A][B],Second=Distance[B][C];
			Score+=First+Second+.3*FMath::Max(First,Second)+.5*FMath::Max(0.,Distance[0][B]-Distance[0][C]);
		}
		if (Score>=Best) continue;
		Best=Score;
		for (int I=3;I<N;++I) Cities[I]=Original[Order[I]];
	}
	while (std::next_permutation(Order+3,Order+N));
}

bool Playable(const TArray<FVector2D>& Cities, bool Generated, TArray<FIntPoint>& Tree)
{
	Tree.Reset();
	if (Cities.Num()!=FCity::Families) return false;
	for (int I=0; I<Cities.Num(); ++I)
	{
		const auto P=Cities[I];
		if (P.ContainsNaN() || !P.Equals(FGlobe::Canonical(P),1.e-6) ||
			(Generated && FMath::Abs(P.Y)>LatitudeLimit)) return false;
		for (int J=0; J<I; ++J)
		{
			const double D=FGlobe::Distance(P,Cities[J]);
			if (!FMath::IsFinite(D) || D<(Generated ? Spacing : 1.)) return false;
		}
	}

	// Only a placement constraint. The player discovers fronts during play.
	bool Seen[FCity::Families]={true};
	if (Generated)
	{
		for (int I : {1,2})
		{
			if (FGlobe::Distance(Cities[0],Cities[I])>FMatch::Reach) return false;
			Tree.Emplace(0,I);
			Seen[I]=true;
		}
	}
	while (Tree.Num()<Cities.Num()-1)
	{
		FIntPoint Edge(INDEX_NONE,INDEX_NONE);
		double Best=FMatch::Reach;
		for (int A=0; A<Cities.Num(); ++A) if (Seen[A])
			for (int B=0; B<Cities.Num(); ++B) if (!Seen[B])
			{
				const double D=FGlobe::Distance(Cities[A],Cities[B]);
				if (D>Best) continue;
				if (Generated && FMath::Abs(FGlobe::Along(Cities[A],Cities[B],.5).Y)>7000.) continue;
				Best=D;
				Edge={A,B};
			}
		if (Edge.Y<0) return false;
		Seen[Edge.Y]=true;
		Tree.Add(Edge);
	}
	return true;
}
}

TOptional<FLevelLayout> FLevelLayout::Build(const TArray<FVector2D>& Towns,const TArray<FVector2D>& Sites,
	int32 Seed,bool Generated)
{
	TArray<FIntPoint> Tree;
	if (!Playable(Towns,Generated,Tree) || Sites.Num()<4) return {};
	for (const auto P : Sites)
		if (P.ContainsNaN() || !P.Equals(FGlobe::Canonical(P),1.e-6)) return {};
	FLevelLayout Out{Towns,Sites};
	if (!Generated) return Out;
	if (Sites.Num()!=Tree.Num()) return {};

	FRandomStream Random(Seed ^ 0x32c1864b);
	auto& Cities=Out.Cities;
	// Preserve a playable layout at every step, even when the map is tightly packed.
	for (int Pass=0; Pass<16; ++Pass)
		for (int I=1; I<Cities.Num(); ++I)
		{
			const auto Before=Cities[I];
			const double Radius=Pass<8 ? 4600. : 1550.;
			const double X=Random.FRandRange(-Radius,Radius);
			const double Y=Random.FRandRange(-Radius,Radius);
			Cities[I]=FGlobe::Canonical(Before+FVector2D(X,Y));
			if (!Playable(Cities,true,Tree)) Cities[I]=Before;
		}
	// Draw the two fronts from every reachable neighbour, including those
	// across the seam. A fork and a triangle lead to different second sieges.
	TArray<FIntPoint> Forks, Triangles;
	for (int A=1; A<Cities.Num(); ++A)
		for (int B=A+1; B<Cities.Num(); ++B)
		{
			if (FGlobe::Distance(Cities[0],Cities[A])>FMatch::Reach ||
				FGlobe::Distance(Cities[0],Cities[B])>FMatch::Reach) continue;
			auto& Pairs=FGlobe::Distance(Cities[A],Cities[B])<=FMatch::Reach ? Triangles : Forks;
			Pairs.Emplace(A,B);
		}
	FRandomStream Fronts(Seed^0x25cf573);
	const auto& Pairs=Forks.IsEmpty() || (!Triangles.IsEmpty() && Fronts.RandRange(0,1)) ? Triangles : Forks;
	const auto Pair=Pairs[Fronts.RandRange(0,Pairs.Num()-1)];
	Cities.Swap(1,Pair.X);
	Cities.Swap(2,Pair.Y);
	const double East=Fronts.RandRange(0,1) ? 1. : -1.;
	const double South=Cities[0].Y!=0 || Fronts.RandRange(0,1) ? 1. : -1.;
	for (int I=1; I<Cities.Num(); ++I)
	{
		auto& P=Cities[I];
		P.X=FGlobe::Longitude(Cities[0].X+East*FGlobe::Longitude(P.X-Cities[0].X));
		P.Y*=South;
	}
	if (Random.RandRange(0,1)) Cities.Swap(1,2);
	for (int I=Cities.Num()-1; I>3; --I) Cities.Swap(I,Random.RandRange(3,I));
	AssignRegions(Cities);
	if (!Playable(Cities,true,Tree)) return {};
	Out.Camps.Reset();
	for (const auto Edge : Tree)
	{
		const auto A=Cities[Edge.X], B=Cities[Edge.Y];
		const auto Mid=FGlobe::Along(A,B,.5);
		const auto D=FGlobe::Heading(Mid,B);
		const auto Side=FVector2D(-D.Y,D.X)*Random.RandRange(280,570);
		bool Placed=false;
		for (const double Sign : {1.,-1.,0.})
		{
			const auto P=FGlobe::Canonical(Mid+Side*Sign);
			if (Cities.ContainsByPredicate([&](FVector2D C){return FGlobe::Distance(P,C)<3000.;}) ||
				Out.Camps.ContainsByPredicate([&](FVector2D C){return FGlobe::Distance(P,C)<1800.;})) continue;
			Out.Camps.Add(P);
			Placed=true;
			break;
		}
		if (!Placed) return {};
	}
	return Out;
}
}
