#pragma once

#include "EW/Frontier/EWCampaign.h"

namespace EW::Frontier
{
struct FRealmTroops
{
	int ByTier[FCity::Tiers]{};
	int Count() const;
	int Highest() const;
};

struct FCommander
{
	FString Name;
	FVector2D At, From, To;
	int Level=1, Site=-1, Front=-1;
	float Remaining=0, Duration=0;
	FVector2D Goal() const { return Remaining>0 ? To : At; }
	bool Chalice=false, Delivering=false;
	FRealmTroops Retinue[3];
	int Spells=0;
	int Total() const { return Retinue[0].Count()+Retinue[1].Count()+Retinue[2].Count(); }
	int Capacity() const { return 22+Level; }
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

struct FRecruitOrder
{
	int Tier, Total, Left;
	float Duration;
};

struct FCityWorks
{
	static constexpr int CivilianFloor=100;
	static constexpr int RecruitGold=6;
	int Residents=120;
	double Growth=0, Trained=0;
	float Flash=0;
	TArray<FRecruitOrder> Queue;
	int Built=1, Building=-1;
	double BuildLeft=0;
	bool Offered=false;
	int Garrison[FCity::Tiers]{};
	bool Has(int Node) const { return (Built & (1<<Node))!=0; }
	int Rate() const { return Has(7) ? 12 : Has(1) ? 6 : 3; }
	int Pending() const;
	int ReadyTier() const;
	void Add(int Tier,int Count);
};
struct FProject
{
	FString Name;
	int Gold, Seconds, School;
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
	FDefense Defense;
	FCityWorks Works[3];
	int Round=4;

	int Wealth=162, Tokens[4]={2,1,0,3};
	int Expedition=0, Source=2, Destination=1;
	FRealmTroops Marching;
	float March=0, Remaining=60, NoticeTime=0;
	double Taxes=0;
	FString Notice;
	bool Started=false;
	ERoundStage Phase=ERoundStage::Manage;
	int Owned() const;
	double Income() const;
	int MaxOrder(int City) const;
	bool Recruit(int City,int Count);
	FProject Project(int City,int Node,int School) const;
	FString BuildBlock(int City,int Node,int School) const;
	bool Construct(int City,int Node,int School);
	void NextWave();
	int Visitor(int City,int Preferred) const;
	int MaxPickup(int City,int Hero) const;
	bool Transfer(int City,int Hero,int Count);
	bool Learn(int City,int Hero);
	bool CanTrain(int City) const;
	int Reserve(int City) const;
	float Period(int City) const;

	int ETA(int Hero,int Front) const;
	bool Available(int Site) const;
	bool CanOffer(int Hero) const;

	bool Allocate(int City,int Front,int Amount);
	bool Assign(int Hero,int Front);
	bool Explore(int Hero,int Site);
	bool Offer(int Hero);
	int SourceFor(int Target) const;
	bool Attack(int Count,int Target=1);
	bool Cast(int Front);
	void StartBattle();
	void Tick(float Seconds);
	void Notify(FString Text);
private:
	void AdvanceCity(int City,double Seconds);
	void ChangeGuard(int City,int Delta,int Tier=0);
	void MoveTroops(int City,int Count,FRealmTroops& Army);
	void MarkLost(int City);
	void CompleteMarch();
	void UpdateHero(int Hero,float Seconds);
	void Settle();
};

namespace HUD
{
enum class ERealmPage : uint8 { Map, City, Plan, Offer, Siege, Stock, Exchange, Recruit, Tech, Unit, Status, Magic };
enum class ERealmAction : uint8
{
	Map, SelectCity, OpenCity, Hero, Site, Inspect, Plan, Offer, Siege, Stock, Back, Recruit, Quantity, Slider, Order,
	Tech, Node, School, Build, Unit, Status, Exchange, Visit, Transfer, Magic, Learn, Next,
	Levy, Assign, Deliver, Count, Attack, Fight, Cast, Restart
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
	int City=0, Hero=-1, ActiveHero=0, Site=-1, Troops=12;
	int Quantity=1, Node=7, School=1, Visitor=-1;
	bool Sliding=false;
	ERealmPage ReturnTo=ERealmPage::Map;
	ERealmPage ParentPage() const
	{
		if (Page==ERealmPage::Exchange || Page==ERealmPage::Stock || Page==ERealmPage::Offer) return ReturnTo;
		return Page>=ERealmPage::Recruit ? ERealmPage::City : ERealmPage::Map;
	}
	void OpenExchange(int SelectedHero,int SelectedCity)
	{
		ReturnTo=Page;
		City=SelectedCity;
		Visitor=SelectedHero;
		Page=ERealmPage::Exchange;
	}
	TArray<FRealmHit> Targets;
};
}
}
