#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
const FCityBlueprint& FCityBlueprint::For(int Family)
{
	static constexpr FCityBlueprint Plans[]={
		{{TEXT("사슴성채"),TEXT("개척농장"),TEXT("근위훈련소"),TEXT("장터"),TEXT("왕립성당"),TEXT("상단회관"),TEXT("기사단마당"),TEXT("대수로"),TEXT("태양궁")},
			{{TEXT("개척민 조합"),1,EGuild::Settlers},{TEXT("왕실 수비대"),2,EGuild::Militia}}},
		{{TEXT("달의샘"),TEXT("마력우물"),TEXT("달빛학당"),TEXT("약초시장"),TEXT("천문대"),TEXT("수정정원"),TEXT("증폭회랑"),TEXT("별빛수로"),TEXT("만월궁")},
			{{TEXT("은빛 서고"),3,EGuild::Scholars},{TEXT("공명 첨탑"),2,EGuild::Focus}}},
		{{TEXT("산의문"),TEXT("광부마을"),TEXT("석갑병영"),TEXT("노점거리"),TEXT("대장간"),TEXT("철제련소"),TEXT("공성공방"),TEXT("수차방앗간"),TEXT("전설의용광로")},
			{{TEXT("룬 갑옷 공방"),2,EGuild::Armor},{TEXT("강철 주조소"),4,EGuild::Alloy}}},
		{{TEXT("백마관"),TEXT("사육장"),TEXT("기병대"),TEXT("교역마당"),TEXT("마상교실"),TEXT("길잡이회관"),TEXT("왕실연무장"),TEXT("초원수로"),TEXT("바람왕좌")},
			{{TEXT("봉화 역로"),1,EGuild::Relay},{TEXT("왕의 대상단"),3,EGuild::Caravan}}},
		{{TEXT("별의계단"),TEXT("구름정원"),TEXT("별지기초소"),TEXT("천구시장"),TEXT("관측탑"),TEXT("은하서고"),TEXT("잔향학당"),TEXT("운하교"),TEXT("별무리왕궁")},
			{{TEXT("멀리보는 탑"),2,EGuild::Scouts},{TEXT("별지도 조합"),3,EGuild::Scholars}}},
		{{TEXT("잿빛화로"),TEXT("재의정원"),TEXT("잿불병영"),TEXT("참숯시장"),TEXT("불씨예배당"),TEXT("성유창고"),TEXT("장작전당"),TEXT("정화수로"),TEXT("꺼지지않는불")},
			{{TEXT("불씨 구호소"),1,EGuild::Recovery},{TEXT("화로 대장간"),4,EGuild::Alloy}}},
		{{TEXT("검은눈"),TEXT("거울못"),TEXT("시선문"),TEXT("반영시장"),TEXT("예언소"),TEXT("물거울방"),TEXT("비밀결사"),TEXT("밤의수로"),TEXT("심연왕좌")},
			{{TEXT("감시자의 눈"),2,EGuild::Hunt},{TEXT("거울 각인실"),4,EGuild::Runes}}},
		{{TEXT("산문"),TEXT("닥나무밭"),TEXT("접지연무장"),TEXT("종이시장"),TEXT("화첩서당"),TEXT("먹물방앗간"),TEXT("천겹누각"),TEXT("구름다리"),TEXT("봉황화실")},
			{{TEXT("접힌 지름길"),1,EGuild::Relay},{TEXT("먼 산의 서재"),4,EGuild::Scouts}}},
		{{TEXT("베틀성"),TEXT("뽕밭"),TEXT("실감개"),TEXT("담화시장"),TEXT("거미서고"),TEXT("비단전당"),TEXT("그물뜰"),TEXT("은실다리"),TEXT("이야기궁전")},
			{{TEXT("직조 길드"),3,EGuild::Exchange},{TEXT("이야기 공방"),2,EGuild::Runes}}},
		{{TEXT("문턱궁"),TEXT("버섯마을"),TEXT("걸음마당"),TEXT("약초장"),TEXT("깃털의원"),TEXT("목조공방"),TEXT("이웃집단"),TEXT("긴다리수로"),TEXT("겨울궁전")},
			{{TEXT("걷는 구호원"),2,EGuild::Recovery},{TEXT("새집 정착소"),1,EGuild::Settlers}}},
		{{TEXT("갈고리문"),TEXT("물풀밭"),TEXT("꼬리연습장"),TEXT("나루장"),TEXT("강의학교"),TEXT("부교창고"),TEXT("어부회관"),TEXT("강둑수문"),TEXT("강왕의궁")},
			{{TEXT("나룻배 조합"),3,EGuild::Caravan},{TEXT("꼬리 추적대"),2,EGuild::Hunt}}},
		{{TEXT("고래굴"),TEXT("조개양식장"),TEXT("뼈초소"),TEXT("등불시장"),TEXT("심해등대"),TEXT("갈비뼈부두"),TEXT("덫의전당"),TEXT("밀물수문"),TEXT("심해연회장")},
			{{TEXT("인양꾼 길드"),3,EGuild::Exchange},{TEXT("한입 사냥대"),2,EGuild::Wild}}},
		{{TEXT("별돛항"),TEXT("소금밭"),TEXT("경계초소"),TEXT("항해시장"),TEXT("해도학당"),TEXT("돛제작소"),TEXT("사격갑판"),TEXT("별운하"),TEXT("수평선궁전")},
			{{TEXT("등대지기 탑"),2,EGuild::Scouts},{TEXT("항로 조합"),3,EGuild::Caravan}}},
		{{TEXT("이빨성문"),TEXT("고철터"),TEXT("철갑막사"),TEXT("고물시장"),TEXT("쇳물학교"),TEXT("못창고"),TEXT("강철주조실"),TEXT("풀무수차"),TEXT("용광로심장")},
			{{TEXT("쇠니 갑주방"),1,EGuild::Armor},{TEXT("대식가 우리"),2,EGuild::Wild}}},
		{{TEXT("가시문"),TEXT("독초밭"),TEXT("쐐기병영"),TEXT("사막장"),TEXT("침술원"),TEXT("가시회관"),TEXT("독침연무장"),TEXT("모래수로"),TEXT("전갈왕궁")},
			{{TEXT("관통 사격대"),2,EGuild::Scouts},{TEXT("독침 공방"),4,EGuild::Alloy}}},
		{{TEXT("비늘성"),TEXT("늪지농장"),TEXT("목의요새"),TEXT("늪장터"),TEXT("재생당"),TEXT("독샘창고"),TEXT("아홉훈련장"),TEXT("잿물수로"),TEXT("불사성소")},
			{{TEXT("재생 온실"),1,EGuild::Recovery},{TEXT("비늘 주조소"),4,EGuild::Armor}}},
		{{TEXT("낮잠문"),TEXT("꿈의과수원"),TEXT("밤지기초소"),TEXT("베개시장"),TEXT("꿈먹이방"),TEXT("수면공방"),TEXT("기억회랑"),TEXT("밤안개수로"),TEXT("아침궁전")},
			{{TEXT("꿈꾸는 조합"),3,EGuild::Exchange},{TEXT("잠의 사육장"),1,EGuild::Wild}}},
		{{TEXT("저울문"),TEXT("갈대밭"),TEXT("추적학교"),TEXT("추시장"),TEXT("심판당"),TEXT("깃털금고"),TEXT("판결회랑"),TEXT("저승수로"),TEXT("최후의법정")},
			{{TEXT("장부 서고"),3,EGuild::Scholars},{TEXT("추격 집행대"),2,EGuild::Hunt}}},
		{{TEXT("불씨문"),TEXT("잿빛숲"),TEXT("눈초소"),TEXT("잔불시장"),TEXT("야광탑"),TEXT("불꽃창고"),TEXT("빛의사당"),TEXT("용암수로"),TEXT("불사조왕좌")},
			{{TEXT("야광 사냥터"),2,EGuild::Focus},{TEXT("눈불 각인실"),4,EGuild::Runes}}},
		{{TEXT("거꾸로문"),TEXT("발자국밭"),TEXT("숲길초소"),TEXT("덩굴장터"),TEXT("발자취당"),TEXT("나무꾼집"),TEXT("사냥꾼뜰"),TEXT("뿌리수로"),TEXT("붉은볏궁")},
			{{TEXT("미로 안내소"),1,EGuild::Relay},{TEXT("발자국 추적대"),2,EGuild::Hunt}}},
		{{TEXT("씨앗거목"),TEXT("묘목밭"),TEXT("수관둥지"),TEXT("열매장"),TEXT("날개서당"),TEXT("과수회관"),TEXT("씨앗지기별채"),TEXT("이슬운하"),TEXT("생명의수관")},
			{{TEXT("정원사 조합"),1,EGuild::Settlers},{TEXT("열매 상단"),3,EGuild::Exchange}}},
		{{TEXT("세갈래문"),TEXT("잿빛목장"),TEXT("사슬병영"),TEXT("뼈시장"),TEXT("문지기당"),TEXT("지하창고"),TEXT("파수꾼회관"),TEXT("용암수문"),TEXT("세머리왕좌")},
			{{TEXT("삼중 방벽"),2,EGuild::Militia},{TEXT("검은 갑주방"),4,EGuild::Armor}}}
	};
	static_assert(UE_ARRAY_COUNT(Plans)>=Atlas::End);
	check(Family>=0 && Family<Atlas::End);
	return Plans[Family];
}

