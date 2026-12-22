#pragma once

#include "EW/Frontier/EWCampaign.h"

namespace EW::Frontier
{
// A family describes a unit line. A city index is a location on one map.
enum class ERealmRegion : uint8 { West, Crown, Atlas, World, Count };
enum class EProvince : uint8 { None, Peaks, Ocean, Foundry, Night, March, Crown, Count };

namespace Atlas
{
constexpr int First=FCity::Families; // the seven original world families have their own art
constexpr int Count=12;
constexpr int RelicBase=300;
constexpr int End=First+Count;
constexpr bool HasArt(int Family) { return Family>=First && Family<End; }
struct FOrigin
{
	const TCHAR* Name;
	const TCHAR* Role;
	int Tier, Soldiers, Groups, School;
	const TCHAR* Sanctuary;
	const TCHAR* Relic;
	const TCHAR* Spell;
	const TCHAR* Mastery;
};
struct FLine
{
	ECitySkill Skill;
	const TCHAR* Specialty;
	FUnitDefinition Grades[FCity::Tiers];
};
const FOrigin& Origin(int Family);
const FLine& Line(int Family);
const TCHAR* Specialty(ECitySkill Skill);
const TCHAR* RegionTitle(ERealmRegion Region);
struct FDomain
{
	const TCHAR* Name;
	const TCHAR* Gift;
	const TCHAR* Benefit;
	int Families[3];
};
const FDomain& Domain(EProvince Province);
struct FPlan
{
	EProvince Left=EProvince::None,Right=EProvince::None;
	int Size() const { return Left==EProvince::None ? 3 : 7; }
	EProvince RegionOf(int City) const;
	int OriginAt(int City) const;
};
FPlan Choose(ERealmRegion Region,int32 Seed);
}
}
