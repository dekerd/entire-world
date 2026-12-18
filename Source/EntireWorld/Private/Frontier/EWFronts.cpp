#include "EW/Frontier/EWCampaign.h"

namespace EW::Frontier
{
bool FMatch::Adjacent(int32 A, int32 B) const
{
	return Links().Contains(FIntPoint(A,B)) || Links().Contains(FIntPoint(B,A));
}

// EW: DP-DEPLOY
bool FMatch::CanRoute(int32 From,int32 To) const
{
	if (!Towns().IsValidIndex(From) || !Towns()[From].Friendly || !Towns().IsValidIndex(To) || From==To) return false;
	if (Map().Known(Towns()[To].At)) return Adjacent(From,To);
	// A march can scout a single leg through fog. It does not create a visible front.
	return FGlobe::Distance(Towns()[From].At,Towns()[To].At)<=Reach;
}

void FTerritoryState::Initialize(int32 Count)
{
	Components.Init(INDEX_NONE,Count);
	Unrolled.SetNumZeroed(Count);
}

void FTerritoryState::Build(int32 From,int32 To)
{
	Roads.AddUnique(FIntPoint(FMath::Min(From,To),FMath::Max(From,To)));
}

// EW: DP-FRONTIERLINK
void FTerritoryState::Discover(const FMatch& Game,int32 City)
{
	const auto& Cities=Game.Towns();
	const auto& Columns=Game.Marches();
	// Connect once to the nearest known town in each reachable component.
	// Previously scouted connections remain stable when a closer town appears.
	Components[City] = City;
	Unrolled[City] = Cities[City].At.X;
	for (;;)
	{
		int Closest = INDEX_NONE;
		double Best = FMatch::Reach;
		for (int I=0; I<Cities.Num(); ++I)
		{
			if (Components[I]<0 || Components[I]==City) continue;
			const double Distance = FGlobe::Distance(Cities[I].At,Cities[City].At);
			if (Distance<=Best) { Closest=I; Best=Distance; }
		}
		if (Closest<0) break;
		Fronts.Emplace(Closest,City);
		const int Joined = Components[Closest];
		const double Shift = FGlobe::Near(Cities[Closest].At,Unrolled[City]).X-Unrolled[Closest];
		for (int I=0; I<Components.Num(); ++I) if (Components[I]==Joined)
		{
			Components[I]=City;
			Unrolled[I]+=Shift;
		}
	}
	// Once the fronts meet from opposite directions, close the circuit around the globe.
	int Across = INDEX_NONE;
	double Best = FMatch::Reach;
	for (int I=0; I<Cities.Num(); ++I)
	{
		if (Components[I]!=City || FMath::Abs(Unrolled[I]-Unrolled[City])<=FGlobe::Circumference*.5) continue;
		const double Distance = FGlobe::Distance(Cities[I].At,Cities[City].At);
		if (Distance<=Best) { Best=Distance; Across=I; }
	}
	if (Across>=0) Fronts.Emplace(Across,City);

	// Keep each ordered approach when another town in the same component is closer.
	for (int From=0; From<Cities.Num(); ++From)
	{
		const auto& Home = Cities[From];
		if (!Home.Friendly || From==City || Game.Adjacent(From,City)) continue;
		if ((Home.Repeat.IsSet() && Home.Repeat->Destination==City) ||
			Columns.ContainsByPredicate([&](const FColumn& G){ return G.Friendly && G.From==From && G.To==City; }))
			Fronts.Emplace(From,City);
	}
}

void FTerritoryState::Connect(FMatch& Game)
{
	const auto& Cities = Game.Towns();
	for (int I=0; I<Cities.Num(); ++I)
		if (Components[I]<0 && Game.Map().Known(Cities[I].At))
		{
			Discover(Game,I);
			Game.Invasion.FrontChanged();
			Game.Exploration.RevealTown(Cities[I].At);
		}
	Game.Exploration.RevealSites();
}

bool FMatch::Visible(const FColumn& Group) const
{
	return Group.Friendly || Map().Known(Location(Group));
}

FVector2D FMatch::Location(const FColumn& Group) const
{
	return FGlobe::Along(Towns()[Group.From].At, Towns()[Group.To].At, Group.Progress);
}
}
