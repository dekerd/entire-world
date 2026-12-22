#pragma once

#include "EW/Frontier/EWGlobe.h"

namespace EW::Frontier
{
struct FCity;
struct FRealmRoad;
enum class EProvince : uint8;
namespace Atlas { struct FPlan; }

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
		float Cover=0, Water=-320, Tone=0;
	};
	static FRealmTerrain Build(int32 Seed,TConstArrayView<FCity> Towns,
		TConstArrayView<FVector2D> Landmarks,TConstArrayView<FRealmRoad> Roads,
		const Atlas::FPlan* Regions=nullptr);
	int MapScale() const { return Width*Step/FGlobe::Circumference; }
	int Period() const { return Width*Step; }
	double ExtentY() const { return MapScale()*FGlobe::TerrainHeight; }
	FSurface Surface(FVector2D At) const;
	ERealmGround Ground(FVector2D At) const;
	static double Resistance(ERealmGround Kind);
	FRealmRoute Trace(FVector2D From,FVector2D To,double Budget=DBL_MAX) const;
	TArray<FVector2D> Banks(TFunction<bool(FVector2D)> Clear={},
		TFunction<double(FVector2D,FVector2D)> Opportunity={}) const;
	bool Dry(FVector2D At,float Clearance) const;
	void OpenRoad(const FRealmRoad& Road);

private:
	static constexpr int Step=90;
	int Width=FGlobe::Circumference/Step, Height=Width/2;
	double Wrap(double X) const { return FGlobe::Longitude(X/MapScale())*MapScale(); }
	template<typename Globe>
	static FRealmTerrain Generate(int32 Seed,TConstArrayView<FCity> Towns,TConstArrayView<FVector2D> Landmarks,
		TConstArrayView<FRealmRoad> Roads,const Atlas::FPlan* Regions);
	struct FCell : FSurface { bool Road=false; };
	TArray<FCell> Cells;
	TArray<FVector2D> Channel;
	int Index(int X,int Y) const;
	void ShapeRegion(int32 Seed,EProvince Region,const FRealmRoad& Road,
		TConstArrayView<FCity> Towns,TConstArrayView<FVector2D> Landmarks);
	template<class F> void Brush(FVector2D Center,double Radius,F Apply);
};
}
