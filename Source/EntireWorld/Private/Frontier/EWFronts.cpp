#include "EW/Frontier/EWCampaign.h"
#include "EW/Run/EWRunStateSubsystem.h"
#include "EW/Production/EWProductionRules.h"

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

// EW: DP-GLOBE
void FExploration::Reveal(FVector2D Center,float Radius)
{
	const auto CenterCell = CellAt(Center);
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
			const double A = FMath::Clamp((Radius-Distance)/390.,0.,1.);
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
	const auto P = CellAt(Point);
	return !Cells.IsEmpty() && Cells[P.Y*Width+P.X]>0;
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

// EW: DP-FRONTIERSCOUT
void FExplorationState::Explore(const FMatch& Game)
{
	for (const auto& C : Game.Towns()) if (C.Friendly) Territory.Reveal(C.At,1320);
	Territory.Reveal(Game.Leader().At,1280);
	for (const auto& G : Game.Marches()) if (G.Friendly) Territory.Reveal(Game.Location(G),800);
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

void FExplorationState::RevealSites()
{
	for (const auto& S : Spots) if (Territory.Known(S.At)) Territory.Reveal(S.At,530);
}

bool FMatch::Visible(const FColumn& Group) const
{
	return Group.Friendly || Map().Known(Location(Group));
}

FVector2D FMatch::Location(const FColumn& Group) const
{
	return FGlobe::Along(Towns()[Group.From].At, Towns()[Group.To].At, Group.Progress);
}

bool FArmyState::Halt(int32 Id,bool Halted)
{
	auto* Group = Columns.FindByPredicate([&](const FColumn& G){ return G.Id==Id && G.Friendly; });
	if (!Group || Group->Halted==Halted) return false;
	Group->Halted=Halted;
	return true;
}

void FArmyState::Launch(const FMatch& Game,FTransfer Group,bool Friendly,int32 Wave,ERaidKind Kind)
{
	const auto [From,To,Count,Wounds] = Group;
	const auto& Cities = Game.Towns();
	const float Distance = FGlobe::Distance(Cities[From].At,Cities[To].At);
	const int32 School = Friendly ? Cities[From].School : -1;
	Columns.Add(FColumn{NextId++,From,To,Count,0,FMath::Max(1.f,Distance/(Friendly ? Cities[From].Speed : 360)),Friendly,School});
	auto& G=Columns.Last();
	G.Wounds=Wounds;
	G.WaveNumber=Wave;
	G.Kind=Kind;
	if (Kind==ERaidKind::Raiders) G.Travel/=1.25f;
}

// EW: DP-RECOVER
void FHeroState::Fall(FMatch& Game)
{
	Hero.Duel = INDEX_NONE;
	Hero.Wounds = 0;
	Hero.Swing = 0;
	Hero.Retinue = 0;
	const int32 Lost = (Hero.Gear+1)/2;
	Game.Exploration.Drop(Game.Random.RandRange(0,Game.Camps().Num()-1),Lost);
	Hero.Gear -= Lost;
	Hero.Recovery = 6;
	Hero.At = Hero.Goal = FGlobe::Canonical(Game.Towns()[0].At + FVector2D(FMatch::HeroOffset,0));
	Game.Tell(FString::Printf(TEXT("영웅 귀환  ·  직속대 전멸  ·  장비 %d개 유실"),Lost),true);
}

bool FHeroState::Travel(FMatch& Game,FVector2D Goal)
{
	if (Hero.Busy()) return Game.Tell(TEXT("영웅이 전투 또는 회복 중입니다"),true);
	Hero.Goal = FGlobe::Canonical(Goal);
	return true;
}

void FHeroState::StepHero(FMatch& Game,float Seconds)
{
	const auto& Spots=Game.Camps();
	if (Hero.Recovery > 0)
	{
		Hero.Recovery = FMath::Max(0.f,Hero.Recovery-Seconds);
		return;
	}
	if (Hero.Fighting >= 0)
	{
		Hero.BattleTime -= Seconds;
		if (Hero.BattleTime > 0) return;
		const int32 Index=Hero.Fighting;
		const auto& S = Spots[Index];
		Hero.Fighting = -1;
		if (Hero.Power() < S.Danger) { Fall(Game); return; }
		Game.Exploration.Take(Index);
		Hero.Retinue = FMath::Max(0, Hero.Retinue-S.Danger/3);
		Hero.XP += 2;
		++Hero.Gear;
		Game.Run->AddResource(EEWResourceType::Gold,20);
		Game.Run->AddResource(FMatch::Currency(S.Resource),2);
		Game.Tell(FMatch::ResourceName(S.Resource) + TEXT(" +2  ·  장비 +1  ·  경험치 +2  ·  +20 G"));
		return;
	}
	if (Hero.Duel>=0) return;
	const double Remaining = FGlobe::Distance(Hero.At,Hero.Goal);
	Hero.At = Remaining<=Seconds*740. ? Hero.Goal : FGlobe::Along(Hero.At,Hero.Goal,Seconds*740./Remaining);
	for (int32 I = 0; I < Spots.Num(); ++I)
	{
		const auto& S = Spots[I];
		const double Distance = FGlobe::Distance(S.At,Hero.At);
		if (Distance < 1000) Game.Exploration.Mark(I);
		if (Distance >= 190 || FGlobe::Distance(Hero.Goal,S.At) >= 250) continue;
		if (S.LostGear)
		{
			Hero.Gear += Game.Exploration.Recover(I);
			Game.Tell(TEXT("유실 장비를 되찾았습니다"));
		}
		if (S.Taken) continue;
		Hero.At = Hero.Goal = S.At;
		Hero.Fighting = I;
		Hero.BattleTime = 2.5f;
		return;
	}
}

// EW: DP-CONTINUOUS
void FMatch::Step(float Seconds)
{
	Elapsed += Seconds;
	if (Production::Advance(IncomeTime,Seconds,5)>0) Run->AddResource(EEWResourceType::Gold,Income());
}

void FCityState::Muster(FMatch& Game,float Seconds)
{
	for (int32 I = 0; I < Cities.Num(); ++I)
	{
		auto& C = Cities[I];
		if (!C.Friendly) continue;
		if (Production::Advance(C.Production,Seconds,1.f)>0) Recruit(Game,I);
	}
}
}
