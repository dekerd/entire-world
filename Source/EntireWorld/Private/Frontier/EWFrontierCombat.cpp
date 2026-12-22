#include "EW/Frontier/EWCampaign.h"
#include "EWFrontierCombatRules.h"
#include "EW/Run/EWRunStateSubsystem.h"

namespace EW::Frontier
{
namespace
{
constexpr double RoadContactRadius = 490.*FMatch::RoadScale;
int Melee(int Soldiers) { return 4*FMath::Min(Soldiers,5); }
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

void FBattleState::Capture(FMatch& Game,const FColumn& G)
{
	Game.City.Capture(G);
	Game.Invasion.OnConquest(G.To,G.Friendly);
	const auto& C = Game.Towns()[G.To];
	if (C.Friendly)
	{
		if (G.From>=0) Game.Land.Build(G.From,G.To);
		Game.Run->AddResource(EEWResourceType::Gold,FMatch::CaptureGold);
		Game.Tell(C.Name + TEXT(" 점령  ·  ") + C.RecruitName() + FString::Printf(TEXT(" 합류  ·  +%d골드"),FMatch::CaptureGold));
		if (!Game.FrontEnabled() && Game.Owned()==Game.Towns().Num()) Game.State = EPhase::Won;
	}
	else
	{
		if (Game.Selected==G.To) Game.Selected = 0;
		Game.Tell(C.Name + TEXT(" 함락"),true);
		if (G.To==0) Game.State = EPhase::Lost;
	}
}

// EW: DP-FRONTIERCOMBAT
void FBattleState::ResolveRoads(FMatch& Game,float Seconds)
{
	if (Game.Legions()) { CheckEncounters(Game); return; }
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
			if (FGlobe::Distance(At,Game.Location(Other))<=RoadContactRadius) Target=J;
		}
		if (Target!=INDEX_NONE) Mode = ECombat::Field;
		// A scout standing on the spawn point cannot pin the whole army inside its keep.
		else if (!G.Friendly && Hero.Fighting<0 && Hero.Recovery<=0 &&
			FGlobe::Distance(At,Cities[G.From].At)>CombatRules::SiegeRange*FMatch::RoadScale && FGlobe::Distance(At,Hero.At)<=400*FMatch::RoadScale)
		{
			Mode = ECombat::Hero;
			if (Duel<0 || G.Id==Hero.Duel) Duel=I;
		}
		else if (C.Friendly!=G.Friendly && FGlobe::Distance(At,C.At)<=CombatRules::SiegeRange*FMatch::RoadScale+.1)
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
