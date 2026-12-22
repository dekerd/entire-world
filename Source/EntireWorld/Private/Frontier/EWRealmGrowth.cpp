#include "EW/Frontier/EWRealmGrowth.h"
#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
namespace
{
struct FGiftText
{
	const TCHAR* Name;
	const TCHAR* Effect;
	const TCHAR* Hint;
};
constexpr FGiftText TalentText[]={
	{TEXT("행군 대열"),TEXT("지도력 +2"),TEXT("영웅이 이끌 수 있는 병사가 늘어납니다.")},
	{TEXT("먼발치"),TEXT("정찰 시야 +450"),TEXT("이동하기 전에 다음 방문지를 찾기 좋습니다.")},
	{TEXT("안장 수선"),TEXT("최대 이동력 +1"),TEXT("다음 회복부터 매번 한 걸음 더 갑니다.")},
	{TEXT("겹방패"),TEXT("근접 병사 1명당 체력 +3"),TEXT("앞줄을 지키는 부대가 많을수록 유리합니다.")},
	{TEXT("궤적 읽기"),TEXT("원거리 부대 사거리 +20"),TEXT("아린의 특성과 흰깃 활에 더해집니다.")},
	{TEXT("연합 훈련"),TEXT("두 도시 이상 병력을 섞으면 공격 간격 −5%"),TEXT("부대의 출신 도시는 병력을 나눠도 같습니다.")},
	{TEXT("야간 당직"),TEXT("밤 방어전에서 아군 공격 +1"),TEXT("지휘할 영웅을 미리 배정해 두세요.")},
	{TEXT("공성 교범"),TEXT("적 성을 공격할 때 아군 공격 +1"),TEXT("중립지 전투에는 적용되지 않습니다.")},
	{TEXT("야전 구호"),TEXT("승리 시 전사자 6명마다 1명 구조"),TEXT("의무실이 살린 뒤 남은 전사자를 셉니다.")},
	{TEXT("진군 북"),TEXT("주문 시전 시 아군 공격 대기 −0.4초"),TEXT("달빛 낙하를 준비할 때 시전해 보세요.")},
	{TEXT("첫 장의 주석"),TEXT("달빛 낙하의 첫 준비 시간 −12%"),TEXT("달샘 병사와 함께할 때 발동합니다.")},
	{TEXT("원정 계약"),TEXT("지휘한 전투 승리 시 3골드 획득"),TEXT("카디르의 보상과 함께 받습니다.")}
};
constexpr FGiftText GearText[]={
	{TEXT("해오름 검"),TEXT("근접 공격 +1, 낮에는 대신 +2"),TEXT("낮의 원정과 공성에 유리합니다.")},
	{TEXT("흰깃 활"),TEXT("원거리 공격 +1, 사거리 +35"),TEXT("숲 장궁병의 첫 사격을 강화합니다.")},
	{TEXT("혼등 지팡이"),TEXT("주문 시전 시 적 선두에 10~30 피해"),TEXT("양측 전사자 1명마다 피해가 2씩 늘어납니다.")},
	{TEXT("균열 망치"),TEXT("적 6명 이상 부대나 군주가 있으면 전군 공격 +2"),TEXT("전투가 시작될 때 적의 편성을 확인합니다.")},
	{TEXT("성문 방패"),TEXT("밤 방어전에서 병사 1명당 체력 +8"),TEXT("합류하는 주둔군에게도 적용됩니다.")},
	{TEXT("늑대 망토"),TEXT("전군 체력 +3, 늑대 송곳니 착용 시 +6"),TEXT("늑대 소굴을 토벌한 영웅에게 잘 맞습니다.")},
	{TEXT("순례자의 갑주"),TEXT("승리 시 전사자 1명 추가 구조"),TEXT("의무실, 라칸, 야전 구호와 함께 적용됩니다.")},
	{TEXT("물비늘 갑옷"),TEXT("적 원거리 부대의 첫 공격 1.4초 지연"),TEXT("헤다가 입으면 총 2.4초를 벌 수 있습니다.")},
	{TEXT("초승달 목걸이"),TEXT("시전 시 가장 오래 기다릴 아군의 대기 −2초"),TEXT("시전한 주문의 효과부터 적용합니다.")},
	{TEXT("귀향 향로"),TEXT("아군 전사자가 있을 때 시전하면 전군 공격 +2"),TEXT("아군이 쓰러진 직후 시전을 노려 보세요.")},
	{TEXT("멈춘 회중시계"),TEXT("첫 시전 8초 뒤 한 번 더 시전"),TEXT("메아리 종과 함께 쓰면 3초 뒤 두 번째 시전입니다.")},
	{TEXT("별눈 망원경"),TEXT("정찰 시야 +900"),TEXT("영웅의 현재 위치에서 새 지형을 밝힙니다.")},
	{TEXT("바람길 장화"),TEXT("최대 이동력 +1, 정찰 시야 +400"),TEXT("착용한 자리에서 더 멀리 지형을 밝힙니다.")},
	{TEXT("갈고리 밧줄"),TEXT("공성전에서 적의 첫 공격 1.5초 지연"),TEXT("토란의 공성 부대와 함께 써 보세요.")},
	{TEXT("제비꽃 연고"),TEXT("시전 시 아군 각 부대의 부상자 완치"),TEXT("전사자는 돌아오지 않습니다.")},
	{TEXT("홍상단 주머니"),TEXT("지휘한 전투 승리 시 6골드 획득"),TEXT("공로금과 원정 계약을 함께 받을 수 있습니다.")},
	{TEXT("붉은 깃 투구"),TEXT("근접 부대 공격 +1"),TEXT("보르의 담금질과 함께 앞줄을 강화합니다.")},
	{TEXT("올빼미 가면"),TEXT("정찰 시야 +600, 원거리 사거리 +15"),TEXT("정찰과 원거리 교전에 모두 유리합니다.")},
	{TEXT("여덟 방울 두건"),TEXT("주문 시전 시 적 전체의 다음 공격 0.7초 지연"),TEXT("메아리 종으로 두 번 울릴 수 있습니다.")},
	{TEXT("태엽 왕관"),TEXT("도시 주문 학습비 8골드 할인"),TEXT("노아의 할인도 함께 적용됩니다.")},
	{TEXT("강철 군화"),TEXT("근접 병사 1명당 체력 +4"),TEXT("달려드는 적에게 맞설 때 신으세요.")},
	{TEXT("해류 장화"),TEXT("하루 첫 승리 후 이동력 2 회복"),TEXT("연어 노와 함께 쓰면 한 번에 5 회복합니다.")},
	{TEXT("그늘 신발"),TEXT("퇴각 시간 1초, 최대 이동력 +1"),TEXT("퇴각이 허용되는 낮 전투에서만 빠져나옵니다.")},
	{TEXT("맹약의 사슬갑옷"),TEXT("두 도시 이상 병력을 섞으면 전군 체력 +6"),TEXT("다른 도시 출신의 수비대가 합류해도 발동합니다.")}
};
constexpr FGiftText ProvisionText[]={
	{TEXT("후원금"),TEXT("공유 금고에 18골드"),TEXT("남은 금액은 다음 날에도 보관합니다.")},
	{TEXT("연구 일지"),TEXT("공유 금고에 연구 1개"),TEXT("마법 건물과 주문을 준비하세요.")},
	{TEXT("기도문"),TEXT("공유 금고에 기적 1개"),TEXT("신앙 건물에 사용할 수 있습니다.")},
	{TEXT("붉은 매듭"),TEXT("공유 금고에 부적 1개"),TEXT("주술 건물에 사용할 수 있습니다.")},
	{TEXT("청동 파편"),TEXT("공유 금고에 유물 1개"),TEXT("고대 건물에 사용할 수 있습니다.")}
};
static_assert(UE_ARRAY_COUNT(TalentText)==int(EHeroTalent::Count));
static_assert(UE_ARRAY_COUNT(GearText)==int(EHeroGear::Discovery));

const FGiftText& Describe(FHeroCard Card)
{
	check(Card.Index>=0);
	switch (Card.Kind)
	{
	case EHeroGift::Talent: check(Card.Index<int(UE_ARRAY_COUNT(TalentText))); return TalentText[Card.Index];
	case EHeroGift::Gear: check(Card.Index<int(UE_ARRAY_COUNT(GearText))); return GearText[Card.Index];
	default: check(Card.Kind==EHeroGift::Supply && Card.Index<int(UE_ARRAY_COUNT(ProvisionText))); return ProvisionText[Card.Index];
	}
}
}

