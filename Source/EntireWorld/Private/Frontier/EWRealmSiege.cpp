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
	if (!Travel(Hero,Approach(City,H.At),City)) return false;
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
	auto& L=DayBattle.Emplace();
	L.Gate=City;
	L.Leader=Hero;
	L.Name=C.Name+(Works[City].EverHeld ? TEXT(" 탈환전") : TEXT(" 공성전"));
	const auto Plan=SiegePlan(Hero,City);
	L.StoodDown=Plan.StoodDown;
	auto& B=L.Battle;
	B.EnemyTotal=Plan.Defenders.Total();
	B.Stage=Phase=ERoundStage::Draft;
	NoticeTime=0;

	DeployParty(L);
	const auto& Army=Plan.Defenders;
	const int Enemies=Army.Groups();
	int Rank=0;
	for (int Slot=0;Slot<FRealmArmy::Size;++Slot)
	{
		const auto& U=Army[Slot];
		if (!U.Count) continue;
		const auto Stats=UnitStats(U.City,U.Tier,false,U.Company,U.School);
		const auto P=FBattlefront::Formation(Rank++,Enemies,false,Stats.Range>150);
		B.Units.Add({INDEX_NONE,U.Tier,Slot,ERaidKind::Infantry,Stats,float(P.X),U.Count*Stats.Health,float(P.Y),U.Count});
		B.Units.Last().EnemyFamily=U.City;
		B.Units.Last().Company=U.Company;
	}
	ApplyCommander(L);
}

FRealmArmy FRealm::NightFormation(int Hero,int* TownSlots) const
{
	if (TownSlots) FMemory::Memzero(TownSlots,sizeof(int)*FRealmArmy::Size);
	const auto& H=Leaders[Hero];
	auto Formation=H.Army;
	if (!TargetKnown() || H.Remaining || !AtCity(Defense.Gate,H.At)) return Formation;
	const auto& Garrison=Works[Defense.Gate].Garrison;
	int Slot=0;
	for (int Tier=FCity::Tiers;Tier>0;--Tier)
		for (int I=0;I<FRealmArmy::Size;++I)
		{
			const auto& U=Garrison[I];
			if (!U.Count || U.Tier!=Tier) continue;
			while (Slot<FRealmArmy::Size && Formation[Slot].Count) ++Slot;
			if (Slot==FRealmArmy::Size) return Formation;
			Formation[Slot]=U;
			if (TownSlots) TownSlots[Slot]=I+1;
		}
	// The settlers answer the call only on their home ground and only
	// after permanent soldiers have had first choice of deployment slots.
	while (Slot<FRealmArmy::Size && Formation[Slot].Count) ++Slot;
	if (Slot<FRealmArmy::Size && CanCallResident(Defense.Gate))
	{
		Formation[Slot]=NativeStack(Defense.Gate,1,1);
		if (TownSlots) TownSlots[Slot]=FDefense::ResidentRank;
	}
	return Formation;
}

void FRealm::DeployParty(FDefense& Encounter)
{
	const auto Army=(&Encounter==&Defense) ? NightFormation(Encounter.Leader,Encounter.TownSlots) : Leaders[Encounter.Leader].Army;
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
		auto Stats=UnitStats(Stack.City,Stack.Tier,true,Stack.Company,Stack.School);
		if (&Encounter==&Defense) Stats.Health+=Yield(Encounter.Gate).Protection;
		const auto P=FBattlefront::Formation(Rank++,Allies,true,Stats.Range>150);
		B.SlotOrigin[Slot]=Stack.City;
		B.SlotTier[Slot]=Stack.Tier;
		B.SlotCompany[Slot]=Stack.Company;
		B.SlotSchool[Slot]=Stats.School;
		B.SlotSize[Slot]=Stack.Count;
		B.Units.Add({Stack.City,Stack.Tier,Slot,ERaidKind::Unknown,Stats,float(P.X),Stack.Count*Stats.Health,float(P.Y),Stack.Count});
		B.Units.Last().Company=Stack.Company;
	}
}

