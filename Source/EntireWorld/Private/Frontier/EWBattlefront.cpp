#include "EW/Frontier/EWCampaign.h"
#include "EW/Run/EWRunStateSubsystem.h"

namespace EW::Frontier
{
namespace
{
constexpr float TickTime=.05f;
constexpr float Spacing=76.f;
constexpr float Reach=41.f;

FFrontUnit Recruit(const FCity& C,int Row,float X)
{
	const auto Stats=C.Recruits();
	return {C.Family,C.Population,Row,ERaidKind::Unknown,Stats,X,Stats.Health};
}

FFrontUnit Invader(int Row,float X,bool Assault)
{
	const FUnitProfile Stats=Assault ? FUnitProfile{32,6,88,1.15f} : FUnitProfile{22,3,82,1.f};
	return {INDEX_NONE,1,Row,Assault ? ERaidKind::Breakers : ERaidKind::Infantry,Stats,X,Stats.Health};
}
}

void FBattlefront::Prepare(TConstArrayView<FCity> Cities,int Round)
{
	*this=FBattlefront{};
	Stage=ERoundStage::Draft;
	EnemyTotal=EnemyReserve=Threat(Round);
	int Walls=0;
	for (int I=0;I<Cities.Num();++I)
	{
		if (!Cities[I].Friendly) continue;
		Levy[I]=Cities[I].Guard;
		Walls+=Cities[I].Fort;
	}
	Breakers=FMath::Max(0,Round-1-Walls);
}

bool FBattlefront::Adjust(TConstArrayView<FCity> Cities,int Index,int Change)
{
	if (Stage!=ERoundStage::Draft || !Cities.IsValidIndex(Index) || !Cities[Index].Friendly ||
		(Change!=1 && Change!=-1)) return false;
	const int Count=Levy[Index]+Change;
	if (Count<0 || Count>Cities[Index].Guard) return false;
	Levy[Index]=Count;
	return true;
}

bool FBattlefront::Deploy(FCityState& City)
{
	if (Stage!=ERoundStage::Draft) return false;
	const auto& Cities=City.Towns();
	int Total=0,Available=0;
	for (int I=0;I<Cities.Num();++I)
	{
		const int Guard=Cities[I].Friendly ? Cities[I].Guard : 0;
		if (Levy[I]<0 || Levy[I]>Guard) return false;
		Available+=Guard;
		Total+=Levy[I];
	}
	if (!Total && Available) return false;
	for (int I=0;I<Cities.Num();++I)
		if (Levy[I]) Reserve[I]=City.Reserve(I,I,Levy[I]).Count;
	Stage=ERoundStage::Fight;
	Reinforce(Cities);
	return true;
}

bool FMatch::NextRoundStage()
{
	if (!FrontEnabled() || Encounter().Active() || State==EPhase::Lost || State==EPhase::Won) return false;
	switch (Battlefront.Stage)
	{
	case ERoundStage::Manage:
		Battlefront.Prepare(Towns(),Wave());
		State=EPhase::Playing;
		return true;
	case ERoundStage::Draft:
		if (!Battlefront.Deploy(City)) return false;
		State=Battlefront.Units.ContainsByPredicate([](const auto& U){return U.Friendly();}) ? EPhase::Playing : EPhase::Lost;
		return true;
	case ERoundStage::Report:
		if (Owned()==Towns().Num()) State=EPhase::Won;
		else
		{
			Run->AdvanceWaveIndex();
			Invasion.PlanWave(*this);
			Battlefront=FBattlefront{};
			State=EPhase::Playing;
		}
		return true;
	default: return false;
	}
}

void FMatch::FightRound(float Seconds)
{
	if (Battlefront.Stage!=ERoundStage::Fight) return;
	const auto Outcome=Battlefront.Step(Seconds,Towns());
	if (Outcome==EPhase::Playing) return;
	// The unfielded reserves are part of the original levy and return too.
	for (int I=0;I<Towns().Num();++I)
	{
		const int Returned=Battlefront.Levy[I]-Battlefront.Fallen[I];
		if (Returned>0) City.Restore({I,I,Returned,0});
	}
	Battlefront.Stage=ERoundStage::Report;
	Battlefront.Units.Reset();
	Battlefront.Strikes.Reset();
	if (Outcome==EPhase::Lost) State=EPhase::Lost;
}

int FBattlefront::RowFor(bool Allied) const
{
	for (int I=0;I<Rows;++I)
	{
		const int Row=(NextRow[Allied]+I)%Rows;
		if (!Units.ContainsByPredicate([=](const FFrontUnit& U)
			{ return U.Row==Row && (Allied ? U.X : Length-U.X)<Spacing; })) return Row;
	}
	return INDEX_NONE;
}

void FBattlefront::Reinforce(TConstArrayView<FCity> Cities)
{
	// Both armies draw from finite reserves. Rotate origins so a large city
	// cannot occupy every place in the first ranks.
	const bool Opening=FightSeconds==0;
	for (int K=0;K<Rows;++K)
	{
		const int Row=RowFor(true);
		if (Row==INDEX_NONE) break;
		int Tried=0;
		while (Tried<Cities.Num() && !Reserve[NextCity])
		{
			NextCity=(NextCity+1)%Cities.Num();
			++Tried;
		}
		if (Tried==Cities.Num()) break;
		Units.Add(Recruit(Cities[NextCity],Row,Opening ? Length/2-90-Row*36 : 0));
		--Reserve[NextCity];
		NextCity=(NextCity+1)%Cities.Num();
		NextRow[1]=(Row+1)%Rows;
	}
	for (int K=0;K<Rows && EnemyReserve>0;++K)
	{
		const int Row=RowFor(false);
		if (Row==INDEX_NONE) break;
		Units.Add(Invader(Row,Opening ? Length/2+90+Row*36 : Length,Breakers>0));
		if (Breakers>0) --Breakers;
		--EnemyReserve;
		NextRow[0]=(Row+1)%Rows;
	}
	SpawnDelay=1.4f;
}

EPhase FBattlefront::Tick(TConstArrayView<FCity> Cities)
{
	FightSeconds+=TickTime;
	SpawnDelay-=TickTime;
	if (SpawnDelay<=0) Reinforce(Cities);
	for (auto& Hit : Strikes) Hit.Age+=TickTime;
	Strikes.RemoveAll([](const auto& Hit){ return Hit.Age>.45f; });

	// Resolve movement and hits from a common snapshot. A lethal hit cannot cancel
	// a counterattack that was already ready on the same tick.
	struct FIntent { float Move=0; int Damage=0; };
	TArray<FIntent,TInlineAllocator<64>> Orders;
	Orders.SetNum(Units.Num());
	for (int I=0;I<Units.Num();++I)
	{
		auto& U=Units[I];
		U.Flash=FMath::Max(0.f,U.Flash-TickTime);
		U.Swing=FMath::Max(0.f,U.Swing-TickTime);
		U.Cooldown=FMath::Max(0.f,U.Cooldown-TickTime);
		const int Sign=U.Friendly() ? 1 : -1;
		float Limit=(U.Origin==3 ? 110.f : 83.f)*TickTime;
		float Nearest=Length+1;
		int Target=INDEX_NONE;
		for (int J=0;J<Units.Num();++J)
		{
			const auto& Other=Units[J];
			const float Gap=Sign*(Other.X-U.X);
			if (Other.Friendly()==U.Friendly())
			{
				if (Other.Row==U.Row && Gap>0) Limit=FMath::Min(Limit,Gap-Spacing);
				continue;
			}
			Limit=FMath::Min(Limit,(Gap-Spacing)*.5f);
			// Depth rows share the same front. Prefer the opposing rank within reach.
			const float Score=Gap+FMath::Abs(Other.Row-U.Row)*35.f;
			if (Gap<=U.Stats.Range && Score<Nearest) { Target=J; Nearest=Score; }
		}
		if (Target==INDEX_NONE) { Orders[I].Move=Sign*FMath::Max(0.f,Limit); continue; }
		if (U.Cooldown>1.e-5f) continue;
		U.Cooldown=U.Stats.Interval;
		U.Swing=.22f;
		const auto& Victim=Units[Target];
		Orders[Target].Damage+=U.Stats.Attack;
		Strikes.Add({U.X,Victim.X,U.Row,Victim.Row,U.Stats.Attack,U.Friendly(),U.Stats.Range>150});
	}

	float Left=0,Right=Length;
	bool HaveAllies=false,HaveEnemies=false;
	for (int I=0;I<Units.Num();++I)
	{
		auto& U=Units[I];
		U.HP-=Orders[I].Damage;
		if (U.HP<=0)
		{
			if (U.Friendly()) { ++AlliedLosses; ++Fallen[U.Origin]; }
			else ++EnemyLosses;
			continue;
		}
		if (Orders[I].Damage>0) U.Flash=.16f;
		U.X=FMath::Clamp(U.X+Orders[I].Move,0.f,Length);
		if (U.Friendly()) { HaveAllies=true; Left=FMath::Max(Left,U.X); }
		else { HaveEnemies=true; Right=FMath::Min(Right,U.X); }
	}
	Units.RemoveAll([](const auto& U){ return U.HP<=0; });
	// Hold conquered ground across gaps. Only an advancing survivor can move the line.
	bool Waiting=false;
	for (int Count : Reserve) Waiting|=Count>0;
	if (!HaveEnemies && !EnemyReserve) { Position=100; return EPhase::Won; }
	if (!HaveAllies && !Waiting) { Position=0; return EPhase::Lost; }
	if (HaveAllies && Left>=Length-Reach) { Position=100; return EPhase::Won; }
	if (HaveEnemies && Right<=Reach) { Position=0; return EPhase::Lost; }
	const double A=HaveAllies ? Left+Reach : 0;
	const double B=HaveEnemies ? Right-Reach : Length;
	Position=100.*(A>B ? (A+B)*.5 : FMath::Clamp(Position*Length/100.,A,B))/Length;
	return EPhase::Playing;
}

EPhase FBattlefront::Step(float Seconds,TConstArrayView<FCity> Cities)
{
	Pending+=Seconds;
	while (Pending+1e-8>=.05)
	{
		Pending-=.05;
		const auto Result=Tick(Cities);
		if (Result!=EPhase::Playing) { Pending=0; return Result; }
	}
	return EPhase::Playing;
}
}
