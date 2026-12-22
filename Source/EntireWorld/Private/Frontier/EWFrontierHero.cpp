#include "EW/Frontier/EWCampaign.h"
#include "EWFrontierCombatRules.h"
#include "EW/Run/EWRunStateSubsystem.h"

namespace EW::Frontier
{
bool FHeroState::Recruit(FMatch& Game)
{
	if (Hero.Busy() || Hero.Retinue >= FMatch::MaxRetinue)
		return Game.Tell(TEXT("전투·회복 중이거나 직속대가 가득 찼습니다"),true);
	if (!Game.Spend(EOrder::Train)) return false;
	Hero.Retinue = FMath::Min(FMatch::MaxRetinue,Hero.Retinue+3);
	return true;
}

int32 FHeroState::Duel(FMatch& Game,int32 Opponent,int32 Damage,float Seconds)
{
	Hero.Duel=Opponent;
	if (Opponent<0) { Hero.Swing=0; return 0; }
	const int32 Amount=CombatRules::Strike(Hero.Swing,Seconds) ? 4*Hero.Power() : 0;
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

// EW: DP-RECOVER
void FHeroState::Fall(FMatch& Game)
{
	Hero.Duel = INDEX_NONE;
	Hero.Wounds = 0;
	Hero.Swing = 0;
	Hero.Retinue = 0;
	Hero.Formation=FFormation();
	const int32 Lost = (Hero.Gear+1)/2;
	Game.Exploration.Drop(Game.Random.RandRange(0,Game.Camps().Num()-1),Lost);
	Hero.Gear -= Lost;
	Hero.Recovery = 6;
	Hero.At = Hero.Goal = FGlobe::Canonical(Game.Towns()[0].At + FVector2D(FMatch::HeroOffset*Game.FieldScale(),0));
	Game.Tell(FString::Printf(TEXT("영웅 귀환  ·  직속대 전멸  ·  장비 %d개 유실"),Lost),true);
}

bool FHeroState::Travel(FMatch& Game,FVector2D Goal)
{
	if (Hero.Busy()) return Game.Tell(TEXT("영웅이 전투 또는 회복 중입니다"),true);
	Hero.Goal = FGlobe::Canonical(Goal);
	return true;
}

void FHeroState::StepHero(FMatch& Game,float Seconds)
{
	if (Game.Legions()) { StepParty(Game,Seconds); return; }
	const auto& Spots=Game.Camps();
	if (Hero.Recovery > 0)
	{
		Hero.Recovery = FMath::Max(0.f,Hero.Recovery-Seconds);
		return;
	}
	if (Hero.Fighting >= 0)
	{
		Hero.BattleTime -= Seconds;
		if (Hero.BattleTime > 0) return;
		const int32 Index=Hero.Fighting;
		const auto& S = Spots[Index];
		Hero.Fighting = -1;
		if (Hero.Power() < S.Danger) { Fall(Game); return; }
		Game.Exploration.Take(Index);
		Hero.Retinue = FMath::Max(0, Hero.Retinue-S.Danger/3);
		Hero.XP += 2;
		++Hero.Gear;
		Game.Run->AddResource(EEWResourceType::Gold,20);
		Game.Run->AddResource(FMatch::Currency(S.Resource),2);
		Game.Tell(FMatch::ResourceName(S.Resource) + TEXT(" +2  ·  장비 +1  ·  경험치 +2  ·  +20골드"));
		return;
	}
	if (Hero.Duel>=0) return;
	const double Remaining = FGlobe::Distance(Hero.At,Hero.Goal);
	const double Step = Seconds*740.*FMatch::RoadScale;
	Hero.At = Remaining<=Step ? Hero.Goal : FGlobe::Along(Hero.At,Hero.Goal,Step/Remaining);
	for (int32 I = 0; I < Spots.Num(); ++I)
	{
		const auto& S = Spots[I];
		const double Distance = FGlobe::Distance(S.At,Hero.At);
		if (Distance < 1000) Game.Exploration.Mark(I);
		if (Distance >= 190 || FGlobe::Distance(Hero.Goal,S.At) >= 250) continue;
		if (S.LostGear)
		{
			Hero.Gear += Game.Exploration.Recover(I);
			Game.Tell(TEXT("유실 장비를 되찾았습니다"));
		}
		if (S.Taken) continue;
		Hero.At = Hero.Goal = S.At;
		Hero.Fighting = I;
		Hero.BattleTime = 2.5f;
		return;
	}
}
}
