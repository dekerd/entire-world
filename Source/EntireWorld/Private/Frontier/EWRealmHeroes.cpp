#include "EW/Frontier/EWRealmHeroes.h"
#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
const FHeroProfile& FHeroProfile::Get(EHeroId Id)
{
	static constexpr FHeroProfile Profiles[]={
		{TEXT("레온"),TEXT("연합의 기수"),TEXT("세 도시 이상이 함께 싸우면 전군 공격 +1"),TEXT("위압"),TEXT("모든 적의 다음 공격을 3초 늦춘다")},
		{TEXT("세린"),TEXT("초원의 길잡이"),TEXT("정찰 시야 +600"),TEXT("가속"),TEXT("아군의 공격 간격과 남은 대기 시간 −35%")},
		{TEXT("아린"),TEXT("매의 눈"),TEXT("원거리 부대 사거리 +45"),TEXT("바람시위"),TEXT("아군 원거리 부대가 즉시 준비되고 사거리 +80")},
		{TEXT("보르"),TEXT("용광로지기"),TEXT("근접 병사 한 명당 체력 +5"),TEXT("담금질"),TEXT("모든 근접 아군의 공격 +2, 1인당 체력 +6")},
		{TEXT("연화"),TEXT("방울 무당"),TEXT("주술 도시 출신 병사의 공격 +2"),TEXT("혼불 잔치"),TEXT("전군 공격 +1, 양측 전사자 3명마다 +1 더해 최대 +4")},
		{TEXT("카디르"),TEXT("사막의 거상"),TEXT("지휘한 전투에서 승리할 때마다 6골드"),TEXT("현상 수배"),TEXT("최대 인원인 적 부대 6초 지연, 승리 시 8골드")},
		{TEXT("미레"),TEXT("해협의 선장"),TEXT("최대 이동력 +2"),TEXT("역류"),TEXT("적 전열을 210 밀어낸다. 군주는 대신 3초 지연")},
		{TEXT("소목"),TEXT("걷는 숲"),TEXT("지도력 +4"),TEXT("덩굴 늪"),TEXT("적의 이동 속도를 7초간 절반으로 줄이고 원거리 적 2초 지연")},
		{TEXT("시엘"),TEXT("여명의 방패"),TEXT("야간 방어 때 병사 체력 +12%"),TEXT("새벽의 성벽"),TEXT("살아 있는 아군 한 명당 현재 체력과 최대 체력 +12")},
		{TEXT("라칸"),TEXT("마지막 배웅"),TEXT("승리 시 의무실 치료 후 전사자 1명 추가 구조"),TEXT("영혼 저울"),TEXT("아군 부상자 완치, 적 선두에 18 + 양측 전사자당 3 피해")},
		{TEXT("노아"),TEXT("별을 읽는 눈"),TEXT("도시 마법 학습비 −10골드"),TEXT("정지 예언"),TEXT("공격이 가장 빨리 준비되는 적 두 부대를 4.5초 지연")},
		{TEXT("토란"),TEXT("산문 파괴자"),TEXT("적 도시를 공격할 때 전군 공격 +2"),TEXT("성문 파쇄"),TEXT("체력 최대인 적에 30 + 인원 × 4 피해, 군주·상한 78")},
		{TEXT("유라"),TEXT("불씨 수집가"),TEXT("화약 투척병과 불눈 병종의 공격 +3"),TEXT("불씨 비"),TEXT("적이 가장 밀집한 곳의 반경 170에 부대당 24 피해")},
		{TEXT("비안"),TEXT("달의 기록관"),TEXT("달빛 낙하의 준비와 공격 간격 −18%"),TEXT("만월"),TEXT("가장 오래 기다릴 아군이 즉시 준비되고 공격 간격 −25%")},
		{TEXT("오르바"),TEXT("늪의 조련사"),TEXT("길들인 야생 부대의 공격 +3"),TEXT("무리의 포효"),TEXT("근접 아군 공격 간격 −30%, 야생 부대는 추가로 즉시 준비")},
		{TEXT("헤다"),TEXT("설원 사냥꾼"),TEXT("적 원거리 부대의 첫 공격 1초 지연"),TEXT("백야"),TEXT("적의 공격 간격 +30%, 4초간 이동 속도 절반")},
		{TEXT("레브"),TEXT("태엽 기술자"),TEXT("고대 도시 출신 병사의 공격 간격 −15%"),TEXT("시계 역전"),TEXT("아군 대기 시간을 2초 줄이고 적의 공격은 1.5초 지연")},
		{TEXT("니샤"),TEXT("밤의 척후"),TEXT("낮 전투에서 퇴각 시간 3초 → 1초"),TEXT("그림자 칼날"),TEXT("체력 비율이 가장 낮은 적에게 36 피해, 절반 이하면 72")}
	};
	static_assert(UE_ARRAY_COUNT(Profiles)==Count);
	check(Id<EHeroId::Count);
	return Profiles[int(Id)];
}