const TCHAR* FCityBlueprint::Benefit(EGuild Craft)
{
	switch (Craft)
	{
	case EGuild::Settlers: return TEXT("매일 인구 +3명 · 경작지 주민 1명 수성");
	case EGuild::Militia: return TEXT("1·2단계 정규병 체력 +4");
	case EGuild::Exchange: return TEXT("영지마다 매일 2골드 · 최대 6골드");
	case EGuild::Focus: return TEXT("정규병 공격 간격 10% 감소");
	case EGuild::Armor: return TEXT("근접 부대 체력 +5");
	case EGuild::Alloy: return TEXT("모든 부대 공격력 +1");
	case EGuild::Relay: return TEXT("방문 시 그날의 이동력 +2");
	case EGuild::Caravan: return TEXT("매일 교역 수입 +4골드");
	case EGuild::Scholars: return TEXT("3~5단계 학파 건설비 12골드 절약");
	case EGuild::Recovery: return TEXT("승리 시 손실 6명당 1명 복귀 · 치유원과 함께 3명당 1명");
	case EGuild::Hunt: return TEXT("근접 부대 공격 간격 12% 감소");
	case EGuild::Wild: return TEXT("야생 부대 체력 +6 · 공격력 +1");
	case EGuild::Scouts: return TEXT("원거리 부대 사거리 +45");
	case EGuild::Runes: return TEXT("3단계 이상 정규병 공격력 +2");
	default: return TEXT("길드가 없습니다");
	}
}

