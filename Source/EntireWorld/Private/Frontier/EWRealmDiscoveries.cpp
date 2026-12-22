#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
const FDiscoveryProfile& FRealm::DiscoveryInfo(EDiscovery Kind)
{
	static constexpr FDiscoveryProfile Entries[]={
		{TEXT("새벽의 샘"),TEXT("샘물 마시기"),TEXT("이동력 전부 회복"),TEXT("깃털 장화"),TEXT("매일 최대 이동력 +2")},
		{TEXT("옛 봉화대"),TEXT("망원경 사용"),TEXT("먼 성과 주변 영지 발견"),TEXT("진군의 뿔나팔"),TEXT("지도력 +3")},
		{TEXT("유랑 상단"),TEXT("선금 받기"),TEXT("즉시 60골드 획득"),TEXT("전리품 주머니"),TEXT("전투에서 승리할 때마다 12골드")},
		{TEXT("네 별의 비석"),TEXT("고문서 해독"),TEXT("모든 사상 자원 +3"),TEXT("뇌광석"),TEXT("특기 시전 시 아군의 다음 공격을 앞당김")}};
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
		H.Equipment|=1<<int(S.Discovery);
		RewardText=FString(Info.Item)+TEXT(" 장착");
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
				const double D=FGlobe::Distance(H.At,City.At)+(Territory.Known(City.At) ? FGlobe::Circumference : 0);
				if (D<Best) { Best=D; Target=&City; }
			}
			Territory.Reveal(Target ? Target->At : S.At,5400);
			RewardText=Target ? Target->Name+TEXT(" 일대 정찰") : TEXT("봉화대 일대 정찰");
			break;
		}
		case EDiscovery::Caravan: Wealth+=60; break;
		case EDiscovery::Tablet: for (auto& N:Tokens) N+=3; break;
		default: return false;
		}
	}
	S.Taken=true;
	S.Benefit=RewardText;
	EncounterSite=EncounterHero=INDEX_NONE;
	Award(Hero,TreasureIcon+int(S.Discovery)+(Equip ? 0 : 4),1,MoveTemp(RewardText));
	return true;
}

void FRealm::PayBounty(FDefense& Fight)
{
	if (!Fight.Won || Fight.Bounty || !HasHero(Fight.Leader) || !Leaders[Fight.Leader].Equipped(EDiscovery::Caravan)) return;
	Fight.Bounty=12;
	Wealth+=Fight.Bounty;
}
}
