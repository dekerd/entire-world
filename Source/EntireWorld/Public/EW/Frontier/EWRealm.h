#pragma once

#include "EW/Frontier/EWCampaign.h"

namespace EW::Frontier
{
struct FRealmTroops
{
	int ByTier[FCity::Tiers]{};
};

struct FCommanderStack
{
	int City=INDEX_NONE, Tier=0, Count=0;
	bool Fits(int Origin,int Rank) const { return !Count || (City==Origin && Tier==Rank); }
};

struct FCommander
{
	FString Name;
	FVector2D At, From, To;
	int Level=1, Site=-1, Front=-1, Assault=-1;
	float Remaining=0, Duration=0;
	FVector2D Goal() const { return Remaining>0 ? To : At; }
	bool Chalice=false, Delivering=false;
	static constexpr int Slots=8;
	FCommanderStack Army[Slots];
	int Spells=0;
	int Experience=0;
	bool Fang=false;
	void Gain(int Value)
	{
		Experience+=Value;
		Level+=Experience/3;
		Experience%=3;
	}
	enum class EPower : uint8 { Delay, Haste };
	EPower Power=EPower::Delay;
	FString PowerName() const { return Power==EPower::Delay ? TEXT("위압") : TEXT("가속"); }
	int Total() const;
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
	// Defeated reinforcements may still have a garrison behind them.
	bool Won=false, CityLost=false, SpellUsed=false;
	int Sent() const;
	int Survivors(bool Friendly) const;
};

struct FCityWorks
{
	static constexpr int CivilianFloor=100;
	static constexpr int RecruitGold=6;
	int Residents=120;
	double Growth=0;
	float Flash=0;
	int Built=1, Building=-1;
	double BuildLeft=0;
	bool Offered=false;
	int Garrison[FCity::Tiers]{};
	bool Has(int Node) const { return (Built & (1<<Node))!=0; }
	int Rate() const { return Has(7) ? 12 : Has(1) ? 6 : 3; }
	int ReadyTier() const;
	void Add(int Tier,int Count);
};
struct FProject
{
	FString Name;
	int Gold, Seconds, School;
};

enum class ERealmIntent : uint8 { Select, Command, Exchange, Learn, Offer, Appoint, Reinforce, Invoke, Siege, MoveStack, Engage, Withdraw };
enum class ERealmEffect : uint8 { None, Focus, Inspect, SelectTown, Enter, Scout, Preview, AssaultPreview, Moving, Visiting, Done };

class FRealmObject
{
	enum class EKind : uint8 { None, Actor, Town, Site, Field, Front };
	EKind Kind=EKind::None;
	int Id=-1;
	FVector2D At=FVector2D::ZeroVector;
	FRealmObject(EKind K,int I):Kind(K),Id(I){}
	friend struct FRealm;
public:
	FRealmObject()=default;
	static FRealmObject Actor(int I) { return {EKind::Actor,I}; }
	static FRealmObject Town(int I) { return {EKind::Town,I}; }
	static FRealmObject Site(int I) { return {EKind::Site,I}; }
	static FRealmObject Field(FVector2D P) { FRealmObject O(EKind::Field,0); O.At=P; return O; }
	static FRealmObject Front() { return {EKind::Front,0}; }
	bool operator==(const FRealmObject&) const =default;
};

struct FRealmPair
{
	FRealmObject From, To;
};

enum class ERealmStart : uint8 { NewGame, Developed };
enum class ERealmEnding : uint8 { None, Victory, Defeat };

// Only the fully covered part may switch between simulation phases.
struct FRealmTransition
{
	static constexpr float Cover=.30f;
	int City=INDEX_NONE;
	bool Returning=false, Lost=false;
	int Attacker=INDEX_NONE;
	bool Offensive() const { return Attacker!=INDEX_NONE; }
	float Elapsed=0;
	bool Active() const { return City!=INDEX_NONE; }
	float RevealAt() const { return Returning ? .40f : Offensive() ? 1.90f : 2.06f; }
	float Duration() const { return RevealAt()+(Returning ? .44f : .54f); }
};

struct FRealm
{
	FRealm(TConstArrayView<FCity> Towns,TConstArrayView<FSite> Camps,ERealmStart Start=ERealmStart::NewGame);
	FExploration Territory;
	static constexpr double CityReach=610.;
	bool AtCity(int City,FVector2D Point) const;
	FVector2D Approach(int City,FVector2D From) const;
	int ApproachSeconds(int City,FVector2D From) const;
	bool CanAssault(int Hero,int City) const;
	bool Contested(int City) const;
	const FDefense& Engagement() const { return Siege ? Siege.GetValue() : Defense; }
	void ResumeSiege();
	int ExploreTime(int Hero,int Site) const;
	bool Travel(int Hero,FVector2D Point);
	void RevealField();
	TArray<FCity> Cities;
	FCommander Leaders[2];
	FRealmSite Sites[4];
	FDefense Defense;
	FRealmTransition Transition;
	TOptional<FDefense> Siege;
	FCityWorks Works[3];
	int Round=1, HeroCount=1;
	bool HasHero(int I) const { return I>=0 && I<HeroCount; }
	bool Title=false, FinalWave=false;
	ERealmEnding Ending=ERealmEnding::None;
	int EncounterHero=-1, Wolves=6;
	static constexpr int Den=3;
	static constexpr FUnitProfile Wolf{18,4,75,1.1f};
	bool ResolveDen(int Hero,bool Fight);
	int RewardHero=-1, RewardIcon=0;
	float RewardTime=0;
	FString Reward;
	FVector2D MarchPoint() const { return FGlobe::Along(Cities[Source].At,Cities[Destination].At,1.-March/12.); }
	void Liberate(int City);
	void Award(int Hero,int Icon,int XP,FString Text);
	static FString SpellName(int Index);
	static FString SpellEffect(int Index);
	bool CanStudy(int City,int Hero,int Spell) const;

