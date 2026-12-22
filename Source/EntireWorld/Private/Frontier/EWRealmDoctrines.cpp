#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
ETactic FRealm::Tactic(int School,bool Alternate)
{
	check(School>=0 && School<int(UE_ARRAY_COUNT(Academies)));
	return ETactic(School*2+int(Alternate));
}

const FRealm::FTeaching& FRealm::Teaching(ETactic T)
{
	static constexpr FTeaching Arts[]={
		{TEXT("교차 관측"),TEXT("배치 때 표적이 다르면 교관이 선제 사격"),TEXT("짝의 기본 화력 60%  ·  교관당 최대 12")},
		{TEXT("합동 관측"),TEXT("두 부대가 같은 적을 노리면 그 적에게 추가 피해"),TEXT("한 번만 발동  ·  교관당 9, 원래 위력 이내")},
		{TEXT("첫 축복"),TEXT("배치가 끝나면 짝에게 보호막 부여"),TEXT("교관 1명당 피해 12 흡수")},
		{TEXT("전장의 성가"),TEXT("짝의 두 번째 공격 때 가까운 아군 세 부대에 보호막"),TEXT("짝 포함 반경 225  ·  교관당 각 6")},
		{TEXT("넋풀이"),TEXT("아군 전사자의 힘을 짝의 다음 공격에 더함"),TEXT("전사자 1명당 피해 10  ·  교관 수만큼")},
		{TEXT("접신"),TEXT("적이 쓰러지면 짝의 다음 공격을 앞당김"),TEXT("적 1명당 0.6초  ·  교관 수만큼")},
		{TEXT("동행"),TEXT("교관과 짝이 가장 먼 적 곁으로 순간이동"),TEXT("착지할 빈자리가 있어야 발동")},
		{TEXT("매복"),TEXT("교관이 짝이 노리는 적 곁으로 순간이동"),TEXT("도착하면 교관당 적 공격을 0.2초 지연")}
	};
	static_assert(UE_ARRAY_COUNT(Arts)==int(ETactic::Count));
	check(T<ETactic::Count);
	return Arts[int(T)];
}

int FRealm::AcademiesHeld(ECompany Kind) const
{
	int Count=0;
	for (int I=0;I<Cities.Num();++I)
		if (Cities[I].Friendly && Graduate(I)==Kind) ++Count;
	return Count;
}

FString FRealm::ReformBlock(int City,int School) const
{
	if (School<0 || School>=int(UE_ARRAY_COUNT(Academies)) || !Cities.IsValidIndex(City) ||
		!Cities[City].Friendly || Phase!=ERoundStage::Manage || Title || Transition.Active() ||
		EncounterHero>=0 || !Works[City].InheritedSchool || Graduate(City)==ECompany::Regular ||
		School==Cities[City].School) return TEXT("전환 불가");
	if (Works[City].Building>=0) return TEXT("건설 중");
	if (Tokens[School]<1) return FMatch::ResourceName(School)+TEXT(" 부족");
	if (Wealth<ReformGold) return TEXT("골드 부족");
	return {};
}

bool FRealm::Reform(int City,int School)
{
	if (!ReformBlock(City,School).IsEmpty()) return false;
	auto& W=Works[City];
	W.InheritedSchool=false;
	W.SingleLesson=false;
	W.Alternate=false;
	W.ChangedOn=0;
	Cities[City].School=School;
	Wealth-=ReformGold;
	--Tokens[School];
	Started=true;
	return true;
}

bool FRealm::ChooseDoctrine(int City,int School,int Lesson)
{
	if (Title || Transition.Active() || Phase!=ERoundStage::Manage || EncounterHero>=0 ||
		!Cities.IsValidIndex(City) || !Cities[City].Friendly || Cities[City].School!=School ||
		Graduate(City)==ECompany::Regular || Lesson<0 || Lesson>BothLessons) return false;
	auto& W=Works[City];
	const bool Legend=Cities[City].Population==FCity::Tiers;
	if (!Legend && Lesson==BothLessons) return false;
	const int Current=Legend && !W.SingleLesson ? BothLessons : int(W.Alternate);
	if (Current==Lesson || W.ChangedOn==Round) return false;
	W.SingleLesson=Legend && Lesson!=BothLessons;
	W.Alternate=Lesson==1;
	W.ChangedOn=Round;
	Started=true;
	return true;
}

TArray<FSchoolLink> FRealm::SchoolLinks(const FBattlefront& B) const
{
	TArray<FSchoolLink> Links;
	auto Pair=[&](int City,ECompany Kind,ETactic Art,bool Visiting)
	{
		const auto& C=Cities[City];
		const FFrontUnit* Teacher=nullptr;
		for (const auto& U:B.Units)
		{
			if (U.Friendly()!=C.Friendly || (U.Friendly() ? U.Origin : U.EnemyFamily)!=City ||
				U.Company!=Kind || U.Count()<Teachers) continue;
			if (!Teacher || U.Count()>Teacher->Count() || (U.Count()==Teacher->Count() && U.Slot<Teacher->Slot)) Teacher=&U;
		}
		if (!Teacher) return;
		const FFrontUnit* Student=nullptr;
		double Best=DBL_MAX;
		bool Exchange=false;
		for (const auto& U:B.Units)
		{
			if (U.Friendly()!=C.Friendly || U.Company==Kind || !U.Count()) continue;
			const int Origin=U.Friendly() ? U.Origin : U.EnemyFamily;
			if (!Cities.IsValidIndex(Origin)) continue;
			const bool Foreign=!Visiting && Origin!=City && C.Population>=4;
			const double Distance=(Teacher->At()-U.At()).SizeSquared();
			if (Distance>FMath::Square(Foreign ? ExchangeRange : LinkRange)) continue;
			if (Distance>Best || (Student && Distance==Best && U.Slot>Student->Slot)) continue;
			Student=&U;
			Exchange=Foreign;
			Best=Distance;
		}
		if (!Student) return;
		const bool Legend=!Visiting && C.Population==FCity::Tiers && !Works[City].SingleLesson;
		const int Strength=FMath::Min3(Teacher->Count(),Student->Count(),Visiting ? FEnvoys::PartySize : FUnitProfile::FrontRank)+int(Exchange);
		Links.Add({City,Teacher->Slot,Student->Slot,Strength,Art,C.Friendly,Legend,Visiting,Student->Friendly() ? Student->Origin!=City : Student->EnemyFamily!=City});
	};
	for (int City=0;City<Cities.Num();++City)
	{
		const auto& C=Cities[City];
		const auto Kind=Graduate(City);
		if (Kind!=ECompany::Regular)
		{
			const auto& W=Works[City];
			const bool Both=C.Population==FCity::Tiers && !W.SingleLesson;
			Pair(City,Kind,Tactic(C.School,!Both && W.Alternate),false);
		}
	}
	// The guest teaches on the last night only. Survivors remain ordinary companies next week.
	if (!DayBattle && WaveTonight() && Envoys.Week==Week() && Envoys.Deal==FEnvoys::EDeal::Enlisted &&
		Cities.IsValidIndex(Envoys.Host) && Cities[Envoys.Host].Friendly)
	{
		const auto& Guest=*Envoys.Visitor();
		Pair(Envoys.Host,Guest.Company,Tactic(Guest.School,Guest.Alternate),true);
	}
	return Links;
}
}
