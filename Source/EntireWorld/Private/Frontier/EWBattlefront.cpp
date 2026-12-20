#include "EW/Frontier/EWCampaign.h"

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

void FBattlefront::Initialize(const FCity& Home)
{
	*this=FBattlefront{};
	for (int Row=0;Row<Rows;++Row)
	{
		const float Gap=Reach+16+Row*33;
		Units.Add(Recruit(Home,Row,Length/2-Gap));
		Units.Add(Invader(Row,Length/2+Gap,false));
	}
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
	int Hostile=0,Walls=0;
	for (const auto& C : Cities)
	{
		// Unclaimed cities have one contingent ready when liberated.
		float& Ready=Credit[C.Family];
		if (!C.Friendly) { ++Hostile; Ready=1; continue; }
		Walls+=C.Fort;
		Ready=FMath::Min(1.f,Ready+TickTime*C.RecruitRate(true));
	}
	// Round robin prevents a fast recruiting capital from monopolising a crowded gate.
	const int First=NextCity;
	for (int I=0;I<Cities.Num();++I)
	{
		const int Index=(First+I)%Cities.Num();
		const auto& C=Cities[Index];
		if (!C.Friendly || Credit[C.Family]<1) continue;
		const int Row=RowFor(true);
		if (Row==INDEX_NONE) break;
		Units.Add(Recruit(C,Row,0));
		Credit[C.Family]=0;
		NextRow[1]=(Row+1)%Rows;
		NextCity=(Index+1)%Cities.Num();
	}
	// Both camps start on the militia cadence. Capturing a hostile city slows
	// future invaders while the first surge breaks an otherwise even opening.
	const float EnemyPeriod=4.5f+.5f*(FCity::Families-1-Hostile);
	EnemyCredit=FMath::Min(1.f,EnemyCredit+TickTime*(1.f/EnemyPeriod));
	if (AssaultLeft>0)
		AssaultCredit=FMath::Min(1.f,AssaultCredit+TickTime*.32f*FMath::Max(0,8-Walls)/8);
	else AssaultCredit=0;
	if (EnemyCredit<1 && AssaultCredit<1) return;
	const int Row=RowFor(false);
	if (Row==INDEX_NONE) return;
	const bool Assault=AssaultCredit>=1;
	Units.Add(Invader(Row,Length,Assault));
	NextRow[0]=(Row+1)%Rows;
	(Assault ? AssaultCredit : EnemyCredit)=0;
}

EPhase FBattlefront::Tick(TConstArrayView<FCity> Cities)
{
	Reinforce(Cities);
	AssaultLeft=FMath::Max(0.f,AssaultLeft-TickTime);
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
		if (U.HP<=0) { ++(U.Friendly() ? AlliedLosses : EnemyLosses); continue; }
		if (Orders[I].Damage>0) U.Flash=.16f;
		U.X=FMath::Clamp(U.X+Orders[I].Move,0.f,Length);
		if (U.Friendly()) { HaveAllies=true; Left=FMath::Max(Left,U.X); }
		else { HaveEnemies=true; Right=FMath::Min(Right,U.X); }
	}
	Units.RemoveAll([](const auto& U){ return U.HP<=0; });
	// Hold conquered ground across gaps. Only an advancing survivor can move the line.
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
		if (Result!=EPhase::Playing) return Result;
	}
	return EPhase::Playing;
}
}
