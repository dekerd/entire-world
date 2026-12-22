#include "EW/Frontier/EWCampaign.h"

namespace EW::Frontier
{
namespace
{
FIntPoint CellAt(FVector2D Point)
{
	using Grid = FExploration;
	const FVector2D P = FGlobe::Canonical(Point);
	const int Row = FMath::FloorToInt(P.Y/Grid::Cell)+Grid::Height/2;
	const int Column = FMath::FloorToInt(P.X/Grid::Cell)+Grid::Width/2;
	return {Column%Grid::Width,
		FMath::Min(Row,Grid::Height/2+Grid::Width/4-1)};
}
}

void FExplorationState::SeedSites(const TArray<FVector2D>& Sites,FRandomStream& Random,TOptional<FVector2D> Origin)
{
	TArray<int32> Kinds;
	for (int32 I = 0; I < Sites.Num(); ++I) Kinds.Add(I % 4);
	for (int32 I = Kinds.Num()-1; I > 0; --I) Kinds.Swap(I, Random.RandRange(0, I));
	for (int32 I = 0; I < Sites.Num(); ++I)
	{
		const double Depth=Origin ? FGlobe::Distance(*Origin,Sites[I]) : 0.;
		const int32 Danger = Origin ? (Depth<6100 ? 2 : Depth<12300 ? 6 : 10) :
			(Sites[I].X < -1000 ? 2 : Sites[I].X < 1000 ? 6 : 10);
		Spots.Add(FSite{Sites[I], Kinds[I], Danger});
	}
}

// EW: DP-GLOBE
void FExploration::Reveal(FVector2D Center,float Radius)
{
	const auto CenterCell = CellAt(Center/MapScale);
	Radius/=MapScale;
	const int CX=CenterCell.X, CY=CenterCell.Y;
	if (Cells.IsEmpty()) Cells.SetNumZeroed(Width*Height);
	float& Previous = Sources.FindOrAdd(CY*Width+CX);
	if (Previous>=Radius) return;
	Previous = Radius;
	const int Extent = FMath::CeilToInt(Radius/Cell);
	constexpr double Step = Cell/FGlobe::Radius;
	const double Lat = (CY+.5-Height*.5)*Step;
	const double Limit = FMath::Cos(Radius/FGlobe::Radius);
	bool Changed = false;
	for (int Y=FMath::Max(Height/2-Width/4,CY-Extent); Y<=FMath::Min(Height/2+Width/4-1,CY+Extent); ++Y)
	{
		// A spherical cap covers more longitudes towards the poles.
		const double Other = (Y+.5-Height*.5)*Step;
		const double Base = FMath::Sin(Lat)*FMath::Sin(Other);
		const double Weight = FMath::Cos(Lat)*FMath::Cos(Other);
		for (int DX=0; DX<=Width/2; ++DX)
		{
			const double Dot = Base+Weight*FMath::Cos(DX*Step);
			if (Dot<Limit) break;
			const double Distance = FGlobe::Radius*FMath::Acos(FMath::Clamp(Dot,-1.,1.));
			const double A = FMath::Clamp((Radius-Distance)*MapScale/390.,0.,1.);
			const uint8 Value = FMath::RoundToInt(255.*A*A*(3.-2.*A));
			for (int X : {(CX+DX)%Width,(CX-DX+Width)%Width})
			{
				uint8& Current = Cells[Y*Width+X];
				if (Value>Current) { Current=Value; Changed=true; }
			}
		}
	}
	if (Changed) ++Version;
}

bool FExploration::Known(FVector2D Point) const
{
	const auto P = CellAt(Point/MapScale);
	return !Cells.IsEmpty() && Cells[P.Y*Width+P.X]>0;
}

// EW: DP-FRONTIERSCOUT
void FExplorationState::Explore(const FMatch& Game)
{
	const float Sight = Game.FieldScale();
	for (const auto& C : Game.Towns()) if (C.Friendly) Territory.Reveal(C.At,1320*Sight);
	if (const auto* Other=Game.Deputy()) Territory.Reveal(Other->At,1280);
	Territory.Reveal(Game.Leader().At,1280*Sight);
	for (const auto& G : Game.Marches()) if (G.Friendly) Territory.Reveal(Game.Location(G),800*Sight);
}

void FExplorationState::RevealSites()
{
	for (const auto& S : Spots) if (Territory.Known(S.At)) Territory.Reveal(S.At,530);
}
}
