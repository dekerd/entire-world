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
	if (!AtCity(City,H.Goal())) return true;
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
	L.Threat=Guard(City);
	auto& B=L.Battle;
	B.EnemyTotal=L.Threat;
	B.Stage=Phase=ERoundStage::Draft;
	NoticeTime=0;

	DeployParty(L);
	const auto& Army=Works[City].Garrison;
	const int Enemies=Army.Groups();
	int Rank=0;
	for (int Slot=0;Slot<FRealmArmy::Size;++Slot)
	{
		const auto& U=Army[Slot];
		if (!U.Count) continue;
		const auto& Origin=Cities[U.City];
		const auto Stats=Origin.Profile(U.Tier,U.Tier>=3 ? Origin.School : -1,1);
		const auto P=FBattlefront::Formation(Rank++,Enemies,false,Stats.Range>150);
		B.Units.Add({INDEX_NONE,U.Tier,Slot,ERaidKind::Infantry,Stats,float(P.X),U.Count*Stats.Health,float(P.Y),U.Count});
		B.Units.Last().EnemyFamily=U.City;
	}
	ApplyCommander(L);
}

void FRealm::DeployParty(FDefense& Encounter)
{
	const auto& Army=Leaders[Encounter.Leader].Army;
	for (const auto& Stack:Army.Stacks)
	{
		if (!Stack.Count) continue;
		Encounter.Battle.Levy[Stack.City]+=Stack.Count;
		++Encounter.Battle.Ranks[Stack.City];
	}
	DeployFormation(Encounter,Army);
}

void FRealm::DeployFormation(FDefense& Encounter,const FRealmArmy& Formation) const
{
	auto& B=Encounter.Battle;
	const int Allies=Formation.Groups();
	int Rank=0;
	for (int Slot=0;Slot<FRealmArmy::Size;++Slot)
	{
		const auto& Stack=Formation[Slot];
		if (!Stack.Count) continue;
		const auto& Origin=Cities[Stack.City];
		const auto Stats=Origin.Profile(Stack.Tier,Stack.Tier>=3 ? Origin.School : -1,1);
		const auto P=FBattlefront::Formation(Rank++,Allies,true,Stats.Range>150);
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
	H.Army={};
	auto& Army=Works[L.Gate].Garrison;
	Army={};
	for (const auto& U:L.Battle.Units)
	{
		if (U.Friendly()) H.Army[U.Slot]={U.Origin,U.Tier,U.Count()};
		else Army.Put(U.Slot,{U.EnemyFamily,U.Tier,U.Count()});
	}
	if (L.Won)
	{
		Liberate(L.Gate);
		H.Gain(2);
	}
	Phase=ERoundStage::Report;
}

void FRealm::ResumeSiege()
{
	if (!Siege || Phase!=ERoundStage::Report || Transition.Active()) return;
	Transition={Siege->Gate,true,!Siege->Won,Siege->Leader};
}
}
