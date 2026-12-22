#pragma once

#include "EW/Frontier/EWGlobe.h"

namespace EW::Frontier
{
struct FCity;
struct FRealmRoad;
enum class EProvince : uint8;
namespace Atlas { struct FPlan; }

enum class ERealmGround : uint8
{
	Plain, Forest, Ridge, River, Road, Bridge, Snow, Sand, Marsh, Ash, DeepWater, Cliff, Lava, Thorns
};
struct FRealmSite;

struct FRealmRoute
{
	struct FSection { double Distance, Cost; FVector2D At; };
	FVector2D Start=FVector2D::ZeroVector;
	bool Reachable=true, Detour=false;
	TArray<FSection> Sections;
	double Cost() const { return Sections.IsEmpty() ? 0. : Sections.Last().Cost; }
	FVector2D AtCost(double Spent) const;
	FVector2D End() const { return Sections.IsEmpty() ? Start : Sections.Last().At; }
	FRealmRoute Slice(double From,double To=DBL_MAX) const;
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
	static double Resistance(ERealmGround Kind,bool ForestPath=false);
	static bool Passable(ERealmGround Kind);
	bool Passable(FVector2D P) const { return Passable(Tile(P)); }
	// One logical obstacle covers four samples of the underlying height field.
	static constexpr int TileSize=180;
	ERealmGround Tile(FVector2D At) const;
	int Revision() const { return RoadCount; }
	TConstArrayView<FVector2D> Relief() const { return Accents; }
	TConstArrayView<FVector2D> Undergrowth() const { return Clumps; }
	void Decorate(int32 Seed,TConstArrayView<FCity> Towns,TConstArrayView<FRealmSite> Sites);
	void FrameWonders(TConstArrayView<FCity> Towns,TConstArrayView<FRealmSite> Sites);
	void SetPassages(TConstArrayView<FCity> Towns,TConstArrayView<FRealmSite> Sites,const Atlas::FPlan& Regions);
	FRealmRoute Trace(FVector2D From,FVector2D To,double Budget=DBL_MAX,bool ForestPath=false) const;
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
	static_assert(TileSize==Step*2);
	TArray<ERealmGround> Tiles;
	TArray<FVector2D> Accents,Clumps;
	int RoadCount=0;
	int TileIndex(int X,int Y) const;
	int TileIndex(FVector2D At) const;
	FVector2D CenterOf(int Id) const;
	bool OpenArc(FVector2D A,FVector2D B) const;
	bool RouteAround(FVector2D From,FVector2D To,TArray<FVector2D>& Path,bool ForestPath) const;
	bool WalkSegment(FRealmRoute& Path,FVector2D To,double Budget,bool ForestPath) const;
	TArray<FVector2D> Channel;
	int Index(int X,int Y) const;
	void ShapeRegion(int32 Seed,EProvince Region,const FRealmRoad& Road,
		TConstArrayView<FCity> Towns,TConstArrayView<FVector2D> Landmarks);
	template<class F> void Brush(FVector2D Center,double Radius,F Apply);
};
}
