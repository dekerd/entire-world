#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
namespace
{
struct FFieldType
{
	const TCHAR* First;
	const TCHAR* Second;
	bool Food;
};

const FFieldType& FieldType(int Family,EEstate Kind)
{
	static constexpr FFieldType Countryside[]={
		{TEXT("개간지"),TEXT("왕실 경작지"),true},
		{TEXT("수정 묘목밭"),TEXT("마력 온실"),false},
		{TEXT("채석장"),TEXT("광산 마을"),false},
		{TEXT("말먹이밭"),TEXT("왕실 목초지"),true},
		{TEXT("별빛 뜰"),TEXT("망원경 공방"),false},
		{TEXT("숯 가마"),TEXT("불씨 제련소"),false},
		{TEXT("거울 연못"),TEXT("수경 농장"),true},
		{TEXT("접힌 계단밭"),TEXT("구름 다랑이"),true},
		{TEXT("누에막"),TEXT("비단 거리"),false},
		{TEXT("버섯뜰"),TEXT("걷는 과수원"),true},
		{TEXT("강변 어촌"),TEXT("그물 양식장"),true},
		{TEXT("인양 부두"),TEXT("뼈고래 조선소"),false},
		{TEXT("작은 포구"),TEXT("별빛 무역항"),false},
		{TEXT("고철 야적장"),TEXT("재생 제철소"),false},
		{TEXT("가시 울타리밭"),TEXT("오아시스 정원"),true},
		{TEXT("늪 양식장"),TEXT("아홉 물길"),true},
		{TEXT("꿈 목화밭"),TEXT("베개 시장"),false},
		{TEXT("깃털 나루"),TEXT("저울 세관"),false},
		{TEXT("불꽃 과수원"),TEXT("밤의 온실"),true},
		{TEXT("숲속 텃밭"),TEXT("숨은 마을"),true},
		{TEXT("씨앗 동산"),TEXT("천 가지 과수원"),true},
		{TEXT("지하 광맥"),TEXT("용암 대장간"),false}
	};
	static_assert(UE_ARRAY_COUNT(Countryside)>=Atlas::End);
	static constexpr FFieldType Estates[]={
		{TEXT("이랑 개간"),TEXT("관개 농장"),true},
		{TEXT("이주민 숙소"),TEXT("전원 마을"),true},
		{TEXT("건초밭"),TEXT("대목장"),true},
		{TEXT("제분소"),TEXT("수차 방앗간"),true},
		{TEXT("금맥 탐사"),TEXT("선광장"),false},
		{TEXT("광차 선로"),TEXT("제철소"),false},
		{TEXT("공구 작업장"),TEXT("장인 거리"),false},
		{TEXT("말 교역소"),TEXT("군마 시장"),false},
		{TEXT("약초밭"),TEXT("수도원 정원"),true},
		{TEXT("필사실"),TEXT("인쇄 공방"),false},
		{TEXT("제례용 과원"),TEXT("신목 과수원"),true},
		{TEXT("발굴 캠프"),TEXT("복원 공방"),false}
	};
	static_assert(UE_ARRAY_COUNT(Estates)==int(EEstate::Count)-1);
	return Kind==EEstate::None ? Countryside[Family] : Estates[int(Kind)-1];
}
}

FString FImprovement::Effect() const
{
	if (Protection) return FString::Printf(TEXT("외곽 습격 방지  ·  성 방어 시 체력 +%d"),Protection);
	if (Growth) return FString::Printf(TEXT("이 도시 인구 매일 +%d명"),Growth);
	if (Income) return FString::Printf(TEXT("이 도시 수입 매일 +%d골드"),Income);
	return {};
}

const FDevelopment* FRealm::Land(int City,int Site) const
{
	if (!Cities.IsValidIndex(City)) return nullptr;
	if (Site==INDEX_NONE) return &Works[City].Outskirts;
	if (!Sites.IsValidIndex(Site) || !Sites[Site].Estate() || Sites[Site].City!=City) return nullptr;
	return &Sites[Site].Development;
}

