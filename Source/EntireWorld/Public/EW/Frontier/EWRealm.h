#pragma once

#include "EW/Frontier/EWCampaign.h"
#include "EW/Frontier/EWRealmAtlas.h"
#include "EW/Frontier/EWRealmLineage.h"
#include "EW/Frontier/EWRealmTerrain.h"
#include "EW/Frontier/EWRealmGrowth.h"

namespace EW::Frontier
{
// City is the unit's origin. Its current owner is the army holding the slot.
struct FRealmStack
{
	int City=INDEX_NONE, Tier=0, Count=0;
	ECompany Company=ECompany::Regular;
	// Only regulars of rank three or higher carry a school. This is a birth record.
	int School=INDEX_NONE;
	bool RegularFrom(int Origin) const { return Count>0 && City==Origin && Company==ECompany::Regular; }
	bool Fits(int Origin,int Rank,ECompany Kind=ECompany::Regular,int Branch=INDEX_NONE) const
	{
		return !Count || (City==Origin && Tier==Rank && Company==Kind &&
			(Kind!=ECompany::Regular || Rank<Lineage::FirstTier || School==Branch));
	}
	bool Fits(const FRealmStack& Other) const { return Fits(Other.City,Other.Tier,Other.Company,Other.School); }
	FRealmStack WithCount(int Number) const { auto Copy=*this; Copy.Count=Number; return Copy; }
	bool operator==(const FRealmStack&) const =default;
};

struct FRealmArmy
{
	static constexpr int Size=FBattlefront::Slots;
	FRealmStack Stacks[Size]{};
	FRealmStack& operator[](int I) { return Stacks[I]; }
	const FRealmStack& operator[](int I) const { return Stacks[I]; }
	static bool Valid(int I) { return I>=0 && I<Size; }
	int Total() const;
	int Fighters() const;
	int Groups() const;
	int RegularsFrom(int City) const;
	bool Accepts(int Slot,int Origin,int Tier,ECompany Kind=ECompany::Regular,int Branch=INDEX_NONE) const;
	int FindSlot(int Origin,int Tier,ECompany Kind=ECompany::Regular,int Branch=INDEX_NONE) const;
	int FindSlot(const FRealmStack& Key) const { return FindSlot(Key.City,Key.Tier,Key.Company,Key.School); }
	void Put(int Slot,FRealmStack Stack);
	FRealmStack Take(int Slot,int Count);
	FRealmArmy Pick(int Count) const;
	void Subtract(const FRealmArmy& Part);
	bool Receive(const FRealmArmy& Part,int ArrivalSlot=INDEX_NONE);
};

struct FStackMove
{
	int Limit=0;
	bool Swap=false;
};

enum class EDiscovery : uint8 { Spring, Beacon, Caravan, Tablet, Ferry, Post, Hunt, Shelf, Light, Anvil, Sleep, Orchard, None };
struct FDiscoveryProfile
{
	const TCHAR* Place;
	const TCHAR* Immediate;
	const TCHAR* Benefit;
	const TCHAR* Item;
	const TCHAR* Passive;
};

struct FJourneyChoice
{
	FString Description;
	int City=INDEX_NONE, Source=INDEX_NONE, Slot=INDEX_NONE, Count=0;
};
struct FTravelNote
{
	int Site,Day;
};
// Stored in atlas order. A location and its outcome live in the site,
// an individual hero keeps only the permanent gifts they actually claimed.
enum class EWonder : uint8 { Hart, Gate, Ark, Nest, Observatory, Crown, Lantern, None };
struct FWonderDefinition
{
	EProvince Province;
	const TCHAR* Name;
	const TCHAR* Tale;
	const TCHAR* Prize;
	int Gold, Experience;
};
struct FCommander
{
	FString Name;
	FVector2D At, From, To;
	int Level=1, Site=-1, Assault=-1;
	static constexpr int DailyMove=12, StepDistance=480, MovePerSecond=4;
	int Movement=DailyMove, Riding=0;
	// Carry partial movement points across orders. A road opened during travel affects the next order.
	double StepProgress=0;
	double Reach() const { return Movement*StepDistance-StepProgress; }
	int MoveCost(double Distance) const { return FMath::Min(Movement,FMath::FloorToInt((StepProgress+Distance+.0001)/StepDistance)); }
	int Equipment=0;
	FHeroGrowth Growth;
	bool Owns(EHeroGear Item) const;
	EHeroGear ItemAt(EKitSlot Slot) const;
	bool Wears(EHeroGear Item) const { return Owns(Item) && ItemAt(FHeroCard::Slot(Item))==Item; }
	bool Equipped(EDiscovery Kind) const { return Wears(FHeroCard::Find(Kind)); }
	bool Receive(EHeroGear Item);
	bool OverCapacityWithout(EHeroGear Item) const;
	int WornCount() const;
	int MaxMovement() const
	{
		return DailyMove+Riding+int(Gift(EWonder::Hart))+int(Id==EHeroId::Mire)*2+(Equipped(EDiscovery::Spring) ? 2 : 0)+
			Growth.Rank(EHeroTalent::Rider)+int(Wears(EHeroGear::Boots) || Wears(EHeroGear::ShadowBoots));
	}
	void RefreshMovement() { Movement=MaxMovement(); StepProgress=0; }
	uint32 Rested=0;
	int Visiting=INDEX_NONE;
	float Remaining=0, Duration=0;
	FVector2D Goal() const { return Remaining>0 ? To : At; }
	uint32 Relics=0;
	bool Carries(int City) const { return City>=0 && City<WorldCityCount && (Relics & (1u<<City)); }
	bool Delivering=false;
	FRealmArmy Army;
	int Spells=0;
	int Experience=0;
	bool Fang=false, EchoBell=false;
	uint32 Gifts=0;
	bool Gift(EWonder Kind) const { return (Gifts & (1u<<int(Kind)))!=0; }
	bool SecondLife=false;
	int RowedDay=0;
	int SuppliedDay=0;
	int Sight() const
	{
		return 2200+1050*int(Gift(EWonder::Observatory))+(Equipped(EDiscovery::Light) ? 1100 : 0)+(Id==EHeroId::Serin ? 600 : 0)+
			450*Growth.Rank(EHeroTalent::Scout)+900*int(Wears(EHeroGear::Scope))+
			600*int(Wears(EHeroGear::OwlMask))+400*int(Wears(EHeroGear::Boots));
	}
	void RecoverSteps(int Steps)
	{
		Movement=FMath::Min(MaxMovement(),Movement+Steps);
		if (Movement==MaxMovement()) StepProgress=0;
	}
	void Gain(int Value)
	{
		Experience+=Value;
		while (Experience>=3)
		{
			Experience-=3;
			Growth.Add(EHeroSource::Level,++Level);
		}
	}
	EHeroId Id=EHeroId::Leon;
	const FHeroProfile& Profile() const { return FHeroProfile::Get(Id); }
	FString PowerName() const { return Profile().Spell; }
	bool HasSecondSpell() const { return Growth.Prepared!=Id && Growth.Knows(Growth.Prepared); }
	int EchoSeconds() const;
	float RetreatSeconds() const { return Equipped(EDiscovery::Sleep) || Wears(EHeroGear::ShadowBoots) || Id==EHeroId::Nisha ? 1.f : 3.f; }
	int Total() const { return Army.Total(); }
	int Capacity() const { return 22+Level+4*int(Gift(EWonder::Crown))+Growth.Rank(EHeroTalent::Column)*2+(Id==EHeroId::Somok ? 4 : 0)+(Equipped(EDiscovery::Beacon) ? 3 : 0); }
	FRealmRoute Route, Onward;
	int OnwardCity=INDEX_NONE, OnwardSite=INDEX_NONE, OnwardVersion=0;
	double Spent=0;
	TArray<FTravelNote> Journal{};
	void Move(FVector2D Destination,float Seconds,FRealmRoute Path={});
};

enum class EEstate : uint8 { None, Wheat, Village, Pasture, Mill, GoldMine, Iron, Forge, Order, Abbey, Academy, Shrine, Ruins, Count };
struct FRealmFunds
{
	static constexpr EEstate Sources[]={EEstate::Academy,EEstate::Abbey,EEstate::Shrine,EEstate::Ruins};
	static constexpr const TCHAR* Names[]={TEXT("연구"),TEXT("기적"),TEXT("부적"),TEXT("유물")};
	static constexpr const TCHAR* Places[]={TEXT("연구소"),TEXT("수도원"),TEXT("당집"),TEXT("발굴지")};
	static constexpr const TCHAR* Branches[]={TEXT("마법"),TEXT("신앙"),TEXT("주술"),TEXT("고대")};
	static constexpr int Schools=UE_ARRAY_COUNT(Sources);
	static_assert(UE_ARRAY_COUNT(Names)==Schools && UE_ARRAY_COUNT(Places)==Schools);
	static_assert(UE_ARRAY_COUNT(Branches)==Schools);
	int Gold=0, Tokens[Schools]{};
	FString RewardText() const;
};

struct FRealmIncome
{
	FRealmFunds Funds;
	int Taxes=0;
	TArray<int,TInlineAllocator<32>> Growth;
};

enum class EFieldService : uint8 { March, Muster };
struct FFieldOrder
{
	EFieldService Service=EFieldService::March;
	int Hero=INDEX_NONE, Site=INDEX_NONE, City=INDEX_NONE, Day=0;
	int School=INDEX_NONE, Tier=0, Slot=INDEX_NONE;
	int Limit=0, Amount=0, Gold=0, Freight=0;
	FString Block;
	bool Ready() const { return Amount>0 && Block.IsEmpty(); }
	bool operator==(const FFieldOrder&) const =default;
};

struct FEstateYield
{
	int Counts[int(EEstate::Count)]={};
	int Total=0, Growth=0, Gold=0;
	int Bastions=0, Protection=0, Harvest=0;
	bool Cultivated=false;
	int Count(EEstate Kind) const { return Counts[int(Kind)]; }
	bool Granary() const { return Count(EEstate::Wheat) && Count(EEstate::Mill); }
	bool Arsenal() const { return Count(EEstate::Iron) && Count(EEstate::Forge); }
	bool Cavalry() const { return Count(EEstate::Pasture) && Count(EEstate::Order); }
};

enum class EDevelopment : uint8 { None, Produce, Watch };
struct FDevelopment
{
	EDevelopment Use=EDevelopment::None;
	int Level=0;
};
struct FFieldCrew
{
	int Site=INDEX_NONE;
	EDevelopment Use=EDevelopment::None;
	int Days=0, People=0;
	bool Active() const { return Days>0; }
};
struct FImprovement
{
	FString Name;
	int Level=0, Gold=0, Workers=0, Days=0;
	int Growth=0, Income=0, Protection=0;
	FString Effect() const;
};
enum class EOutskirtsResult : uint8 { None, Protected, Delayed, Grain, Cargo, Conquered };
struct FOutskirtsRaid
{
	EOutskirtsResult Result=EOutskirtsResult::None;
	int City=INDEX_NONE, Strength=0, Defenders=0, Lost=0;
	bool WatchReady=false;
	int Shortfall() const { return WatchReady ? 0 : FMath::Max(0,Strength-Defenders); }
	FString Outcome() const;
};
struct FCompanyProfile
{
	const TCHAR* Name;
	const TCHAR* Camp;
	const TCHAR* Skill;
	int Cost;
	FUnitProfile Grades[FCity::Tiers];
};

struct FRealmSite
{
	FString Name, Benefit;
	FVector2D At;
	bool Taken=false;
	EEstate Kind=EEstate::None;
	int Settlers=0, Guards=0, City=INDEX_NONE;
	ECompany Company=ECompany::Regular;
	int Recruits=0;
	EDiscovery Discovery=EDiscovery::None;
	int RelicCity=INDEX_NONE;
	FRealmArmy Guardians;
	int BellFloor=0, Reopens=0;
	int SuppliedDay=0;
	FVector2D Landing=FVector2D::ZeroVector;
	bool ChoseItem=false; // A site is resolved once. Equipping another item never rewrites this choice.
	FDevelopment Development;
	EWonder Wonder=EWonder::None;
	int Stone=0, Chamber=1, Twin=INDEX_NONE;
	int StarOrder=0;
	bool Sailed=false;
	FIntPoint Ends=FIntPoint(INDEX_NONE,INDEX_NONE);
	bool ExpeditionSite() const { return Wonder!=EWonder::None; }
	bool HasDepth() const { return Wonder==EWonder::Nest && Chamber==1; }
	bool Belfry() const { return BellFloor>0; }
	bool Shrine() const { return RelicCity!=INDEX_NONE; }
	bool OffersChoice() const { return Discovery!=EDiscovery::None; }
	bool Camp() const { return Company!=ECompany::Regular; }
	bool Estate() const { return Kind!=EEstate::None; }
	FRealmFunds LiberationReward() const;
	ECompany Habitat() const;
	bool Supplies(int Town,ECompany Unit) const;
};

struct FDefense
{
	FString Name;
	int Gate=0, Site=INDEX_NONE;
	float LastStrike=0, RetreatLeft=0;
	bool Retreated=false;
	FBattlefront Battle;
	int Leader=-1;
	bool Won=false, CityLost=false, SpellUsed=false;
	int PromisedGold=0;
	FString LastPower;
	float PowerFlash=0;
	int Bounty=0, Recovered=0;
	float EchoAt=0;
	bool CastPower(const FCommander& Caster,int Page);
	bool Exhausted() const { return SpellUsed && !EchoAt; }
	float EchoWait() const { return FMath::Max(0.f,EchoAt-Battle.FightSeconds); }
	int Joined=0, Stationed=0;
	FRealmArmy StoodDown;
	int Conscripted=0;
	// Positive values identify garrison slots plus one. A temporary citizen
	// returns to town life and must never be written into an army slot.
	static constexpr int ResidentRank=-1;
	int TownSlots[FRealmArmy::Size]{};
	int Sent() const;
	int Survivors(bool Friendly) const;
	EPhase Advance(float Seconds) { return Battle.Step(Seconds,60.f); }
};

// One battle only. No realm, reward or travel state is available to a replay.
class FBattleReview
{
public:
	void Close() { Copy.Reset(); }
	const FDefense* Current() const { return Copy ? &Copy.GetValue() : nullptr; }
	bool Select(int Source,int Target) { return Copy && Copy->Battle.ToggleOpening(Source,Target); }
	bool Play();
	int CastCount() const { return Commands.Num(); }
	int CastsReplayed() const { return Applied; }
	bool Fast() const { return DoubleSpeed; }
	void ToggleSpeed() { DoubleSpeed=!DoubleSpeed; }
private:
	friend struct FRealm;
	void Capture(const FDefense& Draft,const FCommander& Leader);
	void Record(float Seconds,int Page);
	bool Available() const { return Start.IsValid(); }
	bool Open();
	void Advance(float Seconds);
	struct FSnapshot { FDefense Fight; FCommander Leader; };
	struct FCommand { float At; int Page; };
	TSharedPtr<const FSnapshot> Start;
	TArray<FCommand> Commands;
	TOptional<FDefense> Copy;
	double Pending=0;
	int Next=0, Applied=0;
	bool DoubleSpeed=false;
};

// Districts share the construction queue and cost modifiers with the main tree.
enum class EDistrict : uint8 { Granary=9, Exchange, Stables, Infirmary, End };
struct FDistrictDefinition
{
	const TCHAR* Name;
	const TCHAR* Benefit;
	const TCHAR* Condition;
	int Gold, Turns;
};

// The nine rank buildings, four districts and two local guilds share the same queue.
enum class EGuild : uint8 { None, Settlers, Militia, Exchange, Focus, Armor, Alloy, Relay, Caravan, Scholars, Recovery, Hunt, Wild, Scouts, Runes };
struct FGuildSite
{
	const TCHAR* Name;
	int Prerequisite;
	EGuild Craft;
};
struct FCityBlueprint
{
	static constexpr int Core=int(EDistrict::Granary), Guild=int(EDistrict::End), End=Guild+2;
	static constexpr bool SchoolBuilding(int Node)
	{
		return Node>=2*(Lineage::FirstTier-1) && Node<Core && Node%2==0;
	}
	static bool IsGuild(int Node) { return Node>=Guild && Node<End; }
	static bool IsDistrict(int Node) { return Node>=Core && Node<Guild; }
	const TCHAR* Buildings[Core];
	FGuildSite Choices[2];
	static const FCityBlueprint& For(int Family);
	static const TCHAR* Benefit(EGuild Craft);
};
static_assert(FCityBlueprint::End<32);

struct FCityWorks
{
	static constexpr const TCHAR* BuiltText=TEXT("건설했음");
	static constexpr int CivilianFloor=100;
	static constexpr int RecruitGold=6, SpellGold=30;
	int Income(int Departures=0) const { return (Residents-Departures)/10; }
	int Residents=120;
	FDevelopment Outskirts;
	FFieldCrew Crew;
	bool NewOutskirts=false;
	int Available() const { return FMath::Max(0,Residents-CivilianFloor-Crew.People); }
	float Flash=0;
	int FlashSlot=INDEX_NONE;
	int Built=1, Building=-1;
	int Inherited=1, Unseen=0, TradeFromDay=1;
	int RevealBuilding()
	{
		if (!Unseen) return INDEX_NONE;
		const int Node=FMath::CountTrailingZeros(uint32(Unseen));
		Unseen&=~(1<<Node);
		return Node;
	}
	int GuildNode() const
	{
		for (int Node=FCityBlueprint::Guild;Node<FCityBlueprint::End;++Node)
			if (Has(Node) || Building==Node) return Node;
		return INDEX_NONE;
	}
	int BuildLeft=0;
	bool Offered=false, EverHeld=false;
	bool InheritedSchool=false;
	FRealmArmy Garrison;
	bool Has(int Node) const { return Node>=0 && Node<FCityBlueprint::End && (Built & (1<<Node))!=0; }
	bool Original(int Node) const { return Has(Node) && (Inherited & (1<<Node))!=0; }
	bool Has(EDistrict Kind) const { return Has(int(Kind)); }
	int District() const
	{
		for (int I=int(EDistrict::Granary);I<int(EDistrict::End);++I) if (Has(I) || Building==I) return I;
		return INDEX_NONE;
	}
	int Rate() const { return Has(7) ? 12 : Has(1) ? 6 : 3; }
};
struct FProject
{
	FString Name;
	int Gold, Turns, School;
	bool Matches(int Adopted) const { return School<0 || School==Adopted; }
};

enum class ERealmIntent : uint8 { Select, Command, Exchange, Learn, Offer, Appoint, Invoke, Siege, Reinforce, SendStack, MoveStack, Engage, Withdraw, Choose, Hire, Settle, Ascend };
enum class ERealmEffect : uint8 { None, Focus, Inspect, SelectTown, Enter, Reinforce, Preview, AssaultPreview, Moving, Visiting, Done, Meeting };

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
	int ActorId() const { return Kind==EKind::Actor ? Id : INDEX_NONE; }
	int TownId() const { return Kind==EKind::Town ? Id : INDEX_NONE; }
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
	bool Sunrise=false;
	int Site=INDEX_NONE;
	bool Active() const { return Sunrise || City!=INDEX_NONE || Site!=INDEX_NONE; }
	float RevealAt() const { return Sunrise ? .43f : Returning ? .40f : Site>=0 ? 1.24f : Offensive() ? 1.90f : 2.06f; }
	float Duration() const { return RevealAt()+(Sunrise ? .39f : Returning ? .44f : .54f); }
};

