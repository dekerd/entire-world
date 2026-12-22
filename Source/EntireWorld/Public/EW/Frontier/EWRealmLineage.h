#pragma once

#include "CoreMinimal.h"

namespace EW::Frontier::Lineage
{
// School is the saved campaign index. UI order is independent of this index.
constexpr int Schools=4, FirstTier=3, LastTier=5, Steps=LastTier-FirstTier+1;
constexpr int Forms=FirstTier-1+Schools*Steps;
constexpr int DisplayOrder[Schools]={0,1,3,2};
constexpr bool Valid(int School) { return School>=0 && School<Schools; }
constexpr int Bound(int Tier,int School) { return Tier>=FirstTier && Tier<=LastTier && Valid(School) ? School : INDEX_NONE; }

enum class ETrigger : uint8
{
	Strike, Again, Pair, Cluster, Lone, Far, Near, Wound,
	Rescue, Hit, Loss, Cull, Kill, Edge, Charge, Heavy,
	Shift, Bell, Aim, CloseShot, Alone, Trap, Count
};
enum class EAction : uint8
{
	Pulse, Burst, Arc, Pierce, Mine, Mirror, Volley, Seeker,
	Mark, Snipe, Sweep, Ward, Wall, Mercy, Chorus, Pledge,
	Salute, Dome, Refuge, Mend, Shove, Draw, Collapse, Blink,
	Rewind, Retreat, Delay, Hush, Snare, Reset, Refire, Rift,
	Venom, Price, Reap, Curse, Feast, Grief, Thorn, Fire,
	Silk, Hunt, Torrent, Dust, Ebb, Count
};

struct FPath
{
	const TCHAR* Names[Steps];
	const TCHAR* Ability;
	const TCHAR* Ark;
	const TCHAR* Story;
	ETrigger When;
	EAction Actions[Steps];
};

const FPath* Path(int Family,int School);
int GuardianSchool(int Family);
const TCHAR* Question(int Family);
const TCHAR* Condition(ETrigger When);
const TCHAR* ActionName(EAction Action);
const TCHAR* Description(EAction Action);
// One entry for the newly unlocked effect. Effect() also includes earlier tiers.
FString Step(int Family,int Tier,int School);
FString Name(int Family,int Tier,int School);
FString Skill(int Family,int Tier,int School);
FString Effect(int Family,int Tier,int School);
FString Landmark(int Family,int School);

// A unit carries transient effects, while an activation belongs to a whole
// army. Splitting the same branch across slots does not duplicate it.
struct FUnitState
{
	FVector2D Start=FVector2D::ZeroVector;
	int Attacks=0, Shield=0, Blessing=0;
	bool Reflect=false, Marked=false, Cursed=false, Reload=false;
};
struct FEvent
{
	int Family, School, Tier, Slot;
	bool Allied;
	float Time;
};
struct FTimer
{
	EAction Kind;
	bool Allied;
	int Source, Target, Damage, Remaining;
	float Next;
	FVector2D Point;
};
struct FBond
{
	bool Allied;
	int First, Second;
	float Until;
};
struct FBattle
{
	TArray<FEvent> Events;
	TArray<FTimer> Timers;
	TArray<FBond> Bonds;
	int Pledges[2]={};
	bool Active=false;
	bool Fired(int Family,int School,bool Allied) const;
	const FEvent* Best(bool Allied) const;
};
}
