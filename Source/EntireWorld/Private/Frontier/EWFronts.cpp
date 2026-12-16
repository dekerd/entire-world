#include "EW/Frontier/EWCampaign.h"
#include "EW/Run/EWRunStateSubsystem.h"
#include "EW/Production/EWProductionRules.h"

namespace EW::Frontier
{
int32 FMatch::EnemyOrigin(int32 Goal) const
{
	for (auto R : Roads)
	{
		const int32 Other = R.X == Goal ? R.Y : R.Y == Goal ? R.X : -1;
		if (Other >= 0 && !Cities[Other].Friendly) return Other;
	}
	return -1;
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
	if (Warning < 0) return;
	const int32 Origin = EnemyOrigin(Warning);
	if (Origin < 0) return;
	Launch(Origin, Warning, Incoming(), false);
	Tell(FString::Printf(TEXT("제%d파  ·  %s 방면 적군 %d 출현"),Wave(),*Cities[Warning].Name,Incoming()));
	Run->AdvanceWaveIndex();
	PlanWave();
}

FVector2D FMatch::Location(const FColumn& Group) const
{
	return FMath::Lerp(Cities[Group.From].At, Cities[Group.To].At, Group.Progress);
}

void FMatch::Launch(int32 From, int32 To, int32 Count, bool Friendly)
{
	const float Distance = FVector2D::Distance(Cities[From].At,Cities[To].At);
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
	C.Route = -1;
	C.Production = 0;
	if (C.Friendly)
	{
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
	if (State == EPhase::Playing && (!Cities[Warning].Friendly || EnemyOrigin(Warning)<0)) PlanWave();
}

void FMatch::ResolveRoads(float Seconds)
{
	for (auto& G : Columns) G.Progress = FMath::Min(1.f,G.Progress + Seconds/G.Travel);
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
	Hero.At = Hero.Goal = Cities[0].At + FVector2D(720,0);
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
	const auto Delta = Hero.Goal-Hero.At;
	Hero.At += Delta.GetSafeNormal() * FMath::Min(Delta.Size(), Seconds*740.);
	for (int32 I = 0; I < Spots.Num(); ++I)
	{
		auto& S = Spots[I];
		const double Distance = FVector2D::Distance(S.At,Hero.At);
		if (Distance < 1000) S.Known = true;
		if (Distance >= 190 || FVector2D::Distance(Hero.Goal,S.At) >= 250) continue;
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
		if (G.Friendly || G.Intercepted || FVector2D::Distance(Location(G),Hero.At)>330) continue;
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
		if (C.Route >= 0 && C.Guard >= 5)
		{
			Launch(I,C.Route,C.Guard-2,true);
			C.Guard = 2;
		}
	}
	if (Run->ConsumeWaveTime(Seconds)) Invade();
	ResolveRoads(Seconds);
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
