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
		Attack += Towns()[G.From].Assault;
		if (G.School==0) Attack += 2;
		if (Region(1)) Attack += 2;
		if (Schools()>=2) ++Attack;
	}
	return Attack;
}

int32 FMatch::CounterDamage(int32 Town) const
{
	const int Count = Towns()[Town].Guard;
	return Count ? Melee(Count)+Defense(Town) : 0;
}

void FCityState::Capture(const FColumn& G)
{
	auto& C = Cities[G.To];
	C.Friendly = G.Friendly;
	C.Guard = G.Troops;
	C.Wounds = G.Wounds;
	C.Production = C.Volley = C.RecruitCredit = 0;
	C.Besieged = false;
	C.Health = C.MaxHealth()/2;
	C.Repeat.Reset();
	// A supply order must not silently turn into an attack after the destination falls.
	if (!C.Friendly)
		for (auto& Other : Cities)
			if (Other.Repeat.IsSet() && Other.Repeat->Destination==G.To) Other.Repeat.Reset();
}

void FCityState::Receive(const FColumn& G)
{
	auto& C = Cities[G.To];
	C.Guard += G.Troops;
	Hurt(C.Guard,C.Wounds,G.Wounds);
}

void FBattleState::Capture(FMatch& Game,const FColumn& G)
{
	Game.City.Capture(G);
	Game.Invasion.OnConquest(G.To,G.Friendly);
	const auto& C = Game.Towns()[G.To];
	if (C.Friendly)
	{
		Game.Land.Build(G.From,G.To);
		Game.Run->AddResource(EEWResourceType::Gold,FMatch::CaptureGold);
		Game.Tell(C.Name + TEXT(" 점령  ·  ") + C.Unit + FString::Printf(TEXT(" 합류  ·  +%d G"),FMatch::CaptureGold));
		if (Game.Owned()==Game.Towns().Num()) Game.State = EPhase::Won;
	}
	else
	{
		if (Game.Selected==G.To) Game.Selected = 0;
		Game.Tell(C.Name + TEXT(" 함락"),true);
		if (G.To==0) Game.State = EPhase::Lost;
	}
}

void FArmyState::Move(const FMatch& Game,float Seconds)
{
	const auto& Cities=Game.Towns();
	for (auto& G : Columns)
	{
		const auto& C = Cities[G.To];
		const double Length = FGlobe::Distance(Cities[G.From].At,C.At);
		const float Limit = C.Friendly==G.Friendly ? 1.f : FMath::Max(0.,1.-SiegeRange/Length);
		if (!G.Halted && !G.Attacking()) G.Progress = FMath::Max(G.Progress,FMath::Min(Limit,G.Progress+Seconds/G.Travel));
	}
}

bool FArmyState::Engage(int32 Index,FColumn::ECombat Mode,float Seconds)
{
	auto& G=Columns[Index];
	G.Combat=Mode;
	if (!G.Attacking()) { G.Swing=0; return false; }
	return Strike(G.Swing,Seconds);
}

void FArmyState::Damage(int32 Index,int32 Amount)
{
	auto& G=Columns[Index];
	Hurt(G.Troops,G.Wounds,Amount);
}

void FArmyState::RemoveFallen()
{
	Columns.RemoveAll([](const FColumn& G){ return G.Troops<=0; });
}

void FCityState::Defend(int32 Town,int32 Damage,bool Besieged,float Seconds,TFunctionRef<void()> Counter)
{
	auto& C = Cities[Town];
	C.Besieged=Besieged;
	if (!Besieged || !C.Guard) C.Volley=0;
	else if (Strike(C.Volley,Seconds)) Counter();
	// One layer per volley. The castle is vulnerable only after the garrison falls.
	if (C.Guard) Hurt(C.Guard,C.Wounds,Damage);
	else C.Health = FMath::Max(0,C.Health-Damage);
}

int32 FHeroState::Duel(FMatch& Game,int32 Opponent,int32 Damage,float Seconds)
{
	Hero.Duel=Opponent;
	if (Opponent<0) { Hero.Swing=0; return 0; }
	const int32 Amount=Strike(Hero.Swing,Seconds) ? 4*Hero.Power() : 0;
	Hero.Wounds+=Damage;
	if (Hero.Wounds>=Hero.Power()*SoldierHP) Fall(Game);
	return Amount;
}

