#include "EW/Frontier/EWRealmStories.h"
#include "EWRealmCityLore.h"
#include "EWRealmWitnesses.h"

namespace EW::Frontier::Stories
{
namespace
{
constexpr FVisit Visits[]={
	{
		TEXT("물이 솟을 때마다 물속의 아이가 한 뼘씩 자란다."),
		TEXT("기어이 백발이 된 아이가 장화를 벗어 물 위에 띄운다."),
		TEXT("“어서요. 다시 아기가 되면 끈을 못 풀어요.”"),
		TEXT("한 모금 마시자 물속에서 갓난아이의 웃음이 터졌다."),
		TEXT("왼발을 디디면 안감에서 작은 발이 한 걸음 더 걷는다."),
		TEXT("밤에 장화를 벗어 두면 두 짝이 나란히 샘을 향한다.")
	},
	{
		TEXT("봉화지기는 매일 저녁 빈 들에 대고 점호를 한다."),
		TEXT("열한 번째 이름을 부르자 망원경 너머로 불이 하나 켜진다."),
		TEXT("“저 녀석은 제 나팔 소리만 듣고도 집을 찾았지요.”"),
		TEXT("망원경 속 병사가 손을 흔들었다. 지기가 열둘을 불렀다."),
		TEXT("나팔 안에 열한 번째 병사의 이름이 긁혀 있다. 세린."),
		TEXT("불면 먼 곳에서 한 박자 늦게 같은 가락이 돌아온다.")
	},
	{
		TEXT("상인이 당신 앞으로 온 봉급을 내민다. 다섯 번 이긴 몫이란다."),
		TEXT("싸운 기억이 없다고 하자 그는 장부를 거꾸로 돌려 보인다."),
		TEXT("내일 날짜부터 당신의 필체다."),
		TEXT("영수증에 서명했다. 장부에서 내일의 글씨가 한 줄 지워졌다."),
		TEXT("첫 주인이 꿰맨 주머니다. 안쪽에 내 서명이 있다."),
		TEXT("이긴 날 밤이면 실밥 하나가 풀리고 동전이 쏟아진다.")
	},
	{
		TEXT("네 학자가 서로 다른 말로 같은 비문을 읽다가 싸움이 붙었다."),
		TEXT("막내가 돌을 내리치자 번쩍, 네 사람의 그림자가 먼저 절한다."),
		TEXT("한 박자 뒤에야 학자들이 머리를 숙인다."),
		TEXT("네 번역을 포개니 빈칸이 사라졌다. 마지막 줄은 사과문이었다."),
		TEXT("돌을 든 손보다 그림자가 먼저 주먹을 쥔다."),
		TEXT("신호를 기다리던 궁수들이 이제는 내 그림자를 본다.")
	},
	{
		TEXT("물에 비친 배가 나루에 닿는다. 강 위에는 아무것도 없다."),
		TEXT("사공이 물 밑에서 손을 뻗어 노 한 자루를 건넨다."),
		TEXT("“거기서 저어 주시오. 여긴 물살이 너무 세.”"),
		TEXT("노를 당긴 건 한 번이었다. 두 강둑이 서로 자리를 바꿨다."),
		TEXT("나뭇결을 거슬러 비늘이 돋는다. 손잡이에는 작은 아가미도 있다."),
		TEXT("첫 승전보가 울리면 노가 상류를 향해 펄쩍 뛴다.")
	},
	{
		TEXT("주소 없는 편지들이 창문에 부딪힌다. 한 통이 당신 소매에 앉는다."),
		TEXT("“성까지 가실 거면 봉투에 들어가세요.” 우체국장이 입구를 벌린다."),
		TEXT("안에서 갓 구운 빵 냄새가 난다."),
		TEXT("성문에서 봉투를 찢고 나오자 빵집 주인이 배달증을 내밀었다."),
		TEXT("우표를 귀에 대면 누군가 대문을 두드린다."),
		TEXT("성물 곁에 놓으면 그림 속 새가 제 고향 쪽으로 고개를 돌린다.")
	},
	{
		TEXT("풀숲에서 새가 암호를 댄다. 뒤따라 사람 목소리가 들린다."),
		TEXT("“아직도 우리를 데리러 올 사람이 있습니까?”"),
		TEXT("사냥꾼이 입에 댄 풀잎을 살짝 내민다."),
		TEXT("같은 소리로 답했다. 저편에서 오래 참은 숨이 새어 나왔다."),
		TEXT("입술에 대기만 해도 먼 나뭇가지 하나가 흔들린다."),
		TEXT("멀리서 활을 겨누던 자가 잠깐 고개를 돌린다.")
	},
	{
		TEXT("책 한 권이 서가에서 기어 나와 당신의 그림자를 문다."),
		TEXT("펼쳐 보니 열두 쪽까지는 방금 당신이 걸어온 길이다."),
		TEXT("열셋째 쪽을 넘기려는 순간 서가가 뒷걸음질 친다."),
		TEXT("한 쪽을 낚아챘다. 빈 서가에도 내 그림자가 한 장 남았다."),
		TEXT("책갈피에 적힌 지명은 선두에 선 병사의 고향이다."),
		TEXT("행군 순서를 바꾸는 날이면 잉크가 채 마르지 않는다.")
	},
	{
		TEXT("갈비뼈 사이로 난 계단 끝에 등대지기가 미끼를 꿰고 있다."),
		TEXT("바늘 끝에서 깜박이는 것은 먼 산속 성소의 불빛이다."),
		TEXT("“저 아래서 입을 벌리거든 눈부터 감으시오.”"),
		TEXT("환한 뱃속에 산맥과 성소가 한순간 비쳤다. 나는 지도를 폈다."),
		TEXT("불을 끄면 유리 너머로 커다란 눈동자가 뜬다."),
		TEXT("저 녀석이 먼저 발견한 것은 언제나 빛의 바깥쪽에 있다.")
	},
	{
		TEXT("망치를 들자 모루가 이를 악문다. 틈에 군번표 하나가 끼어 있다."),
		TEXT("대장장이가 집게로 뽑아 내자 모루가 조심스레 입을 연다."),
		TEXT("“이번엔 그 애 투구를 한 치만 더 두껍게 해 줘.”"),
		TEXT("모루를 두드릴 때마다 주인 없는 군번표들이 함께 울렸다."),
		TEXT("칼붙이에는 꿈쩍도 않더니 빈 투구에 달라붙어 떨어지지 않는다."),
		TEXT("“첫 전우를 잃는 날, 네 칼이 대신 이를 갈아 줄 거다.”")
	},
	{
		TEXT("막차가 떠난 승강장에 병사 하나가 잠들어 있다. 낯익은 얼굴이다."),
		TEXT("역무원이 이불을 여민다. “내일 여기 누울 분입니다.”"),
		TEXT("차표 뒷면에 당신 부대의 인장이 찍혀 있다."),
		TEXT("표를 샀다. 병사의 가슴이 한 번, 아주 작게 오르내렸다."),
		TEXT("베개를 뒤집으니 반대편에 집으로 가는 시간표가 수놓여 있다."),
		TEXT("떠나야 할 때만 역무원의 기적 소리가 들린다.")
	},
	{
		TEXT("노인이 사과를 따서 가지 끝에 매단다. 주름이 하나 펴진다."),
		TEXT("저녁 내내 지켜보니 나무 아래엔 소년 하나와 빈 바구니만 남았다."),
		TEXT("“내일까지 기다릴래요? 그럼 어제 또 만날 텐데.”"),
		TEXT("한 바구니를 땄다. 소년은 모자를 벗고 늙은 목소리로 인사했다."),
		TEXT("서리 속에 어제의 저녁놀이 갇혀 있다."),
		TEXT("성에서 쉬는 동안 목수들이 해 지기 전의 한 시간을 다시 쓴다.")
	}
};
constexpr FCityTale Cities[]={
	{
		TEXT("성문에 새긴 병사들의 이름 사이에 손바닥만 한 빈칸이 있다."),
		TEXT("“방패를 맞대면 저 틈으로 네 얼굴이 보여. 그래야 안심이 돼.”"),
		TEXT("잔을 돌리던 선두 병사가 한 모금 남겼다. “문밖에 한 사람 더 있어요.”"),
		TEXT("잔 바닥에 새겨진 이름이 성문의 빈칸에 꼭 들어맞는다.")
	},
	{
		TEXT("성벽 아래 흰 금이 그어져 있다. 그 안쪽에만 풀이 살아 있다."),
		TEXT("“흰 금 안으로 오세요. 오늘은 제가 저쪽에 달을 띄울 테니.”"),
		TEXT("돌에는 이슬 한 방울이 매달려 있다. 떨어질 때마다 달이 한 뼘 낮아진다."),
		TEXT("아이들이 흰 금을 지우고 있다. 오늘은 성 밖까지 나가도 된단다.")
	},
	{
		TEXT("채석공이 우리 대열을 세더니 망치를 더 작은 것으로 바꿔 든다."),
		TEXT("“저쪽이 빽빽하군. 망치는 이 작은 걸로 충분하겠어.”"),
		TEXT("바위에 귀를 대니 산 아래 수천 개의 발뒤꿈치가 한꺼번에 땅을 친다."),
		TEXT("광부들이 심장 박동 사이에 버팀목을 박는다. 산이 잠든 틈이다.")
	},
	{
		TEXT("보초가 성문을 활짝 연다. 등 뒤에서 말발굽 소리가 터진다."),
		TEXT("“앞은 맡기겠소. 적의 뒷모습은 내가 더 잘 아니까.”"),
		TEXT("박차 한 짝이 바람에 구른다. 다른 한 짝은 벌써 내 뒤꿈치에 걸렸다."),
		TEXT("옛 왕의 말이 돌아왔다. 이번에도 성문을 등지고 서 있다.")
	},
	{
		TEXT("종을 한 번 쳤는데 별 두 개가 차례로 떤다."),
		TEXT("“처음 한 수만 보여 줘요. 다음은 저 별이 기억할 테니.”"),
		TEXT("수정을 집어 들었다. 잠시 뒤 내 손바닥에 또 하나의 무게가 실렸다."),
		TEXT("종지기가 은퇴했다. 어젯밤의 타종이 오늘 저녁에도 울린다.")
	},
	{
		TEXT("재를 쓸던 사제가 한 줌씩 골라 빈 갑옷에 채워 넣는다."),
		TEXT("“이름을 한 번 더 불러 주게. 저 재 속에서도 들릴 테니.”"),
		TEXT("식은 화로 한가운데서 누군가 장갑 낀 손으로 내 손을 잡는다."),
		TEXT("새벽 점호에서 재가 묻은 장갑 하나가 번쩍 들렸다.")
	},
	{
		TEXT("성문 앞 동상들은 모두 자기 편을 겨누고 서 있다."),
		TEXT("“나와 눈을 맞추지 마시오. 적장이 어디 있는지만 가리켜요.”"),
		TEXT("거울을 천으로 덮었는데도 눈을 감는 쪽은 내 얼굴이었다."),
		TEXT("광장의 석상들이 밤새 돌아섰다. 창끝이 성 밖을 향한다.")
	},
	{
		TEXT("나방이 날개를 접자 산 너머의 후위대와 눈이 마주쳤다."),
		TEXT("“이 모퉁이를 잡아 줘. 저 산등성이를 네 발치까지 접어 올게.”"),
		TEXT("흰 종이 한 장을 펼쳤더니 소매 끝에서 눈 녹은 산물이 쏟아졌다."),
		TEXT("아이들이 종이로 고향을 접는다. 마지막 골짜기에 집집마다 불이 켜진다.")
	},
	{
		TEXT("앞줄의 깃에 화살이 꽂히자 뒷줄에서도 비명이 났다."),
		TEXT("“저 둘을 한 문장에 써 줘. 마침표는 내가 찍지.”"),
		TEXT("거미가 끊긴 실 한쪽을 내 손에 묶었다. 저편에서 맥이 뛴다."),
		TEXT("금실을 걷자 두 집안이 같은 날 입은 상처가 나란히 아물었다.")
	},
	{
		TEXT("다친 병사 하나가 문을 두드리자 집이 성큼 앞으로 나선다."),
		TEXT("“문턱을 밟아요. 이제부터 저 집이 당신 대신 맞아 줄 거예요.”"),
		TEXT("열쇠를 돌리자 문 뒤에서 먼 길을 걸어온 집이 발을 털었다."),
		TEXT("마을에서 가장 오래 비었던 집이 마침내 주인을 업고 돌아왔다.")
	},
	{
		TEXT("물가에서 가장 먼 병사의 발목에 젖은 손가락 자국이 번진다."),
		TEXT("“맨 뒤 녀석이 보여? 저놈하고 우리 중 누가 무거울까?”"),
		TEXT("반지를 움켜쥐자 손가락이 여섯 개가 되었다. 한 개는 내 것이 아니다."),
		TEXT("나루의 뱃사람들이 반지를 던진다. 건너편에서 밧줄을 쥔 손이 솟는다.")
	},
	{
		TEXT("배 한 척이 들어간다. 항구가 침을 삼키며 다음 배를 기다린다."),
		TEXT("“한 놈 더. 아직 입을 닫기엔 아깝대.”"),
		TEXT("어금니를 뽑아낸 자리에 조개와 그물과 낡은 우편함이 박혀 있었다."),
		TEXT("우편함을 열자 사라진 두 배의 선장이 서로에게 쓴 구조 요청이 나왔다.")
	},
	{
		TEXT("성벽 너머로 쏜 화살이 반대편 하늘에서 떨어진다."),
		TEXT("“끝에 서 봐. 저 반대편 녀석이 코앞에 보일 거야.”"),
		TEXT("알의 금을 따라 손톱을 대자 바다 끝에서 흰 파도가 일어섰다."),
		TEXT("껍데기를 배 두 척에 나눠 달았다. 멀어질수록 돛이 맞닿는다.")
	},
	{
		TEXT("보병이 칼을 휘두를 때마다 짐승의 입에 쇠 이빨이 하나씩 는다."),
		TEXT("“한 대만 더 맞아 주면 돼. 이 녀석 아직 배고프거든.”"),
		TEXT("녹슨 그릇에 바늘 하나가 남았다. 혀로도 못 건드릴 만큼 조그맣다."),
		TEXT("바늘을 본 늙은 짐승이 납작 엎드린다. 밥을 주던 할머니의 냄새다.")
	},
	{
		TEXT("방패 한가운데 박힌 가시가 등 뒤 깃발까지 꿰었다."),
		TEXT("“한 줄로 서게 놔둬. 가시는 길을 꺾을 줄 모르거든.”"),
		TEXT("꼬리 끝의 별을 뽑았다. 밤하늘에 바늘구멍 하나가 생겼다."),
		TEXT("왕관을 들어 올리자 가시 그림자들이 성 밖 한 점을 가리켰다.")
	},
	{
		TEXT("앞줄에 선 용의 그림자에서 목이 하나 더 갈라져 옆줄을 문다."),
		TEXT("“놈들을 가까이 불러. 고개마다 물 것이 있어야 얌전해져.”"),
		TEXT("불씨가 든 알을 쪼개자 안에서 서로 다른 아홉 울음이 들렸다."),
		TEXT("아홉 머리가 처음으로 같은 노래를 부른다. 어미가 부르던 자장가다.")
	},
	{
		TEXT("맨 먼저 날아간 화살이 짐승의 입가에서 하품으로 바뀐다."),
		TEXT("“첫 타는 맡겨요. 이 녀석은 험한 꿈을 먹어야 잘 자요.”"),
		TEXT("베개를 들추자 누군가 밤새 삼켜 둔 칼과 화살이 우수수 떨어졌다."),
		TEXT("악몽을 팔러 나온 아이가 한 명도 없다. 상인들도 늦잠을 잤다.")
	},
	{
		TEXT("상처를 동여맨 병사가 움직일 때마다 저울추가 그쪽으로 기운다."),
		TEXT("“피 묻은 발자국은 가려도 저울이 가리키는 쪽은 못 속여.”"),
		TEXT("추가 내 심장을 따라 뛴다. 손을 놓아도 박자가 하나 더 남는다."),
		TEXT("강 건너에서 마지막 부상자가 돌아오자 저울이 수평을 되찾았다.")
	},
	{
		TEXT("먼저 지나간 자의 발자국이 타오른다. 뒤따르던 병사들이 멈춘다."),
		TEXT("“한 발 물러서 있어. 불은 저자가 간 길을 기억해.”"),
		TEXT("비늘 한 장을 뒤집었다. 어둠 속에 어제 지나온 길이 환히 살아났다."),
		TEXT("꺼진 길마다 작은 눈이 뜨인다. 숲에서 길 잃은 이들이 걸어 나온다.")
	},
	{
		TEXT("문을 향해 진군하는 병사의 발자국이 뒤꿈치부터 지워진다."),
		TEXT("“도망치던 날을 떠올려 봐. 저들도 방금 온 길이 그리워질 테니.”"),
		TEXT("발굽을 내려놓자 옛 발자국들이 우리 신발 밑에 줄을 선다."),
		TEXT("나무꾼의 딸이 아버지 신발을 내놓았다. 수십 년 전 첫걸음이 다시 찍혔다.")
	},
	{
		TEXT("새가 깃을 떨군 자리마다 씨앗이 터진다. 다친 적들이 그 곁으로 모인다."),
		TEXT("“화살이 떨어진 자리로 달려요. 거기서 새 살이 돋을 때까지.”"),
		TEXT("연못에서 깃을 건졌더니 물 한 방울마다 서로 다른 숲이 흔들린다."),
		TEXT("한쪽 날개를 잃은 새가 돌아왔다. 나무가 가지를 뻗어 남은 쪽에 맞춘다.")
	},
	{
		TEXT("문지기가 빈 목줄 세 개를 잡고 있다. 다가가는 병사마다 하나씩 팽팽해진다."),
		TEXT("“처음 세 사람은 맡겨 줘. 넷째 녀석은 직접 막아야 해.”"),
		TEXT("아무도 쓰지 않은 열쇠에 이 자국이 났다. 세 걸음마다 한 번씩 짖는 소리가 난다."),
		TEXT("가운데 문이 처음으로 열렸다. 아이 하나가 눈에 보이지 않는 등을 쓰다듬는다.")
	}
};
constexpr const TCHAR* Companies[]={
	TEXT("산장 문에는 한 발로 맞힌 과녁만 걸린다. 두 번째 화살은 사냥꾼의 수치다."),
	TEXT("초소의 방패에는 손잡이가 둘씩 달렸다. 하나는 옆 사람이 잡는다."),
	TEXT("공방에서 가장 먼저 배우는 일은 옆 사람과 거리를 두는 법이다."),
	TEXT("장막이 걷히기도 전에 맨 뒤 궁수의 활시위가 두 동강 났다."),
	TEXT("여기서는 상처를 꿰맨 실로 아침 종을 울린다."),
	TEXT("기마장의 출발선은 어제보다 말 세 걸음만큼 더 멀어졌다."),
	TEXT("첨탑으로 오르는 발자국이 갈수록 촘촘해진다."),
	TEXT("전당 벽에 거인들의 키가 새겨져 있다. 가장 낮은 금도 내 머리 위다."),
	TEXT("먼 별을 맞히던 버릇이 남아 코앞의 과녁은 영 서툴다."),
	TEXT("서약서에는 두 사람의 서명이 있다. 흉터도 짝을 이룬다."),
	TEXT("죽은 이의 이름을 부를 때마다 방울 소리가 하나씩 늘어난다."),
	TEXT("검을 뽑는 소리는 내 곁에서, 칼집에 넣는 소리는 적진에서 들렸다."),
	TEXT("밀밭에 박힌 가시 끝에 부러진 칼날이 걸려 있다."),
	TEXT("광부들은 금이 간 수정부터 캔다. 온전한 것은 화살도 튕겨 낸다."),
	TEXT("한 마리가 울면 나란히 선 두 그루에 벼락이 떨어진다."),
	TEXT("뿔에 손이 닿는 순간 이슬만 남고, 안개 저편에서 발굽이 울린다.")
};
static_assert(UE_ARRAY_COUNT(Visits)==int(EDiscovery::None));
static_assert(UE_ARRAY_COUNT(Cities)==Atlas::End);
static_assert(UE_ARRAY_COUNT(Companies)==int(ECompany::MistStag));
}
static_assert(UE_ARRAY_COUNT(CityMemories)==Atlas::End);
static_assert(UE_ARRAY_COUNT(CityMemories[0].Buildings)==FCityBlueprint::End);

const TCHAR* BuildingMemory(int Family,int Node)
{
	check(Family>=0 && Family<int(UE_ARRAY_COUNT(CityMemories)));
	const auto& Local=CityMemories[Family];
	check(Node>=0 && Node<int(UE_ARRAY_COUNT(Local.Buildings)));
	return Local.Buildings[Node];
}

// The town view pairs a recurring opening image with evidence from completed
// construction. Building inspection retains access to every earlier clue.
FSkyline Skyline(int Family,int Built,bool Offered)
{
	check(Family>=0 && Family<int(UE_ARRAY_COUNT(CityMemories)));
	const auto& Local=CityMemories[Family];
	int LastBuilt=0;
	for (int I=int(UE_ARRAY_COUNT(Local.Buildings))-1;I>0;--I)
		if ((Built & (1<<I))!=0) { LastBuilt=I; break; }
	if (Offered)
		return {Local.Mystery,Local.Buildings[LastBuilt],Local.Consecrated};
	return {Local.Mystery,Local.Buildings[0],LastBuilt ? Local.Buildings[LastBuilt] : Local.Rumour};
}

const FWitness& Witness(EHeroId Id)
{
	check(Id<EHeroId::Count);
	return Witnesses[int(Id)];
}

EHeroId Signature(const FRealmSite& S,int Index)
{
	using I=EHeroId;
	constexpr I VisitWriters[]={I::Reve,I::Noa,I::Kadir,I::Yeonhwa,I::Mire,I::Toran,
		I::Arin,I::Vian,I::Nisha,I::Bor,I::Rakan,I::Yura};
	static_assert(UE_ARRAY_COUNT(VisitWriters)==int(EDiscovery::None));
	if (S.OffersChoice()) return VisitWriters[int(S.Discovery)];
	if (S.Belfry()) return I::Ciel;
	if (Index==FRealm::Den) return I::Orba;
	if (Index==0) return I::Somok;
	if (Index==1) return I::Heda;
	return I::Count;
}

bool Recognizes(EHeroId Id,const FRealmSite& S,int Index)
{
	if (Id==EHeroId::Serin) return S.Discovery==EDiscovery::Beacon;
	if (Id==EHeroId::Leon) return S.Shrine() && S.RelicCity==0;
	return Id!=EHeroId::Count && Signature(S,Index)==Id;
}

const FVisit& Visit(EDiscovery Kind)
{
	check(Kind<EDiscovery::None);
	return Visits[int(Kind)];
}

const FCityTale& City(int Family)
{
	check(Family>=0 && Family<Atlas::End);
	return Cities[Family];
}

const TCHAR* Company(ECompany Kind)
{
	check(Kind>=ECompany::Ranger && Kind<=ECompany::MistStag);
	return Companies[int(Kind)-1];
}

const TCHAR* Hero(const FRealm& World,int Id)
{
	const auto& H=World.Leaders[Id];
	const auto& Line=Witness(H.Id);
	if (H.Id==EHeroId::Serin || H.Id==EHeroId::Leon)
	{
		const bool Guide=H.Id==EHeroId::Serin;
		if (H.Wears(EHeroGear::EchoBell)) return Guide ? TEXT("“종이 내 목소리로 대답해. 이번엔 내가 한발 앞서 볼게.”") :
			TEXT("“한 번은 내가 불렀지. 두 번째는 돌아오지 못한 대원들의 목소리였어.”");
		if (World.FindHero(EHeroId::Serin)!=INDEX_NONE)
			for (int I=0;I<World.HeroCount;++I) if (World.Leaders[I].Equipped(EDiscovery::Beacon))
				return Guide ? TEXT("“점호 때마다 한 박자 늦게 불었어. 그래야 지기가 날 알아보거든.”") :
					TEXT("“나팔이 울리기도 전에 세린이 웃더군. 열한 번째 이름을 기억해 냈어.”");
	}
	for (int I=0;I<World.Sites.Num();++I)
		if (World.Sites[I].Taken && Recognizes(H.Id,World.Sites[I],I)) return Line.Testimony;
	if (H.Id==EHeroId::Leon && H.Fang) return TEXT("“녀석이 마지막에 지키던 건 굴 안의 작은 발자국들이었어.”");
	return World.FindHero(Line.Companion)!=INDEX_NONE ? Line.Together : Line.First;
}

const TCHAR* Gear(const FRealm& World,EHeroGear Item)
{
	using G=EHeroGear;
	auto Found=[&](G Other)
	{
		for (int I=0;I<World.HeroCount;++I) if (World.Leaders[I].Owns(Other)) return true;
		return false;
	};
	if (Item==G::Fang) return Found(G::WolfMantle) ?
		TEXT("털을 헤치자 젖니가 빠진 자리와 꼭 맞는 자국이 있다.") : TEXT("송곳니 뿌리에 젖니 하나가 매달려 있다.");
	if (Item==G::EchoBell) return Found(G::Watch) ?
		TEXT("시계가 멎은 동안에도 종 안의 초침은 돌았다.") : TEXT("종 안쪽에 손톱으로 새긴 글씨가 있다. ‘먼저 대답하지 마.’");
	if (Item>=G::Discovery) return Inscription(World,EDiscovery(int(Item)-int(G::Discovery)));
	const auto& History=Heirlooms[int(Item)];
	if (!Found(Item)) return History.Mark;
	if (Item==G::WolfMantle) return Found(G::Fang) ? History.Origin : History.Mark;
	if (Item==G::Watch) return Found(G::EchoBell) ? History.Origin : History.Mark;
	if (Item==G::SailorBoots) return Found(FHeroCard::Find(EDiscovery::Ferry)) ? History.Origin : History.Mark;
	for (int City=0;City<World.Cities.Num();++City)
		if (World.Cities[City].Family==History.Family && World.Works[City].Offered)
			return History.Origin;
	return History.Mark;
}

const TCHAR* Region(EProvince Area,int Held)
{
	static constexpr const TCHAR* Signs[][3]={
		{TEXT("접은 지도 한 귀퉁이가 자꾸 들린다."),TEXT("지도 틈에서 가느다란 금실이 풀린다."),TEXT("집들이 금실을 따라 접힌 산 너머로 걸어온다.")},
		{TEXT("물에 잠긴 종이 밤마다 울린다."),TEXT("종소리를 따라 부두가 숨을 들이켠다."),TEXT("항구가 입을 벌리자 하늘의 별들이 소용돌이친다.")},
		{TEXT("꺼진 풀무 안에서 무언가 쇠를 씹는다."),TEXT("풀무가 다시 뛴다. 누군가 쓰러질 때마다."),TEXT("쓰러진 전우의 칼이 식기 전에 옆 사람이 쥔다.")},
		{TEXT("이 들판엔 그림자가 먼저 잠든다."),TEXT("저울이 기울자 풀밭에 불씨가 번진다."),TEXT("첫 사냥감이 쓰러지자 온 들에 눈이 뜬다.")},
		{TEXT("빈 종루에 밧줄 세 가닥이 걸려 있다."),TEXT("잡아당긴 밧줄에서 멀리 맥박이 느껴진다."),TEXT("세 성의 종이 울리자 들것 위 병사가 일어선다.")},
		{TEXT("왕명을 전할 전령이 돌아오지 않는다."),TEXT("말발굽 소리가 두 번씩 울린다."),TEXT("비어 있는 왕좌에서 한마디가 들렸다. “한 번 더.”")},
		{TEXT("들어간 이보다 나온 발자국이 많다."),TEXT("그 발자국마다 새싹 하나가 돋는다."),TEXT("세 갈래 길이 한곳으로 돌아왔다. 집 앞에서 개가 짖는다.")}
	};
	static_assert(UE_ARRAY_COUNT(Signs)+1==int(EProvince::Count));
	check(Area>EProvince::None && Area<EProvince::Count);
	return Signs[int(Area)-1][Held==3 ? 2 : Held>0 ? 1 : 0];
}

const TCHAR* Ending(const FRealm& World)
{
	const bool Won=World.Ending==ERealmEnding::Victory;
	for (int I=0;I<World.HeroCount;++I)
		if (World.Leaders[I].Equipped(EDiscovery::Beacon))
			return Won ? TEXT("지기가 열한 번째 이름을 불렀다. 이번에는 바로 곁에서 “예” 하는 대답이 돌아왔다.") :
				TEXT("빈 성벽 너머로 한 박자 늦은 나팔 소리가 들린다. 아직 대답하는 이가 있다.");
	if (World.Works[0].Offered)
		return Won ? TEXT("마지막 병사가 잔을 비웠다. 이제 성문 밖에 남은 이는 없었다.") :
			TEXT("성문에 새긴 이름들은 지워졌다. 잔 바닥에 새긴 한 사람의 이름만 남았다.");
	return Won ? TEXT("동이 틀 때까지 기다려도 명령은 오지 않았다. 병사들은 제 목소리로 고향을 불렀다.") :
		TEXT("성마다 똑같은 목소리가 점호를 시작했다. 아무도 제 이름으로 대답하지 않았다.");
}

const TCHAR* Siege(const FDefense& Fight)
{
	if (Fight.Won)
		return Fight.StoodDown.Total() ? TEXT("빗장이 들렸다. 양쪽에서 고향 말을 쓰는 병사들이 함께 문을 밀었다.") :
			TEXT("부서진 문을 내렸다. 문설주에 우리가 떠날 때 그어 둔 아이들 키가 남아 있었다.");
	if (Fight.StoodDown.Total()) return TEXT("성문이 다시 닫혔다. 창을 내려놓았던 손들이 천천히 담장 너머로 사라진다.");
	return Fight.Retreated ? TEXT("나팔이 짧게 두 번 울렸다. 앞줄부터 천천히 방패를 돌렸다.") :
		TEXT("고개를 돌려 보니 우리가 세운 사다리부터 성 안으로 거두어 가고 있었다.");
}

const TCHAR* Defense(const FDefense& Fight)
{
	if (Fight.CityLost && Fight.Conscripted) return TEXT("빵집에 불이 그대로다. 앞치마를 벗을 새도 없이 성벽으로 끌려간 이들이 있다.");
	if (Fight.CityLost) return TEXT("성문이 닫혔다. 이번엔 우리가 문밖에 남았다.");
	switch (Fight.Battle.FriendlyFeat.Skill)
	{
	case ECitySkill::Moonfall: return TEXT("이번엔 우리 발밑에 흰 금이 있었다. 달이 그 너머로 쏟아졌다.");
	case ECitySkill::Crush: return TEXT("돌마루 병사가 작은 망치를 거둔다. 땅이 한참 더 울린다.");
	case ECitySkill::Flank: return TEXT("우리 뒤로 말 한 필이 돌아왔다. 갈기에 적의 깃발이 엉켜 있다.");
	case ECitySkill::Echo: return TEXT("두 번째 별이 지자 옆에 선 병사가 뒤늦게 눈을 깜빡였다.");
	case ECitySkill::Rekindle: return TEXT("전사자 명단에서 이름 하나를 지웠다. 종이에 재가 묻었다.");
	case ECitySkill::Sway: return TEXT("눈을 뜬 적병이 자기 칼끝에 걸린 제 군기를 보고 주저앉았다.");
	default:
		if (!Fight.Won) return TEXT("파수꾼이 부러진 창으로 돌아오는 이들의 수를 흙바닥에 새긴다.");
		return Fight.Battle.AlliedLosses>Fight.Recovered ? TEXT("저녁 배식이 끝났다. 주인을 기다리는 그릇들이 아직 따뜻하다.") :
			TEXT("문지기가 인원을 다시 셌다. 그제야 빗장을 내려놓고 웃었다.");
	}
}

const TCHAR* Inscription(const FRealm& World,EDiscovery Kind)
{
	using D=EDiscovery;
	auto Found=[&](D Item)
	{
		for (int I=0;I<World.HeroCount;++I) if (World.Leaders[I].Equipped(Item)) return true;
		return false;
	};
	if (Kind==D::Beacon && World.FindHero(EHeroId::Serin)!=INDEX_NONE) return TEXT("세린이 열한 번째 이름을 짚는다. “지기가 아직도 날 부르는구나.”");
	if (Kind==D::Hunt && Found(D::Beacon)) return TEXT("풀잎으로 나팔의 끝 음을 불자 풀숲에서 열한 번째 대답이 들린다.");
	if (Kind==D::Tablet && Found(D::Anvil)) return TEXT("모루에서 빠진 이빨을 갖다 대자 내 그림자가 먼저 망치를 든다.");
	if (Kind==D::Anvil && Found(D::Tablet)) return TEXT("뇌광석이 번쩍일 때만 군번표의 지워진 이름이 읽힌다.");
	if (Kind==D::Post && Found(D::Light)) return TEXT("초롱에 우표를 비추니 등대지기가 쓰고 지운 귀향 편지가 보인다.");
	if (Kind==D::Light && Found(D::Post)) return TEXT("등대지기에게서 답장이 왔다. ‘우편함은 아가미 바로 아래요.’");
	if (Kind==D::Ferry && Found(D::Spring)) return TEXT("노가 상류를 가리킨다. 물살 끝에서 아이가 맨발로 손을 흔든다.");
	if (Kind==D::Spring && Found(D::Ferry)) return TEXT("연어 노로 장화 밑창을 두드리자 샘물이 한 방울씩 거꾸로 오른다.");
	if (Kind==D::Shelf && Found(D::Caravan)) return TEXT("열셋째 쪽을 펼치니 내일 날짜로 된 상인의 영수증이 나온다.");
	if (Kind==D::Caravan && Found(D::Shelf)) return TEXT("주머니 안쪽에 책갈피가 꼭 맞는 홈이 있다. 내일 받을 몫일까?");
	if (Kind==D::Sleep && Found(D::Orchard)) return TEXT("베개에 사과 향이 밴 날, 나는 어제 만난 소년의 노년을 꿈꿨다.");
	if (Kind==D::Orchard && Found(D::Sleep)) return TEXT("베개에 사과를 올려 두었더니 아침엔 흰 꽃 한 송이가 남았다.");
	return Visit(Kind).After;
}

const TCHAR* Site(const FRealm& World,int Index)
{
	const auto& S=World.Sites[Index];
	if (S.ExpeditionSite())
	{
		switch (S.Wonder)
		{
		case EWonder::Hart: return TEXT("사슴이 물을 마시러 내려올 때마다 샘 속의 나무 한 그루가 가지를 잃는다.");
		case EWonder::Gate: return TEXT("돌문이 골짜기 위쪽을 가리고 있다. 손잡이는 어린애의 손이 닿을 만큼 낮다.");
		case EWonder::Ark: return TEXT("선창에서 물을 퍼내던 소년이 내 손에 작은 작살을 하나 쥐여 주고 달아났다.");
		case EWonder::Nest: return TEXT("알 하나가 껍데기를 안에서 두드린다. 두 번 두드리니 용이 바깥에서 한 번 답했다.");
		case EWonder::Observatory:
			return S.Stone ? TEXT("바위에 파묻힌 별이 눈을 가늘게 뜬다. 이쪽을 올려다보고 있었다.") :
				TEXT("천문대의 망원경은 땅을 향해 있다. 그 끝에 담긴 사람 하나가 내 쪽으로 고개를 든다.");
		case EWonder::Crown: return TEXT("용상까지 가는 계단에 무릎 자국이 파였다. 가장 위쪽 두 자국이 유난히 깊다.");
		default: return TEXT("등불을 들어 보니 심지 끝에 불씨 대신 아주 작은 석양 하나가 매달려 있다.");
		}
	}
	if (S.OffersChoice()) return Visit(S.Discovery).Opening;
	if (S.Shrine()) return City(World.Cities[S.RelicCity].Family).Finding;
	if (S.Belfry()) return TEXT("계단에 발을 얹자 위층에서 똑같은 걸음 소리가 났다.");
	if (S.Camp()) return Company(S.Company);
	if (Index==FRealm::Den) return TEXT("굴 안쪽의 늑대는 자꾸만 등 뒤를 돌아본다. 진흙에 찍힌 발자국이 유난히 작다.");
	if (S.Estate()) return World.IsBeast(S.Habitat()) ? Company(S.Habitat()) :
		TEXT("담장 너머로 호미 한 자루가 날아왔다. 손잡이에 ‘아직 여기 살고 있습니다’라고 적혀 있다.");
	return Index==0 ? TEXT("통나무마다 집 한 채씩 그려져 있다. 마지막 통나무엔 다리가 그려져 있었다.") :
		TEXT("채석공이 돌을 두드렸다. 맞은편 산에서 같은 박자로 답이 왔다.");
}

const TCHAR* Margin(const FRealmSite& Place,int Index)
{
	static constexpr const TCHAR* Letters[]={
		TEXT("“저 아이와 나는 동갑이었다. 오늘만 벌써 세 번.”   — 레브"),
		TEXT("“해가 지면 누가 먼저 불을 켜는지 보려고 밤을 새웠다. 별 쪽이 졌다.”   — 노아"),
		TEXT("“외상은 거절했지. 어제의 내가 이미 떼먹고 갔더군.”   — 카디르"),
		TEXT("“번개가 칠 때마다 내 그림자는 누구에게 절을 하는 걸까.”   — 연화"),
		TEXT("“내 배가 나보다 먼저 돌아왔다는 소문을 여기서 들었다.”   — 미레"),
		TEXT("“성문은 부수면 되지만 남의 편지를 뜯는 건 영 마음에 걸려.”   — 토란"),
		TEXT("“새가 우는 동안은 활시위를 놓지 마. 저건 사람이 내는 소리야.”   — 아린"),
		TEXT("“달이 이 책을 읽는 데 한 달이 걸린다. 그래서 하루에 한 쪽씩 밝아진다.”   — 비안"),
		TEXT("“등대를 등지고 서 봐. 맨 앞 사람의 그림자가 한 발 더 가 있을 거야.”   — 니샤"),
		TEXT("“투구 안쪽에 귀 모양을 새긴 건 돌아오는 발소리를 들으라고.”   — 보르"),
		TEXT("“내가 맡은 막차에는 빈자리가 하나 있다. 되도록 오래 비워 둘 생각이다.”   — 라칸"),
		TEXT("“사과를 불에 던지지 마. 다 꺼진 모닥불이 어제만큼 다시 타오르거든.”   — 유라")
	};
	static_assert(UE_ARRAY_COUNT(Letters)==int(EDiscovery::None));
	if (Place.OffersChoice()) return Letters[int(Place.Discovery)];
	if (Place.Belfry()) return TEXT("“밤마다 종을 세었다. 마지막 소리가 들리면 내 보초가 끝났다.”   — 시엘");
	if (Index==FRealm::Den) return TEXT("“늑대 새끼는 아직 사람 발자국이 위험하다는 걸 모른다.”   — 오르바");
	if (Index==0) return TEXT("“잘린 그루터기 위에 앉아 보렴. 그 나무가 어느 쪽으로 걷던 중인지 알게 돼.”   — 소목");
	if (Index==1) return TEXT("“눈이 오면 돌을 나르던 길이 제일 먼저 드러나. 저 밑에 아직 열이 남았어.”   — 헤다");
	return nullptr;
}

const TCHAR* Outcome(const FRealm& World,int Index)
{
	const auto& S=World.Sites[Index];
	if (S.ExpeditionSite())
	{
		switch (S.Wonder)
		{
		case EWonder::Hart: return TEXT("돌아오는 길에 내 발자국에서 싹이 났다. 사슴이 한 걸음 뒤를 따라왔다.");
		case EWonder::Gate: return TEXT("두 골짜기의 종이 한 음으로 울렸다. 문 아래 혼자 남겨진 작은 신이 한 짝 있다.");
		case EWonder::Ark: return S.Sailed ? TEXT("건너편에서 기다리던 소년은 벌써 노인이었다. 작살을 받아 이를 쑤시며 웃는다.") :
			TEXT("보물에 붙은 따개비를 긁어냈다. 금화마다 같은 소년의 얼굴이 한 살씩 늙어 간다.");
		case EWonder::Nest: return S.Chamber>1 ? TEXT("심장이 뛰자 둥지가 안쪽에서 두 번 두드려 왔다. 나도 모르게 가슴을 한 번 쳤다.") :
			TEXT("금화 부딪치는 소리마다 알이 따라 울었다. 고개를 들자 용이 그 소리를 세고 있었다.");
		case EWonder::Observatory:
			if (S.StarOrder==1) return TEXT("첫 불을 켰다. 바위 깊은 곳에서 누가 간신히 한쪽 눈을 뜬다.");
			if (S.StarOrder==2) return TEXT("두 번째 별이 깨어났다. 발밑에서 커다란 것이 나를 알아보고 눈을 깜박인다.");
			return TEXT("세 번째 빛이 켜지자 세상이 환해졌다. 이 땅은 누구의 눈꺼풀 위에 있는 걸까.");
		case EWonder::Crown: return TEXT("금실로 짠 군기 뒷면에 무릎 꿇은 왕이 보인다. 그 앞에는 빈 의자가 놓여 있다.");
		default: return TEXT("두 잎문 사이로 저녁놀이 접혔다. 반딧불이 하나가 아무도 없는 그 길을 먼저 걸었다.");
		}
	}
	if (S.OffersChoice())
	{
		const auto& Story=Visit(S.Discovery);
		return S.ChoseItem ? Story.Kept : Story.Used;
	}
	if (S.Shrine())
	{
		if (World.Works[S.RelicCity].Offered) return City(World.Cities[S.RelicCity].Family).Offering;
		return TEXT("받침대 위에 남은 먼지를 털자, 어딘가의 성문에 꼭 맞을 문장이 드러났다.");
	}
	if (S.Belfry()) return S.BellFloor==FRealm::BellTop ? TEXT("줄을 당긴 손은 하나였는데, 종을 멈춘 손은 둘이었다.") :
		TEXT("전리품을 들고 계단을 내려왔다. 다른 발소리는 한 층 더 올라갔다.");
	if (S.Camp()) return TEXT("막사 앞의 모집 공고에 우리 성의 인장이 찍혔다.");
	if (Index==FRealm::Den) return TEXT("이빨 하나를 주워 칼끝에 달았다. 작은 발자국들은 숲까지 이어졌다.");
	return Index==0 ? TEXT("목수들이 저마다 그려 둔 집을 찾아 목재를 실어 갔다.") :
		TEXT("돌마다 들어갈 자리가 정해져 있었다. 석수가 마지막 돌을 끼우자 노래가 멎었다.");
}
}