EGuild FRealm::GuildCraft(int City) const
{
	if (!Cities.IsValidIndex(City)) return EGuild::None;
	const int Node=Works[City].GuildNode();
	if (!Works[City].Has(Node)) return EGuild::None;
	return Blueprint(City).Choices[Node-FCityBlueprint::Guild].Craft;
}

bool FRealm::CanCallResident(int City) const
{
	return Cities.IsValidIndex(City) && Cities[City].Friendly && Works[City].Available()>0 &&
		UsesCraft(City,EGuild::Settlers) && Yield(City).Cultivated;
}

int FRealm::Partner(int City) const
{
	if (!Cities.IsValidIndex(City) || !Cities[City].Friendly) return INDEX_NONE;
	for (const auto& Pact:Pacts)
	{
		const int Other=Pact.Other(City);
		if (Cities.IsValidIndex(Other) && Cities[Other].Friendly) return Other;
	}
	return INDEX_NONE;
}

bool FRealm::UsesCraft(int City,EGuild Craft) const
{
	return Craft!=EGuild::None && (GuildCraft(City)==Craft || GuildCraft(Partner(City))==Craft);
}

FString FRealm::PactBlock(int City,int Other) const
{
	if (Title || Transition.Active() || Phase!=ERoundStage::Manage || EncounterHero>=0 ||
		!Cities.IsValidIndex(City) || !Cities.IsValidIndex(Other) || City==Other ||
		!Cities[City].Friendly || !Cities[Other].Friendly) return TEXT("아군 도시 필요");
	if (Works[City].TradeFromDay>Round || Works[Other].TradeFromDay>Round) return TEXT("내일 협약 가능");
	if (Partner(City)==Other) return TEXT("협약 유지 중");
	if (Partner(City)>=0 || Partner(Other)>=0) return TEXT("다른 도시와 협약 중");
	if (GuildCraft(City)==EGuild::None || GuildCraft(Other)==EGuild::None) return TEXT("두 길드 완공 필요");
	if (GuildCraft(City)==GuildCraft(Other)) return TEXT("같은 기술 보유");
	return {};
}

bool FRealm::SignPact(int City,int Other)
{
	if (!PactBlock(City,Other).IsEmpty()) return false;
	Pacts.Add(FTradePact{City,Other});
	Started=true;
	return true;
}

bool FRealm::EndPact(int City)
{
	const int Other=Partner(City);
	if (Other<0 || Title || Phase!=ERoundStage::Manage || Transition.Active() || EncounterHero>=0) return false;
	Pacts.RemoveAll([City](const auto& Pact){ return Pact.Other(City)!=INDEX_NONE; });
	Works[City].TradeFromDay=Works[Other].TradeFromDay=Round+1;
	return true;
}

FString FRealm::BuildingBenefit(int City,int Node) const
{
	if (FCityBlueprint::IsGuild(Node))
		return FCityBlueprint::Benefit(Blueprint(City).Choices[Node-FCityBlueprint::Guild].Craft);
	if (FCityBlueprint::IsDistrict(Node)) return DistrictInfo(Node).Benefit;
	switch (Node)
	{
	case 0: return TEXT("도시의 중심 · 주민 10명당 매일 1골드");
	case 1: return TEXT("기본 인구 증가량 3 → 6명 / 턴");
	case 2: return TEXT("두 건물을 완성하면 2단계 병력 모집");
	case 3: return TEXT("외곽과 영지의 2단계 개발 해금");
	case 5: return TEXT("4단계 승급에 필요한 생산 시설");
	case 7: return TEXT("기본 인구 증가량 6 → 12명 / 턴");
	default: return FString::Printf(TEXT("두 건물을 완성하면 %d단계 병력 모집"),Node/2+1);
	}
}
}
