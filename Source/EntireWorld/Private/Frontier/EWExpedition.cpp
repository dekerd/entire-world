#include "EW/Frontier/EWCampaign.h"
#include "EW/Run/EWRunStateSubsystem.h"

namespace EW::Frontier
{
void FHeroState::Prepare()
{
	Hero.Formation.Groups[0]={0,Hero.Retinue,FFormation::DefaultPosition(0)};
}

void FHeroState::WelcomeDeputy(FVector2D At)
{
	if (ReserveHero) return;
	auto& NewHero=ReserveHero.Emplace();
	NewHero.Id=1;
	NewHero.Retinue=0;
	NewHero.At=NewHero.Goal=At;
}

bool FHeroState::Select(int32 Id)
{
	if (ReserveHero && ReserveHero->Id==Id) Swap(Hero,*ReserveHero);
	return Hero.Id==Id;
}

// EW: DP-EXPEDITION
bool FHeroState::Enlist(FMatch& Game,int32 Count)
{
	const int I=Game.Chosen();
	const auto& C=Game.Towns()[I];
	if (Hero.Busy() || !C.Friendly || FGlobe::Distance(C.At,Hero.At)>960)
		return Game.Tell(TEXT("영웅이 도시 근처에 있어야 합니다"),true);
	if (!Count || Count==MIN_int32) return false;
	auto& Army=Hero.Formation;
	if (Count<0)
	{
		int Available=0;
		for (const auto& G : Army.Groups) if (G.Origin==I) Available+=G.Count;
		if (Available < -Count) return Game.Tell(TEXT("이 도시 출신 병력이 부족합니다"),true);
		int Remaining=-Count;
		for (auto& G : Army.Groups)
		{
			if (G.Origin!=I) continue;
			const int Amount=FMath::Min(G.Count,Remaining);
			G.Count-=Amount;
			Remaining-=Amount;
		}
		Game.City.Restore({I,I,-Count,0});
	}
	else
	{
		FCompany Group{I,Count,{},C.Population,C.School};
		if (Count>(Hero.Capacity()-Army.Total(true))/Group.Weight())
			return Game.Tell(TEXT("지도력이 부족합니다"),true);
		FCompany* Slot=nullptr;
		for (auto& G : Army.Groups)
		{
			if (!G.Count && !Slot) Slot=&G;
			if (G.Count && G.Origin==I && G.Tier==Group.Tier && G.School==Group.School) { Slot=&G; break; }
		}
		if (!Slot) return Game.Tell(TEXT("편성 8칸이 가득 찼습니다"),true);
		if (!Game.City.Reserve(I,I,Count).Count) return Game.Tell(TEXT("주둔 병력이 부족합니다"),true);
		Group.At=Slot->At;
		Group.Count+=Slot->Count;
		*Slot=Group;
	}
	Hero.Retinue=Army.Total();
	return true;
}

bool FHeroState::Regroup(int32 Slot)
{
	return !Hero.Busy() && Hero.Formation.Regroup(Slot);
}

void FHeroState::StepParty(FMatch& Game,float Seconds)
{
	for (FHero* H : {&Hero,ReserveHero ? &*ReserveHero : nullptr})
	{
		if (!H) continue;
		if (H->Recovery>0) { H->Recovery=FMath::Max(0.f,H->Recovery-Seconds); continue; }
		const double Remaining=FGlobe::Distance(H->At,H->Goal);
		H->At=Remaining<=Seconds*740. ? H->Goal : FGlobe::Along(H->At,H->Goal,Seconds*740./Remaining);
		for (int I=0; I<Game.Camps().Num(); ++I)
		{
			const auto& Site=Game.Camps()[I];
			const double D=FGlobe::Distance(H->At,Site.At);
			if (D<1000) Game.Exploration.Mark(I);
			if (D<190 && Site.LostGear && FGlobe::Distance(H->Goal,Site.At)<250)
			{
				H->Gear+=Game.Exploration.Recover(I);
				Game.Tell(TEXT("유실 장비를 되찾았습니다"));
			}
		}
	}
}

void FHeroState::Remember(const FEncounter& Arena)
{
	auto& Army=Hero.Formation;
	for (const auto& U : Arena.Units)
		if (U.Ally) (U.Hero ? Army.Commander : Army.Groups[U.Slot].At)=U.At;
	// Reserve collision-free starting positions for future recruits.
	TArray<FVector2D> Taken{Army.Commander};
	for (const auto& G : Army.Groups) if (G.Count) Taken.Add(G.At);
	for (auto& G : Army.Groups)
	{
		if (G.Count) continue;
		for (int I=0; I<24; ++I)
		{
			const auto P=FFormation::DefaultPosition(I);
			if (Taken.ContainsByPredicate([&](FVector2D Q){return (P-Q).Size()<2*Arena.Radius;})) continue;
			G.At=P;
			Taken.Add(P);
			break;
		}
	}
}

void FHeroState::Return(FMatch& Game,const FEncounter& Arena)
{
	if (!Arena.Won) { Fall(Game); return; }
	for (const auto& U : Arena.Units)
		if (U.Ally && !U.Hero) Hero.Formation.Groups[U.Slot].Count=U.Count();
	Hero.Retinue=Hero.Formation.Total();
	Hero.XP+=2;
	if (!Arena.Commanding()) Hero.Recovery=6;
	if (Arena.Kind==EClash::Camp)
	{
		Game.Exploration.Take(Arena.Site);
		++Hero.Gear;
		Game.Run->AddResource(EEWResourceType::Gold,20);
		Game.Run->AddResource(FMatch::Currency(Game.Camps()[Arena.Site].Resource),2);
		Game.Tell(TEXT("탐험 성공  ·  장비 +1  ·  자원 +2  ·  20 G"));
	}
	else Game.Tell(Hero.Name()+TEXT(" 승리  ·  경험치 +2"));
}
}
