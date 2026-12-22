#include "EW/Frontier/EWRealm.h"
#include "EW/Frontier/EWRealmLineage.h"

namespace EW::Frontier
{
int FRealm::Income() const
{
	int Rate=0;
	for (int I=0;I<Cities.Num();++I) if (Cities[I].Friendly) Rate+=Yield(I).Gold;
	return Rate;
}

int FRealm::RecruitSlot(int City,int Preferred,ECompany Kind) const
{
	if (!Cities.IsValidIndex(City) || !Cities[City].Friendly || (Expedition && Destination==City)) return INDEX_NONE;
	const int Tier=Cities[City].Population;
	const auto& Army=Works[City].Garrison;
	if (Kind==ECompany::Regular && !TierOpen(City,Tier)) return INDEX_NONE;
	const auto Unit=NativeStack(City,Tier,1,Kind);
	if (Preferred==INDEX_NONE) return Army.FindSlot(Unit);
	return Army.Accepts(Preferred,City,Tier,Kind,Unit.School) ? Preferred : INDEX_NONE;
}

int FRealm::MaxOrder(int City,int Preferred,ECompany Kind) const
{
	if (Phase!=ERoundStage::Manage || Transition.Active() || Title ||
		RecruitSlot(City,Preferred,Kind)==INDEX_NONE || Works[City].Building>=0) return 0;
	if (!OffersUnit(City,Kind)) return 0;
	const int Stock=WeeklyStock(City,Kind);
	const int Limit=FMath::Clamp(Works[City].Available(),0,Wealth/UnitCost(Kind));
	return Stock==INDEX_NONE ? Limit : FMath::Min(Limit,Stock);
}

bool FRealm::Recruit(int City,int Count,int Preferred,ECompany Kind)
{
	if (Count<=0 || Count>MaxOrder(City,Preferred,Kind)) return false;
	auto& W=Works[City];
	const int Slot=RecruitSlot(City,Preferred,Kind);
	W.Garrison.Put(Slot,NativeStack(City,Cities[City].Population,Count,Kind));
	if (Kind!=ECompany::Regular && !IsAcademy(Kind))
	{
		int Remaining=Count;
		for (auto& S:Sites)
		{
			if (!S.Supplies(City,Kind)) continue;
			const int Used=FMath::Min(Remaining,S.Recruits);
			S.Recruits-=Used;
			Remaining-=Used;
			if (!Remaining) break;
		}
		check(!Remaining);
	}
	FlashSlot(City,Slot);
	W.Residents-=Count;
	Wealth-=Count*UnitCost(Kind);
	Started=true;
	return true;
}

const FDistrictDefinition& FRealm::DistrictInfo(int Node)
{
	static constexpr FDistrictDefinition Options[]={
		{TEXT("곡물 창고"),TEXT("턴당 인구 +4명"),TEXT("밀밭마다 추가 +2명"),40,2},
		{TEXT("교역소"),TEXT("턴당 골드 +4"),TEXT("영지마다 추가 +2골드"),50,2},
		{TEXT("역참"),TEXT("방문 시 이동력 +3"),TEXT("방문한 날에만 적용"),45,1},
		{TEXT("치유원"),TEXT("승리 시 부상병 복귀"),TEXT("이 도시 출신 손실 4명당 1명"),60,2}};
	static_assert(UE_ARRAY_COUNT(Options)==int(EDistrict::End)-int(EDistrict::Granary));
	check(Node>=int(EDistrict::Granary) && Node<int(EDistrict::End));
	return Options[Node-int(EDistrict::Granary)];
}

FProject FRealm::Project(int City,int Node,int School) const
{
	const auto& Plan=Blueprint(City);
	static constexpr int Gold[]={20,20,30,35,40,45,60,60,90};
	static constexpr int Turns[]={1,1,1,1,2,2,2,2,3};
	check(Node>=0 && Node<FCityBlueprint::End && School>=0 && School<4);
	const auto Cost=[this](int Price,int Days)
	{
		const int Discount=Sites[1].Taken && Days==2 ? FCityWorks::RecruitGold : 0;
		return Price*(Sites[0].Taken ? 4 : 5)/5-Discount;
	};
	const auto Duration=[this](int Days){return Days-int(Sites[1].Taken && Days>=3);};
	if (FCityBlueprint::IsGuild(Node))
	{
		const auto& Guild=Plan.Choices[Node-FCityBlueprint::Guild];
		const bool Early=Guild.Prerequisite<3;
		return {Guild.Name,Cost(Early ? 35 : 45,Early ? 1 : 2),Duration(Early ? 1 : 2),-1};
	}
	if (FCityBlueprint::IsDistrict(Node))
	{
		const auto& D=DistrictInfo(Node);
		return {D.Name,Cost(D.Gold,D.Turns),Duration(D.Turns),-1};
	}
	const bool Academy=Node>=4 && !(Node%2);
	const int Tuition=Academy && UsesCraft(City,EGuild::Scholars) ? 12 : 0;
	const FString Name=Node==8 ? Lineage::Landmark(Cities[City].Family,School) : FString(Plan.Buildings[Node]);
	return {Name,FMath::Max(0,Cost(Gold[Node],Turns[Node])-Tuition),Duration(Turns[Node]),Academy ? School : -1};
}

FString FRealm::BuildBlock(int City,int Node,int School) const
{
	if (Title || Transition.Active() || !Cities.IsValidIndex(City) || !Cities[City].Friendly || Phase!=ERoundStage::Manage ||
		Node<0 || Node>=FCityBlueprint::End || School<0 || School>=4) return TEXT("건설 불가");
	const auto& W=Works[City];
	const auto& C=Cities[City];
	const auto P=Project(City,Node,School);
	if (W.Has(Node) && P.Matches(C.School)) return FCityWorks::BuiltText;
	if (FCityBlueprint::IsGuild(Node))
	{
		const int Required=Blueprint(City).Choices[Node-FCityBlueprint::Guild].Prerequisite;
		if (W.Building==Node) return TEXT("건설 중");
		if (W.GuildNode()!=INDEX_NONE) return TEXT("다른 길드 선택");
		if (!W.Has(Required)) return FString(Blueprint(City).Buildings[Required])+TEXT(" 필요");
		if (W.Building>=0) return TEXT("건설 중");
		if (Wealth<P.Gold) return TEXT("골드 부족");
		return {};
	}
	if (FCityBlueprint::IsDistrict(Node))
	{
		if (C.Population<2) return TEXT("도시 2단계 필요");
		if (W.Building==Node) return TEXT("건설 중");
		if (W.District()!=INDEX_NONE) return TEXT("다른 특화 건물 선택");
		if (W.Building>=0) return TEXT("건설 중");
		if (Wealth<P.Gold) return TEXT("골드 부족");
		return {};
	}
	if (C.School>=0 && C.School!=School) return TEXT("다른 사상 미리보기");
	if (W.Building>=0) return TEXT("건설 중");
	if ((Node+1)/2>C.Population) return TEXT("선행 건물 필요");
	if (Node==6 && Owned()<2) return TEXT("도시 2곳 필요");
	if (Node==8 && !W.Offered) return RelicName(City)+TEXT(" 필요");
	if (Wealth<P.Gold) return TEXT("골드 부족");
	if (P.School>=0 && !Tokens[P.School]) return TEXT("사상 자원 부족");
	return {};
}

static void AdvanceConstruction(FCityWorks& W,FCity& C)
{
	if (W.Building<0 || --W.BuildLeft>0) return;
	W.Built|=1<<W.Building;
	W.Unseen|=1<<W.Building;
	W.Building=INDEX_NONE;
	if (C.Population<FCity::Tiers && W.Has(C.Population*2-1) && W.Has(C.Population*2)) ++C.Population;
}

void FRealm::AdvanceWorks(int City,int Turns)
{
	auto& W=Works[City];
	for (int I=0;I<Turns && W.Building>=0;++I) AdvanceConstruction(W,Cities[City]);
}

bool FRealm::Construct(int City,int Node,int School)
{
	if (!BuildBlock(City,Node,School).IsEmpty()) return false;
	const auto P=Project(City,Node,School);
	auto& W=Works[City];
	Wealth-=P.Gold;
	if (P.School>=0)
	{
		Cities[City].School=P.School;
		--Tokens[P.School];
	}
	W.Building=Node;
	W.BuildLeft=P.Turns;
	AdvanceConstruction(W,Cities[City]);
	Started=true;
	return true;
}

void FRealm::AdvanceCity(int City)
{
	auto& W=Works[City];
	const auto Daily=Yield(City);
	W.Residents+=Daily.Growth;
	AdvanceField(City);
	Tokens[0]+=Daily.Count(EEstate::Academy);
	Tokens[1]+=Daily.Count(EEstate::Abbey);
	Tokens[2]+=Daily.Count(EEstate::Shrine);
	Tokens[3]+=Daily.Count(EEstate::Ruins);
	AdvanceConstruction(W,Cities[City]);
}

int FRealm::Visitor(int City,int Preferred) const
{
	if (!Cities.IsValidIndex(City) || !Cities[City].Friendly) return -1;
	auto Present=[&](int I) { return HasHero(I) && !Leaders[I].Remaining && AtCity(City,Leaders[I].At); };
	if (Present(Preferred)) return Preferred;
	for (int I=0;I<HeroCount;++I) if (Present(I)) return I;
	return -1;
}

bool FRealm::Learn(int City,int Hero,int Spell)
{
	if (Spell<0) Spell=City;
	if (!CanStudy(City,Hero,Spell) || Wealth<StudyCost(Hero)) return false;
	Wealth-=StudyCost(Hero);
	Leaders[Hero].Spells|=1<<Spell;
	return true;
}
}