struct FRealmCrossing
{
	FVector2D At;
	int Day;
};

// Samples follow the projected road in travel order. X wraps at the globe seam.
struct FRealmRoad
{
	int A=0, B=0;
	TArray<FVector2D> Points;
	FVector2D At(double Progress) const;
	bool Connects(int From,int To) const { return (From==A && To==B) || (From==B && To==A); }
};

// Witnesses survive a change of commander, the next battle and the loss of a city.
// Keep the first instance per place. The same scene can never acquire a later date.
enum class ERealmWitness : uint8 { Clash, Loss, Draft, Return, Rescue, Transfer, Defense };
struct FRealmMemory
{
	ERealmWitness Kind;
	int City, Day, Count, Hero, Other;
};

struct FRealm
{
	FRealm(TConstArrayView<FCity> Towns,TConstArrayView<FSite> Camps,ERealmStart Start=ERealmStart::NewGame,int32 Seed=0);
	FRealm(Atlas::FPlan Plan,ERealmStart Start,int32 Seed);
	Atlas::FPlan Provinces;
	int Held(EProvince Province) const;
	int UnionMask() const;
	const Atlas::FDomain* ProvincePrize(int City) const;
	FExploration Territory{FRealmGlobe::Scale};
	static constexpr double CityReach=610.;
	bool AtCity(int City,FVector2D Point) const;
	FVector2D Approach(int City,FVector2D From) const;
	static FVector2D Contact(FVector2D Site,FVector2D From);
	FVector2D ExplorePoint(int Site,FVector2D From) const;
	bool CanAssault(int Hero,int City) const;
	bool Contested(int City) const;
	FDefense& Engagement() { return DayBattle ? DayBattle.GetValue() : Defense; }
	const FDefense& Engagement() const { return DayBattle ? DayBattle.GetValue() : Defense; }
	void ResumeDayBattle();
	FRealmTerrain Terrain;
	double TravelCost(FVector2D From,FVector2D To,bool ForestPath=false) const
	{
		const auto Path=Terrain.Trace(From,To,DBL_MAX,ForestPath);
		return Path.Reachable ? Path.Cost() : DBL_MAX;
	}
	FRealmRoute RouteTo(int Hero,FVector2D Point,int City=INDEX_NONE) const;
	bool Travel(int Hero,FVector2D Point,int City=INDEX_NONE);
	void RevealField();
	TArray<FCity> Cities;
	int32 HeroSeed=0;
	TArray<FCommander> Leaders;
	static constexpr int Landmarks=4;
	int LanternHero=INDEX_NONE, LanternGoal=INDEX_NONE;
	static constexpr int WonderIcon=420, NestPurse=100;
	static const FWonderDefinition& WonderInfo(EWonder Kind);
	FRealmArmy WonderGuard(EWonder Kind,int Chamber) const;
	int ProvinceWonder(EProvince Area) const;
	int LitStars() const;
	bool CanParley(int Hero,int Site) const;
	FString WonderGoal(const FRealmSite& Site) const;
	TArray<FRealmSite> Sites;
	int EstateRegion(FVector2D At) const;
	FEstateYield Yield(int City,int Settling=INDEX_NONE) const;
	const FDevelopment* Land(int City,int Site) const;
	FImprovement Improvement(int City,int Site,EDevelopment Use,int Level) const;
	FString DevelopBlock(int City,int Site,EDevelopment Use) const;
	bool Develop(int City,int Site,EDevelopment Use);
	FOutskirtsRaid RaidPreview() const;
	bool MusterWatch(int Expected);
	FOutskirtsRaid LastOutskirts;
	TArray<FRealmMemory> Memories;
	const FRealmMemory* Witness(ERealmWitness Kind,int City=INDEX_NONE) const
	{
		return Memories.FindByPredicate([=](const FRealmMemory& Note)
		{
			return Note.Kind==Kind && (City==INDEX_NONE || Note.City==City);
		});
	}
	void Remember(ERealmWitness Kind,int City,int Count,int Hero,int Other=INDEX_NONE)
	{
		if (Cities.IsValidIndex(City) && Count>0 && !Witness(Kind,City))
			Memories.Add({Kind,City,Round,Count,Hero,Other});
	}
	static constexpr int RaidNight=3;
	static constexpr int MaxBastions=2;
	FRealmStack NativeStack(int City,int Tier,int Count,ECompany Kind=ECompany::Regular) const;
	FUnitProfile UnitStats(int City,int Tier,bool Friendly,ECompany Kind=ECompany::Regular,int School=INDEX_NONE) const;
	static constexpr int TreasureIcon=200, BellIcon=220, BellTop=3;
	static constexpr int JourneyBase=320;
	static constexpr int JourneyCount=int(EDiscovery::None)-int(EDiscovery::Ferry);
	static int GiftIcon(EDiscovery Kind,bool Equipment);
	FJourneyChoice JourneyChoice(int Hero,int Site) const;
	static constexpr float EchoDelay=5;
	static FRealmArmy BellGuard(int Floor);
	static int BellGold(int Floor);
	static constexpr int CompanyLimit=6, HabitatLimit=3;
	static constexpr ECompany Beasts[]={ECompany::BriarBoar,ECompany::QuartzGolem,ECompany::StormHawk,ECompany::MistStag};
	static bool IsBeast(ECompany Kind) { return Kind>=ECompany::BriarBoar && Kind<=ECompany::MistStag; }
	int WeeklyStock(int City,ECompany Kind) const;
	static const FDiscoveryProfile& DiscoveryInfo(EDiscovery Kind);
	static constexpr ECompany Companies[]={ECompany::Ranger,ECompany::Warden,ECompany::Alchemist,ECompany::Shade,
		ECompany::Priest,ECompany::Lancer,ECompany::Frost,ECompany::Hunter};
	static constexpr ECompany Academies[]={ECompany::Astronomer,ECompany::Vowguard,ECompany::Medium,ECompany::Riftblade};
	static bool IsAcademy(ECompany Kind) { return Kind>=ECompany::Astronomer && Kind<=ECompany::Riftblade; }
	ECompany Graduate(int City) const;
	bool OffersUnit(int City,ECompany Kind) const;
	static const FCompanyProfile& CompanyInfo(ECompany Kind);
	static int UnitCost(ECompany Kind);
	FString UnitName(int City,int Tier,ECompany Kind,int School=INDEX_NONE) const;
	const FRealmSite* CampFor(ECompany Kind) const;
	bool CanSettle(int Site,int City) const;
	FDefense Defense;
	FBattleReview Review;
	bool CanReview() const;
	bool OpenReview() { return CanReview() && Review.Open(); }
	const FDefense& DisplayBattle() const
	{
		if (const auto* Trial=Review.Current()) return *Trial;
		return Engagement();
	}
	FRealmTransition Transition;
	TOptional<FDefense> DayBattle;
	FCityWorks Works[WorldCityCount];
	int Round=1, HeroCount=1;
	static constexpr int HireGold=60;
	int FindHero(EHeroId Id) const;
	int Candidate() const;
	TArray<FTavern> Taverns;
	int NextVisitor(int City,int Current) const;
	int StudyCost(int Hero) const
	{
		if (!HasHero(Hero)) return FCityWorks::SpellGold;
		const auto& H=Leaders[Hero];
		return FCityWorks::SpellGold-(H.Id==EHeroId::Noa ? 10 : 0)-(H.Wears(EHeroGear::GearCrown) ? 8 : 0);
	}
	int GearSite(EHeroGear Item) const;
	bool CanLocateGear(EHeroGear Item) const;
	bool CanOutfit(int Hero) const;
	bool ToggleGear(int Hero,EHeroGear Item);
	bool PrepareSpell(int Hero,EHeroId Id);
	bool ClaimGift(int Hero,int Number,int Index);
	int NextClaimant(int Preferred) const;
	bool CanHire(int City,int Profile) const;
	bool HasHero(int I) const { return I>=0 && I<HeroCount; }
	bool Title=false, FinalWave=false;
	ERealmEnding Ending=ERealmEnding::None;
	int EncounterHero=-1, EncounterSite=-1, Wolves=6;
	static constexpr int Den=3;
	static constexpr FUnitProfile Wolf{18,4,75,1100};
	bool ResolveEncounter(int Hero,bool Fight);
	int RewardHero=-1, RewardIcon=0;
	float RewardTime=0;
	FString Reward;
	TArray<FRealmRoad> Roads;
	FRealmRoute SupplyRoute;
	const FRealmRoad* MarchRoad() const;
	FVector2D MarchPoint(double Ahead=0) const;
	void Liberate(int City);
	void Award(int Hero,int Site,int Icon,int XP,FString Text);
	FString SpellName(int Index) const;
	FString SpellEffect(int Index) const;
	bool CanStudy(int City,int Hero,int Spell) const;

