#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
int FCommander::Total() const
{
	int Count=0;
	for (const auto& Stack:Army) Count+=Stack.Count;
	return Count;
}

void FRealm::MoveTroops(int City,int Count,FRealmTroops& Army)
{
	// Positive transfers leave the city. Returning soldiers keep their tier.
	auto& W=Works[City];
	for (int I=FCity::Tiers-1;I>=0 && Count;--I)
	{
		const int N=FMath::Clamp(Count,-Army.ByTier[I],W.Garrison[I]);
		Army.ByTier[I]+=N;
		W.Garrison[I]-=N;
		Cities[City].Guard-=N;
		Count-=N;
	}
	check(!Count);
}

int FCityWorks::Pending() const
{
	int N=0;
	for (const auto& Order:Queue) N+=Order.Left;
	return N;
}

int FCityWorks::ReadyTier() const
{
	for (int I=FCity::Tiers-1;I>=0;--I) if (Garrison[I]) return I+1;
	return 0;
}

void FCityWorks::Add(int Tier,int Count)
{
	check(Tier>=1 && Tier<=FCity::Tiers && Garrison[Tier-1]+Count>=0);
	Garrison[Tier-1]+=Count;
}

void FRealm::ChangeGuard(int City,int Delta,int Tier)
{
	auto& C=Cities[City];
	auto& W=Works[City];
	if (Delta>=0) W.Add(Tier ? Tier : C.Population,Delta);
	else
	{
		int Left=-Delta;
		for (int I=FCity::Tiers-1;I>=0 && Left;--I)
		{
			const int Take=FMath::Min(W.Garrison[I],Left);
			W.Garrison[I]-=Take;
			Left-=Take;
		}
		check(!Left);
	}
	C.Guard+=Delta;
}

double FRealm::Income() const
{
	double Rate=0;
	for (int I=0;I<Cities.Num();++I) if (Cities[I].Friendly) Rate+=Works[I].Residents*.1;
	return Rate;
}

float FRealm::Period(int City) const
{
	return Cities[City].BasePeriod*(Cities[City].School==3 ? .75f : 1.f);
}

bool FRealm::CanTrain(int City) const
{
	return Phase==ERoundStage::Manage && Cities.IsValidIndex(City) && Cities[City].Friendly && Works[City].Building<0;
}

int FRealm::MaxOrder(int City) const
{
	if (!CanTrain(City)) return 0;
	return FMath::Clamp(Works[City].Residents-FCityWorks::CivilianFloor,0,Wealth/FCityWorks::RecruitGold);
}

bool FRealm::Recruit(int City,int Count)
{
	if (Count<=0 || Count>MaxOrder(City)) return false;
	auto& W=Works[City];
	W.Queue.Add({Cities[City].Population,Count,Count,Period(City)});
	W.Residents-=Count;
	Wealth-=Count*FCityWorks::RecruitGold;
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
	static constexpr int Seconds[]={10,10,15,15,20,20,25,30,45};
	check(Node>=0 && Node<9 && School>=0 && School<4);
	return {Common[Node] ? Common[Node] : Paths[School][(Node-4)/2],
		Gold[Node]*(Sites[0].Taken ? 4 : 5)/5,Seconds[Node]*(Sites[1].Taken ? 4 : 5)/5,Common[Node] ? -1 : School};
}

FString FRealm::BuildBlock(int City,int Node,int School) const
{
	if (!Cities.IsValidIndex(City) || !Cities[City].Friendly || Phase!=ERoundStage::Manage ||
		Node<0 || Node>8 || School<0 || School>=4) return TEXT("건설 불가");
	const auto& W=Works[City];
	const auto& C=Cities[City];
	if (C.School>=0 && C.School!=School) return TEXT("다른 사상 미리보기");
	if (W.Has(Node)) return TEXT("완공");
	if (W.Building>=0) return TEXT("건설 중");
	if ((Node+1)/2>C.Population) return TEXT("선행 건물 필요");
	if (Node==6 && Owned()<2) return TEXT("도시 2곳 필요");
	if (Node==8 && !W.Offered) return TEXT("성배 봉헌 필요");
	const auto P=Project(City,Node,School);
	if (Wealth<P.Gold) return TEXT("골드 부족");
	if (P.School>=0 && !Tokens[P.School]) return TEXT("사상 자원 부족");
	return {};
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
	W.BuildLeft=P.Seconds;
	Started=true;
	return true;
}

