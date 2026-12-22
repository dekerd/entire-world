#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
// A neutral shrine can field a high-tier sentinel before its home has chosen
// a school. That sentinel keeps the shrine's path even after an occupation.
FRealmStack FRealm::NativeStack(int City,int Tier,int Count,ECompany Kind) const
{
	if (!Cities.IsValidIndex(City) || Tier<1 || Tier>FCity::Tiers || Count<=0) return {};
	const auto& C=Cities[City];
	const int Chosen=Lineage::Valid(C.School) ? C.School : Lineage::GuardianSchool(C.Family);
	return {City,Tier,Count,Kind,Kind==ECompany::Regular ? Lineage::Bound(Tier,Chosen) : INDEX_NONE};
}

// An inherited academy already chose its school before the player arrived.
// The first liberation gives one opportunity to redirect future training.
// Existing regiments, shrine guardians, guilds and relic offerings are untouched.
bool FRealm::CanAdopt(int City,int School) const
{
	if (Title || Transition.Active() || Phase!=ERoundStage::Manage || !Cities.IsValidIndex(City) ||
		!Cities[City].Friendly || Contested(City) || !Lineage::Valid(School) || Cities[City].School==School) return false;
	const auto& W=Works[City];
	return W.InheritedSchool && W.Has(4) && !W.Has(8) && W.Building!=4 && W.Building!=6 && W.Building!=8;
}

bool FRealm::Adopt(int City,int School)
{
	if (!CanAdopt(City,School)) return false;
	Cities[City].School=School;
	Works[City].InheritedSchool=false;
	Started=true;
	return true;
}

bool FRealm::TierOpen(int City,int Tier) const
{
	if (!Cities.IsValidIndex(City) || Tier<1 || Tier>FCity::Tiers || Cities[City].Population<Tier) return false;
	const auto& W=Works[City];
	if (Tier>=3 && (!Lineage::Valid(Cities[City].School) || !W.Has(3) || !W.Has(4))) return false;
	if (Tier>=4 && (!W.Has(5) || !W.Has(6))) return false;
	return Tier<5 || (W.Offered && W.Has(7) && W.Has(8));
}

FRealmStack FRealm::NextTier(const FRealmStack& Unit,bool AtAnvil) const
{
	if (Unit.Count<=0 || Unit.Company!=ECompany::Regular || !Cities.IsValidIndex(Unit.City) ||
		Unit.Tier<1 || Unit.Tier>=FCity::Tiers) return {};
	// The anvil can teach a native its second form unaided. It cannot choose
	// a school, transfer an oath or manufacture a legendary relic.
	if (AtAnvil && Unit.Tier==1) return NativeStack(Unit.City,2,Unit.Count);
	if (!Cities[Unit.City].Friendly || !TierOpen(Unit.City,Unit.Tier+1)) return {};
	const auto Next=NativeStack(Unit.City,Unit.Tier+1,Unit.Count);
	if (Unit.Tier>=Lineage::FirstTier && Next.School!=Unit.School) return {};
	return Next;
}

int FRealm::PromotionCost(int City,int Slot) const
{
	if (!Cities.IsValidIndex(City) || !FRealmArmy::Valid(Slot) ||
		!Cities[City].Friendly || Title || Transition.Active() || Phase!=ERoundStage::Manage ||
		Works[City].Building>=0 || Contested(City)) return 0;
	const auto& Unit=Works[City].Garrison[Slot];
	if (Unit.City!=City) return 0;
	const auto Next=NextTier(Unit);
	return Next.Tier*Next.Count;
}

bool FRealm::Promote(int City,int Slot,const FRealmStack& Expected)
{
	const int Cost=PromotionCost(City,Slot);
	if (Cost<=0 || Wealth<Cost) return false;
	auto& Unit=Works[City].Garrison[Slot];
	if (Unit!=Expected) return false;
	Unit=NextTier(Unit);
	Wealth-=Cost;
	FlashSlot(City,Slot);
	Started=true;
	return true;
}
}
