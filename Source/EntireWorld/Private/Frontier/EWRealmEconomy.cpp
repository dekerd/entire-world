#include "EW/Frontier/EWRealm.h"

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
	if (!Cities.IsValidIndex(City) || !Cities[City].Friendly) return INDEX_NONE;
	const int Tier=Cities[City].Population;
	const auto& Army=Works[City].Garrison;
	if (Preferred==INDEX_NONE) return Army.FindSlot(City,Tier,Kind);
	return Army.Accepts(Preferred,City,Tier,Kind) ? Preferred : INDEX_NONE;
}

int FRealm::MaxOrder(int City,int Preferred,ECompany Kind) const
{
	if (Phase!=ERoundStage::Manage || Transition.Active() || Title ||
		RecruitSlot(City,Preferred,Kind)==INDEX_NONE || Works[City].Building>=0) return 0;
	const auto* Camp=CampFor(Kind);
	if (Kind!=ECompany::Regular && (!Camp || !Camp->Taken)) return 0;
	const int Limit=FMath::Clamp(Works[City].Residents-FCityWorks::CivilianFloor,0,Wealth/UnitCost(Kind));
	return Camp ? FMath::Min(Limit,Camp->Recruits) : Limit;
}

bool FRealm::Recruit(int City,int Count,int Preferred,ECompany Kind)
{
	if (Count<=0 || Count>MaxOrder(City,Preferred,Kind)) return false;
	auto& W=Works[City];
	const int Slot=RecruitSlot(City,Preferred,Kind);
	W.Garrison.Put(Slot,{City,Cities[City].Population,Count,Kind});
	if (Kind!=ECompany::Regular)
		for (auto& S:Sites) if (S.Company==Kind) { S.Recruits-=Count; break; }
	FlashSlot(City,Slot);
	W.Residents-=Count;
	Wealth-=Count*UnitCost(Kind);
	Started=true;
	return true;
}

FProject FRealm::Project(int City,int Node,int School) const
{
	static const TCHAR* const Common[]={TEXT("마을 회관"),TEXT("농장"),TEXT("훈련소"),TEXT("시장"),nullptr,
		TEXT("상단 회관"),nullptr,TEXT("대수로"),nullptr};
	static const TCHAR* const Paths[4][3]={
		{TEXT("연구탑"),TEXT("마검 학당"),TEXT("별의 관측소")},
		{TEXT("성당"),TEXT("기사단 본부"),TEXT("태양 대성당")},
		{TEXT("제단"),TEXT("접신당"),TEXT("영혼의 숲")},
		{TEXT("공방"),TEXT("기관 공장"),TEXT("천공 조선소")}};
	static constexpr int Gold[]={20,20,30,35,40,45,60,60,90};
	static constexpr int Turns[]={1,1,1,1,2,2,2,2,3};
	check(Node>=0 && Node<9 && School>=0 && School<4);
	return {Common[Node] ? Common[Node] : Paths[School][(Node-4)/2],
		Gold[Node]*(Sites[0].Taken ? 4 : 5)/5,FMath::Max(1,Turns[Node]-int(Sites[1].Taken)),Common[Node] ? -1 : School};
}

FString FRealm::BuildBlock(int City,int Node,int School) const
{
	if (Title || Transition.Active() || !Cities.IsValidIndex(City) || !Cities[City].Friendly || Phase!=ERoundStage::Manage ||
		Node<0 || Node>8 || School<0 || School>=4) return TEXT("건설 불가");
	const auto& W=Works[City];
	const auto& C=Cities[City];
	const auto P=Project(City,Node,School);
	if (W.Has(Node) && P.Matches(C.School)) return FCityWorks::BuiltText;
	if (C.School>=0 && C.School!=School) return TEXT("다른 사상 미리보기");
	if (W.Building>=0) return TEXT("건설 중");
	if ((Node+1)/2>C.Population) return TEXT("선행 건물 필요");
	if (Node==6 && Owned()<2) return TEXT("도시 2곳 필요");
	if (Node==8 && !W.Offered) return TEXT("성배 봉헌 필요");
	if (Wealth<P.Gold) return TEXT("골드 부족");
	if (P.School>=0 && !Tokens[P.School]) return TEXT("사상 자원 부족");
	return {};
}

static void AdvanceConstruction(FCityWorks& W,FCity& C)
{
	if (W.Building<0 || --W.BuildLeft>0) return;
	W.Built|=1<<W.Building;
	W.Building=INDEX_NONE;
	if (C.Population<FCity::Tiers && W.Has(C.Population*2-1) && W.Has(C.Population*2)) ++C.Population;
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
	Tokens[0]+=Daily.Count(EEstate::Academy);
	Tokens[1]+=Daily.Count(EEstate::Abbey);
	AdvanceConstruction(W,Cities[City]);
}

int FRealm::Visitor(int City,int Preferred) const
{
	if (!Cities.IsValidIndex(City) || !Cities[City].Friendly) return -1;
	for (int I:{Preferred,1-Preferred})
		if (HasHero(I) && !Leaders[I].Remaining && AtCity(City,Leaders[I].At)) return I;
	return -1;
}

bool FRealm::Learn(int City,int Hero,int Spell)
{
	if (Spell<0) Spell=City;
	if (!CanStudy(City,Hero,Spell) || Wealth<FCityWorks::SpellGold) return false;
	Wealth-=FCityWorks::SpellGold;
	Leaders[Hero].Spells|=1<<Spell;
	return true;
}
}
