#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
bool FRealm::Contested(int City) const
{
	if (Expedition && Destination==City) return true;
	for (const auto& H:Leaders) if (H.Assault==City) return true;
	return false;
}

bool FRealm::CanAssault(int Hero,int City) const
{
	return Phase==ERoundStage::Manage && HasHero(Hero) &&
		Cities.IsValidIndex(City) && !Cities[City].Friendly && Territory.Known(Cities[City].At) &&
		!Contested(City) && Leaders[Hero].Total()>0;
}

bool FRealm::StartAssault(int Hero,int City)
{
	if (!CanAssault(Hero,City)) return false;
	auto& H=Leaders[Hero];
	if (!Travel(Hero,Approach(City,H.At))) return false;
	H.Assault=City;
	if (!H.Remaining) BeginSiege(Hero);
	return true;
}

void FRealm::BeginSiege(int Hero)
{
	auto& H=Leaders[Hero];
	const int City=H.Assault;
	H.Assault=-1;
	if (!CanAssault(Hero,City) || !AtCity(City,H.At)) return;
	Transition={City,false,false,Hero};
}

void FRealm::DeploySiege(int Hero,int City)
{
	const auto& C=Cities[City];
	auto& L=Siege.Emplace();
	L.Gate=City;
	L.Leader=Hero;
	L.Name=C.Name+TEXT(" 공성전");
	L.Threat=C.Guard;
	auto& B=L.Battle;
	B.EnemyTotal=C.Guard;
	B.Stage=Phase=ERoundStage::Fight;
	NoticeTime=0;

	DeployParty(L);
	int Enemies=0;
	for (int Count:Works[City].Garrison) if (Count) ++Enemies;
	int Rank=0;
	for (int Tier=1;Tier<=FCity::Tiers;++Tier)
	{
		const int Count=Works[City].Garrison[Tier-1];
		if (!Count) continue;
		const auto Stats=C.Profile(Tier,Tier>=3 ? C.School : -1,1);
		const auto P=FBattlefront::Formation(Rank,Enemies,false,Stats.Range>150);
		B.Units.Add({INDEX_NONE,Tier,Rank++,ERaidKind::Infantry,Stats,float(P.X),Count*Stats.Health,float(P.Y),Count});
		B.Units.Last().EnemyFamily=City;
	}
	ApplyCommander(L);
}

void FRealm::DeployParty(FDefense& Encounter)
{
	const auto& H=Leaders[Encounter.Leader];
	auto& B=Encounter.Battle;
	// Formation positions are dense. Casualties always return to the original slot.
	static_assert(FCommander::Slots==FBattlefront::Slots);
	int Allies=0;
	for (const auto& Stack:H.Army) if (Stack.Count) ++Allies;
	int Rank=0;
	for (int Slot=0;Slot<FCommander::Slots;++Slot)
	{
		const auto& Stack=H.Army[Slot];
		if (!Stack.Count) continue;
		const auto& Origin=Cities[Stack.City];
		const auto Stats=Origin.Profile(Stack.Tier,Stack.Tier>=3 ? Origin.School : -1,1);
		const auto P=FBattlefront::Formation(Rank++,Allies,true,Stats.Range>150);
		B.Levy[Stack.City]+=Stack.Count;
		++B.Ranks[Stack.City];
		B.SlotOrigin[Slot]=Stack.City;
		B.SlotTier[Slot]=Stack.Tier;
		B.SlotSize[Slot]=Stack.Count;
		B.Units.Add({Stack.City,Stack.Tier,Slot,ERaidKind::Unknown,Stats,float(P.X),Stack.Count*Stats.Health,float(P.Y),Stack.Count});
	}
}

void FRealm::ResolveSiege()
{
	auto& L=Siege.GetValue();
	auto& H=Leaders[L.Leader];
	auto& C=Cities[L.Gate];
	for (auto& Stack:H.Army) Stack={};
	ChangeGuard(L.Gate,-C.Guard);
	for (const auto& U:L.Battle.Units)
	{
		if (U.Friendly()) H.Army[U.Slot]={U.Origin,U.Tier,U.Count()};
		else ChangeGuard(L.Gate,U.Count(),U.Tier);
	}
	L.Held=H.Total()>0 && C.Guard==0;
	if (L.Held)
	{
		Liberate(L.Gate);
		H.Gain(2);
	}
	Phase=ERoundStage::Report;
}

void FRealm::ResumeSiege()
{
	if (!Siege || Phase!=ERoundStage::Report || Transition.Active()) return;
	Transition={Siege->Gate,true,!Siege->Held,Siege->Leader};
}
}
