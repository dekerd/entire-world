#include "EW/Frontier/EWCampaign.h"
#include "EW/Run/EWRunStateSubsystem.h"

namespace EW::Frontier
{
// EW: DP-FRONTIERSPLIT
bool FMatch::Allocate(int32 To,int32 Share)
{
	auto& C = Cities[Selected];
	if (!C.Friendly || !Cities.IsValidIndex(To) || !Adjacent(Selected,To) || !Territory.Known(Cities[To].At)) return false;
	const int Old = C.Shares.FindRef(To);
	if (Share<0 || Share>Old+C.Reserve() || Share==Old) return false;
	if (Share) C.Shares.Add(To,Share);
	else C.Shares.Remove(To);
	C.Credit.Reset();
	return true;
}

// EW: DP-FRONTIERSPLIT
void FMatch::Produce(int32 From,int32 Count)
{
	auto& C = Cities[From];
	if (C.Shares.IsEmpty()) { C.Guard+=Count; return; }
	// Smooth weighted round robin. Only newly produced soldiers are assigned.
	while (Count-- > 0)
	{
		int Winner = From, Best = MIN_int32;
		for (int I=0; I<Cities.Num(); ++I)
		{
			const int Weight = I==From ? C.Reserve() : C.Shares.FindRef(I);
			if (!Weight) continue;
			int& Score = C.Credit.FindOrAdd(I);
			Score+=Weight;
			if (Score>Best) { Best=Score; Winner=I; }
		}
		C.Credit[Winner]-=10;
		if (Winner==From) ++C.Guard;
		else Launch(From,Winner,1,true);
	}
}

// EW: DP-MARCH
void FMatch::PlanWave()
{
	WaveLoss=0;
	Scouted.Reset();
	Raids.Reset();
	Run->SetWaveTimeRemaining(Random.FRandRange(28.f,40.f));
	RebuildWave();
}

// EW: DP-MARCH
void FMatch::RebuildWave()
{
	bFrontsChanged=false;
	TArray<FIntPoint> Open;
	for (const auto& Link : Fronts)
	{
		const bool A=Cities[Link.X].Friendly;
		if (A!=Cities[Link.Y].Friendly) Open.Add(A ? FIntPoint(Link.Y,Link.X) : Link);
	}
	// If the player has not reached a frontier yet, the nearest enemy can still invade.
	// This concealed approach grants neither a player route nor vision.
	if (Open.IsEmpty())
	{
		double Best = Reach;
		FIntPoint Nearest(INDEX_NONE,INDEX_NONE);
		for (int I=0; I<Cities.Num(); ++I)
			for (int J=0; J<Cities.Num(); ++J)
			{
				if (Cities[I].Friendly || !Cities[J].Friendly || (Components[I]>=0 && Components[J]>=0)) continue;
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
	Open.Swap(0,Previous>=0 ? Previous : Random.RandRange(0,N-1));
	Raids.Reset();
	WaveLoss=FMath::Max(0,FMath::Min(WaveLoss,Incoming()+WaveLoss-N));
	const int Total=Incoming();
	const int Main=N==1 ? Total : FMath::Clamp(FMath::RoundToInt(Total*.60),1,Total-N+1);
	const int Rest=Total-Main;
	for (int I=0; I<N; ++I)
	{
		const int Troops=I==0 ? Main : Rest/(N-1)+(I<=Rest%(N-1) ? 1 : 0);
		const auto Edge=Open[I];
		const auto Kind=Wave()==1 ? ERaidKind::Infantry : ERaidKind(1+(Wave()+Edge.X)%3);
		Raids.Add(FRaid{Edge.X,Edge.Y,Troops,Kind});
	}
}

// EW: DP-MARCH
void FMatch::OnConquest(int32 City)
{
	bFrontsChanged=true;
	auto& C=Cities[City];
	C.Shares.Reset();
	C.Credit.Reset();
	if (!C.Friendly)
	{
		// A supply order must not silently turn into an attack after the destination falls.
		for (auto& Other : Cities) if (Other.Shares.Remove(City)) Other.Credit.Reset();
		return;
	}
	int Gathered=0;
	for (const auto& Raid : Raids) if (Raid.From==City) Gathered+=Raid.Troops;
	WaveLoss+=Gathered/2;
	Scouted.Remove(City);
}

// EW: DP-MARCH
void FMatch::Invade()
{
	if (Raids.IsEmpty()) return;
	for (int I=0; I<Raids.Num(); ++I)
	{
		const auto& Raid = Raids[I];
		auto* Line = EnemyLines.FindByPredicate([&](const FEnemyLine& L){return L.From==Raid.From && L.To==Raid.To;});
		check(Line && !Line->Remaining);
		Line->Remaining = Raid.Troops;
		Line->Kind = Raid.Kind;
		Line->WaveNumber = Wave();
		Line->Delay = 0;
		// Complete the current wave within 16 seconds even on a single long-running front.
		Line->Interval = FMath::Min(I==0 ? .75f : 1.25f,16.f/Raid.Troops);
	}
	Tell(FString::Printf(TEXT("제%d파  ·  %d개 전선  ·  총 %d명"),Wave(),Raids.Num(),Incoming()));
	Run->AdvanceWaveIndex();
	PlanWave();
}

// EW: DP-MARCH
void FMatch::Reinforce(float Seconds)
{
	for (auto& Line : EnemyLines)
	{
		if (!Line.Remaining && !Adjacent(Line.From,Line.To)) continue;
		Line.Delay -= Seconds;
		while (Line.Delay<=0)
		{
			Launch(Line.From,Line.To,1,false);
			auto& G = Columns.Last();
			G.WaveNumber = Line.Remaining ? Line.WaveNumber : 0;
			G.Kind = Line.Remaining ? Line.Kind : ERaidKind::Infantry;
			if (G.Kind==ERaidKind::Raiders) G.Travel/=1.25f;
			if (Line.Remaining) --Line.Remaining;
			Line.Delay += Line.Remaining ? Line.Interval : FEnemyLine::Period;
		}
	}
}

// EW: DP-FRONTIERINTEL
void FMatch::ScoutWave()
{
	if (Hero.Recovery>0) return;
	for (const auto& Raid : Raids)
		if (!Scouted.Contains(Raid.From) && Territory.Known(Cities[Raid.From].At) &&
			FGlobe::Distance(Hero.At,Cities[Raid.From].At)<=1280.)
			Scouted.Add(Raid.From);
}

int32 FMatch::Assembly(int32 City) const
{
	if (!Scouted.Contains(City)) return INDEX_NONE;
	int Total=0;
	for (const auto& Raid : Raids) if (Raid.From==City) Total+=Raid.Troops;
	return Total;
}

// EW: DP-FRONTIERINTEL
TOptional<FRaid> FMatch::MainReport() const
{
	if (Raids.IsEmpty()) return {};
	auto Result=Raids[0];
	if (!Scouted.Contains(Result.From) && UntilWave()>(bWatch ? 20.f : 10.f)) return {};
	if (!Territory.Known(Cities[Result.From].At)) Result.From=INDEX_NONE;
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