void FHeroState::FinishDuel(FMatch& Game,int32 Next)
{
	Hero.Duel=Next;
	Hero.Swing=0;
	if (Next>=0) return;
	Hero.Retinue = FMath::Max(0,Hero.Retinue-Hero.Wounds/SoldierHP);
	Hero.Wounds = 0;
	++Hero.XP;
	Game.Tell(TEXT("영웅이 적 부대를 차단했습니다"));
}

// EW: DP-FRONTIERCOMBAT
void FBattleState::ResolveRoads(FMatch& Game,float Seconds)
{
	const auto& Cities=Game.Towns();
	const auto& Columns=Game.Marches();
	const auto& Hero=Game.Leader();
	using ECombat = FColumn::ECombat;
	for (auto& Hit : Impacts) Hit.Age += Seconds;
	Impacts.RemoveAll([](const FImpact& Hit){ return Hit.Age>=.75f; });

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
		if (Game.Map().Known(From) && Game.Map().Known(To))
			Impacts.Add(FImpact{From,To,Amount,Friendly});
	};
	for (int I=0; I<Columns.Num(); ++I)
	{
		const auto& G = Columns[I];
		auto Mode = ECombat::None;
		const auto At = Game.Location(G);
		const auto& C = Cities[G.To];
		int Target = INDEX_NONE;
		for (int J=0; J<Columns.Num(); ++J)
		{
			const auto& Other = Columns[J];
			if (Other.Friendly==G.Friendly || G.From!=Other.To || G.To!=Other.From) continue;
			if (Target!=INDEX_NONE && Other.Progress<=Columns[Target].Progress) continue;
			if (FGlobe::Distance(At,Game.Location(Other))<=Contact) Target=J;
		}
		if (Target!=INDEX_NONE) Mode = ECombat::Field;
		// A scout standing on the spawn point cannot pin the whole army inside its keep.
		else if (!G.Friendly && Hero.Fighting<0 && Hero.Recovery<=0 &&
			FGlobe::Distance(At,Cities[G.From].At)>SiegeRange && FGlobe::Distance(At,Hero.At)<=400)
		{
			Mode = ECombat::Hero;
			if (Duel<0 || G.Id==Hero.Duel) Duel=I;
		}
		else if (C.Friendly!=G.Friendly && FGlobe::Distance(At,C.At)<=SiegeRange+.1)
		{
			Mode = ECombat::Siege;
			if (Counter[G.To]<0) Counter[G.To]=I;
		}
		if (!Game.Army.Engage(I,Mode,Seconds)) continue;
		const int Amount = Game.StrikeDamage(G);
		if (Target>=0)
		{
			Damage[Target] += Amount;
			Impact(At,Game.Location(Columns[Target]),Amount,G.Friendly);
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

	const auto HeroAt=Hero.At;
	const int ReturnHit=Game.Champion.Duel(Game,Duel<0 ? INDEX_NONE : Columns[Duel].Id,HeroDamage,Seconds);
	if (ReturnHit)
	{
		Damage[Duel] += ReturnHit;
		Impact(HeroAt,Game.Location(Columns[Duel]),ReturnHit,true);
	}
	for (int I=0; I<Cities.Num(); ++I)
	{
		Game.City.Defend(I,Siege[I],Counter[I]>=0,Seconds,[&] {
			const auto& C=Cities[I];
			const int Amount = Game.CounterDamage(I);
			Damage[Counter[I]] += Amount;
			Impact(C.At,Game.Location(Columns[Counter[I]]),Amount,C.Friendly);
		});
	}
	for (int I=0; I<Columns.Num(); ++I) Game.Army.Damage(I,Damage[I]);
	// A continuous fight counts as one interception even when soldiers arrive separately.
	if (Duel>=0 && Hero.Duel>=0 && !Columns[Duel].Troops)
	{
		const auto* Next = Columns.FindByPredicate([](const FColumn& G){
			return G.Combat==ECombat::Hero && G.Troops>0;
		});
		Game.Champion.FinishDuel(Game,Next ? Next->Id : INDEX_NONE);
	}
	for (int I=0; I<Columns.Num(); ++I)
	{
		const auto& G=Columns[I];
		if (Game.Phase()!=EPhase::Playing || !G.Troops) continue;
		const auto& C = Cities[G.To];
		if (G.Friendly!=C.Friendly && G.Combat==ECombat::Siege && !C.Health)
			Capture(Game,G);
		else if (G.Friendly==C.Friendly && G.Progress>=1 && !G.Attacking())
			Game.City.Receive(G);
		else continue;
		Game.Army.Disband(I);
	}
	Game.Army.RemoveFallen();
}
}