// Split at building completion and population changes so a long frame cannot
// train through construction, lose the remainder, or tax a future resident.
void FRealm::AdvanceCity(int City,double Seconds)
{
	auto& W=Works[City];
	auto& C=Cities[City];
	W.Flash=FMath::Max(0.f,W.Flash-float(Seconds));
	while (Seconds>1.e-8)
	{
		const bool Building=W.Building>=0;
		const double Rate=W.Rate()/60.;
		double Step=FMath::Min(Seconds,(1.-W.Growth)/Rate);
		if (Building) Step=FMath::Min(Step,W.BuildLeft);
		Seconds-=Step;
		Taxes+=Step*W.Residents/600.;
		W.Growth+=Rate*Step;
		if (W.Growth>=1.-1.e-8) { ++W.Residents; W.Growth=0; }
		if (Building)
		{
			W.BuildLeft-=Step;
			if (W.BuildLeft<=1.e-6)
			{
				W.Built|=1<<W.Building;
				W.Building=-1;
				W.BuildLeft=0;
				if (C.Population<FCity::Tiers && W.Has(C.Population*2-1) && W.Has(C.Population*2)) ++C.Population;
			}
			continue;
		}
		if (W.Queue.IsEmpty()) continue;
		W.Trained+=Step;
		while (!W.Queue.IsEmpty() && W.Trained+1.e-6>=W.Queue[0].Duration)
		{
			auto& Order=W.Queue[0];
			W.Trained=FMath::Max(0.,W.Trained-Order.Duration);
			ChangeGuard(City,1,Order.Tier);
			W.Flash=.3f;
			if (!--Order.Left) W.Queue.RemoveAt(0);
		}
		if (W.Queue.IsEmpty()) W.Trained=0;
	}
}

int FRealm::Visitor(int City,int Preferred) const
{
	if (!Cities.IsValidIndex(City) || !Cities[City].Friendly) return -1;
	for (int I:{Preferred,1-Preferred})
		if (I>=0 && I<2 && !Leaders[I].Remaining && Leaders[I].At.Equals(Gate(City),1.)) return I;
	return -1;
}

int FRealm::MaxPickup(int City,int Hero) const
{
	if (Phase!=ERoundStage::Manage || !Cities.IsValidIndex(City) || !Cities[City].Friendly || Hero<0 || Hero>=2) return 0;
	const auto& H=Leaders[Hero];
	int Free=0, Possible=0;
	bool Present[FCity::Tiers]{};
	for (const auto& Stack:H.Army)
	{
		if (!Stack.Count) ++Free;
		else if (Stack.City==City) Present[Stack.Tier-1]=true;
	}
	TArray<int,TInlineAllocator<FCity::Tiers>> NewStacks;
	for (int I=0;I<FCity::Tiers;++I)
	{
		if (Present[I]) Possible+=Works[City].Garrison[I];
		else if (Works[City].Garrison[I]) NewStacks.Add(Works[City].Garrison[I]);
	}
	NewStacks.Sort();
	while (Free>0 && !NewStacks.IsEmpty()) { Possible+=NewStacks.Pop(); --Free; }
	return FMath::Max(0,FMath::Min3(Possible,Reserve(City),H.Capacity()-H.Total()));
}

int FRealm::SlotLimit(int City,int Hero,int Tier,int Slot) const
{
	if (Phase!=ERoundStage::Manage || Hero<0 || Hero>=2 || Slot<0 || Slot>=FCommander::Slots ||
		Tier<1 || Tier>FCity::Tiers || Visitor(City,Hero)!=Hero) return 0;
	const auto& H=Leaders[Hero];
	if (!H.Army[Slot].Fits(City,Tier)) return 0;
	return FMath::Min3(Works[City].Garrison[Tier-1],Reserve(City),H.Capacity()-H.Total());
}

bool FRealm::Transfer(int City,int Hero,int Tier,int Slot,int Count)
{
	if (Phase!=ERoundStage::Manage || Hero<0 || Hero>=2 || Slot<0 || Slot>=FCommander::Slots ||
		Tier<1 || Tier>FCity::Tiers || Visitor(City,Hero)!=Hero || !Count) return false;
	auto& Stack=Leaders[Hero].Army[Slot];
	if (!Stack.Fits(City,Tier) || Count < -Stack.Count || Count>SlotLimit(City,Hero,Tier,Slot)) return false;
	Works[City].Add(Tier,-Count);
	Cities[City].Guard-=Count;
	Stack={City,Tier,Stack.Count+Count};
	if (!Stack.Count) Stack={};
	return true;
}

bool FRealm::Learn(int City,int Hero)
{
	if (Phase!=ERoundStage::Manage || Hero<0 || Hero>1 || Visitor(City,Hero)!=Hero ||
		Wealth<30 || (Leaders[Hero].Spells & (1<<City))) return false;
	Wealth-=30;
	Leaders[Hero].Spells|=1<<City;
	return true;
}
}