	int Wealth=162, Tokens[FRealmFunds::Schools]={2,1,0,3};
	struct FDispatch
	{
		FRealmArmy Outbound,AfterArrival;
	};
	int Expedition=0, Source=2, Destination=1, ArrivalSlot=INDEX_NONE;
	FRealmArmy Marching;
	int Defender=0;
	float March=0, NoticeTime=0;
	FString Notice;
	bool Started=false;
	ERoundStage Phase=ERoundStage::Manage;
	ERealmEffect Interact(FRealmPair Pair,ERealmIntent Intent,int Amount=0,int Index=0,int Slot=-1);
	int Owned() const;
	FRealmIncome NextIncome() const;
	static constexpr int FieldSteps=2, SettledSteps=4, MarchRate=FCityWorks::RecruitGold, DeliveryFee=FCityWorks::RecruitGold;
	static constexpr int FreightRange=FCommander::DailyMove*FCommander::StepDistance;
	int FreightRate(int City,int Site) const;
	bool SupplyPost(int Site) const;
	int SupplySite(int Hero) const;
	int ResourceSite(int Hero,int School) const;
	FFieldOrder FieldOrder(int Hero,EFieldService Service,int City=INDEX_NONE,int Amount=0) const;
	bool Supply(const FFieldOrder& Shown);
	int Income() const { return NextIncome().Funds.Gold; }
	int Guard(int City) const { return Works[City].Garrison.Total(); }
	int RecruitSlot(int City,int Preferred=INDEX_NONE,ECompany Kind=ECompany::Regular) const;
	int MaxOrder(int City,int Preferred=INDEX_NONE,ECompany Kind=ECompany::Regular) const;
	bool Recruit(int City,int Count,int Preferred=INDEX_NONE,ECompany Kind=ECompany::Regular);
	bool TierOpen(int City,int Tier) const;
	FRealmStack NextTier(const FRealmStack& Unit,bool AtAnvil=false) const;
	int PromotionCost(int City,int Slot) const;
	bool Promote(int City,int Slot,const FRealmStack& Expected);
	bool CanAdopt(int City,int School) const;
	bool Adopt(int City,int School);
	static const FDistrictDefinition& DistrictInfo(int Node);
	const FCityBlueprint& Blueprint(int City) const { return FCityBlueprint::For(Cities[City].Family); }
	EGuild GuildCraft(int City) const;
	bool UsesCraft(int City,EGuild Craft) const;
	int Partner(int City) const;
	FString PactBlock(int City,int Other) const;
	bool SignPact(int City,int Other);
	bool EndPact(int City);
	FString BuildingBenefit(int City,int Node) const;
	FProject Project(int City,int Node,int School) const;
	FString BuildBlock(int City,int Node,int School) const;
	bool Construct(int City,int Node,int School);
	void NextWave();
	bool IsVisitor(int City,int Hero) const;
	int Visitor(int City,int Preferred) const;
	int MaxPickup(int City,int Hero) const;
	const FRealmArmy* Roster(FRealmObject Owner) const;
	FStackMove PreviewMove(FRealmPair Pair,int From,int To) const;
	bool CanMeet(int From,int To) const;
	bool MeetingPlanned(int From,int To) const;
	bool Together(int From,int To) const;
	bool Learn(int City,int Hero,int Spell=-1);
	static constexpr int DaysPerWeek=7;
	int Week() const { return 1+(Round-1)/DaysPerWeek; }
	int TurnsToWave() const { return Week()*DaysPerWeek-Round+1; }
	bool TargetKnown() const { return TurnsToWave()<=4; }
	bool WaveTonight() const { return TurnsToWave()==1; }
	bool CanEndTurn() const;
	bool Visit(int Hero,int City);
	bool Available(int Site) const;
	FString RelicName(int City) const;
	int RelicIcon(int City) const;
	int SpellIcon(int City) const { return Cities[City].Family<3 ? 4+Cities[City].Family : RelicIcon(City); }
	const FRealmSite* ShrineFor(int City) const;
	bool CanOffer(int Hero,int City=0) const;

