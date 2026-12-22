#pragma once

#include "EW/Frontier/EWRealmHeroes.h"

namespace EW::Frontier
{
enum class EDiscovery : uint8;
enum class EHeroTalent : uint8
{
	Column, Scout, Rider, Shields, Archery, Unity, Shelter, Breach, Triage, Drums, Scholar, Bounty, Count
};
enum class EKitSlot : uint8 { Helm, Weapon, Armor, Boots, Charm, Offhand, Count };
enum class EHeroGear : uint8
{
	Sunblade, Windbow, SpiritStaff, SiegeHammer, GateShield, WolfMantle, MercyPlate, TideScale,
	Crescent, Incense, Watch, Scope, Boots, Hook, Salve, Purse,
	RedHelm, OwlMask, BellHood, GearCrown, SteelSoles, SailorBoots, ShadowBoots, DarkMail,
	Discovery, Fang=Discovery+12, EchoBell, Count
};
enum class EHeroSource : uint8 { Level, Den, Temple, Keep, Belfry, Defense, Count };
enum class EHeroGift : uint8 { Talent, Spell, Gear, Supply };

struct FHeroCard
{
	EHeroGift Kind;
	int Index;
	bool operator==(const FHeroCard&) const =default;
	FString Title() const;
	FString Effect() const;
	FString Category() const;
	FString Hint() const;
	static FHeroCard Gear(EHeroGear Item) { return {EHeroGift::Gear,int(Item)}; }
	static EHeroGear Find(EDiscovery Kind);
	static EKitSlot Slot(EHeroGear Item);
	static const TCHAR* SlotName(EKitSlot Slot);
	static const TCHAR* Source(EHeroSource Cause);
	static EKitSlot Favored(EHeroSource Cause);
	static FString FindAt(EHeroGear Item);
};

struct FHeroClaim
{
	int Number;
	EHeroSource Cause;
	int Level;
	int Roll;
};

struct FHeroGrowth
{
	static constexpr int Choices=3, MaxRank=2;
	uint8 Ranks[int(EHeroTalent::Count)]={};
	uint32 Gear=0, Spells=0;
	// 0 = initial loadout from pickups, -1 = explicitly empty, otherwise item + 1.
	int8 Active[int(EKitSlot::Count)]={};
	EHeroId Prepared=EHeroId::Count;
	int NextNumber=0;
	int Draws[int(EHeroSource::Count)]={};
	TArray<FHeroClaim> Pending;
	int Rank(EHeroTalent Talent) const { return Ranks[int(Talent)]; }
	bool Knows(EHeroId Id) const { return Id<EHeroId::Count && (Spells & (1u<<int(Id))); }
	void Add(EHeroSource Cause,int Level);
	using FHand=TArray<FHeroCard,TInlineAllocator<Choices>>;
	FHand Deal(int32 WorldSeed,EHeroId Owner) const;
};
static_assert(int(EHeroGear::Discovery)==4*int(EKitSlot::Count));
static_assert(int(EHeroGear::Discovery)<=32 && FHeroProfile::Count<=32);
}