void FRealm::ReturnCompany(FDefense& Fight)
{
	const auto& Order=Fight.Battle.OpeningOrder();
	Remember(ERealmWitness::Clash,Order.HomeClashCity,Order.Damage,Fight.Leader);
	PayBounty(Fight);
	FRealmArmy Party;
	const auto& B=Fight.Battle;
	for (const auto& U:B.Units)
		if (U.Friendly()) Party.Put(U.Slot,{U.Origin,U.Tier,U.Count(),U.Company,U.Stats.School});
	// Pool casualties by training town, so splitting one unit across slots
	// neither increases nor suppresses the number saved by its infirmary.
	int Lost[WorldCityCount]={};
	for (int I=0;Fight.Won && I<FRealmArmy::Size;++I)
	{
		if (!B.SlotSize[I]) continue;
		const int City=B.SlotOrigin[I];
		if (!Cities[City].Friendly) continue;
		const bool Infirmary=Works[City].Has(EDistrict::Infirmary),Recovery=UsesCraft(City,EGuild::Recovery);
		if (!Infirmary && !Recovery) continue;
		const int PerPatient=Infirmary ? (Recovery ? 3 : 4) : 6;
		Lost[City]+=B.SlotSize[I]-Party[I].Count;
		const int Returned=Lost[City]/PerPatient;
		Lost[City]%=PerPatient;
		if (!Returned) continue;
		Party.Put(I,{City,B.SlotTier[I],Returned,B.SlotCompany[I],B.SlotSchool[I]});
		Fight.Recovered+=Returned;
	}
	if (Fight.Won)
	{
		const auto& H=Leaders[Fight.Leader];
		int Missing=0;
		for (int I=0;I<FRealmArmy::Size;++I) Missing+=B.SlotSize[I]-Party[I].Count;
		int Rescue=int(H.Id==EHeroId::Rakan)+int(H.Wears(EHeroGear::MercyPlate))+
			(Missing/6)*H.Growth.Rank(EHeroTalent::Triage);
		for (int I=0;Rescue>0 && I<FRealmArmy::Size;++I)
		{
			const int Saved=FMath::Min(Rescue,B.SlotSize[I]-Party[I].Count);
			if (Saved<=0) continue;
			Party.Put(I,{B.SlotOrigin[I],B.SlotTier[I],Saved,B.SlotCompany[I],B.SlotSchool[I]});
			Fight.Recovered+=Saved;
			Rescue-=Saved;
		}
	}
	auto& Hero=Leaders[Fight.Leader].Army;
	for (int I=0;I<FRealmArmy::Size;++I)
	{
		const int Slot=Fight.TownSlots[I];
		if (Slot==FDefense::ResidentRank)
		{
			// The preview is read-only. Settle the actual loss after all healing.
			const int Fallen=B.SlotSize[I]-Party[I].Count;
			check(Fallen>=0 && Fallen<=1 && Works[Fight.Gate].Available()>=Fallen);
			Works[Fight.Gate].Residents-=Fallen;
		}
		else if (Slot>0) Works[Fight.Gate].Garrison[Slot-1]=Party[I];
		else Hero[I]=Party[I];
	}
}

void FRealm::ResolveDayBattle()
{
	auto& L=DayBattle.GetValue();
	ReturnCompany(L);
	Phase=ERoundStage::Report;
	if (L.Site>=0)
	{
		FinishEncounter(L);
		return;
	}
	auto& Army=Works[L.Gate].Garrison;
	Army=L.StoodDown;
	for (const auto& U:L.Battle.Units)
		if (!U.Friendly()) Army.Put(U.Slot,{U.EnemyFamily,U.Tier,U.Count(),U.Company,U.Stats.School});
	if (L.Won)
	{
		const bool First=!Works[L.Gate].EverHeld;
		if (!First)
		{
			Remember(ERealmWitness::Return,L.Gate,1,L.Leader);
			Remember(ERealmWitness::Rescue,L.Gate,L.StoodDown.Total(),L.Leader);
		}
		Liberate(L.Gate);
		auto& H=Leaders[L.Leader];
		H.Gain(2);
		if (First)
		{
			H.Growth.Add(EHeroSource::Keep,H.Level);
			const int Tier=Cities[L.Gate].Population;
			const auto VolunteersHere=NativeStack(L.Gate,Tier,Volunteers);
			const int Slot=H.Army.FindSlot(VolunteersHere);
			L.Joined=Slot==INDEX_NONE ? 0 : FMath::Clamp(H.Capacity()-H.Total(),0,Volunteers);
			L.Stationed=Volunteers-L.Joined;
			if (L.Joined) H.Army.Put(Slot,VolunteersHere.WithCount(L.Joined));
			if (L.Stationed) Army.Put(0,VolunteersHere.WithCount(L.Stationed));
		}
	}
}

void FRealm::ResumeDayBattle()
{
	if (Review.Current()) return;
	if (!DayBattle || Phase!=ERoundStage::Report || Transition.Active()) return;
	if (DayBattle->Won && DayBattle->Site>=0 && Sites[DayBattle->Site].Belfry()) ClaimBelfry(DayBattle.GetValue());
	if (DayBattle->Site>=0 && Sites[DayBattle->Site].ExpeditionSite())
	{
		auto& S=Sites[DayBattle->Site];
		if (DayBattle->Won && S.HasDepth()) ClaimWonder(DayBattle->Leader,DayBattle->Site);
		else if (!DayBattle->Won)
		{
			S.Chamber=1;
			S.Guardians=WonderGuard(S.Wonder,1);
			S.Guards=S.Guardians.Total();
		}
	}
	Transition={DayBattle->Gate,true,!DayBattle->Won,DayBattle->Leader};
	Transition.Site=DayBattle->Site;
}
}