int FRealm::FindHero(EHeroId Id) const
{
	for (int I=0;I<HeroCount;++I) if (Leaders[I].Id==Id) return I;
	return INDEX_NONE;
}

int FRealm::Candidate() const
{
	// A first conquest supplies a second commander if the player has not already hired one.
	return HeroCount==1 ? int(EHeroId::Serin) : INDEX_NONE;
}

void FRealm::RefreshTaverns()
{
	Taverns.SetNum(Cities.Num());
	for (int City=0;City<Cities.Num();++City)
	{
		auto& Board=Taverns[City];
		if (Board.Week!=Week())
		{
			const auto Previous=Board;
			Board=FTavern{};
			Board.Week=Week();
			const auto Local=HashCombine(uint32(HeroSeed),HashCombine(0xc35a4bd1u,uint32(City)));
			FRandomStream Roll(int32(HashCombine(Local,uint32(Board.Week))));
			for (int Id=1;Id<FHeroProfile::Count;++Id)
				if (FindHero(EHeroId(Id))==INDEX_NONE) Board.Order.Add(Id);
			for (int I=Board.Order.Num()-1;I>0;--I) Board.Order.Swap(I,Roll.RandRange(0,I));
			// Prefer new faces, but never leave an empty seat if the only remaining
			// eligible candidates were already on display last week.
			Board.Order.StableSort([&](int A,int B){return !Previous.Contains(A) && Previous.Contains(B);});
		}
		for (int& Id:Board.Seats)
			if (Id>=0 && FindHero(EHeroId(Id))!=INDEX_NONE) Id=INDEX_NONE;
		for (int& Id:Board.Seats)
		{
			if (Id!=INDEX_NONE) continue;
			for (int Next:Board.Order)
			{
				if (Board.Contains(Next) || FindHero(EHeroId(Next))!=INDEX_NONE) continue;
				Id=Next;
				break;
			}
		}
	}
}

bool FRealm::CanHire(int City,int Profile) const
{
	return !Title && Phase==ERoundStage::Manage && !Transition.Active() && EncounterHero<0 && Ending==ERealmEnding::None &&
		Cities.IsValidIndex(City) && Cities[City].Friendly && Profile>0 && Profile<FHeroProfile::Count &&
		Taverns.IsValidIndex(City) && Taverns[City].Week==Week() && Taverns[City].Contains(Profile) &&
		FindHero(EHeroId(Profile))==INDEX_NONE && Wealth>=HireGold;
}

void FRealm::JoinHero(int City,EHeroId Id)
{
	check(FindHero(Id)==INDEX_NONE && Id<EHeroId::Count);
	const int Hero=HeroCount;
	if (!Leaders.IsValidIndex(Hero)) Leaders.AddDefaulted();
	auto& H=Leaders[Hero];
	H=FCommander{};
	H.Id=Id;
	H.Name=H.Profile().Name;
	H.RefreshMovement();
	const auto Center=Cities[City].At;
	// Space out arrivals and keep their exact travel origins even in a visitor group.
	double Space=-1;
	for (int Side=0;Side<18;++Side)
	{
		const auto At=FRealmGlobe::Canonical(Center+FVector2D(550.,0).GetRotated(Side*20.));
		double Nearest=DBL_MAX;
		for (int I=0;I<HeroCount;++I) Nearest=FMath::Min(Nearest,FRealmGlobe::Distance(At,Leaders[I].At));
		if (Nearest>Space) { Space=Nearest; H.At=At; }
	}
	++HeroCount;
	RefreshTaverns();
	RewardHero=Hero;
	RewardIcon=14;
	Reward=H.Name+TEXT(" 합류");
	RewardTime=3;
	RevealField();
}

FRealmVisitors::FRealmVisitors(const FRealm& Realm)
{
	for (int& Town:TownOf) Town=INDEX_NONE;
	Counts.SetNumZeroed(Realm.Cities.Num());
	for (int I=0;I<Realm.HeroCount;++I)
		for (int City=0;City<Realm.Cities.Num();++City)
			if (Realm.IsVisitor(City,I))
			{
				TownOf[I]=City;
				++Counts[City];
				break;
			}
}

int FRealm::NextVisitor(int City,int Current) const
{
	if (!Cities.IsValidIndex(City) || !Cities[City].Friendly || !HasHero(Current)) return INDEX_NONE;
	for (int Step=1;Step<HeroCount;++Step)
	{
		const int Other=(Current+Step)%HeroCount;
		if (IsVisitor(City,Other)) return Other;
	}
	return INDEX_NONE;
}
}