static_assert(int(EHeroGear::Fang)-int(EHeroGear::Discovery)==int(EDiscovery::None));

EHeroGear FHeroCard::Find(EDiscovery Kind)
{
	return Kind<EDiscovery::None ? EHeroGear(int(EHeroGear::Discovery)+int(Kind)) : EHeroGear::Count;
}

EKitSlot FHeroCard::Slot(EHeroGear Item)
{
	using S=EKitSlot;
	static constexpr S Parts[]={
		S::Weapon,S::Weapon,S::Weapon,S::Weapon,S::Offhand,S::Armor,S::Armor,S::Armor,
		S::Charm,S::Charm,S::Charm,S::Charm,S::Boots,S::Offhand,S::Offhand,S::Offhand,
		S::Helm,S::Helm,S::Helm,S::Helm,S::Boots,S::Boots,S::Boots,S::Armor,
		// Spring, Beacon, Caravan, Tablet, Ferry, Post, Hunt, Shelf, Light, Anvil, Sleep, Orchard
		S::Boots,S::Offhand,S::Offhand,S::Charm,S::Offhand,S::Charm,S::Charm,S::Charm,
		S::Offhand,S::Charm,S::Offhand,S::Charm,S::Charm,S::Offhand
	};
	static_assert(UE_ARRAY_COUNT(Parts)==int(EHeroGear::Count));
	return Item<EHeroGear::Count ? Parts[int(Item)] : EKitSlot::Count;
}

