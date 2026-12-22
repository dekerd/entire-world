#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
// The site, not its current owner, determines which species lives here.
// Towns have independent weekly stocks even when both share the same species.
ECompany FRealmSite::Habitat() const
{
	switch (Kind)
	{
	case EEstate::Wheat: return ECompany::BriarBoar;
	case EEstate::GoldMine:
	case EEstate::Iron:
	case EEstate::Ruins: return ECompany::QuartzGolem;
	case EEstate::Mill:
	case EEstate::Academy: return ECompany::StormHawk;
	case EEstate::Pasture:
	case EEstate::Abbey:
	case EEstate::Shrine: return ECompany::MistStag;
	default: return ECompany::Regular;
	}
}

bool FRealmSite::Supplies(int Town,ECompany Unit) const
{
	if (FRealm::IsBeast(Unit)) return Town>=0 && City==Town && !Guards && Habitat()==Unit;
	return Camp() && Taken && Company==Unit;
}

// INDEX_NONE denotes an unlimited source. Exhausted sources still appear in the roster.
int FRealm::WeeklyStock(int City,ECompany Kind) const
{
	if (!Cities.IsValidIndex(City) || !Cities[City].Friendly) return 0;
	if (Kind==ECompany::Regular || Kind==Graduate(City)) return INDEX_NONE;
	int Total=0;
	for (const auto& Site:Sites)
		if (Site.Supplies(City,Kind)) Total+=Site.Recruits;
	return Total;
}
}