	int Wealth=162, Tokens[4]={2,1,0,3};
	int Expedition=0, Source=2, Destination=1;
	FRealmTroops Marching;
	static constexpr float ManagementSeconds=180.f;
	float March=0, Remaining=ManagementSeconds, NoticeTime=0;
	double Taxes=0;
	FString Notice;
	bool Started=false;
	ERoundStage Phase=ERoundStage::Manage;
	ERealmEffect Interact(FRealmPair Pair,ERealmIntent Intent,int Amount=0,int Tier=0,int Slot=-1);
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
	int SlotLimit(int City,int Hero,int Tier,int Slot) const;
	bool Transfer(int City,int Hero,int Tier,int Slot,int Count);
	bool Learn(int City,int Hero,int Spell=-1);
	int Reserve(int City) const;

	int ETA(int Hero,int Front) const;
	bool Available(int Site) const;
	bool CanOffer(int Hero) const;

	bool Allocate(int City,int Front,int Amount);
	bool Assign(int Hero,int Front);
	bool Explore(int Hero,int Site);
	bool Offer(int Hero);
	bool Attack(int From,int Target,int Count);
	bool Cast(int Front);
	void StartBattle();
	void Tick(float Seconds);
	void Notify(FString Text);
private:
	void DeployDefense();
	void ResumeManagement();
	void AdvanceCity(int City,double Seconds);
	void ChangeGuard(int City,int Delta,int Tier=0);
	void MoveTroops(int City,int Count,FRealmTroops& Army);
	void MarkLost(int City);
	void CompleteMarch();
	bool StartAssault(int Hero,int City);
	void BeginSiege(int Hero);
	void DeploySiege(int Hero,int City);
	void ResolveSiege();
	void DeployParty(FDefense& Encounter);
	void ApplyCommander(FDefense& Encounter);
	void UpdateHero(int Hero,float Seconds);
	void Settle();
};

namespace HUD
{
enum class ERealmPage : uint8 { Map, City, Plan, Offer, Siege, Assault, Stock, Exchange, Character, Encounter, InspectUnit, Recruit, Tech, Unit, Status, Magic };
enum class ERealmAction : uint8
{
	Map, Object, OpenCity, Plan, Offer, Stock, Back, Recruit, Quantity, Slider, Order,
	Tech, Node, School, Build, Unit, Status, Exchange, GarrisonCard, ArmySlot, SplitBar, SplitAdjust, SplitCancel, Transfer, Magic, Learn, Next,
	Levy, Assign, Deliver, Count, Attack, Assault, Fight, Cast, Restart,
	NewRun, Title, Settings, Controls, Volume, Resolution, Sensitivity, Quit, Confirm, Cancel, Finish,
	Character, Item, InspectUnit, Engage, Withdraw, March, Commander, Spell, Front, Origin, Reward, PickVisitor
};
struct FRealmHit
{
	FBox2D Bounds;
	ERealmAction Action;
	int A,B,C;
	FRealmObject Object{};
};
struct FSlotTransfer
{
	int Tier=0, Slot=INDEX_NONE, Amount=0;
	bool Returning=false, Adjusting=false, Picked=false;
	bool Dragging() const { return Tier && !Amount && !Picked; }
};
struct FRealmPanel
{
	ERealmPage Page=ERealmPage::Map;
	int City=0, Hero=-1, ActiveHero=0, Site=-1, Troops=12;
	int Quantity=1, Node=7, School=1, Visitor=-1;
	bool FocusTown=false, MarchSelected=false, PickingCommander=false;
	int Item=-1, Spell=0, UnitCity=0, UnitTier=1;
	ERealmPage Previous=ERealmPage::Map;
	int ExpeditionTarget=INDEX_NONE;
	int VisitCity=INDEX_NONE, VisitHero=INDEX_NONE;
	FSlotTransfer Split;
	FRealmObject Selected() const
	{
		if (Hero>=0) return FRealmObject::Actor(Hero);
		if (Site>=0) return FRealmObject::Site(Site);
		return FocusTown ? FRealmObject::Town(City) : FRealmObject{};
	}
	FRealmPair VisitPair() const { return {FRealmObject::Actor(Visitor),FRealmObject::Town(City)}; }
	static constexpr int RecruitBarLeft=711, RecruitBarWidth=455;
	static int SliderCount(double X,int Limit)
	{
		if (Limit<=1) return Limit;
		return 1+FMath::RoundToInt(FMath::Clamp((X-RecruitBarLeft)/RecruitBarWidth,0.,1.)*(Limit-1));
	}
	bool Sliding=false;
	ERealmPage ReturnTo=ERealmPage::Map;
	ERealmPage ParentPage() const
	{
		if (Page==ERealmPage::InspectUnit) return Previous;
		if (Page==ERealmPage::Exchange || Page==ERealmPage::Stock || Page==ERealmPage::Offer) return ReturnTo;
		return Page>=ERealmPage::Recruit ? ERealmPage::City : ERealmPage::Map;
	}
	void OpenExchange(int SelectedHero,int SelectedCity)
	{
		VisitCity=VisitHero=INDEX_NONE;
		Split={};
		ReturnTo=Page;
		City=SelectedCity;
		Visitor=SelectedHero;
		Page=ERealmPage::Exchange;
	}
	TArray<FRealmHit> Targets;
};
}
}
