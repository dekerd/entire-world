#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
FString FRealm::RelicName(int City) const
{
	return Cities.IsValidIndex(City) ? Atlas::Origin(Cities[City].Family).Relic : TEXT("성물");
}

int FRealm::RelicIcon(int City) const
{
	const int Family=Cities[City].Family;
	return Family<3 ? TreasureIcon+8+Family : Atlas::RelicBase+Family-3;
}

const FRealmSite* FRealm::ShrineFor(int City) const
{
	if (!Cities.IsValidIndex(City)) return nullptr;
	return Sites.FindByPredicate([City](const auto& S){return S.RelicCity==City;});
}

void FRealm::BuildShrines(int32 Seed)
{
	// The starting chalice stays at the original star sanctuary.
	Sites[2].RelicCity=0;
	FRandomStream R(Seed ^ 0x136a25);
	for (int City=1;City<Cities.Num();++City)
	{
		const auto Point=FindSite(R,City,false);
		auto& S=Sites.AddDefaulted_GetRef();
		const int Family=Cities[City].Family;
		S.Name=Atlas::Origin(Family).Sanctuary;
		S.At=Point;
		S.RelicCity=City;
		S.Benefit=RelicName(City);
		if (Family>=3)
		{
			// A shrine previews the native guard with a second creature from its own province.
			const auto Province=Provinces.RegionOf(City);
			const auto& Domain=Atlas::Domain(Province);
			const int Partner=Domain.Families[0]==Family ? Domain.Families[1] : Domain.Families[0];
			const int Ally=Cities.IndexOfByPredicate([Partner](const FCity& C){ return C.Family==Partner; });
			check(Ally!=INDEX_NONE);
			S.Guardians.Put(0,NativeStack(City,4,4));
			S.Guardians.Put(1,NativeStack(Ally,3,5));
			S.Guardians.Put(2,{City,3,4,Domain.Families[2]==Family ? ECompany::Warden : ECompany::Ranger});
		}
		else if (Family==1)
		{
			S.Guardians.Put(0,{City,3,5,ECompany::Warden});
			S.Guardians.Put(1,NativeStack(City,3,4));
			S.Guardians.Put(2,{City,3,4,ECompany::Ranger});
		}
		else
		{
			S.Guardians.Put(0,NativeStack(City,3,6));
			S.Guardians.Put(1,{City,3,4,ECompany::Alchemist});
			S.Guardians.Put(2,{City,2,6,ECompany::Shade});
		}
		S.Guards=S.Guardians.Total();
	}
}

void FRealm::DeployGuardians(FBattlefront& Battle,const FRealmSite& Site) const
{
	int Order=0;
	for (int Slot=0;Slot<FRealmArmy::Size;++Slot)
	{
		const auto& U=Site.Guardians[Slot];
		if (!U.Count) continue;
		const auto Profile=U.Company==ECompany::Regular ? Cities[U.City].RealmProfile(U.Tier,U.School) : CompanyInfo(U.Company).Grades[U.Tier-1];
		const auto P=FBattlefront::Formation(Order++,Site.Guardians.Groups(),false,Profile.Range>150);
		Battle.Units.Add({INDEX_NONE,U.Tier,Slot,ERaidKind::Raiders,Profile,float(P.X),U.Count*Profile.Health,float(P.Y),U.Count});
		auto& Guard=Battle.Units.Last();
		Guard.Company=U.Company;
		Guard.EnemyFamily=U.City;
		Battle.EnemyTotal+=U.Count;
	}
}

void FRealm::TakeRelic(int Hero,int Index)
{
	auto& Site=Sites[Index];
	if (Site.Taken) return;
	Leaders[Hero].Relics|=1u<<Site.RelicCity;
	DeliverMail(Leaders[Hero]);
	Site.Taken=true;
	++Tokens[3];
	Award(Hero,Index,RelicIcon(Site.RelicCity),Site.RelicCity==0 ? 1 : 3,RelicName(Site.RelicCity)+(Works[Site.RelicCity].Offered ? TEXT("  우편 봉헌 · 유물 +1") : TEXT("    유물 +1")));
	if (Site.RelicCity!=0) Leaders[Hero].Growth.Add(EHeroSource::Temple,Leaders[Hero].Level);
}

bool FRealm::CanOffer(int Hero,int City) const
{
	if (!HasHero(Hero) || !Cities.IsValidIndex(City)) return false;
	const auto& H=Leaders[Hero];
	return Cities[City].Friendly && !Works[City].Offered && H.Carries(City) && !H.Remaining && H.Site<0 &&
		!H.Delivering && AtCity(City,H.At);
}

bool FRealm::Offer(int Hero,int City)
{
	if (Phase!=ERoundStage::Manage || Title || Transition.Active() || EncounterHero>=0 ||
		!HasHero(Hero) || !Cities.IsValidIndex(City)) return false;
	auto& H=Leaders[Hero];
	if (!Cities[City].Friendly || Works[City].Offered || !H.Carries(City) || H.Site>=0 || H.Delivering) return false;
	if (CanOffer(Hero,City))
	{
		H.Relics&=~(1u<<City);
		Works[City].Offered=true;
		Notify(RelicName(City)+TEXT(" 봉헌"));
	}
	else
	{
		if (!Visit(Hero,City)) return false;
		H.Delivering=H.Visiting==City;
	}
	return true;
}
}
