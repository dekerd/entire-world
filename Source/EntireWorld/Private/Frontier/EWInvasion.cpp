#include "EW/Frontier/EWCampaign.h"
#include "EW/Run/EWRunStateSubsystem.h"

namespace EW::Frontier
{
// EW: DP-MARCH
void FInvasionState::PlanWave(FMatch& Game)
{
	WaveLoss=0;
	Scouted.Reset();
	Raids.Reset();
	Game.Run->SetWaveTimeRemaining(Game.FrontEnabled() ? FBattlefront::ManagementSeconds : Game.Random.FRandRange(28.f,40.f));
	if (Game.FrontEnabled()) return;
	RebuildWave(Game);
}

// EW: DP-MARCH
void FInvasionState::RebuildWave(FMatch& Game)
{
	const auto& Cities=Game.Towns();
	bFrontsChanged=false;
	TArray<FIntPoint> Open;
	for (const auto& Link : Game.Links())
	{
		const bool A=Cities[Link.X].Friendly;
		if (A!=Cities[Link.Y].Friendly) Open.Add(A ? FIntPoint(Link.Y,Link.X) : Link);
	}
	// If the player has not reached a frontier yet, the nearest enemy can still invade.
	// This concealed approach grants neither a player route nor vision.
	if (Open.IsEmpty())
	{
		double Best = FMatch::Reach;
		FIntPoint Nearest(INDEX_NONE,INDEX_NONE);
		for (int I=0; I<Cities.Num(); ++I)
			for (int J=0; J<Cities.Num(); ++J)
			{
				if (Cities[I].Friendly || !Cities[J].Friendly || (Game.Land.Discovered(I) && Game.Land.Discovered(J))) continue;
				const double Distance = FGlobe::Distance(Cities[I].At,Cities[J].At);
				if (Distance<=Best) { Best=Distance; Nearest={I,J}; }
			}
		if (Nearest.X>=0) Open.Add(Nearest);
	}
	// Keep each open road's cadence across discoveries. A force already ordered
	// out of the fog finishes marching unless one of its endpoints changes hands.
	EnemyLines.RemoveAll([&](const FEnemyLine& Line) {
		return Cities[Line.From].Friendly || !Cities[Line.To].Friendly ||
			(!Line.Remaining && !Open.Contains(FIntPoint(Line.From,Line.To)));
	});
	for (const auto& Edge : Open)
		if (!EnemyLines.ContainsByPredicate([&](const FEnemyLine& Line){return Line.From==Edge.X && Line.To==Edge.Y;}))
			EnemyLines.Add(FEnemyLine{Edge.X,Edge.Y});
	const int N=Open.Num();
	if (!N) { Raids.Reset(); return; }
	// Keep the reported main front stable until it closes. Discovery never resets the clock.
	const int Previous = Raids.IsEmpty() ? INDEX_NONE : Open.IndexOfByKey(FIntPoint(Raids[0].From,Raids[0].To));
	Open.Swap(0,Previous>=0 ? Previous : Game.Random.RandRange(0,N-1));
	Raids.Reset();
	WaveLoss=FMath::Max(0,FMath::Min(WaveLoss,Game.Incoming()+WaveLoss-N));
	const int Total=Game.Incoming();
	const int Main=N==1 ? Total : FMath::Clamp(FMath::RoundToInt(Total*.60),1,Total-N+1);
	const int Rest=Total-Main;
	for (int I=0; I<N; ++I)
	{
		const int Troops=I==0 ? Main : Rest/(N-1)+(I<=Rest%(N-1) ? 1 : 0);
		const auto Edge=Open[I];
		const auto Kind=Game.Wave()==1 ? ERaidKind::Infantry : ERaidKind(1+(Game.Wave()+Edge.X)%3);
		Raids.Add(FRaid{Edge.X,Edge.Y,Troops,Kind});
	}
}

// EW: DP-MARCH
void FInvasionState::OnConquest(int32 City,bool Friendly)
{
	FrontChanged();
	if (!Friendly) return;
	int Gathered=0;
	for (const auto& Raid : Raids) if (Raid.From==City) Gathered+=Raid.Troops;
	WaveLoss+=Gathered/2;
	Scouted.Remove(City);
}

// EW: DP-MARCH
void FInvasionState::Invade(FMatch& Game)
{
	if (Raids.IsEmpty()) return;
	for (int I=0; I<Raids.Num(); ++I)
	{
		const auto& Raid = Raids[I];
		if (Game.Legions())
		{
			Game.Army.Launch(Game,{Raid.From,Raid.To,Raid.Troops,0},false,Game.Wave(),Raid.Kind);
			continue;
		}
		auto* Line = EnemyLines.FindByPredicate([&](const FEnemyLine& L){return L.From==Raid.From && L.To==Raid.To;});
		check(Line && !Line->Remaining);
		Line->Remaining = Raid.Troops;
		Line->Kind = Raid.Kind;
		Line->WaveNumber = Game.Wave();
		Line->Delay = 0;
		// Complete the current wave within 16 seconds even on a single long-running front.
		Line->Interval = FMath::Min(I==0 ? .75f : 1.25f,16.f/Raid.Troops);
	}
	Game.Run->AdvanceWaveIndex();
	PlanWave(Game);
}

// EW: DP-MARCH
void FInvasionState::Reinforce(FMatch& Game,float Seconds)
{
	if (Game.Run->ConsumeWaveTime(Seconds))
	{
		if (Game.FrontEnabled())
		{
			if (!Game.Encounter().Active()) Game.NextRoundStage();
		}
		else Invade(Game);
	}
	if (Game.Legions()) return;
	for (auto& Line : EnemyLines)
	{
		if (!Line.Remaining && !Game.Adjacent(Line.From,Line.To)) continue;
		Line.Delay -= Seconds;
		while (Line.Delay<=0)
		{
			Game.Army.Launch(Game,{Line.From,Line.To,1,0},false,Line.Remaining ? Line.WaveNumber : 0,
				Line.Remaining ? Line.Kind : ERaidKind::Infantry);
			if (Line.Remaining) --Line.Remaining;
			Line.Delay += Line.Remaining ? Line.Interval : FEnemyLine::Period;
		}
	}
}

// EW: DP-FRONTIERINTEL
void FInvasionState::ScoutWave(FMatch& Game)
{
	if (Game.FrontEnabled() || Game.Phase()!=EPhase::Playing) return;
	if (bFrontsChanged) RebuildWave(Game);
	const auto& Hero=Game.Leader();
	const auto& Cities=Game.Towns();
	auto Near=[&](const FHero& H,int32 From){return H.Recovery<=0 && FGlobe::Distance(H.At,Cities[From].At)<=1280.;};
	for (const auto& Raid : Raids)
		if (!Scouted.Contains(Raid.From) && Game.Map().Known(Cities[Raid.From].At) &&
			(Near(Hero,Raid.From) || (Game.Deputy() && Near(*Game.Deputy(),Raid.From))))
			Scouted.Add(Raid.From);
}

bool FInvasionState::EstablishWatch(FMatch& Game)
{
	if (bWatch || !Game.Spend(EOrder::Watch)) return false;
	bWatch=true;
	return true;
}

int32 FInvasionState::Assembly(int32 City) const
{
	if (!Scouted.Contains(City)) return INDEX_NONE;
	int Total=0;
	for (const auto& Raid : Raids) if (Raid.From==City) Total+=Raid.Troops;
	return Total;
}

// EW: DP-FRONTIERINTEL
TOptional<FRaid> FInvasionState::MainReport(const FMatch& Game) const
{
	const auto& Cities=Game.Towns();
	if (Raids.IsEmpty()) return {};
	auto Result=Raids[0];
	if (!Scouted.Contains(Result.From) && Game.UntilWave()>(bWatch ? 20.f : 10.f)) return {};
	if (!Game.Map().Known(Cities[Result.From].At)) Result.From=INDEX_NONE;
	if (!Cities.ContainsByPredicate([](const FCity& C){return C.Friendly && C.School==0;}))
		Result.Kind=ERaidKind::Unknown;
	return Result;
}

int32 FMatch::Target() const
{
	const auto Report=MainReport();
	return Report.IsSet() ? Report->To : INDEX_NONE;
}

FString FMatch::UnitName(ERaidKind Kind)
{
	switch (Kind)
	{
	case ERaidKind::Infantry: return TEXT("보병");
	case ERaidKind::Raiders: return TEXT("돌격대");
	case ERaidKind::Breakers: return TEXT("공성대");
	default: return TEXT("미확인");
	}
}
}