	bool Assign(int Hero,int Front);
	bool Explore(int Hero,int Site);
	bool Offer(int Hero,int City=0);
	static constexpr int Volunteers=3;
	TOptional<FDispatch> PlanReinforcement(int From,int Target,int Count,int FromSlot=INDEX_NONE,int ToSlot=INDEX_NONE) const;
	bool CanReinforce(int From,int Target,int Count) const { return PlanReinforcement(From,Target,Count).IsSet(); }
	bool Reinforce(int From,int Target,int Count,int FromSlot=INDEX_NONE,int ToSlot=INDEX_NONE);
	bool Retreat();

	bool Cast(int Front,int Page=0);
	int RaidCity=INDEX_NONE;
	FRealmStack Column;
	FUnitProfile ColumnStats{};
	int RaidCount() const;
	const TCHAR* SiegeSpecialty(int City,int Hero=INDEX_NONE) const;
	int ArrivalDay(int Hero,int City) const;
	int VisitDay(int Hero,int Site) const;
	FVector2D VisitPoint(int Hero,int Site) const;
	TOptional<FRealmCrossing> EarlierCrossing(int Hero,int City) const;
	FBattlefront PreviewInvasion() const;
	struct FSiegePlan
	{
		FRealmArmy Defenders, StoodDown;
		int CanSave=0;
	};
	FSiegePlan SiegePlan(int Hero,int City,bool AfterDispatch=false) const;
	bool CanCallResident(int City) const;
	FRealmArmy NightFormation(int Hero,int* TownSlots=nullptr) const;
	void EndDay();
	static FBox2D DeploymentArea() { return {{75,-FBattlefront::HalfDepth},{600,FBattlefront::HalfDepth}}; }
	bool CanPlace(int Slot,FVector2D At) const;
	bool PlaceUnit(int Slot,FVector2D At);
	bool OrderOpening(int SourceSlot,int TargetSlot);
	bool ConfirmDeployment();
	void Tick(float Seconds);
	void Notify(FString Text);
private:
	struct FTradePact
	{
		int A,B;
		int Other(int City) const { return City==A ? B : City==B ? A : INDEX_NONE; }
	};
	TArray<FTradePact> Pacts;
	void Occupy(FDefense& Loss);
	FRealmArmy SiegeGuard(int City,bool AfterDispatch) const;
	void PlanRaid(int First);
	void SendRaid();
	void ResupplyRaid();
	void RefreshTaverns();
	void JoinHero(int City,EHeroId Id);
	void ApplyHeroTraits(FDefense& Encounter) const;
	void ApplyOpening(const FCommander& H,FDefense& Encounter) const;
	void BuildRoads(int32 Seed);
	void BuildEstates(int32 Seed,FVector2D Outpost);
	void BuildCamps(int32 Seed,FVector2D Outpost);
	void BuildDiscoveries(int32 Seed);
	void BuildJourneys(int32 Seed);
	bool JourneyGift(int Hero,int Site,FString& Text);
	void DeliverMail(FCommander& H);
	void AdvanceWorks(int City,int Turns);
	void BuildShrines(int32 Seed);
	void BuildBelfry(int32 Seed);
	void BuildWonders(int32 Seed);
	void BuildLanterns(int32 Seed);
	void SettleWonder(const FDefense& Fight);
	void ClaimWonder(int Hero,int Site,bool Alternate=false);
	bool ChooseWonder(int Hero,int Site,int Option);
	void Unbar(const FRealmSite& Gate);
	void HintWonder(EProvince Area);
	void PlaceDen(int32 Seed);
	TArray<FVector2D> FerryBanks() const;
	bool Ascend(int Hero,int Site);
	void SettleBelfry(const FDefense& Encounter);
	void ClaimBelfry(const FDefense& Encounter);
	void DeployGuardians(FBattlefront& Battle,const FRealmSite& Site) const;
	void TakeRelic(int Hero,int Index);
	bool ChooseGift(int Hero,int Site,int Option);
	void PayBounty(FDefense& Fight);
	void ReturnCompany(FDefense& Fight);
	double SiteSpace(FVector2D At,double CastleGap) const;
	FVector2D FindSite(FRandomStream& R,int City,bool Nearby) const;
	void ConnectEstate(int Site,int City);
	bool Annex(int Site,int City);
	void DeployDefense();
	void SpawnVanguard(FBattlefront& Wave,int Reserved) const;
	void ResumeManagement();
	void Dawn(int Fallen=INDEX_NONE);
	void Collect(const FRealmFunds& Funds);
	void AdvanceCity(int City,int Growth);
	void AdvanceField(int City);
	void CollectFields(int City,FEstateYield& Yield) const;
	void ResolveOutskirts();
	void Rest(int Hero);
	bool MoveStack(FRealmPair Pair,int From,int To,int Count);
	void FlashSlot(int City,int Slot);
	void MarkLost(int City);
	void CompleteMarch();
	bool StartAssault(int Hero,int City);
	void BeginSiege(int Hero);
	void DeploySiege(int Hero,int City);
	void ResolveDayBattle();
	void DeployEncounter(int Hero,int Site);
	void FinishEncounter(const FDefense& Fight);
	void DeployParty(FDefense& Encounter);
	void DeployFormation(FDefense& Encounter,const FRealmArmy& Formation) const;
	void ApplyCommander(FDefense& Encounter);
	void UpdateHero(int Hero,float Seconds);
	void Settle();
};

