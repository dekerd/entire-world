#include "EW/Frontier/EWCampaign.h"
#include "EWFrontierCombatRules.h"

namespace EW::Frontier
{
static void AddSoldiers(FEncounter& A,const FCity& C,const FCompany& G,int Slot,bool Ally)
{
	const auto Unit=C.Profile(G.Tier,G.School,Ally ? C.UnitRank : 1);
	auto& Fighter=A.Units.Add_GetRef({C.Unit(G.Tier).Name,Ally,false,false,Slot,G.At,Unit.Health*G.Count,Unit.Health,Unit.Attack,Unit.Range,Unit.AttackSeconds()});
	Fighter.Origin=G.Origin;
	Fighter.Tier=G.Tier;
	Fighter.Rank=Ally ? C.UnitRank : 1;
}

TArray<int32,TInlineAllocator<3>> FCity::GuardStacks() const
{
	TArray<int32,TInlineAllocator<3>> Counts;
	const int N=FMath::Min(3,FMath::DivideAndRoundUp(Guard,8));
	for (int I=0;I<N;++I) Counts.Add(Guard/N+(I<Guard%N));
	return Counts;
}

static void AddGarrison(FEncounter& A,const FCity& C,int Town,bool Ally)
{
	const int HP=FMath::Max(1,C.Health);
	A.Units.Add({C.Name,Ally,false,true,-1,{460,Ally ? 560. : 60.},HP,HP,4+C.Fort*3,720,1.6f});
	const auto Stacks=C.GuardStacks();
	for (int I=0; I<Stacks.Num(); ++I)
	{
		const FVector2D Position{460.+(I==0 ? 0 : I==1 ? -157 : 157),Ally ? 418. : 202.};
		AddSoldiers(A,C,{Town,Stacks[I],Position,C.Population,C.School},I,Ally);
	}
}

void FBattleState::Open(FMatch& Game,EClash Kind,int32 Town,int32 Enemy,int32 Site)
{
	Arena=FEncounter();
	Arena.Stage=EStage::Formation;
	Arena.Kind=Kind;
	Arena.Site=Site;
	Arena.Town=Town;
	const auto& H=Game.Leader();
	if (Kind==EClash::Defense)
	{
		AddGarrison(Arena,Game.Towns()[Town],Town,true);
		Arena.Title=Game.Towns()[Town].Name+TEXT("  ·  수성전");
	}
	else
	{
		Arena.Mana=70+H.Level()*5+H.Gear*5;
		const int HP=90+H.Level()*15+H.Gear*12;
		Arena.Units.Add({H.Name(),true,true,false,-1,H.Formation.Commander,HP,HP,7+H.Level()*2+H.Gear*2,162,.9f});
		for (int I=0; I<FFormation::Slots; ++I)
		{
			const auto& G=H.Formation.Groups[I];
			if (G.Count) AddSoldiers(Arena,Game.Towns()[G.Origin],G,I,true);
		}
	}
	if (Kind==EClash::Siege)
	{
		AddGarrison(Arena,Game.Towns()[Town],Town,false);
		Arena.Title=Game.Towns()[Town].Name+TEXT("  ·  공성전");
	}
	else if (Kind==EClash::Camp)
	{
		Arena.Title=TEXT("중립 유적  ·  탐험");
		Arena.Units.Add({TEXT("파수꾼"),false,false,false,0,{460,202},18*Game.Camps()[Site].Danger,18,4,82,1.15f});
	}
	else
	{
		const auto& G=Game.Marches()[Enemy];
		Arena.Enemy=G.Id;
		if (Kind==EClash::Field) Arena.Title=H.Name()+TEXT("  ·  야전");
		const int HP=50+G.WaveNumber*8;
		Arena.Units.Add({TEXT("침공자"),false,true,false,-1,{460,66},HP,HP,6+G.WaveNumber,162,1.f});
		const int N=FMath::Min(4,(G.Troops+5)/6);
		for (int I=0; I<N; ++I)
		{
			const int Count=G.Troops/N+(I<G.Troops%N);
			const auto Unit=G.Raider();
			Arena.Units.Add({FMatch::UnitName(G.Kind),false,false,false,I,{460.+(I-(N-1)*.5)*132.,195.},Count*Unit.Health,Unit.Health,
				Unit.Attack,Unit.Range,Unit.AttackSeconds()});
		}
	}
	Arena.Initial=Arena.Survivors(true);
	Arena.Hostile=Arena.Survivors(false);
}

// EW: DP-LEGIONBATTLE
void FBattleState::CheckEncounters(FMatch& Game)
{
	if (Arena.Active()) return;
	const auto& Towns=Game.Towns();
	const auto& Columns=Game.Marches();
	for (int I=0; I<Columns.Num(); ++I)
	{
		const auto& G=Columns[I];
		const auto At=Game.Location(G);
		const auto& C=Towns[G.To];
		if (!C.Friendly)
		{
			if (G.Progress>=1.f) { Game.City.Receive(G); Game.Army.Disband(I); Game.Army.RemoveFallen(); return; }
			continue;
		}
		for (const FHero* H : {&Game.Leader(),Game.Deputy()})
			if (H && !H->Busy() && FGlobe::Distance(H->At,At)<410)
			{
				Game.Champion.Select(H->Id);
				Open(Game,EClash::Field,G.To,I,-1);
				return;
			}
		if (FGlobe::Distance(C.At,At)<=CombatRules::SiegeRange+1)
		{
			Open(Game,EClash::Defense,G.To,I,-1);
			return;
		}
	}
	for (const FHero* H : {&Game.Leader(),Game.Deputy()})
	{
		if (!H || H->Busy()) continue;
		for (int I=0; I<Towns.Num(); ++I)
			if (!Towns[I].Friendly && FGlobe::Distance(H->Goal,Towns[I].At)<470 && FGlobe::Distance(H->At,Towns[I].At)<480)
			{
				Game.Champion.Select(H->Id);
				Open(Game,EClash::Siege,I,-1,-1);
				return;
			}
		for (int I=0; I<Game.Camps().Num(); ++I)
		{
			const auto& S=Game.Camps()[I];
			if (S.Taken || FGlobe::Distance(H->Goal,S.At)>=250 || FGlobe::Distance(H->At,S.At)>=190) continue;
			Game.Champion.Select(H->Id);
			Open(Game,EClash::Camp,-1,-1,I);
			return;
		}
	}
}

bool FBattleState::Tempo(int32 Speed)
{
	if (Arena.Stage!=EStage::Live || (Speed!=1 && Speed!=2 && Speed!=4)) return false;
	Arena.Speed=Speed;
	return true;
}

bool FBattleState::Engage(FMatch& Game)
{
	if (!Arena.Begin()) return false;
	if (Arena.Kind!=EClash::Defense) Game.Champion.Remember(Arena);
	return true;
}

// EW: DP-LEGIONBATTLE
bool FBattleState::Settle(FMatch& Game)
{
	if (Arena.Stage!=EStage::Result) return false;
	const bool Defense=Arena.Kind==EClash::Defense;
	const int Index=Game.Marches().IndexOfByPredicate([&](const FColumn& G){ return G.Id==Arena.Enemy; });
	if (Arena.Enemy>=0 && Index<0) return false;
	if (!Defense) Game.Champion.Return(Game,Arena);
	if (Defense || Arena.Kind==EClash::Siege)
	{
		const int Target=Arena.Town;
		if (Arena.Won!=Defense)
		{
			int From=Defense ? Game.Marches()[Index].From : INDEX_NONE;
			if (!Defense)
				for (int I=0; I<Game.Towns().Num(); ++I)
					if (Game.Towns()[I].Friendly && Game.Adjacent(I,Target)) { From=I; break; }
			Capture(Game,FColumn{0,From,Target,Defense ? Arena.Survivors(false) : 0,1,1,!Defense,-1});
			if (!Defense && !Game.Deputy())
			{
				const auto Home=Game.Towns()[0].Friendly ? Game.Towns()[0].At : Game.Towns()[Target].At;
				Game.Champion.WelcomeDeputy(FGlobe::Canonical(Home-FVector2D(FMatch::HeroOffset,0)));
			}
			Game.Invasion.ScoutWave(Game);
		}
		else
		{
			for (const auto& U : Arena.Units)
				if (U.Tower) Game.City.AfterSiege(Target,Arena.Survivors(Defense),U.HP);
		}
	}
	if (Index>=0)
	{
		const auto& G=Game.Marches()[Index];
		if (!Defense && !Arena.Won && Arena.Survivors(false)>0)
			Game.Army.Damage(Index,(G.Troops-Arena.Survivors(false))*SoldierHP);
		else Game.Army.Disband(Index);
		Game.Army.RemoveFallen();
	}
	Arena=FEncounter();
	return true;
}
}
