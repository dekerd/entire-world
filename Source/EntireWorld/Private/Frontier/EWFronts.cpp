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

// EW: DP-FRONTIERLINK
void FMatch::Discover(int32 City)
{
	// Connect once to the nearest known town in each reachable component.
	// Previously scouted connections remain stable when a closer town appears.
	Components[City] = City;
	Unrolled[City] = Cities[City].At.X;
	for (;;)
	{
		int Closest = INDEX_NONE;
		double Best = Reach;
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
	double Best = Reach;
	for (int I=0; I<Cities.Num(); ++I)
	{
		if (Components[I]!=City || FMath::Abs(Unrolled[I]-Unrolled[City])<=FGlobe::Circumference*.5) continue;
		const double Distance = FGlobe::Distance(Cities[I].At,Cities[City].At);
		if (Distance<=Best) { Best=Distance; Across=I; }
	}
	if (Across>=0) Fronts.Emplace(Across,City);
}

// EW: DP-FRONTIERSCOUT
void FMatch::Explore()
{
	for (const auto& C : Cities) if (C.Friendly) Territory.Reveal(C.At,1320);
	Territory.Reveal(Hero.At,1280);
	for (const auto& G : Columns) if (G.Friendly) Territory.Reveal(Location(G),800);
	for (int I=0; I<Cities.Num(); ++I)
		if (Components[I]<0 && Territory.Known(Cities[I].At))
		{
			Discover(I);
			Territory.Reveal(Cities[I].At,910);
		}
	for (const auto& S : Spots) if (Territory.Known(S.At)) Territory.Reveal(S.At,530);
}

bool FMatch::Visible(const FColumn& Group) const
{
	return Group.Friendly || Territory.Known(Location(Group));
}

int32 FMatch::EnemyOrigin(int32 Goal) const
{
	int Source = INDEX_NONE;
	double Best = Reach;
	for (int I=0; I<Cities.Num(); ++I)
	{
		if (Cities[I].Friendly || (Components[I]>=0 && !Adjacent(Goal,I))) continue;
		const double Distance = FGlobe::Distance(Cities[Goal].At,Cities[I].At);
		if (Distance<=Best) { Best=Distance; Source=I; }

	}
	return Source;
}

// EW: DP-MARCH
void FMatch::PlanWave()
{
	TArray<int32> Edges;
	for (int32 I = 0; I < Cities.Num(); ++I)
		if (Cities[I].Friendly && EnemyOrigin(I) >= 0) Edges.Add(I);
	Warning = Edges.IsEmpty() ? -1 : Edges[Random.RandRange(0, Edges.Num()-1)];
	if (UntilWave() <= 0 || Elapsed == 0)
		Run->SetWaveTimeRemaining(Random.FRandRange(28.f,40.f));
}

void FMatch::Invade()
{
	if (Warning < 0) { PlanWave(); return; }
	const int32 Origin = EnemyOrigin(Warning);
	if (Origin < 0) return;
	Launch(Origin, Warning, Incoming(), false);
	Tell(FString::Printf(TEXT("제%d파  ·  %s 방면 적군 %d 출현"),Wave(),*Cities[Warning].Name,Incoming()));
	Run->AdvanceWaveIndex();
	PlanWave();
}

FVector2D FMatch::Location(const FColumn& Group) const
{
	return FGlobe::Along(Cities[Group.From].At, Cities[Group.To].At, Group.Progress);
}

void FMatch::Launch(int32 From, int32 To, int32 Count, bool Friendly)
{
	const float Distance = FGlobe::Distance(Cities[From].At,Cities[To].At);
	const int32 School = Friendly ? Cities[From].School : -1;
	Columns.Add(FColumn{NextId++,From,To,Count,0,FMath::Max(1.f,Distance/(Friendly ? Cities[From].Speed : 360)),Friendly,School});
}

void FMatch::Arrive(const FColumn& Group)
{
	auto& C = Cities[Group.To];
	if (Group.Friendly == C.Friendly)
	{
		C.Guard += Group.Troops;
		return;
	}
	int32 Attack = Group.Troops;
	if (Group.Friendly)
	{
		Attack += Cities[Group.From].Assault;
		if (Group.School == 0) Attack += 2;
		if (Region(1)) Attack += 2;
		if (Schools() >= 2) ++Attack;
	}
	const int32 Balance = Attack - C.Guard - Defense(Group.To);
	if (Balance <= 0)
	{
		C.Guard = FMath::Max(0,C.Guard-Attack);
		Tell(C.Name + (C.Friendly ? TEXT("  ·  방어 성공") : TEXT("  ·  공격 저지됨")));
		return;
	}
	C.Guard = FMath::Min(Balance,Group.Troops);
	C.Friendly = Group.Friendly;
	C.Production = 0;
	if (C.Friendly)
	{
		Roads.AddUnique(FIntPoint(FMath::Min(Group.From,Group.To),FMath::Max(Group.From,Group.To)));
		Run->AddResource(EEWResourceType::Gold,35);
		Tell(C.Name + TEXT(" 점령  ·  ") + C.Unit + TEXT(" 합류  ·  +35 G"));
		if (Owned() == Cities.Num()) State = EPhase::Won;
	}
	else
	{
		if (Selected == Group.To) Selected = 0;
		Tell(C.Name + TEXT(" 함락"), true);
		if (Group.To == 0) State = EPhase::Lost;
	}

}

void FMatch::ResolveRoads(float Seconds)
{
	for (auto& G : Columns)
		if (!G.Halted) G.Progress = FMath::Min(1.f,G.Progress + Seconds/G.Travel);
	for (auto& A : Columns)
	{
		if (!A.Friendly) continue;
		for (auto& B : Columns)
		{
			if (B.Friendly || A.From != B.To || A.To != B.From || A.Progress+B.Progress < 1) continue;
			const int32 Loss = FMath::Min(A.Troops,B.Troops);
			A.Troops -= Loss;
			B.Troops -= Loss;
		}
	}
	for (const auto& G : Columns)
		if (State == EPhase::Playing && G.Progress >= 1 && G.Troops > 0) Arrive(G);
	Columns.RemoveAll([](const FColumn& G){return G.Progress >= 1 || G.Troops <= 0;});
}

// EW: DP-RECOVER
void FMatch::Fall()
{
	Hero.Retinue = 0;
	const int32 Lost = (Hero.Gear+1)/2;
	Spots[Random.RandRange(0,Spots.Num()-1)].LostGear += Lost;
	Hero.Gear -= Lost;
	Hero.Recovery = 6;
	Hero.At = Hero.Goal = FGlobe::Canonical(Cities[0].At + FVector2D(HeroOffset,0));
	Tell(FString::Printf(TEXT("영웅 귀환  ·  직속대 전멸  ·  장비 %d개 유실"),Lost),true);
}

void FMatch::StepHero(float Seconds)
{
	if (Hero.Recovery > 0)
	{
		Hero.Recovery = FMath::Max(0.f,Hero.Recovery-Seconds);
		return;
	}
	if (Hero.Fighting >= 0)
	{
		Hero.BattleTime -= Seconds;
		if (Hero.BattleTime > 0) return;
		auto& S = Spots[Hero.Fighting];
		Hero.Fighting = -1;
		if (Hero.Power() < S.Danger) { Fall(); return; }
		S.Taken = true;
		Hero.Retinue = FMath::Max(0, Hero.Retinue-S.Danger/3);
		Hero.XP += 2;
		++Hero.Gear;
		Run->AddResource(EEWResourceType::Gold,20);
		Run->AddResource(Currency(S.Resource),2);
		Tell(ResourceName(S.Resource) + TEXT(" +2  ·  장비 +1  ·  경험치 +2  ·  +20 G"));
		return;
	}
	const double Remaining = FGlobe::Distance(Hero.At,Hero.Goal);
	Hero.At = Remaining<=Seconds*740. ? Hero.Goal : FGlobe::Along(Hero.At,Hero.Goal,Seconds*740./Remaining);
	for (int32 I = 0; I < Spots.Num(); ++I)
	{
		auto& S = Spots[I];
		const double Distance = FGlobe::Distance(S.At,Hero.At);
		if (Distance < 1000) S.Known = true;
		if (Distance >= 190 || FGlobe::Distance(Hero.Goal,S.At) >= 250) continue;
		if (S.LostGear)
		{
			Hero.Gear += S.LostGear;
			S.LostGear = 0;
			Tell(TEXT("유실 장비를 되찾았습니다"));
		}
		if (S.Taken) continue;
		Hero.At = Hero.Goal = S.At;
		Hero.Fighting = I;
		Hero.BattleTime = 2.5f;
		return;
	}
	for (auto& G : Columns)
	{
		if (G.Friendly || G.Intercepted || FGlobe::Distance(Location(G),Hero.At)>330) continue;
		G.Intercepted = true;
		const int32 Loss = FMath::Min(Hero.Power(),G.Troops);
		G.Troops -= Loss;
		if (G.Troops > 0) { Fall(); return; }
		Hero.Retinue = FMath::Max(0,Hero.Retinue-Loss/3);
		++Hero.XP;
		Tell(TEXT("영웅이 적 부대를 차단했습니다"));
	}
}

// EW: DP-CONTINUOUS
void FMatch::Step(float Seconds)
{
	Elapsed += Seconds;
	if (Production::Advance(IncomeTime,Seconds,5)>0) Run->AddResource(EEWResourceType::Gold,Income());
	StepHero(Seconds);
	for (int32 I = 0; I < Cities.Num(); ++I)
	{
		auto& C = Cities[I];
		if (!C.Friendly) continue;
		const int32 Produced = Production::Advance(C.Production, Seconds, Period(I));
		C.Guard += Produced * (C.School == 3 ? 2 : 1);
	}
	if (Run->ConsumeWaveTime(Seconds)) Invade();
	ResolveRoads(Seconds);
	Explore();
	if (State==EPhase::Playing && (Warning<0 || !Cities[Warning].Friendly || EnemyOrigin(Warning)<0)) PlanWave();
}

void FMatch::Advance(float Seconds)
{
	if (!FMath::IsFinite(Seconds) || !Run.IsValid()) return;
	double Left = Seconds * double(Rate);
	while (Left > 0 && State == EPhase::Playing)
	{
		const double Slice = FMath::Min(Left,0.05);
		Step(Slice);
		Left -= Slice;
	}
}
}