FString FHeroCard::Title() const
{
	if (Kind==EHeroGift::Gear && Index>=int(EHeroGear::Discovery))
	{
		if (Index==int(EHeroGear::Fang)) return TEXT("늑대 송곳니");
		if (Index==int(EHeroGear::EchoBell)) return TEXT("메아리 종");
		return FRealm::DiscoveryInfo(EDiscovery(Index-int(EHeroGear::Discovery))).Item;
	}
	return Kind==EHeroGift::Spell ? FHeroProfile::Get(EHeroId(Index)).Spell : Describe(*this).Name;
}

FString FHeroCard::Effect() const
{
	if (Kind==EHeroGift::Gear && Index>=int(EHeroGear::Discovery))
	{
		if (Index==int(EHeroGear::Fang)) return TEXT("지휘하는 모든 부대의 공격력 +1");
		if (Index==int(EHeroGear::EchoBell)) return TEXT("첫 시전 5초 뒤 주문을 한 번 더 시전");
		return FRealm::DiscoveryInfo(EDiscovery(Index-int(EHeroGear::Discovery))).Passive;
	}
	return Kind==EHeroGift::Spell ? FHeroProfile::Get(EHeroId(Index)).Effect : Describe(*this).Effect;
}

FString FHeroCard::Hint() const
{
	if (Kind==EHeroGift::Gear && Index>=int(EHeroGear::Discovery))
	{
		if (Index==int(EHeroGear::Fang)) return TEXT("늑대 소굴에서 획득합니다. 늑대 망토와 어울립니다.");
		if (Index==int(EHeroGear::EchoBell)) return TEXT("검은 종탑 정상에서 획득합니다. 회중시계와 함께 쓰면 3초만 기다립니다.");
		return FString(FRealm::DiscoveryInfo(EDiscovery(Index-int(EHeroGear::Discovery))).Place)+TEXT("에서 얻은 장비입니다.");
	}
	if (Kind!=EHeroGift::Spell) return Describe(*this).Hint;
	return FString(FHeroProfile::Get(EHeroId(Index)).Name)+TEXT("의 주문입니다. 고유 주문과 횟수를 공유합니다.");
}

const TCHAR* FHeroCard::SlotName(EKitSlot Slot)
{
	static constexpr const TCHAR* Names[]={TEXT("투구"),TEXT("무기"),TEXT("갑옷"),TEXT("신발"),TEXT("장신구"),TEXT("보조 장비")};
	static_assert(UE_ARRAY_COUNT(Names)==int(EKitSlot::Count));
	check(Slot<EKitSlot::Count);
	return Names[int(Slot)];
}

EKitSlot FHeroCard::Favored(EHeroSource Cause)
{
	using S=EKitSlot;
	static constexpr S Preferred[]={S::Count,S::Armor,S::Charm,S::Weapon,S::Boots,S::Helm};
	static_assert(UE_ARRAY_COUNT(Preferred)==int(EHeroSource::Count));
	return Cause<EHeroSource::Count ? Preferred[int(Cause)] : S::Count;
}

FString FHeroCard::FindAt(EHeroGear Item)
{
	if (Item>=EHeroGear::Count) return {};
	if (Item==EHeroGear::Fang) return TEXT("늑대 소굴을 토벌하면 확정 획득");
	if (Item==EHeroGear::EchoBell) return TEXT("검은 종탑 3층을 돌파하면 확정 획득");
	if (Item>=EHeroGear::Discovery)
	{
		const auto& D=FRealm::DiscoveryInfo(EDiscovery(int(Item)-int(EHeroGear::Discovery)));
		return FString(D.Place)+TEXT("에서 장비 선택");
	}
	const auto Part=Slot(Item);
	for (int I=1;I<int(EHeroSource::Count);++I)
	{
		const auto Cause=EHeroSource(I);
		if (Favored(Cause)!=Part) continue;
		const auto Place=Cause==EHeroSource::Belfry ? TEXT("종탑 2층 이상 정산") : Cause==EHeroSource::Den ? TEXT("늑대 소굴 토벌") :
			Cause==EHeroSource::Temple ? TEXT("성물 수호대 격파") : Source(Cause);
		return FString(Place)+TEXT(" 시 ")+SlotName(Part)+TEXT(" 우선");
	}
	return TEXT("레벨업 또는 전투 전리품에서 무작위 등장");
}

FString FHeroCard::Category() const
{
	switch (Kind)
	{
	case EHeroGift::Talent: return TEXT("특성");
	case EHeroGift::Spell: return TEXT("전투 주문");
	case EHeroGift::Gear: return SlotName(Slot(EHeroGear(Index)));
	default: return TEXT("보급");
	}
}

const TCHAR* FHeroCard::Source(EHeroSource Cause)
{
	static constexpr const TCHAR* Names[]={TEXT("레벨 상승"),TEXT("늑대 소굴"),TEXT("성물 수호대"),TEXT("성 첫 점령"),TEXT("검은 종탑"),TEXT("방어전 승리")};
	static_assert(UE_ARRAY_COUNT(Names)==int(EHeroSource::Count));
	check(Cause<EHeroSource::Count);
	return Names[int(Cause)];
}
}
