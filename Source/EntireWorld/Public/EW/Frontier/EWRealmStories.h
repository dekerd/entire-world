#pragma once

#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier::Stories
{
struct FVisit
{
	const TCHAR *Opening, *Turn, *Invitation, *Used, *Kept, *After;
};
struct FCityTale
{
	const TCHAR *Warning, *Ally, *Finding, *Offering;
};
struct FSkyline
{
	const TCHAR* Title;
	const TCHAR* Trace;
	const TCHAR* Reply;
};
struct FWitness
{
	EHeroId Id, Companion;
	const TCHAR *First, *Testimony, *Together;
};
const FWitness& Witness(EHeroId Id);
EHeroId Signature(const FRealmSite& S,int Index);
const TCHAR* BuildingMemory(int Family,int Node);
FSkyline Skyline(int Family,int Built,bool Offered);
const FVisit& Visit(EDiscovery Kind);
const FCityTale& City(int Family);
const TCHAR* Company(ECompany Kind);
const TCHAR* Hero(const FRealm& World,int Id);
const TCHAR* Region(EProvince Area,int Held);
const TCHAR* Ending(const FRealm& World);
const TCHAR* Defense(const FDefense& Fight);
const TCHAR* Siege(const FDefense& Fight);
const TCHAR* Gear(const FRealm& World,EHeroGear Item);
const TCHAR* Inscription(const FRealm& World,EDiscovery Kind);
const TCHAR* Site(const FRealm& World,int Index);
const TCHAR* Margin(const FRealmSite& Site,int Index);
const TCHAR* Outcome(const FRealm& World,int Index);
}
