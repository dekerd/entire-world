#include "EW/Frontier/EWRealmAtlas.h"
#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
namespace Atlas
{
const FOrigin& Origin(int Family)
{
	static const FOrigin Places[]={
		{TEXT("브랜포드"),TEXT("근접 보병"),1,23,1,-1,TEXT("별빛 성소"),TEXT("태양의 성배"),TEXT("수호의 빛"),TEXT("체력 +10%  ·  전열 보호 거리 +40%")},
		{TEXT("달샘"),TEXT("원거리 화력"),2,14,4,-1,TEXT("월식의 정원"),TEXT("초승달의 눈물"),TEXT("달의 칼날"),TEXT("공격 +2  ·  첫 달빛 준비 시간 −25%")},
		{TEXT("돌마루"),TEXT("중장 보병"),3,15,3,0,TEXT("심층의 전당"),TEXT("산의 심장"),TEXT("진군"),TEXT("간격 −10%  ·  첫 분쇄 시 표적 +3명 판정")},
		{TEXT("왕의 관문"),TEXT("기동 돌격"),2,15,3,-1,TEXT("바람길 초소"),TEXT("왕의 은박차"),TEXT("질풍의 길"),TEXT("측면 돌파 시 공격 지연 1초 → 2초")},
		{TEXT("별의 첨탑"),TEXT("원거리 지원"),2,16,4,-1,TEXT("별자리 회랑"),TEXT("쌍성의 수정"),TEXT("별의 잔향"),TEXT("재현 위력 50% → 75%")},
		{TEXT("잿빛 성소"),TEXT("근접 강타"),2,12,3,-1,TEXT("꺼진 화로"),TEXT("첫 불씨"),TEXT("잿불의 서약"),TEXT("불씨가 3초 대신 2초 뒤에 피어남")},
		{TEXT("심연의 눈"),TEXT("근접 기사"),3,12,3,2,TEXT("검은 거울"),TEXT("잠든 자의 눈동자"),TEXT("시선의 매듭"),TEXT("시선 준비 2초 → 1.5초")},
		{TEXT("두루재"),TEXT("전열 접기"),2,12,3,-1,TEXT("백지 폭포"),TEXT("먼 산의 첫 장"),TEXT("산수접기"),TEXT("접을 수 있는 폭 180 → 300")},
		{TEXT("매듭성"),TEXT("피해 연결"),3,14,3,0,TEXT("끊어진 결말"),TEXT("마지막 금실"),TEXT("공동 운명"),TEXT("실에 전해지는 피해 35% → 55%")},
		{TEXT("새발궁"),TEXT("전열 교대"),4,12,2,1,TEXT("잠든 문턱"),TEXT("세 번째 열쇠"),TEXT("긴 다리"),TEXT("구출 거리 390 → 650")},
		{TEXT("손끝나루"),TEXT("꼬리 견인"),2,14,3,-1,TEXT("잠긴 선착장"),TEXT("잡히지 않는 반지"),TEXT("깊은 손"),TEXT("꼬리가 당기는 거리 430 → 650")},
		{TEXT("고래턱"),TEXT("매복 포식"),3,15,3,1,TEXT("흰 갈비 동굴"),TEXT("섬의 어금니"),TEXT("심해 만찬"),TEXT("뼈고래의 입 반경 185 → 235")},
		{TEXT("별돛섬"),TEXT("경계 사격"),4,12,3,3,TEXT("별이 새는 바다"),TEXT("수평선의 알"),TEXT("밤하늘 항로"),TEXT("경계 너머 사격 위력 +50%")},
		{TEXT("쇠울"),TEXT("근접 반격"),2,14,3,-1,TEXT("녹슨 밥그릇"),TEXT("첫 쇠붙이"),TEXT("용광로 이빨"),TEXT("저장할 이빨 3개 → 5개")},
		{TEXT("가시왕관"),TEXT("직선 관통"),3,15,3,2,TEXT("전갈자리 둥지"),TEXT("꼬리의 별"),TEXT("쐐기바람"),TEXT("관통 피해 60% → 90%")},
		{TEXT("아홉목"),TEXT("다중 공격"),4,12,2,0,TEXT("잿물 분화구"),TEXT("꺼지지 않는 목숨"),TEXT("갈라지는 목"),TEXT("자라난 머리의 위력 50% → 75%")},
		{TEXT("잠장터"),TEXT("첫 타격 흡수"),2,12,3,-1,TEXT("반쯤 꾼 꿈"),TEXT("아침의 베개"),TEXT("단잠"),TEXT("삼킬 피해 한도 1인당 8 → 13")},
		{TEXT("검은 저울"),TEXT("부상자 추격"),3,15,3,2,TEXT("깃털의 뜰"),TEXT("두근거리는 추"),TEXT("저무는 재판"),TEXT("판결 기준 체력 35% → 50%")},
		{TEXT("눈불숲"),TEXT("불길 추적"),4,12,3,3,TEXT("재 속의 눈"),TEXT("밤을 비추는 비늘"),TEXT("야광"),TEXT("불길 반경 130 → 175")},
		{TEXT("뒤꿈치골"),TEXT("발길 되감기"),2,14,3,-1,TEXT("떠난 자의 샛길"),TEXT("거꾸로 난 발굽"),TEXT("되밟는 산길"),TEXT("되돌리는 거리 260 → 410")},
		{TEXT("만씨앗정"),TEXT("아군 회복"),3,13,3,1,TEXT("첫 빗방울의 연못"),TEXT("만종수의 깃털"),TEXT("꽃비"),TEXT("씨앗이 맺히는 반경 155 → 235")},
		{TEXT("문지기굴"),TEXT("길목 봉쇄"),4,11,2,2,TEXT("강 아래 세 문"),TEXT("아무도 쓰지 않은 열쇠"),TEXT("세 번째 문"),TEXT("문지기의 공격 지연 0.8초 → 1.4초")}
	};
	static_assert(UE_ARRAY_COUNT(Places)==End);
	check(Family>=0 && Family<End);
	return Places[Family];
}

const FLine& Line(int Family)
{
	static const FLine Lines[]={
		{ECitySkill::Fold,TEXT("접힌 산길  ·  첫 사격 때 같은 길의 후열을 끌어옴"),{
			{TEXT("접지나방"),{16,3,320,1220}},
			{TEXT("부채여우"),{27,5,335,1180}},
			{TEXT("쌍머리제비"),{40,8,350,1150}},
			{TEXT("화첩공작"),{55,12,370,1100}},
			{TEXT("천겹봉황"),{75,17,390,1050}}
		}},
		{ECitySkill::Story,TEXT("이야기실  ·  첫 표적과 그 곁의 적이 상처를 나눔"),{
			{TEXT("실타래거미"),{16,3,260,1300}},
			{TEXT("웃는탈거미"),{26,5,290,1250}},
			{TEXT("깃펜거미"),{37,7,305,1220}},
			{TEXT("책등거미"),{54,10,325,1200}},
			{TEXT("천년 이야기거미"),{72,15,350,1180}}
		}},
		{ECitySkill::Stilt,TEXT("문턱 넘기  ·  체력 절반 이하 아군과 한 번 자리를 바꿈"),{
			{TEXT("버섯집"),{29,3,85,1200}},
			{TEXT("닭발 오두막"),{50,5,90,1150}},
			{TEXT("황새방앗간"),{80,7,96,1100}},
			{TEXT("걸음산채"),{110,10,100,1050}},
			{TEXT("걷는 겨울궁전"),{159,14,110,1000}}
		}},
		{ECitySkill::Hook,TEXT("꼬리손  ·  가장 먼 적과 겨뤄 수가 적은 쪽이 끌려감"),{
			{TEXT("물갈퀴도롱뇽"),{23,3,88,1100}},
			{TEXT("손꼬리수달"),{38,5,92,1050}},
			{TEXT("아우이소틀"),{59,8,95,1000}},
			{TEXT("갈고리발톱"),{84,11,100,965}},
			{TEXT("강을 낚는 왕"),{110,15,105,925}}
		}},
		{ECitySkill::Maw,TEXT("갈비 덫  ·  적 두 부대가 입 안에 들면 함께 덮침"),{
			{TEXT("송곳조개"),{27,3,90,1200}},
			{TEXT("미끼초롱어"),{48,5,90,1170}},
			{TEXT("닻아귀"),{72,8,100,1150}},
			{TEXT("묘지뼈고래"),{108,11,105,1110}},
			{TEXT("섬고래 하프구파"),{147,15,110,1070}}
		}},
		{ECitySkill::Horizon,TEXT("하늘바다  ·  전장 위와 아래가 이어져 경계 너머로 사격"),{
			{TEXT("구름날치"),{16,3,300,1080}},
			{TEXT("별무늬가오리"),{25,5,325,1050}},
			{TEXT("날개잉어"),{39,8,340,1020}},
			{TEXT("고래꼬리붕"),{54,12,350,990}},
			{TEXT("천해곤붕"),{72,16,380,950}}
		}},
		{ECitySkill::Iron,TEXT("쇠 먹기  ·  근접 공격을 받을수록 이빨이 자라 반격 강화"),{
			{TEXT("밥풀쥐"),{27,3,83,1210}},
			{TEXT("호미멧돼지"),{46,5,86,1190}},
			{TEXT("불가사리"),{72,7,90,1160}},
			{TEXT("화로철웅"),{103,10,97,1130}},
			{TEXT("성문 먹는 불가살"),{143,14,106,1100}}
		}},
		{ECitySkill::Thorn,TEXT("꼬리 가시  ·  표적을 관통해 바로 뒤의 적도 공격"),{
			{TEXT("자수정전갈"),{17,4,312,1370}},
			{TEXT("쐐기사자"),{27,6,326,1340}},
			{TEXT("만티코어"),{41,9,340,1300}},
			{TEXT("밤날개 만티코어"),{57,13,360,1270}},
			{TEXT("가시관 제왕"),{75,18,390,1240}}
		}},
		{ECitySkill::Hydra,TEXT("갈라지는 목  ·  잃은 수만큼 다른 적도 공격, 최대 두 곳"),{
			{TEXT("잿도마뱀"),{25,3,98,1190}},
			{TEXT("쌍두독룡"),{43,5,100,1170}},
			{TEXT("삼두룡"),{68,8,105,1130}},
			{TEXT("늪 히드라"),{95,11,108,1090}},
			{TEXT("화산 히드라"),{128,16,110,1050}}
		}},
		{ECitySkill::Dream,TEXT("꿈 먹기  ·  첫 공격을 삼켜 가까운 아군의 다음 타격에 실음"),{
			{TEXT("졸음맥"),{25,3,89,1200}},
			{TEXT("잠주머니맥"),{43,4,94,1120}},
			{TEXT("바쿠"),{67,7,100,1090}},
			{TEXT("반달바쿠"),{98,10,102,1050}},
			{TEXT("영원을 삼킨 바쿠"),{135,13,110,1000}}
		}},
		{ECitySkill::Judgement,TEXT("심장 재판  ·  가까운 빈사 부대를 골라 두 배 피해"),{
			{TEXT("강둑악어"),{21,3,89,1020}},
			{TEXT("사자발악어"),{38,5,90,980}},
			{TEXT("저울아귀"),{56,7,94,950}},
			{TEXT("아미트"),{81,11,100,920}},
			{TEXT("일몰의 재판관"),{109,15,105,890}}
		}},
		{ECitySkill::Ember,TEXT("불눈  ·  첫 명중 자리에 3초간 다른 적도 태우는 불길"),{
			{TEXT("불씨벌레"),{16,3,298,1300}},
			{TEXT("등불구렁이"),{26,5,312,1270}},
			{TEXT("보이타타"),{38,8,329,1240}},
			{TEXT("눈불비룡"),{53,12,349,1200}},
			{TEXT("천눈의 태양뱀"),{73,16,366,1150}}
		}},
		{ECitySkill::Backtrack,TEXT("거꾸로 난 발굽  ·  걸어서 접근한 적 하나를 출발점 쪽으로 되돌림"),{
			{TEXT("불볏새끼노루"),{23,3,88,1010}},
			{TEXT("거꾸로산양"),{39,5,92,965}},
			{TEXT("역보산양"),{59,8,99,930}},
			{TEXT("불볏나침수"),{85,11,105,895}},
			{TEXT("발자국을 쓴 산신"),{116,15,110,855}}
		}},
		{ECitySkill::Seed,TEXT("씨앗길  ·  첫 명중 지점에 씨앗을 뿌려 그곳의 아군 또는 밀려난 적 곁의 아군을 치료"),{
			{TEXT("씨눈참새"),{17,3,302,1250}},
			{TEXT("꽃비늘매"),{28,5,320,1210}},
			{TEXT("구름꼬리새"),{41,8,336,1150}},
			{TEXT("약초날개"),{58,11,352,1100}},
			{TEXT("만종수의 시무르그"),{79,16,375,1050}}
		}},
		{ECitySkill::Threshold,TEXT("세 개의 입  ·  반경 180에 들어온 서로 다른 적 셋을 한 번씩 물고 공격을 늦춤"),{
			{TEXT("열쇠강아지"),{26,3,82,1100}},
			{TEXT("쌍문사냥개"),{45,5,88,1060}},
			{TEXT("지하삼두견"),{69,8,95,1010}},
			{TEXT("망혼을 좇는 개"),{97,11,100,970}},
			{TEXT("검은 문 케르베로스"),{135,15,107,930}}
		}}
	};
	static_assert(UE_ARRAY_COUNT(Lines)==Count);
	check(HasArt(Family));
	return Lines[Family-First];
}

const TCHAR* Specialty(ECitySkill Skill)
{
	const int Index=int(Skill)-int(ECitySkill::Fold);
	if (Index<0 || Index>=Count) return TEXT("");
	const auto& Species=Line(First+Index);
	check(Species.Skill==Skill);
	return Species.Specialty;
}

const FDomain& Domain(EProvince Province)
{
	static const FDomain Domains[]={
		{TEXT("서부 변경"),TEXT(""),TEXT(""),{0,1,2}},
		{TEXT("천겹산"),TEXT("종이 대역"),TEXT("새발궁이 구한 아군이 다음 한 번의 피해를 무시"),{7,8,9}},
		{TEXT("뒤집힌 바다"),TEXT("소용돌이"),TEXT("꼬리손으로 끌어온 적 주위의 다른 적도 빨려 듦"),{10,11,12}},
		{TEXT("검은 풀무"),TEXT("담금질"),TEXT("첫 전사자가 나오면 가장 가까운 아군이 즉시 반격"),{13,14,15}},
		{TEXT("해 없는 들"),TEXT("밤 사냥"),TEXT("첫 적 부대가 쓰러지면 가까운 적에게 불길이 옮겨붙음"),{16,17,18}},
		{TEXT("옛 변경"),TEXT("귀환의 종"),TEXT("체력이 처음 절반 이하가 된 아군이 방금 잃은 체력의 절반 회복"),{1,2,5}},
		{TEXT("옛 왕도"),TEXT("왕명"),TEXT("첫 공격을 마친 아군이 사거리 안이면 즉시 한 번 더 공격"),{3,4,6}},
		{TEXT("돌아오는 숲"),TEXT("귀로"),TEXT("처음 밀려난 적이 옛자리를 다시 지나면 1.5초 지연 · 아군 한 부대 치료"),{19,20,21}}
	};
	static_assert(UE_ARRAY_COUNT(Domains)==int(EProvince::Count));
	return Domains[int(Province)];
}

EProvince FPlan::RegionOf(int City) const
{
	if (City<=0 || City>=Size() || Size()<First) return EProvince::None;
	for (int I=1;I<=ProvinceCount;++I)
		for (int Family:Domain(EProvince(I)).Families)
			if (Family==OriginAt(City)) return EProvince(I);
	checkNoEntry();
	return EProvince::None;
}
}

int FRealm::Held(EProvince Province) const
{
	if (Province==EProvince::None) return 0;
	int N=0;
	for (int I=1;I<Cities.Num();++I)
		if (Cities[I].Friendly && Provinces.RegionOf(I)==Province) ++N;
	return N;
}

// The same two neighbouring keeps must be held both before the assault and after a successful capture.
const Atlas::FDomain* FRealm::ProvincePrize(int City) const
{
	const auto Province=Provinces.RegionOf(City);
	if (Province==EProvince::None || !Cities.IsValidIndex(City)) return nullptr;
	return Held(Province)-int(Cities[City].Friendly)==2 ? &Atlas::Domain(Province) : nullptr;
}

int FRealm::UnionMask() const
{
	int Mask=0;
	for (int I=1;I<=ProvinceCount;++I)
		if (Held(EProvince(I))==KeepsPerProvince) Mask|=1<<I;
	return Mask;
}
}
