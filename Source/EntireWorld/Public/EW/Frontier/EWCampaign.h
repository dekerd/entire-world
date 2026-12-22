#pragma once

#include "CoreMinimal.h"
#include <functional>
#include "EW/Frontier/EWLegions.h"
#include "EW/Frontier/EWRealmLineage.h"
#include <utility>
#include "EW/Frontier/EWGlobe.h"
#include "EW/Run/EWRunDataTypes.h"

class UEWRunStateSubsystem;
namespace core_architecture_Frontier { struct CampaignState; struct FrontSummary; struct WaveInfo; struct CitySummary; struct BattleInfo; }

namespace EW::Frontier
{
enum class ELevelSource : uint8 { Authored, Generated };
enum class EPhase : uint8 { Ready, Playing, Paused, Won, Lost };
enum class EOrder : uint8 { Pick, Target, Adjust, Dispatch, Hold, Resume, Grow, Wall, Train, School, Travel, Pace, Restart, Help, Close, InspectHero, InspectColumn, InspectEnemy, PrepareFrom, Repeat, StopRepeat, Manage, Watch, Lead, CityStack, Regroup, Arrange, Engage, Magic, Tempo, ContinueWorld, Aim, HeroStack, Panorama, Interact, Visit, Assign, TownAudio, UpgradeUnit, SwitchMap, LevyLess, LevyMore, MergeRank, SplitRank, RoundNext };

inline constexpr int SoldierHP = 10;
inline constexpr float StrikePeriod = 1.f;
struct FImpact
{
	FVector2D From, At;
	int32 Damage;
	bool Friendly;
	float Age = 0;
};
enum class ERaidKind : uint8 { Unknown, Infantry, Raiders, Breakers };
struct FRaid
{
	int32 From, To, Troops;
	ERaidKind Kind = ERaidKind::Unknown;
};

struct FRepeatOrder
{
	int32 Destination, Count;
};
enum class EProvince : uint8 { None, Peaks, Ocean, Foundry, Night, March, Crown, Grove, Count };
inline constexpr int ProvinceCount=int(EProvince::Count)-1;
inline constexpr int KeepsPerProvince=3;
inline constexpr int WorldCityCount=1+ProvinceCount*KeepsPerProvince;
static_assert(WorldCityCount<31); // commander spells, rests and relics are indexed by city
enum class ECitySkill : uint8
{
	None, Hold, Moonfall, Crush, Flank, Echo, Rekindle, Sway,
	Fold=32, Story, Stilt, Hook, Maw, Horizon, Iron, Thorn, Hydra, Dream, Judgement, Ember, Backtrack, Seed, Threshold
};

struct FUnitProfile
{
	int32 Health, Attack, Range;
	int32 IntervalMs;
	ECitySkill Skill=ECitySkill::None;
	static constexpr double MoonRadius=160.;
	bool Empowered=false;
	int School=INDEX_NONE, Family=INDEX_NONE;
	double CoverReach() const { return Empowered ? 280. : 200.; }
	float ChargeTime() const { return AttackSeconds()*(Empowered ? .75f : 1.f); }
	static constexpr int FrontRank=6;
	float Interruption() const { return Empowered ? 2.f : 1.f; }
	int EchoPercent() const { return Empowered ? 75 : 50; }
	float AshDelay() const { return Empowered ? 2.f : 3.f; }
	float GazeDuration() const { return Empowered ? 1.5f : 2.f; }
	const TCHAR* Specialty() const;
	float AttackSeconds() const { return IntervalMs/1000.f; }
	void ScaleInterval(int32 Percent) { IntervalMs=(IntervalMs*Percent+50)/100; }
};
struct FUnitDefinition
{
	FString Name;
	FUnitProfile Base;
};
struct FCity
{
	FVector2D At;
	FString Name, Trait, Role;
	static constexpr int32 Families=7, Tiers=5;
	int32 Family=INDEX_NONE;
	const FUnitDefinition& Unit(int32 Tier) const;
	const FString& RecruitName() const { return Unit(Population).Name; }
	static constexpr int32 MaxRank=5;
	int32 UnitRank=1;
	int32 UpgradeCost() const { return UnitRank<MaxRank ? 60*UnitRank : 0; }
	FUnitProfile Profile(int32 Tier,int32 Doctrine,int32 Rank) const;
	TArray<int32,TInlineAllocator<3>> GuardStacks() const;
	FUnitProfile RealmProfile(int32 Tier,int32 Branch=INDEX_NONE) const;
	FUnitProfile Recruits() const { return Profile(Population,School,Friendly ? UnitRank : 1); }
	int32 Assault = 0, Armor = 0;
	float BasePeriod = 1.f, Speed = 480;
	float RecruitRate(bool Legion) const;
	int32 Guard = 0, Population = 1, Fort = 0, School = -1;
	float Production = 0;
	bool Friendly = false;
	static constexpr int WallHP = 25;
	int32 Health = 60, Wounds = 0;
	float Volley = 0;
	bool Besieged = false;
	int32 MaxHealth() const { return 60 + Fort*WallHP; }
	float RecruitCredit = 0;
	TOptional<FRepeatOrder> Repeat;
};
struct FColumn
{
	int32 Id, From, To, Troops;
	float Progress, Travel;
	bool Friendly;
	int32 School;
	bool Halted = false;
	int32 Wounds = 0;
	float Swing = 0;
	enum class ECombat : uint8 { None, Field, Hero, Siege };
	ECombat Combat = ECombat::None;
	bool Attacking() const { return Combat!=ECombat::None; }
	int32 InitialTroops = Troops;
	int32 WaveNumber = 0;
	ERaidKind Kind = ERaidKind::Unknown;
	FUnitProfile Raider() const { return {18+WaveNumber,Kind==ERaidKind::Breakers ? 6 : 3,82,Kind==ERaidKind::Raiders ? 750 : 1000}; }
	int32 MaxHealth() const { return InitialTroops*SoldierHP; }
	int32 Health() const { return Troops*SoldierHP-Wounds; }
};
struct FSite
{
	FVector2D At;
	int32 Resource, Danger;
	bool Known = false, Taken = false;
	int32 LostGear = 0;
};
struct FHero
{
	FVector2D At, Goal;
	int32 Id = 0;
	FFormation Formation;
	int32 Capacity() const { return 24+6*(Level()-1)+Gear*2; }
	FString Name() const { return Id ? TEXT("세린") : TEXT("레온"); }
	int32 Retinue = 4, XP = 0, Gear = 0, Fighting = -1;
	float BattleTime = 0, Recovery = 0;
	int32 Duel = INDEX_NONE, Wounds = 0;
	float Swing = 0;
	bool Busy() const { return Fighting>=0 || Duel>=0 || Recovery>0; }
	bool Visiting(const FCity& City) const { return City.Friendly && !Busy() && FGlobe::Distance(At,City.At)<=960; }
	int32 Level() const { return 1 + XP / 3; }
	int32 Power() const { return Level() + Gear * 2 + Retinue; }
};

class FExploration
{
public:
	static constexpr int Cell = 45, Width = FGlobe::Circumference/Cell, Height = Width/2 + 228;
	static_assert(FGlobe::Circumference%(4*Cell)==0);
	FExploration()=default;
	explicit FExploration(int Scale) : MapScale(Scale) {}
	int WorldScale() const { return MapScale; }
	void Reveal(FVector2D Center,float Radius);
	bool Known(FVector2D Point) const;
	const TArray<uint8>& Clarity() const { return Cells; }
	uint32 Revision() const { return Version; }
private:
	int MapScale=1;
	TArray<uint8> Cells;
	TMap<int32,float> Sources;
	uint32 Version = 0;
};

class FMatch;

struct FHeroCityPair
{
	int32 Hero, City;
	bool Friendly;
	bool Matches(const FMatch& M) const;
};

struct FTransfer
{
	int32 From, To, Count, Wounds;
};

class FCityState
{
	TArray<FCity> Cities;
	void Recruit(FMatch& Game,int32 From);
public:
	const TArray<FCity>& Towns() const { return Cities; }
	void AfterSiege(int32 Index,int32 Count,int32 HP);
	void Found(const TArray<FVector2D>& Places);
	void Muster(FMatch& Game,float Seconds);
	bool ImproveUnit(FMatch& Game,int32 Origin);
	bool Upgrade(FMatch& Game,EOrder Action,int32 School);
	FTransfer Reserve(int32 From,int32 To,int32 Count);
	void Restore(FTransfer Group);
	bool SetRepeat(const FMatch& Game,int32 To,int32 Count);
	bool ClearRepeat(int32 From);
	FTransfer SendReady(const FMatch& Game,int32 From);
	void Defend(int32 Town,int32 Damage,bool Besieged,float Seconds,TFunctionRef<void()> Counter);
	void Capture(const FColumn& Group);
	void Receive(const FColumn& Group);
};

class FArmyState
{
	TArray<FColumn> Columns;
	int32 NextId = 1;
public:
	const TArray<FColumn>& Marches() const { return Columns; }
	void Launch(const FMatch& Game,FTransfer Group,bool Friendly,int32 Wave=0,ERaidKind Kind=ERaidKind::Unknown);
	bool Halt(int32 Id,bool Halted);
	void Move(const FMatch& Game,float Seconds);
	bool Engage(int32 Index,FColumn::ECombat Mode,float Seconds);
	void Damage(int32 Index,int32 Amount);
	void Disband(int32 Index) { Columns[Index].Troops=0; }
	void RemoveFallen();
};

class FBattleState
{
	TArray<FImpact> Impacts;
	FEncounter Arena;
	void CheckEncounters(FMatch& Game);
	void Open(FMatch& Game,EClash Kind,int32 Town,int32 Enemy,int32 Site);
	void Capture(FMatch& Game,const FColumn& Group);
public:
	const TArray<FImpact>& Hits() const { return Impacts; }
	const FEncounter& Encounter() const { return Arena; }
	bool Arrange(int32 From,FVector2D To) { return Arena.Arrange(From,To); }
	bool Magic(int32 Index,FVector2D Point) { return Arena.Spell(Index,Point); }
	bool Tick(float Delta) { return Arena.Tick(Delta); }
	bool Tempo(int32 Speed);
	bool Engage(FMatch& Game);
	bool Settle(FMatch& Game);
	void ResolveRoads(FMatch& Game,float Seconds);
};

class FHeroState
{
	FHero Hero;
	TOptional<FHero> ReserveHero;
	void StepParty(FMatch& Game,float Seconds);
	void Fall(FMatch& Game);
public:
	const FHero& Leader() const { return Hero; }
	const FHero* Deputy() const { return ReserveHero ? &*ReserveHero : nullptr; }
	void Prepare();
	void WelcomeDeputy(FVector2D At);
	bool Select(int32 Id);
	bool Enlist(FMatch& Game,int32 City,int32 Count);
	bool Regroup(int32 Slot);
	void Remember(const FEncounter& Arena);
	void Return(FMatch& Game,const FEncounter& Arena);
	void Spawn(FVector2D At) { Hero.At=Hero.Goal=At; }
	bool Travel(FMatch& Game,FVector2D Goal);
	bool Recruit(FMatch& Game);
	void StepHero(FMatch& Game,float Seconds);
	int32 Duel(FMatch& Game,int32 Opponent,int32 Damage,float Seconds);
	void FinishDuel(FMatch& Game,int32 Next);
};

class FTerritoryState
{
	TArray<FIntPoint> Fronts, Roads;
	TArray<int32> Components;
	TArray<double> Unrolled;
	void Discover(const FMatch& Game,int32 City);
public:
	const TArray<FIntPoint>& Links() const { return Fronts; }
	const TArray<FIntPoint>& BuiltRoads() const { return Roads; }
	bool Discovered(int32 City) const { return Components[City]>=0; }
	void Initialize(int32 Count);
	void Connect(FMatch& Game);
	void Build(int32 From,int32 To);
};

class FExplorationState
{
	FExploration Territory;
	TArray<FSite> Spots;
public:
	const FExploration& Map() const { return Territory; }
	const TArray<FSite>& Camps() const { return Spots; }
	void SeedSites(const TArray<FVector2D>& Sites,FRandomStream& Random,TOptional<FVector2D> Origin);
	void Explore(const FMatch& Game);
	void RevealTown(FVector2D At) { Territory.Reveal(At,910); }
	void RevealSites();
	void Mark(int32 Index) { Spots[Index].Known=true; }
	void Take(int32 Index) { Spots[Index].Taken=true; }
	void Drop(int32 Index,int32 Count) { Spots[Index].LostGear+=Count; }
	int32 Recover(int32 Index) { return std::exchange(Spots[Index].LostGear,0); }
};

class FInvasionState
{
	struct FEnemyLine
	{
		int32 From, To;
		static constexpr float Period = 3.6f;
		float Delay = Period, Interval = Period;
		int32 Remaining = 0, WaveNumber = 0;
		ERaidKind Kind = ERaidKind::Infantry;
	};
	TArray<FEnemyLine> EnemyLines;
	TArray<FRaid> Raids;
	TSet<int32> Scouted;
	int32 WaveLoss = 0;
	bool bWatch = false, bFrontsChanged = true;
	void RebuildWave(FMatch& Game);
	void Invade(FMatch& Game);
public:
	void PlanWave(FMatch& Game);
	void FrontChanged() { bFrontsChanged=true; }
	void OnConquest(int32 City,bool Friendly);
	void Reinforce(FMatch& Game,float Seconds);
	void ScoutWave(FMatch& Game);
	bool EstablishWatch(FMatch& Game);
	bool HasWatch() const { return bWatch; }
	int32 Disrupted() const { return WaveLoss; }
	TOptional<FRaid> MainReport(const FMatch& Game) const;
	int32 Assembly(int32 City) const;
};

// Specialty travels with a stack. Origin identifies only the town that trained it.
enum class ECompany : uint8 { Regular, Ranger, Warden, Alchemist, Shade, Priest, Lancer, Frost, Hunter, Astronomer, Vowguard, Medium, Riftblade, BriarBoar, QuartzGolem, StormHawk, MistStag, Wolf, Warlord };

struct FFrontUnit
{
	// A spawned recruit keeps its original stats even if the city upgrades mid-fight.
	int Origin, Tier, Slot;
	ERaidKind Kind;
	FUnitProfile Stats;
	float X;
	int HP;
	float Y=0;
	int Initial=1;
	float Cooldown=0, Swing=0, Flash=0, Distance=0;
	bool Moving=false;
	int EnemyFamily=INDEX_NONE;
	ECompany Company=ECompany::Regular;
	bool HasStruck=false;
	float Chilled=0;
	bool Shifted=false, Turned=false;
	int Teeth=0, StoredDream=0;
	bool UsedTrait=false, PaperGuard=false, Hesitate=false;
	Lineage::FUnitState Branch;
	FVector2D AimAt(const FFrontUnit& Other) const;
	double ReachSquared() const { return FMath::Square(Stats.Range+.01); }
	double PriorityOf(const FFrontUnit& Other) const;
	static constexpr float RiftDelay=.8f;
	static constexpr float FarShot=300.f, OathRadius=190.f;
	static constexpr float SlamRadius=189.f, Windup=1.5f;
	double BlastRadius() const
	{
		return Company==ECompany::Warlord ? SlamRadius : Stats.Skill==ECitySkill::Moonfall ?
			FUnitProfile::MoonRadius : Company==ECompany::Alchemist ? 145. : 0.;
	}
	bool ChargingSlam() const { return Company==ECompany::Warlord && HasStruck && !Moving && Cooldown>0 && Cooldown<=Windup; }
	int Count() const { return HP>0 ? 1+(HP-1)/Stats.Health : 0; }
	int HookWeight() const { return Company==ECompany::Warlord ? 2*FUnitProfile::FrontRank : Count(); }
	FVector2D At() const { return {X,Y}; }
	bool Friendly() const { return Origin!=INDEX_NONE; }
};

struct FFrontStrike
{
	FVector2D From, To;
	int Damage;
	bool Allied, Ranged;
	float Age=0;
	ECompany Company=ECompany::Regular;
	bool Blocked=false;
	int Restored=0;
	bool Warp=false, Shared=false;
	ECitySkill Skill=ECitySkill::None;
	bool Thorns=false;
};

// One entry per deployed tactic. Slots survive compaction of the unit array on a kill.
struct FCityTactic
{
	ECitySkill Skill=ECitySkill::None;
	bool Allied=false;
	int Source=INDEX_NONE, Target=INDEX_NONE;
	int Wing=0, Power=0;
	bool Triggered=false, Done=false;
	float Remaining=0;
	FVector2D Point=FVector2D::ZeroVector;
	double Radius=0;
	TOptional<FFrontUnit> Ash;
	static constexpr int EmberMinimum=4;
	static constexpr double LinkReach=260., LaneWidth=180., GazeReach=520., EchoReach=90.;
	static constexpr float RideTime=1.5f, EchoWait=2.f, TurnTime=2.f;
};

struct FMonsterBattle
{
	// All links outlive array compaction, so they store side + formation slot.
	struct FThread { bool Allied; int A,B,Percent; };
	struct FFlame { FVector2D Center; bool Allied; int Power,Radius; float Next; int Pulses=3; };
	struct FSeed { FVector2D Center; bool Allied; int Power; double Radius; };
	struct FTrail { FVector2D At; bool Allied; int Slot; };
	TArray<FSeed> Seeds;
	TOptional<FTrail> Trail;
	int Bitten[2]={},Mouths[2]={};
	struct FSignal { FVector2D From,To; const TCHAR* Text; bool Allied; float Time=.82f; };
	TArray<FThread> Threads;
	TArray<FFlame> Flames;
	TArray<FSignal> Signals;
	int Peak=0, SharedWounds=0, ExtraHits=0;
	int Boons=0, Triggered=0;
	int Spent[2]={};
	bool Enabled=false, Whistle=false, Magnet=false, SecondLife=false;
	bool United(EProvince Province) const { return (Boons & (1<<int(Province)))!=0; }
	bool Ready(EProvince Province) const { return United(Province) && !(Triggered & (1<<int(Province))); }
	void Gift(EProvince Province,FVector2D At);
	void Signal(FVector2D From,FVector2D To,const TCHAR* Text,bool Allied);
};

struct FFrontIntent
{
	FVector2D At=FVector2D::ZeroVector;
	int Damage=0, Healing=0;
	bool Frost=false;
	int Focus=INDEX_NONE;
	TOptional<FVector2D> Via;
	float Delay=0;
	bool Waiting=false, Betray=false;
	int StrikeAt=INDEX_NONE, Strength=0, Teeth=0, Dream=0;
	bool Opening=false, Displaced=false;
	int NativeTarget=INDEX_NONE, StruckBy=INDEX_NONE;
};

enum class ERoundStage : uint8 { Manage, Draft, Fight, Report };

struct FCityFeat
{
	ECitySkill Skill=ECitySkill::None;
	int Targets=0, Value=0;
};

// Slots are relative to their own side. Never keep an index into the compacting Units array.
struct FOpeningOrder
{
	enum class EResult : uint8 { Pending, Hit, Intercepted, Flanked, Betrayed, TargetLost, SourceLost };
	int Source=INDEX_NONE, Target=INDEX_NONE;
	EResult Result=EResult::Pending;
	float ResolvedAt=0;
	FVector2D Impact=FVector2D::ZeroVector;
	int Hits=0, Damage=0;
	int HomeClashCity=INDEX_NONE; // Direct damage between regulars from the very same town.
	bool Active() const { return Source!=INDEX_NONE && Result==EResult::Pending; }
	bool Commands(const FFrontUnit& U) const { return Active() && U.Friendly() && U.Slot==Source; }
};

struct FBattlefront
{
	static constexpr float Length=1384.f;
	static constexpr int Slots=8;
	static constexpr float HalfDepth=300;
	static constexpr double TickSeconds=.05;
	static constexpr float HookTime=1.45f;
	static constexpr double HookGap=82.;
	static constexpr double RockClearance=88., FriendlySpacing=108.;
	static FVector2D Boulder(int Side) { return {Length*.5+Side*222.,Side*212.}; }
	double Position=50.;
	static constexpr float ManagementSeconds=60.f;
	ERoundStage Stage=ERoundStage::Manage;
	TArray<FFrontUnit> Units;
	TArray<FFrontStrike> Strikes;
	TArray<FCityTactic> Tactics;
	FMonsterBattle Monsters;
	struct FHeroBolt { int From, Target, Power; };
	TArray<FHeroBolt> HeroBolts;
	Lineage::FBattle Lineages;
	FCityFeat FriendlyFeat, EnemyFeat;
	FString MonsterHighlight;
	FString BattleHighlight(bool PreferEnemy) const;
	TArray<FCityTactic> PlanTactics() const;
	int UnitAtSlot(bool Allied,int Slot) const;
	int AlliedLosses=0, EnemyLosses=0;
	int Levy[WorldCityCount]{}, Ranks[WorldCityCount]{}, Fallen[WorldCityCount]{};
	int EnemyTotal=0, Breakers=0;
	ECompany SlotCompany[Slots]{};
	// Kept after a unit dies, for its original portrait and infirmary return.
	int SlotSchool[Slots]={-1,-1,-1,-1,-1,-1,-1,-1};
	int SlotOrigin[Slots]{}, SlotSize[Slots]{}, SlotTier[Slots]{};
	static FVector2D Formation(int Slot,int Total,bool Friendly,bool Ranged);
	bool RealmBattle=false;
	bool HasOpeningChoice() const;
	bool ToggleOpening(int SourceSlot,int TargetSlot);
	const FOpeningOrder& OpeningOrder() const { return Opening; }
	int OpeningTarget(const FFrontUnit& U,int TargetSlot) const;
	int ArcTarget(int Target) const;
	int HookTarget(const FFrontUnit& Holder) const;
	// Present formation only. Positive pulls the opponent in, negative moves the holder.
	static int HookDirection(const FFrontUnit& Holder,const FFrontUnit& Other);
	int TargetFor(const FFrontUnit& U) const;
	void PrepareRanks();
	int Used() const;
	bool Divide(TConstArrayView<FCity> Cities,int Index,int Change);
	float FightSeconds=0;
	static int Threat(int Round) { return 10+5*(Round-1); }
	void Prepare(TConstArrayView<FCity> Cities,int Round);
	bool Adjust(TConstArrayView<FCity> Cities,int City,int Change);
	bool Deploy(FCityState& City);
	void Spawn(TConstArrayView<FCity> Cities);
	void SpawnEnemies(int Reserved=0);
	EPhase Step(float Seconds,float TimeLimit=0);
private:
	double Pending=0;
	FOpeningOrder Opening;
	int GuardedTarget(const FFrontUnit& U,int Target) const;
	void ResolveOpening(const FFrontUnit& Victim,bool Forced,int Hits,int Damage);
	void OpeningLoss(const FFrontUnit& Dead);
	void RecordMonster(const TCHAR* Caption,int Value,int Score);
	void BeginMonsters();
	void ResolveHeroBolts(TArrayView<FFrontIntent> Orders);
	friend struct FLineageOrders;
	void ResolveLineages(TArrayView<FFrontIntent> Orders);
	int MonsterPower(FFrontUnit& U,const FFrontUnit& Target,int Power);
	void MonsterGuard(TArrayView<FFrontIntent> Orders,int Target,const FFrontUnit& Source,int& Damage,bool Contact);
	void MonsterOrders(TArrayView<FFrontIntent> Orders,float Delta);
	void MonsterBoon(TArrayView<FFrontIntent> Orders);
	void ForestOrders(TArrayView<FFrontIntent> Orders);
	void ForestBoon(TArrayView<FFrontIntent> Orders);
	void RecordFeat(bool Allied,ECitySkill Skill,int Targets,int Value);
	void ReturnAshes(float Delta);
	void TacticOrders(TArrayView<FFrontIntent> Orders,float Delta);
	void TacticStrike(const FFrontUnit& Attacker,const FFrontUnit& Victim,int Power,FFrontIntent& Order);
	void TacticLoss(const FFrontUnit& FallenUnit);
	void QueueDamage(TArrayView<FFrontIntent> Orders,const FFrontUnit& Attacker,int Target,int Power,ECitySkill Skill);
	EPhase Tick();
};

class ENTIREWORLD_API FMatch
{
	friend class FCampaignEngine;
	friend class FSession;
	friend class FCommand;
	friend class FCityState;
	friend class FBattleState;
	friend class FHeroState;
	friend class FTerritoryState;
	friend class FInvasionState;
	FMatch() = default;
	bool Start(UEWRunStateSubsystem* Owner, const TArray<FVector2D>& Places,
		const TArray<FVector2D>& Sites, int32 Seed, ERules Rules, ELevelSource Source);
	void Step(float Seconds);
	bool NextRoundStage();
	void FightRound(float Seconds);
	bool SpendGold(int32 Amount,int32 School=-1);
	bool Spend(EOrder Action,int32 School=-1);
public:
	const FExploration& Map() const { return Exploration.Map(); }
	bool Visible(const FColumn& Group) const;
	const TArray<FCity>& Towns() const { return City.Towns(); }
	const TArray<FImpact>& Hits() const { return Battle.Hits(); }
	int32 StrikeDamage(const FColumn& Group) const;
	int32 CounterDamage(int32 Town) const;
	const TArray<FColumn>& Marches() const { return Army.Marches(); }
	const TArray<FSite>& Camps() const { return Exploration.Camps(); }
	const TArray<FIntPoint>& Links() const { return Land.Links(); }
	const TArray<FIntPoint>& BuiltRoads() const { return Land.BuiltRoads(); }
	static constexpr double Reach = 10600;
	// Legacy road battles use the original marching timetable on the expanded globe.
	static constexpr double RoadScale = Reach/5300.;
	double FieldScale() const { return Legions() ? 1. : RoadScale; }
	static constexpr double HeroOffset = 720;
	const FHero& Leader() const { return Champion.Leader(); }
	const FHero* Deputy() const { return Champion.Deputy(); }
	const FEncounter& Encounter() const { return Battle.Encounter(); }
	int32 SeedValue() const { return LevelSeed; }
	bool Generated() const { return Procedural; }
	bool Legions() const { return Mode!=ERules::Roads; }
	bool FrontEnabled() const { return Mode==ERules::Battlefront; }
	const FBattlefront& Front() const { return Battlefront; }
	bool Managing() const { return !FrontEnabled() || Front().Stage==ERoundStage::Manage; }
	EPhase Phase() const { return State; }
	int32 Chosen() const { return Selected; }
	int32 Speed() const { return Rate; }
	int32 Owned() const;
	int32 Stock(int32 Kind = -1) const;
	int32 Wave() const;
	int32 Target() const;
	bool HasWatch() const { return Invasion.HasWatch(); }
	int32 Disrupted() const { return Invasion.Disrupted(); }
	TOptional<FRaid> MainReport() const { return Invasion.MainReport(*this); }
	int32 Assembly(int32 Index) const { return Invasion.Assembly(Index); }
	static FString UnitName(ERaidKind Kind);
	int32 Incoming() const;
	float UntilWave() const;
	float Time() const { return Elapsed; }
	int32 Price(EOrder Action) const;
	float RecruitsPerSecond(int32 Town) const;
	int32 Income() const;
	int32 Defense(int32 Town) const;
	bool Adjacent(int32 A, int32 B) const;
	bool CanRoute(int32 From,int32 To) const;
	bool Region(int32 Side) const;
	int32 Schools() const;
	FVector2D Location(const FColumn& Group) const;
	const FString& Notice() const { return Message; }
	int32 Revision() const { return Event; }
	bool Error() const { return bError; }
	static FString SchoolName(int32 I);
	static FString ResourceName(int32 I);
	static EEWResourceType Currency(int32 I);
	static constexpr int32 CaptureGold = 35;
	static constexpr int32 MaxPop = FCity::Tiers;
	static constexpr int32 MaxWall = 3;
	static constexpr int32 MaxRetinue = 12;
private:
	TWeakObjectPtr<UEWRunStateSubsystem> Run;
	FCityState City;
	FArmyState Army;
	FBattleState Battle;
	FHeroState Champion;
	ERules Mode=ERules::Legions;
	FBattlefront Battlefront;
	int32 LevelSeed=0;
	bool Procedural=false;
	FTerritoryState Land;
	FExplorationState Exploration;
	FInvasionState Invasion;
	FRandomStream Random;
	EPhase State = EPhase::Ready;
	int32 Selected = 0, Rate = 1, Event = 0;
	float Elapsed = 0, IncomeTime = 0;
	FString Message;
	bool bError = false;
	bool Tell(FString Text, bool Failed = false);
};

class ENTIREWORLD_API FSession
{
	struct FBindings;
	FMatch Match;
	TSharedPtr<FBindings> Bindings;
public:
	FSession() = default;
	FSession(const FSession&) = delete;
	FSession& operator=(const FSession&) = delete;
	bool Start(UEWRunStateSubsystem* Owner, const TArray<FVector2D>& Places,
		const TArray<FVector2D>& Sites, int32 Seed,
		std::function<void(const char*)> ObserveWrite = {}, ERules Rules=ERules::Legions, ELevelSource Source=ELevelSource::Authored);
	bool Restart(int32 Seed);
	bool Tactical(EOrder Action,int32 Index=-1,FVector2D Target=FVector2D::ZeroVector);
	core_architecture_Frontier::BattleInfo BattleReport() const;
	bool Exchange(FHeroCityPair Pair,int32 Count);
	bool Visit(FHeroCityPair Pair);
	bool Dispatch(int32 Target,int32 Troops);
	bool SetRepeat(int32 Target,int32 Troops);
	bool Submit(EOrder Action, int32 Index = -1, FVector2D Point = FVector2D::ZeroVector);
	void Advance(float Delta);
	const FMatch& View() const { return Match; }
	core_architecture_Frontier::CampaignState Status() const;
	core_architecture_Frontier::FrontSummary FrontStatus() const;
	core_architecture_Frontier::WaveInfo Forecast() const;
	core_architecture_Frontier::CitySummary Garrison() const;
	double HomeLongitude() const;
};
}
