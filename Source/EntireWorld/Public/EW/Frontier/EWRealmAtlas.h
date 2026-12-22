#pragma once

#include "EW/Frontier/EWCampaign.h"

namespace EW::Frontier
{
// A family describes a unit line. A city index is a location on one map.

namespace Atlas
{
constexpr int First=FCity::Families; // the seven original world families have their own art
constexpr int Count=12;
constexpr int RelicBase=300;
constexpr int End=First+Count;
static_assert(End==WorldCityCount);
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
struct FDomain
{
	const TCHAR* Name;
	const TCHAR* Gift;
	const TCHAR* Benefit;
	int Families[KeepsPerProvince];
};
const FDomain& Domain(EProvince Province);
struct FPlan
{
	// The same plan owns names, roads and province membership. A city id
	// denotes a slot. Its family survives changes in the order of provinces.
	TArray<int> Origins;
	TArray<FVector2D> Places;
	TArray<FVector2D> Landmarks;
	TArray<FIntPoint> Routes;
	int Size() const { return Origins.Num(); }
	EProvince RegionOf(int City) const;
	int OriginAt(int City) const { return Origins[City]; }
	int Slot(EProvince Province,int Depth) const { return Origins.IndexOfByKey(Domain(Province).Families[Depth]); }
};
FPlan Generate(TConstArrayView<FCity> Towns,TConstArrayView<FSite> Camps,int32 Seed);
}
}