FImprovement FRealm::Improvement(int City,int Site,EDevelopment Use,int Level) const
{
	if (!Land(City,Site) || Level<1 || Level>2 || (Use!=EDevelopment::Produce && Use!=EDevelopment::Watch)) return {};
	const auto& Type=FieldType(Cities[City].Family,Site==INDEX_NONE ? EEstate::None : Sites[Site].Kind);
	const bool Watch=Use==EDevelopment::Watch;
	FImprovement Result;
	Result.Name=Watch ? (Level==1 ? TEXT("감시탑") : TEXT("전초 요새")) : (Level==1 ? Type.First : Type.Second);
	Result.Gold=Level*10;
	Result.Workers=Level==1 ? 5 : 8;
	Result.Level=Level;
	Result.Days=Watch && Level==1 ? 1 : 2;
	if (Watch) Result.Protection=Level;
	else if (Type.Food) Result.Growth=Level*2;
	else Result.Income=Level*2;
	return Result;
}

void FRealm::CollectFields(int City,FEstateYield& Totals) const
{
	const auto Add=[&](int Site,const FDevelopment& Area)
	{
		if (!Area.Level) return;
		const auto Extra=Improvement(City,Site,Area.Use,Area.Level);
		Totals.Growth+=Extra.Growth;
		Totals.Harvest+=Extra.Growth;
		if (Extra.Growth>0) Totals.Cultivated=true;
		Totals.Gold+=Extra.Income;
		Totals.Protection+=Extra.Protection;
		if (Extra.Protection) ++Totals.Bastions;
	};
	Add(INDEX_NONE,Works[City].Outskirts);
	for (int I=0;I<Sites.Num();++I)
		if (Sites[I].City==City && Sites[I].Estate()) Add(I,Sites[I].Development);
}

FString FRealm::DevelopBlock(int City,int Site,EDevelopment Use) const
{
	const auto* Area=Land(City,Site);
	if (!Area || !Cities[City].Friendly || Title || Transition.Active() || Phase!=ERoundStage::Manage || EncounterHero>=0 ||
		(Use!=EDevelopment::Produce && Use!=EDevelopment::Watch)) return TEXT("개발 불가");
	const auto& W=Works[City];
	if (Area->Use!=EDevelopment::None && Area->Use!=Use) return TEXT("다른 용도로 개발");
	if (Area->Level>=2) return TEXT("최대 단계");
	if (W.Crew.Active()) return W.Crew.Site==Site ? TEXT("작업 중") : TEXT("다른 곳에서 작업 중");
	if (Use==EDevelopment::Watch && Area->Level==0 && Yield(City).Bastions>=MaxBastions)
		return TEXT("방어 시설 두 곳 보유");
	if (Area->Level==1 && !W.Has(3)) return FString(Blueprint(City).Buildings[3])+TEXT(" 필요");
	const auto Next=Improvement(City,Site,Use,Area->Level+1);
	if (W.Available()<Next.Workers) return TEXT("일꾼 부족");
	if (Wealth<Next.Gold) return TEXT("골드 부족");
	return {};
}

bool FRealm::Develop(int City,int Site,EDevelopment Use)
{
	if (!DevelopBlock(City,Site,Use).IsEmpty()) return false;
	auto& Work=Works[City];
	const auto Next=Improvement(City,Site,Use,Land(City,Site)->Level+1);
	Work.Crew={Site,Use,Next.Days,Next.Workers};
	Wealth-=Next.Gold;
	Started=true;
	return true;
}

