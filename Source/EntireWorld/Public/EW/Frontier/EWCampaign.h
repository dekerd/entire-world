#pragma once

#include "CoreMinimal.h"
#include <functional>
#include "EW/Frontier/EWGlobe.h"
#include "EW/Run/EWRunDataTypes.h"

class UEWRunStateSubsystem;
namespace ga_Frontier { struct CampaignState; struct WaveInfo; struct CitySummary; }

namespace EW::Frontier
{
enum class EPhase : uint8 { Ready, Playing, Paused, Won, Lost };
enum class EOrder : uint8 { Pick, Target, Adjust, Dispatch, Hold, Resume, Grow, Wall, Train, School, Travel, Pace, Restart, Help, Close, InspectHero, InspectColumn, InspectEnemy, PrepareFrom, Repeat, StopRepeat, Manage, Watch };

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
struct FCity
{
	FVector2D At;
	FString Name, Unit, Trait;
	int32 Assault = 0, Armor = 0;
	float BasePeriod = 1.f, Speed = 480;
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
	int32 Retinue = 4, XP = 0, Gear = 0, Fighting = -1;
	float BattleTime = 0, Recovery = 0;
	int32 Duel = INDEX_NONE, Wounds = 0;
	float Swing = 0;
	bool Busy() const { return Fighting>=0 || Duel>=0 || Recovery>0; }
	int32 Level() const { return 1 + XP / 3; }
	int32 Power() const { return Level() + Gear * 2 + Retinue; }
};

class FExploration
{
public:
	static constexpr int Cell = 45, Width = FGlobe::Circumference/Cell, Height = 448;
	static_assert(FGlobe::Circumference%(4*Cell)==0);
	void Reveal(FVector2D Center,float Radius);
	bool Known(FVector2D Point) const;
	const TArray<uint8>& Clarity() const { return Cells; }
	uint32 Revision() const { return Version; }
private:
	TArray<uint8> Cells;
	TMap<int32,float> Sources;
	uint32 Version = 0;
};

class ENTIREWORLD_API FMatch
{
	friend class FCampaignEngine;
	friend class FSession;
	FMatch() = default;
	bool Start(UEWRunStateSubsystem* Owner, const TArray<FVector2D>& Places,
		const TArray<FVector2D>& Sites, int32 Seed);
	void Advance(float Seconds);
	bool Dispatch(int32 Index,int32 Troops);
	FExploration Territory;
	void Explore();
public:
	const FExploration& Map() const { return Territory; }
	bool Visible(const FColumn& Group) const;
	const TArray<FCity>& Towns() const { return Cities; }
	const TArray<FImpact>& Hits() const { return Impacts; }
	int32 StrikeDamage(const FColumn& Group) const;
	int32 CounterDamage(int32 Town) const;
	const TArray<FColumn>& Marches() const { return Columns; }
	const TArray<FSite>& Camps() const { return Spots; }
	const TArray<FIntPoint>& Links() const { return Fronts; }
	const TArray<FIntPoint>& BuiltRoads() const { return Roads; }
	static constexpr double Reach = 5300;
	static constexpr double HeroOffset = 720;
	const FHero& Leader() const { return Hero; }
	EPhase Phase() const { return State; }
	int32 Chosen() const { return Selected; }
	int32 Speed() const { return Rate; }
	int32 Owned() const;
	int32 Stock(int32 Kind = -1) const;
	int32 Wave() const;
	int32 Target() const;
	bool HasWatch() const { return bWatch; }
	int32 Disrupted() const { return WaveLoss; }
	TOptional<FRaid> MainReport() const;
	int32 Assembly(int32 City) const;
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
	static constexpr int32 MaxPop = 5;
	static constexpr int32 MaxWall = 3;
	static constexpr int32 MaxRetinue = 12;
private:
	TWeakObjectPtr<UEWRunStateSubsystem> Run;
	TArray<FCity> Cities;
	TArray<FColumn> Columns;
	TArray<FImpact> Impacts;
	TArray<FIntPoint> Fronts, Roads;
	TArray<int32> Components;
	TArray<double> Unrolled;
	void Discover(int32 City);
	TArray<FSite> Spots;
	FHero Hero;
	FRandomStream Random;
	EPhase State = EPhase::Ready;
	int32 Selected = 0, Rate = 1, NextId = 1, Event = 0;
	float Elapsed = 0, IncomeTime = 0;
	FString Message;
	bool bError = false;
	bool Tell(FString Text, bool Failed = false);
	bool Buy(EOrder Action, int32 School);
	void Launch(int32 From, int32 To, int32 Count, bool Friendly);
	void Capture(FColumn& Group);
	void ResolveRoads(float Seconds);
	void StepHero(float Seconds);
	struct FEnemyLine
	{
		int32 From, To;
		static constexpr float Period = 3.6f;
		float Delay = Period, Interval = Period;
		int32 Remaining = 0, WaveNumber = 0;
		ERaidKind Kind = ERaidKind::Infantry;
	};
	TArray<FEnemyLine> EnemyLines;
	void Reinforce(float Seconds);
	TArray<FRaid> Raids;
	TSet<int32> Scouted;
	int32 WaveLoss = 0;
	bool bWatch = false, bFrontsChanged = true;
	bool SetRepeat(int32 To,int32 Count);
	bool ClearRepeat();
	void Send(int32 From,int32 To,int32 Count);
	void SendReady(int32 From);
	void Recruit(int32 From);
	void PlanWave();
	void RebuildWave();
	void ScoutWave();
	void OnConquest(int32 City);
	void Invade();
	void Step(float Seconds);
	void Fall();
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
		std::function<void(const char*)> ObserveWrite = {});
	bool Restart(int32 Seed);
	bool Dispatch(int32 Target,int32 Troops);
	bool SetRepeat(int32 Target,int32 Troops);
	bool Submit(EOrder Action, int32 Index = -1, FVector2D Point = FVector2D::ZeroVector);
	void Advance(float Delta);
	const FMatch& View() const { return Match; }
	ga_Frontier::CampaignState Status() const;
	ga_Frontier::WaveInfo Forecast() const;
	ga_Frontier::CitySummary Garrison() const;
	double HomeLongitude() const;
};
}
