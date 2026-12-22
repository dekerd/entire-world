#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
const FCompanyProfile& FRealm::CompanyInfo(ECompany Kind)
{
	// HP, attack, reach and attack interval in milliseconds, from T1 to T5.
	static constexpr FCompanyProfile Profiles[]={
		{TEXT("숲 장궁병"),TEXT("사냥꾼 산장"),TEXT("첫 사격 피해 2배"),9,
			{{16,4,380,1300},{25,6,395,1260},{36,9,410,1220},{50,13,425,1180},{69,18,440,1140}}},
		{TEXT("철문 방패병"),TEXT("철문 초소"),TEXT("자신과 주변 아군의 원거리 피해 40% 감소"),9,
			{{32,2,85,1080},{55,4,88,1060},{85,6,92,1040},{125,9,96,1020},{174,12,100,1000}}},
		{TEXT("화약 투척병"),TEXT("화약 공방"),TEXT("폭발 지점 주변의 적에게 피해 50%"),10,
			{{17,5,271,1800},{25,8,283,1750},{35,12,295,1700},{46,17,307,1650},{61,23,319,1600}}},
		{TEXT("붉은 쌍검병"),TEXT("붉은 장막"),TEXT("빠르게 파고들어 원거리 유닛부터 공격"),10,
			{{18,3,85,720},{30,5,88,700},{46,8,92,680},{64,11,96,660},{88,15,100,640}}}
	};
	static_assert(UE_ARRAY_COUNT(Profiles)==UE_ARRAY_COUNT(Companies));
	check(Kind>=ECompany::Ranger && Kind<=ECompany::Shade);
	return Profiles[int(Kind)-1];
}

int FRealm::UnitCost(ECompany Kind)
{
	return Kind==ECompany::Regular ? FCityWorks::RecruitGold : CompanyInfo(Kind).Cost;
}

FString FRealm::UnitName(int City,int Tier,ECompany Kind) const
{
	return Kind==ECompany::Regular ? Cities[City].Unit(Tier).Name : FString(CompanyInfo(Kind).Name);
}

const FRealmSite* FRealm::CampFor(ECompany Kind) const
{
	if (Kind==ECompany::Regular) return nullptr;
	return Sites.FindByPredicate([Kind](const auto& S){ return S.Company==Kind; });
}

// Place independent discoveries without changing the estate deal or extending its roads.
FVector2D FRealm::FindSite(FRandomStream& R,int City,bool Nearby) const
{
	const auto Center=Cities[City].At;
	FVector2D Best=Center;
	double Score=-DBL_MAX;
	for (int I=0;I<192;++I)
	{
		const bool Local=Nearby;
		const double Angle=(I%12+R.FRand())*UE_DOUBLE_PI/6.;
		const double Radius=Local ? R.FRandRange(2480.f,3080.f) : R.FRandRange(3600.f,5650.f);
		const FVector2D Offset(FMath::Cos(Angle)*Radius,FMath::Sin(Angle)*Radius);
		if (Local && (Offset.Y<-1800 || Offset.Y>1080)) continue;
		const auto P=FGlobe::Canonical(Center+Offset);
		if (EstateRegion(P)!=City) continue;
		double Space=FMath::Min(1800.,FGlobe::Pole-FMath::Abs(P.Y));
		for (const auto& Town:Cities) Space=FMath::Min(Space,FGlobe::Distance(P,Town.At)-620.);
		for (const auto& S:Sites) Space=FMath::Min(Space,FGlobe::Distance(P,S.At));
		for (const auto& H:Leaders) Space=FMath::Min(Space,FGlobe::Distance(P,H.At));
		if (Space<=Score) continue;
		for (const auto& Road:Roads)
			for (const auto& Point:Road.Points)
				Space=FMath::Min(Space,1020.+FVector2D::Distance(P,FGlobe::Near(Point,P.X)));
		if (Space>Score) { Best=P; Score=Space; }
		if (Score>=1650 || (Local && Score>=1290)) break;
	}
	return Best;
}

void FRealm::BuildCamps(int32 Seed)
{
	FRandomStream R(Seed ^ 0x71b5e);
	TArray<ECompany,TInlineAllocator<4>> Deck;
	Deck.Append(Companies,UE_ARRAY_COUNT(Companies));
	for (int I=Deck.Num()-1;I>0;--I) Swap(Deck[I],Deck[R.RandRange(0,I)]);
	for (int I=0;I<Deck.Num();++I)
	{
		const auto& Info=CompanyInfo(Deck[I]);
		const auto At=FindSite(R,I==0 ? 0 : I-1,I==0);
		auto& S=Sites.AddDefaulted_GetRef();
		S.Name=Info.Camp;
		S.Benefit=FString(Info.Name)+TEXT(" 모집");
		S.At=At;
		S.Company=Deck[I];
		S.Guards=6+I*2;
	}
}
}
