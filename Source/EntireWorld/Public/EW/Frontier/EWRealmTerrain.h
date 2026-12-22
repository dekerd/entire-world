#pragma once

#include "EW/Frontier/EWGlobe.h"

namespace EW::Frontier
{
struct FCity;
struct FRealmRoad;

enum class ERealmGround : uint8 { Plain, Forest, Ridge, River, Road, Bridge };

struct FRealmRoute
{
	struct FSection { double Distance, Cost; };
	TArray<FSection> Sections;
	double Cost() const { return Sections.IsEmpty() ? 0. : Sections.Last().Cost; }
	double Fraction(double Spent) const;
};

class FRealmTerrain
{
public:
	struct FSurface
	{
		float Cover=0, Water=-320;
	};
	static FRealmTerrain Build(int32 Seed,TConstArrayView<FCity> Towns,
		TConstArrayView<FVector2D> Landmarks,TConstArrayView<FRealmRoad> Roads);
	FSurface Surface(FVector2D At) const;
	ERealmGround Ground(FVector2D At) const;
	static double Resistance(ERealmGround Kind);
	FRealmRoute Trace(FVector2D From,FVector2D To,double Budget=DBL_MAX) const;
	TArray<FVector2D> Banks(TFunction<bool(FVector2D)> Clear={}) const;
	bool Dry(FVector2D At,float Clearance) const;
	void OpenRoad(const FRealmRoad& Road);

private:
	static constexpr int Step=90, Width=FGlobe::Circumference/Step, Height=Width/2;
	struct FCell : FSurface { bool Road=false; };
	TArray<FCell> Cells;
	TArray<FVector2D> Channel;
	static int Index(int X,int Y);
	template<class F> void Brush(FVector2D Center,double Radius,F Apply);
};
}