void FRealm::AdvanceField(int City)
{
	auto& W=Works[City];
	auto& Crew=W.Crew;
	if (!Crew.Active()) return;
	if (Round==RaidNight+1 && City==0 && LastOutskirts.Result==EOutskirtsResult::Delayed) return;
	if (!ensure(Land(City,Crew.Site))) { Crew={}; return; }
	if (--Crew.Days>0) return;
	auto& Area=Crew.Site==INDEX_NONE ? W.Outskirts : Sites[Crew.Site].Development;
	Area.Use=Crew.Use;
	++Area.Level;
	if (Crew.Site==INDEX_NONE) W.NewOutskirts=true;
	const auto Done=Improvement(City,Crew.Site,Area.Use,Area.Level);
	Notify(Cities[City].Name+TEXT("   ·   ")+Done.Name+TEXT(" 완공   ·   ")+Done.Effect());
	Crew={};
}

FString FOutskirtsRaid::Outcome() const
{
	switch (Result)
	{
	case EOutskirtsResult::Protected: return TEXT("외곽 방어 성공");
	case EOutskirtsResult::Delayed: return TEXT("외곽 공사 하루 지연");
	case EOutskirtsResult::Grain: return FString::Printf(TEXT("수확 피해로 새 주민 %d명 감소"),Lost);
	case EOutskirtsResult::Cargo: return FString::Printf(TEXT("수송대에서 %d골드 약탈"),Lost);
	case EOutskirtsResult::Conquered: return TEXT("출발지 점령으로 습격 취소");
	default: return {};
	}
}

FOutskirtsRaid FRealm::RaidPreview() const
{
	if (Round<RaidNight-1 || Round>RaidNight || !Cities.IsValidIndex(RaidCity) || !Cities[0].Friendly) return {};
	FOutskirtsRaid Attack;
	Attack.City=RaidCity;
	if (Cities[RaidCity].Friendly)
	{
		Attack.Result=EOutskirtsResult::Conquered;
		return Attack;
	}
	Attack.Strength=RaidCount();
	if (!Attack.Strength) return {};
	Attack.Defenders=Guard(0);
	for (int I=0;I<HeroCount;++I)
		if (!Leaders[I].Remaining && AtCity(0,Leaders[I].At)) Attack.Defenders+=Leaders[I].Total();
	auto Economy=Yield(0);
	// On day two the next sunrise still precedes the raid. Price only the change in
	// output from a finishing job. Never tick a copy of the world to draw a warning.
	const auto& Crew=Works[0].Crew;
	const bool Finishes=Crew.Active() && Crew.Days<=RaidNight-Round;
	if (Finishes)
	{
		const auto* Field=Land(0,Crew.Site);
		if (Field)
		{
			const auto Was=Improvement(0,Crew.Site,Field->Use,Field->Level);
			const auto Next=Improvement(0,Crew.Site,Crew.Use,Field->Level+1);
			Economy.Protection+=Next.Protection-Was.Protection;
			Economy.Harvest+=Next.Growth-Was.Growth;
		}
	}
	Attack.WatchReady=Economy.Protection>0;
	if (Attack.WatchReady || Attack.Defenders>=Attack.Strength) Attack.Result=EOutskirtsResult::Protected;
	else if (Crew.Active() && !Finishes) Attack.Result=EOutskirtsResult::Delayed;
	else if (Economy.Harvest>0)
	{
		Attack.Result=EOutskirtsResult::Grain;
		Attack.Lost=FMath::Min(2,Economy.Harvest);
	}
	else
	{
		Attack.Result=EOutskirtsResult::Cargo;
		Attack.Lost=FMath::Clamp(Wealth+Economy.Gold,0,FCityWorks::RecruitGold);
	}
	return Attack;
}

bool FRealm::MusterWatch(int Expected)
{
	// A different garrison or a newly finished watchtower invalidates a quote.
	const auto Forecast=RaidPreview();
	return Expected>0 && Forecast.Shortfall()==Expected && EncounterHero<0 && Recruit(0,Expected);
}

void FRealm::ResolveOutskirts()
{
	// Scouts probe the walls before their column departs. Only day five debits the garrison.
	LastOutskirts=RaidPreview();
}
}
