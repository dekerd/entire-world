#pragma once

#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier::Stories
{
struct FWitness
{
	EHeroId Id, Companion;
	const TCHAR *First, *Testimony, *Together;
};

inline constexpr FWitness Witnesses[]={
	{EHeroId::Leon,EHeroId::Serin,
		TEXT("“성문이 닫힐 때 멈추라고 외쳤어. 적도 아군도 내 말을 들었지.”"),
		TEXT("“성배 밑 글씨는 아버지 필체야. 그런데 왜 딸을 위해 남겼다고 썼지?”"),
		TEXT("“세린과 같은 집에서 자랐다면 믿겠어? 둘 다 그 집에 혼자 살았는데.”")},
	{EHeroId::Serin,EHeroId::Noa,
		TEXT("“명부에는 실종으로 적혔겠지. 난 그냥 먼저 길을 보러 간 건데.”"),
		TEXT("“열한 번째에만 대답이 늦었어. 누가 먼저 내 목소리로 대답하거든.”"),
		TEXT("“노아에게 내 별자릴 물었더니 봉화대 불빛을 하나 세어 넣더라.”")},
	{EHeroId::Arin,EHeroId::Heda,
		TEXT("“첫 화살을 쏜 뒤엔 두 눈을 감아. 그래야 숲이 감췄던 소리가 나.”"),
		TEXT("“새가 낸 암호는 나만 알아. 아버지가 내게 준 첫 사과였거든.”"),
		TEXT("“헤다가 화살에서 털어낸 눈, 아직도 안 녹아. 그날 숲엔 여름이었어.”")},
	{EHeroId::Bor,EHeroId::Toran,
		TEXT("“난 장수의 투구에 제일 조용한 아이의 귓바퀴를 새겨.”"),
		TEXT("“모루에 쇠를 놓자 내 투구에서 대장장이 열셋이 뛰어 나가는 소리가 났어.”"),
		TEXT("“토란이 부순 문 경첩을 주웠어. 어릴 적 내 다리에 채웠던 바로 그 쇠야.”")},
	{EHeroId::Yeonhwa,EHeroId::Rakan,
		TEXT("“이 방울들은 아는 사람을 만나면 꼭 한 번씩만 울려요. 방금은 왜 둘이었죠?”"),
		TEXT("“그림자가 절한 자리엔 따뜻한 밥 네 그릇이 놓여 있었어요. 수저는 다섯 벌.”"),
		TEXT("“라칸이 넘겨준 명부엔 명복을 빌 이름마다 출생 시간이 덧붙어 있어요.”")},
	{EHeroId::Kadir,EHeroId::Reve,
		TEXT("“첫 장사는 내 생일을 파는 거였지. 사 간 사람을 아직 찾아다녀.”"),
		TEXT("“장부를 태우니 하루가 비었어. 그날 태어난 애들이 다 내 이름을 대더군.”"),
		TEXT("“레브가 내 잔돈을 시계에 넣었어. 내일부터 태엽 대신 이자가 감긴대.”")},
	{EHeroId::Mire,EHeroId::Nisha,
		TEXT("“배가 좌초하면 나부터 건져 줘. 우리 배는 혼자서도 잘 돌아가.”"),
		TEXT("“노 밑에 긁힌 흠집을 봤어? 물 밑에서 올려다보던 게 바로 내 배야.”"),
		TEXT("“니샤는 내 그림자도 배멀미를 한다고 했어. 난 아직 육지에 있었는데.”")},
	{EHeroId::Somok,EHeroId::Yura,
		TEXT("“나이테를 센다면 뿌리 쪽에서 세어 줘. 떠난 해까지 잊긴 싫거든.”"),
		TEXT("“제재소의 마지막 통나무에 다리를 그린 건 나야. 그 나무가 강을 무서워했어.”"),
		TEXT("“유라가 준 사과씨를 심었더니 내 첫 잎이 났어. 어느 쪽이 더 어릴까?”")},
	{EHeroId::Ciel,EHeroId::Leon,
		TEXT("“새벽을 기다리는 사람은 성 안에도, 성 밖에도 있지. 방패를 한 장 더 챙겨.”"),
		TEXT("“종이 멎은 뒤에도 내 교대 암호를 부르는 사람이 있었어. 그날 난 혼자였는데.”"),
		TEXT("“레온이 잠든 동안에도 밖에서 지휘하는 소리가 나. 오늘은 내가 먼저 답할 거야.”")},
	{EHeroId::Rakan,EHeroId::Ciel,
		TEXT("“내가 살린 사람들은 늘 빈자리 하나를 양보해. 다음 사람이 탈 자리라면서.”"),
		TEXT("“막차에 남겨 둔 자리에 누가 내 외투를 걸어 뒀더군. 주머니에 표도 한 장.”"),
		TEXT("“시엘의 방패는 저울에 달면 이상하게 가벼워. 구한 사람 수만큼 가벼워지는 걸까?”")},
	{EHeroId::Noa,EHeroId::Vian,
		TEXT("“별은 다 읽었어요. 이제 별이 지워진 자리를 읽고 싶어요.”"),
		TEXT("“열한 번째는 밤하늘에 없어요. 누가 매일 땅에서 그 별을 다시 그려요.”"),
		TEXT("“비안이 책 여백에 찍은 마침표가 자꾸 움직여요. 맨눈으론 볼 수 없는 별이죠.”")},
	{EHeroId::Toran,EHeroId::Bor,
		TEXT("“무너뜨린 문마다 한 조각씩 챙겨. 하나만 더 있으면 우리 집 문이 되거든.”"),
		TEXT("“부치지 않은 편지를 읽었어. ‘아버지, 이번엔 밖에서 잠그세요.’”"),
		TEXT("“보르가 망치를 내려놓더군. 내 문 조각을 두드렸더니 안에서 대답이 왔대.”")},
	{EHeroId::Yura,EHeroId::Somok,
		TEXT("“불씨한테도 고향이 있어. 바람을 거슬러 날면 돌아가는 길이야.”"),
		TEXT("“사과를 가르니까 엄마가 내 손을 데워 주던 그 겨울 저녁이 아직 뜨거웠어.”"),
		TEXT("“소목이 잠든 틈에 낙엽 하나를 태웠어. 새파란 재가 남더라.”")},
	{EHeroId::Vian,EHeroId::Arin,
		TEXT("“달에 빠진 글자들을 모은다. 보름에는 지워 둔 글도 다 읽히니까.”"),
		TEXT("“서가에서 열셋째 쪽을 찾았어. 내가 어릴 때 잃어버린 하루를 누가 베껴 썼더라.”"),
		TEXT("“아린의 깃을 펜촉에 끼우니 쏜 사람이 슬퍼한 화살만 거꾸로 날아왔어.”")},
	{EHeroId::Orba,EHeroId::Arin,
		TEXT("“어미 늑대는 낯선 아이의 신발을 아주 오래 물고 다녀. 짝을 찾을 때까지.”"),
		TEXT("“굴에 남은 건 사람 아이의 젖니야. 날 길러 준 어미도 저렇게 모아 뒀지.”"),
		TEXT("“아린이 새소리를 냈을 때 늑대가 젖을 물리려 했어. 그 노래를 누가 가르쳤지?”")},
	{EHeroId::Heda,EHeroId::Orba,
		TEXT("“눈에 묻힌 길을 찾으려면 귀를 대. 발자국은 녹아도 소리는 남아.”"),
		TEXT("“채석장에 귀를 댔지. 발밑에서 저 많은 사람들이 짐을 꾸리고 있어.”"),
		TEXT("“오르바가 눈길에 엎드렸어. 땅속 발소리 중에 오래전에 보낸 녀석이 있대.”")},
	{EHeroId::Reve,EHeroId::Kadir,
		TEXT("“시계는 자꾸만 자기보다 먼저 간 사람을 따라잡으려 해요.”"),
		TEXT("“샘에서 시곗바늘을 뽑으니 아이가 한 살 덜 자랐어요. 그 한 살은 제게 왔고요.”"),
		TEXT("“카디르가 판 생일을 찾았어요. 제 시계에 매년 하루가 두 번씩 와요.”")},
	{EHeroId::Nisha,EHeroId::Mire,
		TEXT("“그림자를 세면 행군 인원이 하나 더 나와. 오늘은 나도 모른 척할래.”"),
		TEXT("“등대에서 내 그림자를 놓아줬어. 이젠 그 애가 먼저 가서 길을 살펴.”"),
		TEXT("“미레의 배를 밤새 쫓아갔어. 항구를 떠난 건 그림자뿐이었는데, 밧줄은 젖었더라.”")}
};

struct FHeirloom
{
	EHeroGear Item;
	int Family;
	const TCHAR *Mark, *Origin;
};
inline constexpr FHeirloom Heirlooms[]={
	{EHeroGear::Sunblade,0,
		TEXT("날에 맺힌 이슬을 닦았다. 바닥에 떨어진 방울마다 작은 해가 하나씩 떴다."),
		TEXT("칼집 안에 첫 해가 갇혀 있다. 날을 반쯤 빼니 동쪽의 닭만 울었다.")},
	{EHeroGear::Windbow,12,
		TEXT("깃을 뽑은 자리에 새살이 돋는다. 활 한쪽이 바람결에 내 품으로 파고들었다."),
		TEXT("흰깃 끝을 귀에 댔다. 돌아올 철새들이 땅속에서 날갯짓하고 있다.")},
	{EHeroGear::SpiritStaff,5,
		TEXT("불을 끄니 누가 화를 냈다. 한창 책을 읽고 있었단다."),
		TEXT("등잔 유리에 비친 병사가 내일 자기에게 올 부고를 또박또박 읽는다.")},
	{EHeroGear::SiegeHammer,2,
		TEXT("망치 자루에 반지 한 쌍이 박혀 있다. 부딪칠 때마다 혼인 종이 울린다."),
		TEXT("금 간 성벽에서 반쪽짜리 혼인 증서가 떨어졌다. 신랑 칸엔 산의 이름이 있다.")},
	{EHeroGear::GateShield,0,
		TEXT("안쪽에 달린 빗장을 밀었다. 내 손등에 저녁 식사 냄새가 밴다."),
		TEXT("빗장 뒤 작은 부엌에서 누가 문을 꼭 닫으라며 내 밥그릇을 밀어 줬다.")},
	{EHeroGear::WolfMantle,3,
		TEXT("비를 맞아도 마르지 않는 곳이 하나 있다. 새끼의 코가 닿는 자리다."),
		TEXT("송곳니가 털을 헤치고 파고들었다. 내 등에서 잠든 것의 숨이 느려진다.")},
	{EHeroGear::MercyPlate,17,
		TEXT("갑주 안감에 버선 한 켤레가 기워져 있다. 전부 뒤꿈치부터 닳았다."),
		TEXT("이 갑주를 입고 부상병을 업으면 등 뒤에서 두 발이 더 걷는다.")},
	{EHeroGear::TideScale,12,
		TEXT("비늘에 맺힌 물 한 방울이 달이 기울 때마다 목깃까지 차오른다."),
		TEXT("동쪽 물방울에 서쪽 항구가 보인다. 배 한 척이 목깃 안에 정박했다.")},
	{EHeroGear::Crescent,1,
		TEXT("은고리를 맞물려도 달이 차지 않는다. 목에 걸면 딱 내 그림자만큼 찬다."),
		TEXT("물속에서 올려다보니 내 그림자 위에 집 열두 채가 겹쳐져 있다.")},
	{EHeroGear::Incense,5,
		TEXT("연기가 멀리 가지 않는다. 막 떠난 사람의 발목을 찾아 똬리를 튼다."),
		TEXT("불씨를 옮기자 연기가 시신 곁을 지나 방금 태어난 아이의 발목에 감겼다.")},
	{EHeroGear::Watch,4,
		TEXT("유리는 멀쩡한데 초침이 시계 밖을 돌고 있다. 내 심장 쪽에서 잠시 멎는다."),
		TEXT("종과 시계를 포개자 잃어버린 다섯 초 동안 내 눈을 빌린 사람이 눈을 감았다.")},
	{EHeroGear::Scope,4,
		TEXT("렌즈 속에 바늘구멍 하나가 있다. 그리로 들여다보면 하늘에서 내가 보인다."),
		TEXT("먼 곳의 내가 먼저 망원경을 내린다. 얼굴 가득 안도의 빛이 돈다.")},
	{EHeroGear::Boots,3,
		TEXT("밑창을 갈아 끼워도 같은 솔잎이 박힌다. 이 부츠에만 부는 바람이 있다."),
		TEXT("발을 모으자 솔잎이 내 등 뒤를 가리킨다. 돌아가는 길을 외우고 있었다.")},
	{EHeroGear::Hook,10,
		TEXT("갈고리 끝이 두 손 모양이다. 잡아당기려다 그만 손가락을 맞잡았다."),
		TEXT("물가에 내려놓자 저쪽에서 힘이 들어왔다. 첫 주인이 아직도 줄을 붙들고 있다.")},
	{EHeroGear::Salve,7,
		TEXT("빈 통 뚜껑에서 제비꽃 한 송이가 돋았다. 뿌리가 흉터 모양으로 얽혔다."),
		TEXT("붕대를 풀어 밭에 묻었더니 다친 적 없는 자리에까지 보랏빛 꽃이 번졌다.")},
	{EHeroGear::Purse,8,
		TEXT("동전을 꺼낼 때마다 누군가 꽁꽁 묶어 둔 매듭이 한 번 늦게 풀린다."),
		TEXT("안감을 뒤집자 내 수입에 꼭 맞춰 급여를 잃는 군대의 장부가 나왔다.")},
	{EHeroGear::RedHelm,3,
		TEXT("투구 안에 깃털 한 가닥이 더 돋았다. 바람이 불지 않는 쪽으로 눕는다."),
		TEXT("붉은 깃털에 물을 뿌렸다. 기수의 마지막 명령이 잉크처럼 번져 나왔다.")},
	{EHeroGear::OwlMask,18,
		TEXT("둘이서 한 번씩 눈을 깜빡이기로 했다. 그래야 밤새 아무도 놓치지 않는다."),
		TEXT("가면이 눈을 감는 찰나, 어둠 속에서 나를 기다리던 아이 얼굴을 봤다.")},
	{EHeroGear::BellHood,17,
		TEXT("여덟 방울이 차례로 울고 나면 한 번 더 딸랑인다. 혀 밑을 살펴봤다."),
		TEXT("두건을 벗어도 마지막 소리는 내 입안에서 난다. 이름을 잊은 누군가의 신호다.")},
	{EHeroGear::GearCrown,4,
		TEXT("왕관을 뒤집으니 톱니 사이로 네 계절이 하룻밤 만에 흘러갔다."),
		TEXT("톱니 하나를 빼니 왕이 늙기 시작했다. 궁 밖에서는 더 이상 생일을 사지 않는다.")},
	{EHeroGear::SteelSoles,10,
		TEXT("바닥에 돋을새김한 발가락이 여섯 개다. 걸을 때마다 하나가 움찔한다."),
		TEXT("빗물에 찍힌 여섯째 자국만 홀로 남아 잃어버린 사람의 길을 걷는다.")},
	{EHeroGear::SailorBoots,12,
		TEXT("한 짝엔 밀물이, 한 짝엔 썰물이 든다. 나란히 두면 작은 소용돌이가 돈다."),
		TEXT("두 짝 사이에 노를 대니 실종된 배 한 척이 신발 끈을 밧줄 삼아 기어올랐다.")},
	{EHeroGear::ShadowBoots,18,
		TEXT("벗어 두면 그림자만 신발을 신고 경계를 돈다. 떠나기 전 꼭 나를 돌아본다."),
		TEXT("흙을 털자 오랫동안 그림자가 나 대신 꽃을 바쳐 온 무덤의 이름이 보였다.")},
	{EHeroGear::DarkMail,8,
		TEXT("서로 다른 도시의 반지들을 엮어 만든 갑옷이다. 빈 고리가 목 아래 하나 남았다."),
		TEXT("마지막 고리에 새끼손가락을 끼웠다. 등 뒤에서 스무 사람이 동시에 맹세했다.")}
};

static_assert(UE_ARRAY_COUNT(Witnesses)==FHeroProfile::Count);
static_assert(UE_ARRAY_COUNT(Heirlooms)==int(EHeroGear::Discovery));
static_assert([]() constexpr
{
	for (int I=0;I<FHeroProfile::Count;++I)
		if (int(Witnesses[I].Id)!=I || int(Witnesses[I].Companion)==I) return false;
	for (int I=0;I<int(EHeroGear::Discovery);++I)
		if (int(Heirlooms[I].Item)!=I || Heirlooms[I].Family>=Atlas::End) return false;
	return true;
}());

inline const FWitness& Witness(EHeroId Id)
{
	check(Id<EHeroId::Count);
	return Witnesses[int(Id)];
}

inline EHeroId Signature(const FRealmSite& S,int Index)
{
	using I=EHeroId;
	constexpr I Visits[]={I::Reve,I::Noa,I::Kadir,I::Yeonhwa,I::Mire,I::Toran,
		I::Arin,I::Vian,I::Nisha,I::Bor,I::Rakan,I::Yura};
	static_assert(UE_ARRAY_COUNT(Visits)==int(EDiscovery::None));
	if (S.OffersChoice()) return Visits[int(S.Discovery)];
	if (S.Belfry()) return I::Ciel;
	if (Index==FRealm::Den) return I::Orba;
	if (Index==0) return I::Somok;
	if (Index==1) return I::Heda;
	return I::Count;
}

inline bool Recognizes(EHeroId Id,const FRealmSite& S,int Index)
{
	if (Id==EHeroId::Serin) return S.Discovery==EDiscovery::Beacon;
	if (Id==EHeroId::Leon) return S.Shrine() && S.RelicCity==0;
	return Id!=EHeroId::Count && Signature(S,Index)==Id;
}
}
