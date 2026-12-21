#include "EW/Frontier/EWRealm.h"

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
		constexpr int Steps=96;
		for (int I=0;I<Steps;++I)
		{
			const double T=double(I)/Steps;
			const int K=1+I/12;
			const double S=FMath::CubicInterp(Knots[K],(Knots[K+1]-Knots[K-1])*.5,
				Knots[K+1],(Knots[K+2]-Knots[K])*.5,T*8-(K-1));
			const auto Base=FGlobe::Along(Start,End,T);
			const auto Tangent=FGlobe::Heading(Base,End);
			Road.Points.Add(FGlobe::Canonical(Base+FVector2D(-Tangent.Y,Tangent.X)*S));
		}
		Road.Points.Add(End);
	};
	Connect(0,1,2);
	Connect(0,2,0);
	// Nearby outer castles form a loop. A far pair stays connected via the capital.
	if (FGlobe::Distance(Cities[1].At,Cities[2].At)<=FMatch::Reach) Connect(1,2,INDEX_NONE);
}
}
