#pragma once

#include "EW/Frontier/EWCampaign.h"

namespace EW::Frontier::HUD
{
// One game-thread draw. Borrow immutable entities and fog only until DrawHUD returns.
struct FFrontBar
{
	ERoundStage Stage;
	float Position, Time, Next;
	int Wave, Speed;
	bool Paused;
};
FFrontBar ReadFrontBar(const FSession& Session);

struct FFrontView
{
	struct FSource { FString City, Unit; int Family, Tier, Index, Guard, Levy, Ranks, Fallen, Attack; };
	ERoundStage Stage;
	int HostileCities, AlliedLosses, Threat, Slots;
	bool Watch;
	int Available=0, Selected=0;
	TArray<FSource,TInlineAllocator<FCity::Families>> Sources{};
};
FFrontView ReadFront(const FMatch& Game);

struct FFieldView
{
	struct FSlot { int Art=0, Initial=0, Current=0; };
	TConstArrayView<FFrontUnit> Units;
	TConstArrayView<FFrontStrike> Strikes;
	int Allies=0, Enemies=0;
	FSlot Roster[FBattlefront::Slots]{};
	bool DayBattle=false;
	ECompany Wildlife=ECompany::Regular;
};
FFieldView ReadField(const FMatch& Game);
FFieldView ReadField(const FBattlefront& Front,TConstArrayView<FCity> Cities);

struct FResourceBar
{
	int Gold, Income, Occupied, Total, Speed;
	float Time;
	EPhase Phase;
	int Tokens[4];
	FString Names[4];
	bool Waiting=false;
};

struct FWaveForecast
{
	struct FIncursion { FVector2D At, Target; int Troops; };
	int Number;
	bool Watch;
	TArray<FIncursion,TInlineAllocator<8>> Active{};
};

struct FWorldMap
{
	struct FTown { int Id; FVector2D At; bool Friendly, Besieged; int Health, Maximum; FString Recruit; };
	struct FCamp { int Id; const FSite* Site; };
	struct FMarch { FVector2D At; const FColumn* Group; };
	struct FLink { FVector2D From, To; bool Built, Contested; };
	TArray<FTown,TInlineAllocator<7>> Towns;
	TArray<FCamp,TInlineAllocator<16>> Camps;
	TArray<FMarch,TInlineAllocator<32>> Marches;
	TArray<FLink,TInlineAllocator<8>> Links;
	TOptional<FLink> SelectedRoute;
	const FExploration& Fog;
	const FHero& Hero;
	const FHero* Deputy;
	TConstArrayView<FImpact> Impacts;
	int Selected;
	FWorldMap(const FExploration& Area,const FHero& First,const FHero& Second)
		: Fog(Area), Hero(First), Deputy(&Second), Selected(-1) {}
	FWorldMap(const FMatch& Match, int ColumnId, bool ShowOtherHeroes);
};

struct FMinimap
{
	const FWorldMap& Markers;
	const FWaveForecast& Wave;
	double HomeX;
	EPhase Phase;
};

struct FUnitTarget;
struct FUnitDetails
{
	FString Name, Role, Source, Status;
	FUnitProfile Stats{}, Next{};
	struct FGrade { FString Name; FUnitProfile Stats; int Portrait, Weight; };
	TArray<FGrade,TInlineAllocator<FCity::Tiers>> Grades;
	int32 Portrait=0, Count=0, Health=0, Tier=0, Rank=0, Leadership=0;
	int32 Gold=0, Cost=0, Origin=INDEX_NONE;
	bool Ally=false, CanBuy=false;
};
TOptional<FUnitDetails> ReadUnit(const FSession& Session,const FUnitTarget& Target);

struct FHeroPanel
{
	const FHero& Hero;
	int Known, Cleared, Capacity, TrainCount, TrainCost;
	bool CanTrain;
	TArray<FString> Units{};
	TArray<int32> Ranks{};
};

struct FBattlePanel
{
	const FEncounter& Arena;
	int32 Mana, Alive, Hostile;
	TArray<int32,TInlineAllocator<16>> Portraits;
};

struct FArmyPanel
{
	const FColumn& Group;
	int Damage, Picture, ReturnCity;
	bool SourceKnown;
	FString Unit, School, Origin, Destination, ReturnName;
	// No enemy statistics are available while the destination is in fog.
	const FCity* Target;
	bool Legion;
};

struct FCityPanel
{
	const FCity& Town;
	int Id, Moving, Halted;
	float Period, Remaining;
	bool Legion;
};

struct FDeployment
{
	struct FDirection { int Id; FString Label; bool Known, Friendly; };
	TArray<FDirection,TInlineAllocator<6>> Routes;
	TOptional<FRepeatOrder> Repeat;
	int Source, Guard;
	const FDirection* Find(int City) const;
};

struct FHeroCity
{
	const FCity& Town;
	int Source;
	const FHero& Hero;
	bool Nearby, Space=false;
	int Limit=0, Available=0, Weight=1;
};

struct FSiegePanel
{
	struct FStack
	{
		FString Name, Role;
		int Portrait, Tier, Count, Index;
		FUnitProfile Stats;
	};
	const FCity& Town;
	const FHero& Hero;
	TArray<FStack,TInlineAllocator<FFormation::Slots>> Attackers{}, Defenders{};
	bool Paused=false;
};

struct FManagement
{
	const FCity& Town;
	int Counter, Gold, PopulationLimit, WallLimit, GrowCost, WallCost, WatchCost, SchoolCost;
	bool HasWatch, Legion, Front;
	struct FDoctrine { FString Name, Resource; bool Enabled; };
	FDoctrine Schools[4];
};

struct FEnemyCityPanel
{
	struct FOrigin { int Id; FString Name; int Guard; };
	int Counter, Assembly, CaptureGold;
	bool Front;
	bool Legion;
	TArray<FOrigin,TInlineAllocator<6>> Origins;
};

struct FOverlay
{
	EPhase Phase;
	float Time;
	int Owned, Wave, Revision;
	FString Notice;
	bool Error, Legion;
	int32 Seed;
	bool Generated, Front;
};

FString RouteLabel(const FMatch& M,int32 From,int32 To);
FResourceBar ReadResources(const FSession& Session);
FWaveForecast ReadForecast(const FSession& Session);
FBattlePanel ReadBattle(const FSession& Session);
FHeroPanel ReadHero(const FMatch& M);
FArmyPanel ReadArmy(const FMatch& M,const FColumn& G);
FCityPanel ReadCity(const FSession& Session);
FHeroCity ReadInteraction(const FMatch& M,FHeroCityPair Pair);
FSiegePanel ReadSiege(const FMatch& M,FHeroCityPair Pair);
FDeployment ReadDeployment(const FMatch& M);
FManagement ReadManagement(const FMatch& M);
FEnemyCityPanel ReadEnemy(const FMatch& M,int City);
}
