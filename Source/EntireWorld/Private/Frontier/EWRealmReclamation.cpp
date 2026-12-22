#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
void FRealm::Occupy(FDefense& Loss)
{
	const int City=Loss.Gate;
	auto& W=Works[City];
	auto& Army=W.Garrison;
	const auto Recruit=NativeStack(City,Cities[City].Population,1);
	const int Slot=Army.FindSlot(Recruit);
	if (Slot==INDEX_NONE) return;

	// A surviving invader takes the empty gate. Others can press one local
	// resident each, up to a single front rank including the surviving guard.
	int Invaders=Loss.Survivors(false);
	if (!Army.Total() && Invaders>0)
	{
		Army.Put(Slot,Recruit);
		--Invaders;
	}
	const int Vacancies=FUnitProfile::FrontRank-Army.Total();
	Loss.Conscripted=FMath::Max(0,FMath::Min3(Invaders,Vacancies,W.Available()));
	if (!Loss.Conscripted) return;
	W.Residents-=Loss.Conscripted;
	Army.Put(Slot,Recruit.WithCount(Loss.Conscripted));
}

FRealm::FSiegePlan FRealm::SiegePlan(int Hero,int City,bool AfterDispatch) const
{
	FSiegePlan Plan;
	if (!Cities.IsValidIndex(City) || Cities[City].Friendly) return Plan;
	Plan.Defenders=SiegeGuard(City,AfterDispatch);
	if (!Works[City].EverHeld || !HasHero(Hero)) return Plan;

	const int Escort=Leaders[Hero].Army.RegularsFrom(City);
	const int Local=Plan.Defenders.RegularsFrom(City);
	// Even with a full escort, at least one enemy must hold the gate.
	Plan.CanSave=FMath::Max(0,FMath::Min3(Local,FUnitProfile::FrontRank,Plan.Defenders.Total()-1));
	int Remaining=FMath::Min(Escort,Plan.CanSave);
	for (int Tier=FCity::Tiers;Tier>0 && Remaining>0;--Tier)
		for (int I=0;I<FRealmArmy::Size && Remaining>0;++I)
		{
			const auto& S=Plan.Defenders[I];
			if (!S.RegularFrom(City) || S.Tier!=Tier) continue;
			Plan.StoodDown[I]=Plan.Defenders.Take(I,FMath::Min(S.Count,Remaining));
			Remaining-=Plan.StoodDown[I].Count;
		}
	return Plan;
}
}
