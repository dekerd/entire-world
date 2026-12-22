#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
const FDiscoveryProfile& FRealm::DiscoveryInfo(EDiscovery Kind)
{
	static constexpr FDiscoveryProfile Entries[]={
		{TEXT("새벽의 샘"),TEXT("샘물 마시기"),TEXT("이동력 전부 회복"),TEXT("깃털 장화"),TEXT("매일 최대 이동력 +2")},
		{TEXT("옛 봉화대"),TEXT("망원경 사용"),TEXT("먼 성과 주변 영지 발견"),TEXT("진군의 뿔나팔"),TEXT("지도력 +3")},
		{TEXT("유랑 상단"),TEXT("선금 받기"),TEXT("즉시 60골드 획득"),TEXT("전리품 주머니"),TEXT("전투에서 승리할 때마다 12골드")},
		{TEXT("네 별의 비석"),TEXT("고문서 해독"),TEXT("모든 사상 자원 +3"),TEXT("뇌광석"),TEXT("특기 시전 시 아군의 다음 공격을 앞당김")},
		{TEXT("거꾸로 선 나루"),TEXT("물살 뒤집기"),TEXT("건너편으로 이동하고 이동력 4 회복"),TEXT("연어 노"),TEXT("하루 첫 승리 후 이동력 3 회복")},
		{TEXT("해넘이 우체국"),TEXT("귀향 편지"),TEXT("가장 먼 아군 성으로 즉시 이동"),TEXT("집을 찾는 우표"),TEXT("소지한 성물은 해당 성이 아군이면 즉시 봉헌")},
		{TEXT("풀잠 사냥터"),TEXT("울음 따라 하기"),TEXT("가까운 적 성의 병사 3명 합류 · 숲에서 접근하면 4명"),TEXT("풀잎 호루라기"),TEXT("적의 사거리가 가장 긴 한 부대가 2초 늦게 첫 공격")},
		{TEXT("달아나는 서가"),TEXT("한 쪽 붙잡기"),TEXT("가까운 성의 미습득 주문을 하나 배움"),TEXT("열셋째 책갈피"),TEXT("첫 직속 부대에 출신 도시 주문의 특기 강화 적용")},
		{TEXT("뱃속의 등대"),TEXT("불빛 깨우기"),TEXT("남은 모든 성물의 위치 공개"),TEXT("아귀 초롱"),TEXT("영웅의 정찰 반경이 1.5배")},
		{TEXT("이 빠진 모루"),TEXT("허물 두드리기"),TEXT("가장 큰 직속 정규 부대 한 단계 승급"),TEXT("자석 이빨"),TEXT("첫 아군 전사 이후 전투가 끝날 때까지 아군 공격 +1")},
		{TEXT("잠을 파는 역"),TEXT("내일의 잠 사기"),TEXT("다음 전투에서 아군의 첫 전멸을 체력 1로 막음"),TEXT("돌아눕는 베개"),TEXT("낮 전투의 퇴각 시간 3초에서 1초로 단축")},
		{TEXT("어제의 과수원"),TEXT("하루 수확하기"),TEXT("아군 성마다 진행 중인 공사를 2턴 앞당김"),TEXT("서리 사과"),TEXT("하루에 성마다 첫 휴식 때 공사 1턴 진행")}
	};
	static_assert(UE_ARRAY_COUNT(Entries)==int(EDiscovery::None));
	check(Kind<EDiscovery::None);
	return Entries[int(Kind)];
}

void FRealm::BuildDiscoveries(int32 Seed)
{
	FRandomStream R(Seed ^ 0x683e4);
	EDiscovery Deck[]={EDiscovery::Spring,EDiscovery::Beacon,EDiscovery::Caravan,EDiscovery::Tablet};
	for (int I=UE_ARRAY_COUNT(Deck)-1;I>0;--I) Swap(Deck[I],Deck[R.RandRange(0,I)]);
	for (int I=0;I<int(UE_ARRAY_COUNT(Deck));++I)
	{
		const auto At=FindSite(R,I==0 ? 0 : I-1,false);
		auto& S=Sites.AddDefaulted_GetRef();
		S.Discovery=Deck[I];
		S.Name=DiscoveryInfo(S.Discovery).Place;
		S.At=At;
	}
}

bool FRealm::ChooseGift(int Hero,int Site,int Option)
{
	if (Hero!=EncounterHero || Site!=EncounterSite || !HasHero(Hero) || !Sites.IsValidIndex(Site) ||
		(Option!=0 && Option!=1)) return false;
	auto& S=Sites[Site];
	if (!S.OffersChoice() || S.Taken) return false;
	auto& H=Leaders[Hero];
	const auto& Info=DiscoveryInfo(S.Discovery);
	const bool Equip=Option==1;
	FString RewardText;
	if (Equip)
	{
		const auto Item=FHeroCard::Find(S.Discovery);
		H.Receive(Item);
		RewardText=FString(Info.Item)+(H.Wears(Item) ? TEXT(" 장착") : TEXT(" 배낭 보관"));
		if (S.Discovery==EDiscovery::Post) DeliverMail(H);
		if (S.Discovery==EDiscovery::Light) Territory.Reveal(H.At,H.Sight());
	}
	else
	{
		RewardText=Info.Benefit;
		switch (S.Discovery)
		{
		case EDiscovery::Spring: H.RefreshMovement(); break;
		case EDiscovery::Beacon:
		{
			const FCity* Target=nullptr;
			double Best=DBL_MAX;
			for (const auto& City:Cities)
			{
				if (City.Friendly) continue;
				const double D=FRealmGlobe::Distance(H.At,City.At)+(Territory.Known(City.At) ? FRealmGlobe::Circumference : 0);
				if (D<Best) { Best=D; Target=&City; }
			}
			Territory.Reveal(Target ? Target->At : S.At,5400);
			RewardText=Target ? Target->Name+TEXT(" 일대 정찰") : TEXT("봉화대 일대 정찰");
			break;
		}
		case EDiscovery::Caravan: Wealth+=60; break;
		case EDiscovery::Tablet: for (auto& N:Tokens) N+=3; break;
		default: if (!JourneyGift(Hero,Site,RewardText)) return false; break;
		}
	}
	S.ChoseItem=Equip;
	S.Taken=true;
	S.Benefit=RewardText;
	EncounterSite=EncounterHero=INDEX_NONE;
	Award(Hero,Site,GiftIcon(S.Discovery,Equip),1,MoveTemp(RewardText));
	return true;
}

void FRealm::PayBounty(FDefense& Fight)
{
	if (!Fight.Won || !HasHero(Fight.Leader)) return;
	auto& H=Leaders[Fight.Leader];
	const int Steps=3*int(H.Equipped(EDiscovery::Ferry))+2*int(H.Wears(EHeroGear::SailorBoots));
	if (Steps && H.RowedDay!=Round)
	{
		H.RecoverSteps(Steps);
		H.RowedDay=Round;
	}
	if (Fight.Bounty) return;
	Fight.Bounty=(H.Equipped(EDiscovery::Caravan) ? 12 : 0)+(H.Id==EHeroId::Kadir ? 6 : 0)+Fight.PromisedGold+
		3*H.Growth.Rank(EHeroTalent::Bounty)+6*int(H.Wears(EHeroGear::Purse));
	Wealth+=Fight.Bounty;
}
}
