#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
void FEnvoys::Prepare(int32 WorldSeed,TConstArrayView<ECompany> Absent)
{
	check(Absent.Num()>=3);
	Seed=WorldSeed;
	Travellers.Reset();
	Travellers.Append(Absent.GetData(),Absent.Num());
	OpenWeek(1);
}

void FEnvoys::OpenWeek(int NewWeek)
{
	if (NewWeek<=Week) return;
	const FDelegation Last=Visitor() ? *Visitor() : FDelegation{};
	Week=NewWeek;
	Signal=Arrival=Host=ThanksChance=INDEX_NONE;
	ThanksReceived=false;
	Deal=EDeal::Open;
	const uint32 WeekSeed=HashCombine(uint32(Seed),uint32(Week));
	FRandomStream R(int32(HashCombine(WeekSeed,0x615da825u)));
	FRandomStream Lessons(int32(HashCombine(WeekSeed,0x3581b0a6u)));
	TArray<ECompany,TInlineAllocator<4>> Teams[2];
	for (auto Unit:Travellers)
		if (Unit!=Last.Company) Teams[FRealm::CompanyInfo(Unit).Grades[0].Range>150].Add(Unit);
	TArray<int,TInlineAllocator<4>> Schools={0,1,2,3};
	Schools.Remove(Last.School);
	for (int I=0;I<2;++I)
	{
		const auto& Pool=Teams[I];
		check(!Pool.IsEmpty());
		const int Unit=R.RandRange(0,Pool.Num()-1), School=R.RandRange(0,Schools.Num()-1);
		Routes[I]={Pool[Unit],Schools[School],Lessons.RandRange(0,1)!=0};
		Schools.RemoveAt(School);
	}
	// One hidden roll. Spending gold moves a threshold and never redraws the event.
	Draw=FRandomStream(int32(HashCombine(WeekSeed,0x44726177u))).RandRange(0,3);
	ThankYou=FRandomStream(int32(HashCombine(WeekSeed,0x1642ba89u))).RandRange(0,3);
}

void FEnvoys::Reveal()
{
	if (Arrival==INDEX_NONE) Arrival=Draw<Chance(0)/25 ? 0 : 1;
}

void FRealm::InviteEnvoys(int32 Seed)
{
	TArray<ECompany,TInlineAllocator<8>> Absent;
	for (auto Kind:Companies) if (!CampFor(Kind)) Absent.Add(Kind);
	Envoys.Prepare(Seed,Absent);
	if (TargetKnown()) Envoys.Reveal();
}

// One letter per week. A guest can earn it only through a lesson that actually happened.
void FRealm::SettleEnvoys()
{
	auto& E=Envoys;
	if (E.Deal!=FEnvoys::EDeal::Enlisted || E.Week!=Week() || E.ThanksChance!=INDEX_NONE) return;
	E.ThanksChance=0;
	if (!Defense.Won) return;
	const auto& Battle=Defense.Battle;
	for (const auto& Art:Battle.Arts)
	{
		const auto& L=Art.Link;
		if (!L.Visiting || !L.Allied || !Art.Uses) continue;
		const bool Survived=Battle.InSlot(true,L.Mentor) && Battle.InSlot(true,L.Partner);
		E.ThanksChance=E.ThanksRate(L.Foreign,Survived);
		E.ThanksReceived=E.ThankYou<E.ThanksChance/25;
		if (E.ThanksReceived) ++Tokens[E.Visitor()->School];
		break;
	}
}

bool FRealm::CanAnswerEnvoy(int WeekId) const
{
	return WeekId==Week() && WeekId==Envoys.Week && !Title && !Transition.Active() &&
		Phase==ERoundStage::Manage && EncounterHero<0 && Ending==ERealmEnding::None &&
		Envoys.Deal==FEnvoys::EDeal::Open;
}

bool FRealm::GuideEnvoy(int Route,int WeekId)
{
	if (!CanAnswerEnvoy(WeekId) || TargetKnown() || Envoys.Visitor() || (Route!=0 && Route!=1) ||
		Envoys.Guided() || Wealth<FEnvoys::SignalCost) return false;
	Envoys.Guide(Route);
	Wealth-=FEnvoys::SignalCost;
	Started=true;
	return true;
}

bool FRealm::TakeSupplies(int WeekId)
{
	if (!CanAnswerEnvoy(WeekId) || !Envoys.Visitor()) return false;
	Tokens[Envoys.Visitor()->School]+=FEnvoys::Gift;
	Envoys.Deal=FEnvoys::EDeal::Supplies;
	Started=true;
	return true;
}

FString FRealm::EnvoyBlock(int City) const
{
	if (!CanAnswerEnvoy(Week()) || !Envoys.Visitor() || !Cities.IsValidIndex(City) || !Cities[City].Friendly) return TEXT("영입 불가");
	const auto Company=Envoys.Visitor()->Company;
	if (Expedition && Destination==City) return TEXT("증원 중");
	if (Works[City].Building>=0) return TEXT("건설 중");
	if (RecruitSlot(City,INDEX_NONE,Company)==INDEX_NONE) return TEXT("빈칸 부족");
	if (Works[City].Residents-FEnvoys::PartySize<FCityWorks::CivilianFloor) return TEXT("주민 부족");
	if (Wealth<FEnvoys::PartySize*UnitCost(Company)) return TEXT("골드 부족");
	return {};
}

bool FRealm::HireEnvoy(int City,int WeekId)
{
	if (Week()!=WeekId || !EnvoyBlock(City).IsEmpty()) return false;
	Raise(City,FEnvoys::PartySize,INDEX_NONE,Envoys.Visitor()->Company);
	Envoys.Deal=FEnvoys::EDeal::Enlisted;
	Envoys.Host=City;
	return true;
}
}
