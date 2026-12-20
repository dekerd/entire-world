#include "EW/Frontier/EWCampaign.h"
#include "EWFrontierCombatRules.h"

namespace EW::Frontier
{
void FArmyState::Move(const FMatch& Game,float Seconds)
{
	const auto& Cities=Game.Towns();
	for (auto& G : Columns)
	{
		const auto& C = Cities[G.To];
		const double Length = FGlobe::Distance(Cities[G.From].At,C.At);
		const float Limit = C.Friendly==G.Friendly ? 1.f : FMath::Max(0.,1.-CombatRules::SiegeRange*Game.FieldScale()/Length);
		if (!G.Halted && !G.Attacking()) G.Progress = FMath::Max(G.Progress,FMath::Min(Limit,G.Progress+Seconds/G.Travel));
	}
}

bool FArmyState::Engage(int32 Index,FColumn::ECombat Mode,float Seconds)
{
	auto& G=Columns[Index];
	G.Combat=Mode;
	if (!G.Attacking()) { G.Swing=0; return false; }
	return CombatRules::Strike(G.Swing,Seconds);
}

void FArmyState::Damage(int32 Index,int32 Amount)
{
	auto& G=Columns[Index];
	CombatRules::Hurt(G.Troops,G.Wounds,Amount);
}

void FArmyState::RemoveFallen()
{
	Columns.RemoveAll([](const FColumn& G){ return G.Troops<=0; });
}

bool FArmyState::Halt(int32 Id,bool Halted)
{
	auto* Group = Columns.FindByPredicate([&](const FColumn& G){ return G.Id==Id && G.Friendly; });
	if (!Group || Group->Halted==Halted) return false;
	Group->Halted=Halted;
	return true;
}

// EW: DP-DEPLOY
void FArmyState::Launch(const FMatch& Game,FTransfer Group,bool Friendly,int32 Wave,ERaidKind Kind)
{
	const auto [From,To,Count,Wounds] = Group;
	const auto& Cities = Game.Towns();
	const float Distance = FGlobe::Distance(Cities[From].At,Cities[To].At)/Game.FieldScale();
	const int32 School = Friendly ? Cities[From].School : -1;
	Columns.Add(FColumn{NextId++,From,To,Count,0,FMath::Max(1.f,Distance/(Friendly ? Cities[From].Speed : 360)),Friendly,School});
	auto& G=Columns.Last();
	G.Wounds=Wounds;
	G.WaveNumber=Wave;
	G.Kind=Kind;
	if (Kind==ERaidKind::Raiders) G.Travel/=1.25f;
}
}
