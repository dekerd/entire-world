#pragma once

#include "EW/Frontier/EWCampaign.h"

namespace EW::Frontier
{
struct FCommander
{
	FString Name;
	FVector2D At, From, To;
	int Level=1, Site=-1, Front=-1;
	float Remaining=0, Duration=0;
	FVector2D Goal() const { return Remaining>0 ? To : At; }
	bool Chalice=false, Delivering=false;
	void Move(FVector2D Destination,float Seconds);
};

struct FRealmSite
{
	FString Name, Benefit;
	FVector2D At;
	bool Taken=false;
};

struct FDefense
{
	FString Name;
	int Gate=0, Threat=0;
	FBattlefront Battle;
	int Leader=-1;
	bool Held=false, Breached=false, SpellUsed=false;
	int Sent() const;
	int Survivors(bool Friendly) const;
};

struct FRealm
{
	FRealm(TConstArrayView<FCity> Towns,TConstArrayView<FSite> Camps);
	FExploration Territory;
	FVector2D Gate(int City) const;
	int ExploreTime(int Hero,int Site) const;
	bool Travel(int Hero,FVector2D Point);
	void RevealField();
	TArray<FCity> Cities;
	FCommander Leaders[2];
	FRealmSite Sites[4];
	FDefense Lines[2];

	int Wealth=162, Tokens[4]={2,1,0,3}, Residents[3]{};
	int Expedition=0;
	float March=0, Remaining=60, Taxes=0, NoticeTime=0;
	FString Notice;
	bool Started=false;
	ERoundStage Phase=ERoundStage::Manage;
	int Owned() const;
	int Income() const { return 6+2*Owned(); }
	int Reserve(int City) const;
	float Period(int City) const;
	int Cost(int City,int Upgrade) const;
	int ETA(int Hero,int Front) const;
	bool Available(int Site) const;
	bool CanOffer(int Hero) const;
	bool Invest(int City,int Upgrade);
	bool Allocate(int City,int Front,int Amount);
	bool Assign(int Hero,int Front);
	bool Explore(int Hero,int Site);
	bool Offer(int Hero);
	bool Attack(int Count);
	bool Cast(int Front);
	void StartBattle();
	void Tick(float Seconds);
	void Notify(FString Text);
private:
	int InitialResidents[3]{};
	void CompleteMarch();
	void UpdateHero(int Hero,float Seconds);
	void Settle();
};

namespace HUD
{
enum class ERealmPage : uint8 { Map, City, Plan, Offer, Siege, Stock };
enum class ERealmAction : uint8
{
	Map, SelectCity, OpenCity, Hero, Site, Inspect, Plan, Offer, Siege, Stock, Invest,
	Levy, Assign, Deliver, Count, Attack, Fight, Focus, Cast, Restart
};
struct FRealmHit
{
	FBox2D Bounds;
	ERealmAction Action;
	int A,B,C;
};
struct FRealmPanel
{
	ERealmPage Page=ERealmPage::Map;
	int City=0, Hero=-1, ActiveHero=0, Site=-1, Focus=0, Troops=12;
	TArray<FRealmHit> Targets;
};
}
}
