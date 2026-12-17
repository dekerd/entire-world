#include "EW/Frontier/EWCampaign.h"
#include "EW/Run/EWRunStateSubsystem.h"

namespace EW::Frontier
{
namespace
{
constexpr double Contact = 490.;
constexpr double SiegeRange = 640.;
int Melee(int Soldiers) { return 4*FMath::Min(Soldiers,5); }

bool Strike(float& Timer, float Delta)
{
	Timer += Delta;
	if (Timer+1.e-5f<StrikePeriod) return false;
	Timer = FMath::Max(0.f,Timer-StrikePeriod);
	return true;
}

// Only the front soldier can have partial health. Carry the remainder between blows.
void Hurt(int& Count, int& Wounds, int Damage)
{
	const int Remaining = FMath::Max(0,Count*SoldierHP-Wounds-Damage);
	Count = (Remaining+SoldierHP-1)/SoldierHP;
	Wounds = Count*SoldierHP-Remaining;
}
}

int32 FMatch::StrikeDamage(const FColumn& G) const
{
	int Attack = Melee(G.Troops);
	if (G.Kind==ERaidKind::Breakers && G.Combat==FColumn::ECombat::Siege) Attack+=4;
	if (G.Friendly)
	{
		Attack += Cities[G.From].Assault;
		if (G.School==0) Attack += 2;
		if (Region(1)) Attack += 2;
		if (Schools()>=2) ++Attack;
	}
	return Attack;
}

int32 FMatch::CounterDamage(int32 Town) const
{
	const int Count = Cities[Town].Guard;
	return Count ? Melee(Count)+Defense(Town) : 0;
}

void FMatch::Capture(FColumn& G)
{
	auto& C = Cities[G.To];
	C.Friendly = G.Friendly;
	OnConquest(G.To);
	C.Guard = G.Troops;
	C.Wounds = G.Wounds;
	G.Troops = 0;
	C.Production = C.Volley = 0;
	C.Besieged = false;
	C.Health = C.MaxHealth()/2;
	if (C.Friendly)
	{
		Roads.AddUnique(FIntPoint(FMath::Min(G.From,G.To),FMath::Max(G.From,G.To)));
		Run->AddResource(EEWResourceType::Gold,CaptureGold);
		Tell(C.Name + TEXT(" 점령  ·  ") + C.Unit + FString::Printf(TEXT(" 합류  ·  +%d G"),CaptureGold));
		if (Owned()==Cities.Num()) State = EPhase::Won;
	}
	else
	{
		if (Selected==G.To) Selected = 0;
		Tell(C.Name + TEXT(" 함락"),true);
		if (G.To==0) State = EPhase::Lost;
	}
}

// EW: DP-FRONTIERCOMBAT
void FMatch::ResolveRoads(float Seconds)
{
	using ECombat = FColumn::ECombat;
	for (auto& Hit : Impacts) Hit.Age += Seconds;
	Impacts.RemoveAll([](const FImpact& Hit){ return Hit.Age>=.75f; });
	for (auto& C : Cities) C.Besieged = false;
	for (auto& G : Columns)
	{
		const auto& C = Cities[G.To];
		const double Length = FGlobe::Distance(Cities[G.From].At,C.At);
		const float Limit = C.Friendly==G.Friendly ? 1.f : FMath::Max(0.,1.-SiegeRange/Length);
		if (!G.Halted && !G.Attacking()) G.Progress = FMath::Max(G.Progress,FMath::Min(Limit,G.Progress+Seconds/G.Travel));
		G.Combat = ECombat::None;
	}

	// Choose targets first. A lethal blow cannot cancel a return hit due on the same tick.
	TArray<int32,TInlineAllocator<32>> Damage;
	Damage.Init(0,Columns.Num());
	TArray<int32,TInlineAllocator<8>> Siege, Counter;
	Siege.Init(0,Cities.Num());
	Counter.Init(INDEX_NONE,Cities.Num());
	int Duel = INDEX_NONE;
	int HeroDamage = 0;
	auto Impact = [&](FVector2D From, FVector2D To, int Amount, bool Friendly)
	{
		if (Territory.Known(From) && Territory.Known(To))
			Impacts.Add(FImpact{From,To,Amount,Friendly});
	};
	for (int I=0; I<Columns.Num(); ++I)
	{
		auto& G = Columns[I];
		const auto At = Location(G);
		const auto& C = Cities[G.To];
		int Target = INDEX_NONE;
		for (int J=0; J<Columns.Num(); ++J)
		{
			const auto& Other = Columns[J];
			if (Other.Friendly==G.Friendly || G.From!=Other.To || G.To!=Other.From) continue;
			if (Target!=INDEX_NONE && Other.Progress<=Columns[Target].Progress) continue;
			if (FGlobe::Distance(At,Location(Other))<=Contact) Target=J;
		}
		if (Target!=INDEX_NONE) G.Combat = ECombat::Field;
		// A scout standing on the spawn point cannot pin the whole army inside its keep.
		else if (!G.Friendly && Hero.Fighting<0 && Hero.Recovery<=0 &&
			FGlobe::Distance(At,Cities[G.From].At)>SiegeRange && FGlobe::Distance(At,Hero.At)<=400)
		{
			G.Combat = ECombat::Hero;
			if (Duel<0 || G.Id==Hero.Duel) Duel=I;
		}
		else if (C.Friendly!=G.Friendly && FGlobe::Distance(At,C.At)<=SiegeRange+.1)
		{
			G.Combat = ECombat::Siege;
			Cities[G.To].Besieged = true;
			if (Counter[G.To]<0) Counter[G.To]=I;
		}
		if (!G.Attacking()) { G.Swing=0; continue; }
		if (!Strike(G.Swing,Seconds)) continue;
		const int Amount = StrikeDamage(G);
		if (Target>=0)
		{
			Damage[Target] += Amount;
			Impact(At,Location(Columns[Target]),Amount,G.Friendly);
		}
		else if (G.Combat==ECombat::Hero)
		{
			HeroDamage += Amount;
			Impact(At,Hero.At,Amount,false);
		}
		else
		{
			Siege[G.To] += Amount;
			Impact(At,C.At,Amount,G.Friendly);
		}
	}

	if (Duel>=0)
	{
		Hero.Duel = Columns[Duel].Id;
		if (Strike(Hero.Swing,Seconds))
		{
			const int Amount = 4*Hero.Power();
			Damage[Duel] += Amount;
			Impact(Hero.At,Location(Columns[Duel]),Amount,true);
		}
		Hero.Wounds += HeroDamage;
		if (Hero.Wounds>=Hero.Power()*SoldierHP) Fall();
	}
	else { Hero.Duel=INDEX_NONE; Hero.Swing=0; }

	for (int I=0; I<Cities.Num(); ++I)
	{
		auto& C = Cities[I];
		if (!C.Besieged || !C.Guard) C.Volley=0;
		else if (Strike(C.Volley,Seconds))
		{
			const int Amount = CounterDamage(I);
			Damage[Counter[I]] += Amount;
			Impact(C.At,Location(Columns[Counter[I]]),Amount,C.Friendly);
		}
		// One layer per volley. The castle is vulnerable only after the garrison falls.
		if (C.Guard) Hurt(C.Guard,C.Wounds,Siege[I]);
		else C.Health = FMath::Max(0,C.Health-Siege[I]);
	}
	for (int I=0; I<Columns.Num(); ++I)
	{
		auto& G = Columns[I];
		Hurt(G.Troops,G.Wounds,Damage[I]);
	}
	// A continuous fight counts as one interception even when soldiers arrive separately.
	if (Duel>=0 && Hero.Duel>=0 && !Columns[Duel].Troops)
	{
		const auto* Next = Columns.FindByPredicate([](const FColumn& G){
			return G.Combat==ECombat::Hero && G.Troops>0;
		});
		Hero.Duel = Next ? Next->Id : INDEX_NONE;
		Hero.Swing = 0;
		if (!Next)
		{
			Hero.Retinue = FMath::Max(0,Hero.Retinue-Hero.Wounds/SoldierHP);
			Hero.Wounds = 0;
			++Hero.XP;
			Tell(TEXT("영웅이 적 부대를 차단했습니다"));
		}
	}
	for (auto& G : Columns)
	{
		if (State!=EPhase::Playing || !G.Troops) continue;
		auto& C = Cities[G.To];
		if (G.Friendly!=C.Friendly && G.Combat==ECombat::Siege && !C.Health)
			Capture(G);
		else if (G.Friendly==C.Friendly && G.Progress>=1 && !G.Attacking())
		{
			C.Guard += G.Troops;
			Hurt(C.Guard,C.Wounds,G.Wounds);
			G.Troops = 0;
		}
	}
	Columns.RemoveAll([](const FColumn& G){ return G.Troops<=0; });
}
}
