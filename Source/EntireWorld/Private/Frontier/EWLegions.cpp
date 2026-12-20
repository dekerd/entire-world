#include "EW/Frontier/EWLegions.h"

namespace EW::Frontier
{
FVector2D FFormation::DefaultPosition(int32 Slot)
{
	// Starting positions only. Movement and targeting use unconstrained world coordinates.
	const int Side=Slot%2 ? 1 : -1;
	return {460.+Side*(80+(Slot/2%4)*107),409.+(Slot/8)*86};
}

FFormation::FFormation()
{
	for (int I=0; I<Slots; ++I) Groups[I].At=DefaultPosition(I);
}

int32 FFormation::Total(bool Weighted) const
{
	int Sum=0;
	for (const auto& G : Groups) Sum+=G.Count*(Weighted ? G.Weight() : 1);
	return Sum;
}

bool FFormation::Regroup(int32 Slot)
{
	if (Slot<0 || Slot>=Slots || !Groups[Slot].Count) return false;
	auto& A=Groups[Slot];
	// Selecting a later detachment returns it to the first matching stack.
	for (int I=0; I<Slot; ++I)
	{
		auto& B=Groups[I];
		if (!B.Count || B.Origin!=A.Origin || B.Tier!=A.Tier || B.School!=A.School) continue;
		B.Count+=std::exchange(A.Count,0);
		return true;
	}
	if (A.Count<2) return false;
	for (auto& B : Groups)
	{
		if (B.Count) continue;
		const auto Position=B.At;
		B=A;
		B.At=Position;
		B.Count/=2;
		A.Count-=B.Count;
		return true;
	}
	return false;
}

int32 FEncounter::Survivors(bool Ally) const
{
	int Total=0;
	for (const auto& U : Units) if (U.Ally==Ally && !U.Hero && !U.Tower) Total+=U.Count();
	return Total;
}

bool FEncounter::Commanding(bool Ally) const
{
	return Units.ContainsByPredicate([&](const FFighter& U){return U.Ally==Ally && U.Hero && U.HP>0;});
}

int32 FEncounter::FighterAt(FVector2D At) const
{
	return Units.IndexOfByPredicate([&](const FFighter& U){
		return U.Ally && !U.Tower && (U.At-At).Size()<=Radius;
	});
}

bool FEncounter::Placement(int32 Unit,FVector2D To,int32& SwapWith) const
{
	SwapWith=INDEX_NONE;
	if (Stage!=EStage::Formation || !Units.IsValidIndex(Unit) || !Valid(To) || To.Y<Front) return false;
	if (!Units[Unit].Ally || Units[Unit].Tower) return false;
	To=Bound(To);
	for (int I=0; I<Units.Num(); ++I)
	{
		const auto& V=Units[I];
		if (I==Unit || (V.At-To).Size()>=2*Radius) continue;
		if (V.Tower || (V.At-To).Size()>Radius) return false;
		SwapWith=I;
		break;
	}
	return true;
}

bool FEncounter::Arrange(int32 Unit,FVector2D To)
{
	int32 Other;
	if (!Placement(Unit,To,Other)) return false;
	if (Other>=0) Swap(Units[Other].At,Units[Unit].At);
	else Units[Unit].At=Bound(To);
	return true;
}

bool FEncounter::Begin()
{
	if (Stage!=EStage::Formation) return false;
	Stage=EStage::Live;
	Evaluate();
	return true;
}

void FEncounter::Hurt(FFighter& U,int32 Damage,FVector2D From)
{
	if (U.Ward>0) Damage=FMath::Max(1,Damage/3);
	Damage=FMath::Min(U.HP,Damage);
	U.HP-=Damage;
	U.Flash=.18f;
	Effects.Add({From,U.At,Damage,.48f});
}

void FEncounter::Blast(FVector2D Point,int32 Damage,double Range)
{
	for (auto& U : Units)
		if (U.HP && !U.Ally && (Point-U.At).Size()<=Range) Hurt(U,Damage,Point);
}

bool FEncounter::Ready(int32 Index) const
{
	return Stage==EStage::Live && Index>=0 && Index<4 && Commanding() && Cooldown[Index]<=0 && Mana>=Cost[Index];
}

bool FEncounter::CanCast(int32 Index,FVector2D Point) const
{
	if (!Ready(Index) || !Valid(Point)) return false;
	return Index==0 || Index==3 || Units.ContainsByPredicate([&](const FFighter& U){
		return U.Ally && U.HP && (Point-U.At).Size()<=Area[Index];
	});
}

// EW: DP-LEGIONCLOCK
bool FEncounter::Spell(int32 Index,FVector2D Point)
{
	if (!CanCast(Index,Point)) return false;
	if (Index==0) Blast(Point,32,Area[Index]);
	else if (Index==3) { Meteor=Point; MeteorTime=1.2f; }
	else
	{
		bool Applied=false;
		for (auto& U : Units)
			if (U.Ally && U.HP && (Point-U.At).Size()<=Area[Index])
			{
				(Index==1 ? U.Haste : U.Ward)=4;
				Applied=true;
			}
		if (!Applied) return false;
	}
	LastCast=Point;
	LastSpell=Index;
	CastTime=.4f;
	Mana-=Cost[Index];
	Cooldown[Index]=Recharge[Index];
	Evaluate();
	return true;
}

// Integrate all desired velocities together. Separate overlapping circles without
// forcing stationary ranged units to walk, or pushing a castle off its foundation.
void FEncounter::MoveUnits(float Seconds)
{
	for (auto& U : Units) if (U.HP && !U.Tower) U.At=Bound(U.At+U.Velocity*Seconds);
	for (int Pass=0; Pass<4; ++Pass)
		for (int I=0; I<Units.Num(); ++I)
			for (int J=I+1; J<Units.Num(); ++J)
			{
				auto& A=Units[I];
				auto& B=Units[J];
				if (!A.HP || !B.HP || (A.Tower && B.Tower)) continue;
				const auto Gap=B.At-A.At;
				const double Length=Gap.Size();
				if (Length>=Radius*2) continue;
				const auto Push=(Length>1.e-6 ? Gap/Length : FVector2D(1,0))*(Radius*2-Length);
				if (!A.Tower) A.At=Bound(A.At-Push*(B.Tower ? 1. : .5));
				if (!B.Tower) B.At=Bound(B.At+Push*(A.Tower ? 1. : .5));
			}
}

void FEncounter::Evaluate()
{
	bool Allies=false, Enemies=false;
	for (const auto& U : Units) if (U.HP) (U.Ally ? Allies : Enemies)=true;
	if (Allies && Enemies && Elapsed<120) return;
	// Mutual destruction is a loss. A surviving defender wins on timeout.
	Won=Allies && (!Enemies || (Elapsed>=120 && Kind==EClash::Defense));
	Stage=EStage::Result;
}

void FEncounter::StepBattle(float Seconds)
{
	Elapsed+=Seconds;
	for (float& Timer : Cooldown) Timer=FMath::Max(0.f,Timer-Seconds);
	for (auto& Fx : Effects) Fx.Life-=Seconds;
	Effects.RemoveAll([](const FEffect& Fx){ return Fx.Life<=0; });
	CastTime=FMath::Max(0.f,CastTime-Seconds);
	if (MeteorTime>0 && (MeteorTime-=Seconds)<=0)
	{
		Blast(Meteor,95,Area[3]);
		LastCast=Meteor;
		LastSpell=3;
		CastTime=.5f;
	}
	struct FStrike { FFighter* Victim; int Damage; FVector2D Origin; };
	TArray<FStrike,TInlineAllocator<18>> Pending;
	for (auto& U : Units)
	{
		if (!U.HP) continue;
		U.Flash=FMath::Max(0.f,U.Flash-Seconds);
		U.Velocity=FVector2D::ZeroVector;
		U.Haste=FMath::Max(0.f,U.Haste-Seconds);
		U.Ward=FMath::Max(0.f,U.Ward-Seconds);
		const double Rate=U.Haste>0 ? 1.8 : 1.;
		U.Delay=FMath::Max(0.f,U.Delay-Seconds*float(Rate));
		FFighter* Target=nullptr;
		double Best=MAX_flt;
		for (auto& V : Units)
		{
			if (U.Ally==V.Ally || !V.HP) continue;
			const double D=(U.At-V.At).Size();
			if (D<Best) { Best=D; Target=&V; }
		}
		if (!Target) continue;
		if (Best<=U.Range)
		{
			if (U.Delay>0) continue;
			const int Base=U.Attack*U.Count();
			Pending.Add({Target,Base+(!U.Hero && Commanding(U.Ally) ? (Base+4)/5 : 0),U.At});
			U.Delay=U.Interval;
		}
		else if (!U.Tower)
		{
			auto Direction=(Target->At-U.At)/Best;
			// Steer around a friendly front rank instead of running into its back.
			const FVector2D Side(-Direction.Y,Direction.X);
			for (const auto& V : Units)
			{
				if (&V==&U || !V.HP || V.Ally!=U.Ally) continue;
				const auto Gap=V.At-U.At;
				const double Forward=Gap|Direction, Lateral=Gap|Side;
				if (Forward<=0 || Forward>=108 || FMath::Abs(Lateral)>=Radius*2) continue;
				Direction=(Direction+Side*(Lateral>=0 ? -1.6 : 1.6)).GetSafeNormal();
				break;
			}
			U.Velocity=Direction*(Rate*100./U.Interval);
		}
	}
	for (auto Hit : Pending) if (Hit.Victim->HP) Hurt(*Hit.Victim,Hit.Damage,Hit.Origin);
	MoveUnits(Seconds);
	Evaluate();
}

// Fixed steps keep casualties and casting windows independent of frame rate.
bool FEncounter::Tick(float Seconds)
{
	if (Stage!=EStage::Live || !FMath::IsFinite(Seconds) || Speed<=0 || Seconds<=0) return false;
	// Count fractional steps. Subtracting decimal seconds repeatedly can drop
	// the last step of a half-second frame, changing the collision outcome.
	constexpr int StepsPerSecond=40;
	Remainder+=double(Seconds)*Speed*StepsPerSecond;
	while (Remainder>=1. && Stage==EStage::Live)
	{
		StepBattle(1.f/StepsPerSecond);
		Remainder-=1.;
	}
	return true;
}
}