// Both map layers use the same stationary parties. No group id is stored in
// the simulation: moving or losing the town immediately restores the marker.
struct FRealmVisitors
{
	static constexpr int GroupSize=4;
	explicit FRealmVisitors(const FRealm& Realm);
	int AtTown(int Town) const { return Counts.IsValidIndex(Town) ? Counts[Town] : 0; }
	bool Grouped(int Town) const { return AtTown(Town)>=GroupSize; }
	bool InGroup(int Hero) const { return Hero>=0 && Hero<FHeroProfile::Count && Grouped(TownOf[Hero]); }
private:
	TArray<int,TInlineAllocator<FCity::Families>> Counts;
	int TownOf[FHeroProfile::Count];
};

namespace HUD
{
enum class ERealmPage : uint8 { Map, Ledger, HeroList, City, Plan, Offer, Reinforce, Assault, Stock, Exchange, Character, Encounter, InspectUnit, Recruit, Tavern, Tech, Magic, Estates, Districts, Guilds, Skyline, FieldOffice, Journal, Armory, HeroBook, HeroGifts, Meeting, GearIndex };
enum class ERealmAction : uint8
{
	Map, Object, OpenCity, Plan, Offer, Stock, Back, Recruit, RecruitUnit, Slider, Order,
	FindSource, SupplyHero, SupplyCity, SupplyAmount, BuyMarch, BuyMuster,
	Tech, Node, Build, Districts, District, Exchange, GarrisonCard, ArmySlot, SplitBar, SplitAdjust, SplitCancel, Transfer, Magic, Learn, Next,
	Assign, Deliver, Count, Reinforce, SendSlot, Assault, ViaBridge, Fight, Position, FirstTarget, BeginFight, Cast, Retreat, Organize, Restart,
	ReviewBattle, LeaveReview, ReviewSpeed,
	NewRun, Ledger, Province, Locate, LocateWonder, MarchToSite, OriginPage, Title, Settings, Controls, Volume, Resolution, Sensitivity, Quit, Confirm, Cancel, Finish,
	Character, Item, InspectUnit, InspectColumn, Forecast, RaidGoal, Engage, Withdraw, Choose, March, Spell, Front, Origin, Reward, PickVisitor, HeroList, FocusHero, Tavern, Hire, Settle, Estates, EndDay, Ascend,
	Lots, Landmark, Guilds, TradePage, Pact, Dissolve, Skyline, FieldSite, Develop, FieldOffice, RaidWatch, MusterWatch, ReadNote,
	Armory, HeroBook, HeroGifts, PickGear, WearGear, PickLesson, PrepareSpell, ChooseGift, VisitTown,
	ShowForm, PromoteStack, SelectAcademy, ConfirmAcademy,
	GearIndex, BrowseGear, LocateGear, InspectOwned, CityHeroes
};
struct FRealmHit
{
	FBox2D Bounds;
	ERealmAction Action;
	int A,B,C;
	FRealmObject Object{};
	int School=INDEX_NONE;
	bool VisitorCard() const { return Action==ERealmAction::Exchange && Object.ActorId()!=INDEX_NONE; }
};
struct FSlotTransfer
{
	FRealmPair Pair;
	int From=INDEX_NONE, To=INDEX_NONE, Amount=0;
	FRealmStack Source, Target;
	bool Adjusting=false, Picked=false;
	bool Active() const { return From!=INDEX_NONE; }
	bool Dragging() const { return Active() && !Amount && !Picked; }
	// A visit shortcut can merge a matching stack or fill a free slot. It never swaps automatically.
	int VisitorSlot(const FRealm& M,FRealmObject Hero) const
	{
		if (!Active() || Hero.ActorId()==INDEX_NONE || Pair.From.TownId()==INDEX_NONE) return INDEX_NONE;
		const auto* ToArmy=M.Roster(Hero);
		if (!ToArmy) return INDEX_NONE;
		const int Slot=ToArmy->FindSlot(Source);
		if (Slot<0) return INDEX_NONE;
		const auto Move=M.PreviewMove({Pair.From,Hero},From,Slot);
		return Move.Limit && !Move.Swap ? Slot : INDEX_NONE;
	}
	FStackMove Preview(const FRealm& M) const
	{
		const auto* A=M.Roster(Pair.From);
		const auto* B=M.Roster(Pair.To);
		if (!A || !B || !FRealmArmy::Valid(From) || !FRealmArmy::Valid(To) ||
			(*A)[From]!=Source || (*B)[To]!=Target) return {};
		return M.PreviewMove(Pair,From,To);
	}
};
struct FRealmField
{
	static FVector2D Project(FVector2D P) { return {800+(P.X-692)*.95,441+P.Y*.85}; }
	static FVector2D Unproject(FVector2D P) { return {692+(P.X-800)/.95,(P.Y-441)/.85}; }
};
struct FRealmPanel
{
	// A short dwell filters ordinary pointer travel across a busy map.
	struct FHover
	{
		FVector2D Anchor=FVector2D(-100,-100), Camera=FVector2D::ZeroVector;
		double Since=-1;
		bool Ready=false;
		void Move(FVector2D P,FVector2D View,double Now)
		{
			if (Since<0 || FVector2D::DistSquared(P,Anchor)>25. || !View.Equals(Camera,.1))
			{
				Anchor=P;
				Camera=View;
				Since=Now;
			}
			Ready=Now-Since>=.23;
		}
	} Hover;
	struct FTreasury
	{
		int Hero=0, City=INDEX_NONE;
		int Steps=0, Troops=0;
		FFieldOrder March, Muster;
	};
	FTreasury Treasury;
	double LastPickTime=-1;
	FVector2D LastPickPoint=FVector2D::ZeroVector;
	int DeploySlot=INDEX_NONE;
	FVector2D GrabOffset=FVector2D::ZeroVector;
	int OpeningSlot=INDEX_NONE;
	FVector2D DeployPress=FVector2D::ZeroVector;
	bool MovingStack(FVector2D P) const { return DeploySlot>=0 && (P-DeployPress).SizeSquared()>=25.; }
	int OpeningMarkAt(FVector2D P) const
	{
		const int I=HitIndex(P);
		return I>=0 && Targets[I].Action==ERealmAction::FirstTarget ? Targets[I].A : INDEX_NONE;
	}
	ERealmPage Page=ERealmPage::Map;
	int City=0, Hero=-1, ActiveHero=0, Site=-1, Troops=12;
	int Quantity=1, RecruitAt=INDEX_NONE, Visitor=-1;
	int Node=0, School=INDEX_NONE;
	void PreviewBuilding(int Building,int Branch=INDEX_NONE)
	{
		if (Building<0 || Building>=FCityBlueprint::Core) return;
		Node=Building;
		School=FCityBlueprint::SchoolBuilding(Node) && Lineage::Valid(Branch) ? Branch : INDEX_NONE;
	}
	bool FocusTown=false, MarchSelected=false, ViewingColumn=false;
	ECompany UnitCompany=ECompany::Regular, Recruiting=ECompany::Regular;
	int District=int(EDistrict::Granary);
	int Note=INDEX_NONE;
	bool ShowLots=false, RevealLand=false;
	int TradePage=0, FieldSite=INDEX_NONE;
	int RevealCity=INDEX_NONE, RevealNode=INDEX_NONE, RevealDay=INDEX_NONE;
	double RevealStart=0;
	EProvince LedgerArea=EProvince::March;
	int SourcePage=0;
	static constexpr int SupplyPageSize=6;
	static constexpr int RelicId(int City){return 10+City;}
	static constexpr int SpellId(int City){return City<3 ? 3+City : 10+WorldCityCount+City;}
	static constexpr int WonderId(EWonder Kind){return 10+2*WorldCityCount+int(EDiscovery::None)+int(Kind);}
	static constexpr int GearId(EDiscovery Kind){return Kind<EDiscovery::Ferry ? 6+int(Kind) : 10+2*WorldCityCount+int(Kind);}
	int Item=-1, Spell=0, UnitCity=0, UnitTier=1;
	int UnitSlot=INDEX_NONE, FormTier=1, FormSchool=INDEX_NONE;
	FRealmStack Inspected;
	bool ConfirmSchool=false;
	void Inspect(FRealmStack Unit,int HomeSlot=INDEX_NONE,bool Column=false)
	{
		if (Page!=ERealmPage::InspectUnit) Previous=Page;
		Page=ERealmPage::InspectUnit;
		ViewingColumn=Column;
		Inspected=Unit;
		UnitCity=Unit.City;
		UnitCompany=Unit.Company;
		UnitTier=FormTier=Unit.Tier;
		UnitSlot=HomeSlot;
		FormSchool=Lineage::Bound(FormTier,Unit.School);
		ConfirmSchool=false;
		Targets.Reset();
	}
	void Preview(const FRealm& M,const FRealmHit& Hit)
	{
		auto Unit=M.NativeStack(Hit.A,Hit.B,1,ECompany(Hit.C));
		if (Unit.City<0) return;
		if (Lineage::Valid(Hit.School)) Unit.School=Lineage::Bound(Unit.Tier,Hit.School);
		const bool Column=Hit.Action==ERealmAction::InspectColumn;
		if (Column && M.Column.Count && M.Column.City==Hit.A) Unit=M.Column;
		Inspect(Unit,INDEX_NONE,Column);
	}
	int ListTown=INDEX_NONE;
	int PartPick=0, CatalogPick=INDEX_NONE;
	int GearPick=INDEX_NONE, Lesson=INDEX_NONE, PrizeHero=INDEX_NONE;
	ERealmPage GiftParent=ERealmPage::Map;
	bool EditingArmy() const { return Page==ERealmPage::Exchange || Page==ERealmPage::Meeting || Page==ERealmPage::City || Page==ERealmPage::Character || Page==ERealmPage::Assault; }
	ERealmPage Previous=ERealmPage::Map;
	ERealmPage RecruitParent=ERealmPage::City;
	ERealmPage FieldParent=ERealmPage::City, BranchParent=ERealmPage::Tech;
	int ExpeditionTarget=INDEX_NONE, SendFrom=INDEX_NONE, SendTo=INDEX_NONE;
	int DispatchLimit(const FRealm& M) const;
	void DispatchAmount(const FRealm& M,int Value,bool Exact=false);
	int VisitCity=INDEX_NONE, VisitHero=INDEX_NONE, MeetHero=INDEX_NONE;
	FSlotTransfer Split;
	FRealmObject Selected() const
	{
		if (Hero>=0) return FRealmObject::Actor(Hero);
		if (Site>=0) return FRealmObject::Site(Site);
		return FocusTown ? FRealmObject::Town(City) : FRealmObject{};
	}
	FRealmPair VisitPair() const { return {FRealmObject::Actor(Visitor),FRealmObject::Town(City)}; }
	static constexpr int RecruitBarLeft=728, RecruitBarWidth=524, RecruitBarY=440;
	static constexpr int SplitBarLeft=560, SplitBarWidth=480, SplitBarY=446;
	static int SliderCount(double X,int Limit,double Left=RecruitBarLeft,double Width=RecruitBarWidth)
	{
		if (Limit<=1) return Limit;
		return 1+FMath::RoundToInt(FMath::Clamp((X-Left)/Width,0.,1.)*(Limit-1));
	}
	bool Sliding=false;
	ERealmPage ReturnTo=ERealmPage::Map;
	ERealmPage ParentOf(ERealmPage Window) const
	{
		using P=ERealmPage;
		switch (Window)
		{
		case P::Journal: return P::Character;
		case P::GearIndex: return P::Armory;
		case P::Armory:
		case P::HeroBook: return P::Character;
		case P::HeroGifts: return GiftParent;
		case P::InspectUnit: return Previous;
		case P::Assault: return ReturnTo==P::Plan ? P::Plan : P::Map;
		case P::HeroList:
		case P::Ledger: return ReturnTo;
		case P::Exchange:
		case P::Stock:
		case P::Offer: return ReturnTo;
		case P::Guilds:
		case P::Districts: return BranchParent;
		case P::Skyline: return P::City;
		case P::FieldOffice: return FieldParent;
		case P::Recruit: return RecruitParent;
		case P::Estates:
		case P::Tavern:
		case P::Tech:
		case P::Magic: return P::City;
		default: return P::Map;
		}
	}
	bool InCity() const
	{
		for (auto Window=Page;Window!=ERealmPage::Map;Window=ParentOf(Window))
			if (Window==ERealmPage::City || Window==ERealmPage::FieldOffice) return true;
		return false;
	}
	void CloseWindow(bool ToMap=false)
	{
		Page=ToMap ? ERealmPage::Map : ParentOf(Page);
		if (Page!=ERealmPage::HeroList) ListTown=INDEX_NONE;
		Targets.Reset();
		Sliding=false;
		Split={};
		if (Page==ERealmPage::Map)
		{
			Visitor=VisitHero=VisitCity=MeetHero=RecruitAt=INDEX_NONE;
			Previous=ReturnTo=ERealmPage::Map;
		}
	}
	void OpenRecruitment(ECompany Kind=ECompany::Regular,int Preferred=INDEX_NONE)
	{
		if (Page!=ERealmPage::Recruit)
		{
			RecruitParent=Page==ERealmPage::Estates ? Page : ERealmPage::City;
			RecruitAt=Preferred;
		}
		Recruiting=Kind;
		Sliding=false;
		Quantity=1;
		Page=ERealmPage::Recruit;
		Targets.Reset();
	}
	void OpenExchange(int SelectedHero,int SelectedCity)
	{
		VisitCity=VisitHero=MeetHero=INDEX_NONE;
		Split={};
		ReturnTo=Page;
		City=SelectedCity;
		Visitor=SelectedHero;
		Page=ERealmPage::Exchange;
	}
	TArray<FRealmHit> Targets;

	// Use the same stacking order for pointer feedback, commands and clicks.
	static bool OnMap(FVector2D P) { return P.X>=0 && P.X<1600 && P.Y>=77 && P.Y<692; }
	int HitIndex(FVector2D P,bool Command=false) const
	{
		return Targets.FindLastByPredicate([&](const FRealmHit& Hit)
		{
			if (!Hit.Bounds.IsInsideOrOn(P)) return false;
			return !(Command && Hero>=0 && Hit.Action==ERealmAction::Object && Hit.Object==Selected());
		});
	}
};
}
}
