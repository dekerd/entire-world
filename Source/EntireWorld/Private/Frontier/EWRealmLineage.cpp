#include "EW/Frontier/EWRealmLineage.h"
#include "EW/Frontier/EWRealmAtlas.h"

namespace EW::Frontier::Lineage
{
namespace
{
using T=ETrigger;
using A=EAction;

struct FHouse
{
	const TCHAR* Question;
	FPath Paths[Schools];
};

// Each row keeps the body's original attack. The three actions accumulate in order.
// Magic, Faith, Shamanism and Ancient are the four stable campaign indices.
constexpr FHouse Houses[]={
	{ // 브랜포드
		TEXT("성문에 남긴 빈 이름 한 칸은 누구를 위한 것인가?"), {
			{{TEXT("측량 근위대"),TEXT("일식 방패대"),TEXT("해를 재는 기사단")}, TEXT("반사각"), TEXT("일식계 성궤"),
			 TEXT("방패의 흠집을 모으면 다음 화살이 보인다."), T::Hit, {A::Mark,A::Thorn,A::Pierce}},
			{{TEXT("맹세 근위대"),TEXT("왕실 기사"),TEXT("태양 성기사")}, TEXT("빈자리 서약"), TEXT("열세 번째 방패"),
			 TEXT("내 뒤에 자리가 하나 있다. 네 이름부터 말해라."), T::Rescue, {A::Ward,A::Refuge,A::Pledge}},
			{{TEXT("잿이름 근위대"),TEXT("장송 기수"),TEXT("주인 없는 태양")}, TEXT("호명"), TEXT("이름을 삼키는 종"),
			 TEXT("명부의 빈칸에서 방금 전우의 목소리가 났다."), T::Loss, {A::Grief,A::Curse,A::Hunt}},
			{{TEXT("경첩 근위대"),TEXT("접문 기사"),TEXT("두 곳의 문지기")}, TEXT("두 번째 성문"), TEXT("앞뒤 없는 성문"),
			 TEXT("문이 움직이면 도망친 적도 우리 성안이다."), T::Near, {A::Shove,A::Reset,A::Rift}}
		}
	},
	{ // 달샘
		TEXT("흰 금 바깥에도 같은 달을 띄울 수 있을까?"), {
			{{TEXT("월면 마도사"),TEXT("월광 현자"),TEXT("만월 대마법사")}, TEXT("식의 예보"), TEXT("달을 재는 우물"),
			 TEXT("한 번 고인 달빛은 정확히 한 박자 뒤 다시 떨어진다."), T::Strike, {A::Mine,A::Mark,A::Mirror}},
			{{TEXT("초승달 순례자"),TEXT("성월 기도사"),TEXT("금 밖의 성모")}, TEXT("달울타리"), TEXT("경계 없는 예배당"),
			 TEXT("금 밖에서 아이가 울었다. 그래서 금을 지웠다."), T::Aim, {A::Ward,A::Chorus,A::Dome}},
			{{TEXT("몽유 술사"),TEXT("월식 무당"),TEXT("검은 달의 태주")}, TEXT("이슬 굿"), TEXT("달잠 성궤"),
			 TEXT("고인 달을 깨우지 마라. 몸을 뒤척일 때마다 마을이 탄다."), T::Cluster, {A::Curse,A::Silk,A::Fire}},
			{{TEXT("반월 기술자"),TEXT("달궤도 직공"),TEXT("두 하늘의 주인")}, TEXT("월면 전위"), TEXT("이면의 달문"),
			 TEXT("수면을 올려다보면 적의 등짝이 보인다."), T::Far, {A::Mirror,A::Collapse,A::Refire}}
		}
	},
	{ // 돌마루
		TEXT("산의 심장과 망치가 같은 박자로 뛰는 날에는?"), {
			{{TEXT("진동 석갑병"),TEXT("균열 감정관"),TEXT("산을 가르는 자")}, TEXT("공명 시험"), TEXT("일곱 음의 채석장"),
			 TEXT("제일 작은 망치가 가장 멀리 닿는 틈이 있다."), T::Heavy, {A::Pulse,A::Pierce,A::Burst}},
			{{TEXT("석벽 수호병"),TEXT("수정 수호자"),TEXT("산맥의 방패")}, TEXT("받침돌"), TEXT("첫 버팀목 성궤"),
			 TEXT("내가 견디고 있으니 산 아래 마을도 숨 쉰다."), T::Hit, {A::Wall,A::Mercy,A::Dome}},
			{{TEXT("무덤 채석공"),TEXT("골종 타수"),TEXT("산 아래의 장례왕")}, TEXT("묻힌 발소리"), TEXT("천 겹의 묘실"),
			 TEXT("발걸음 하나가 멎을 때 땅 밑에서 열 걸음이 울린다."), T::Loss, {A::Grief,A::Draw,A::Sweep}},
			{{TEXT("기어 석갑병"),TEXT("단층 운반자"),TEXT("움직이는 산맥")}, TEXT("지층 역전"), TEXT("접히는 산맥"),
			 TEXT("산은 옮기기 어렵다. 산 밑의 눈금을 돌리는 편이 쉽다."), T::CloseShot, {A::Shove,A::Dust,A::Rewind}}
		}
	},
	{ // 왕의 관문
		TEXT("문을 등진 말은 누구를 마중하는가?"), {
			{{TEXT("풍압 창기사"),TEXT("혜성 기병"),TEXT("폭풍을 꿰는 창")}, TEXT("쐐기 궤적"), TEXT("풍속계 성궤"),
			 TEXT("창끝이 그릴 선을 먼지가 먼저 그려 준다."), T::Charge, {A::Mark,A::Pierce,A::Seeker}},
			{{TEXT("서임 창기사"),TEXT("백마 기수"),TEXT("돌아온 왕의 창")}, TEXT("왕의 귀로"), TEXT("마중의 개선문"),
			 TEXT("나는 마지막 기수가 돌아올 때까지 뒤를 맡는다."), T::Rescue, {A::Refuge,A::Ward,A::Chorus}},
			{{TEXT("황혼 적창병"),TEXT("홍련 무장"),TEXT("용창 대장군")}, TEXT("무주마의 질주"), TEXT("빈 안장의 왕좌"),
			 TEXT("주인이 내린 말의 그림자는 아직 달리고 있다."), T::Alone, {A::Venom,A::Price,A::Reap}},
			{{TEXT("기륜 창병"),TEXT("질주 기관사"),TEXT("황금 바퀴의 왕")}, TEXT("샛길 열기"), TEXT("끝없는 회전문"),
			 TEXT("말발굽 세 번. 네 번째는 적의 뒤에서 난다."), T::Charge, {A::Blink,A::Delay,A::Torrent}}
		}
	},
	{ // 별의 첨탑
		TEXT("종은 한 번 울렸는데 어디서 두 번째 소리가 났을까?"), {
			{{TEXT("별빛 예언자"),TEXT("연성 관측자"),TEXT("쌍성의 증명자")}, TEXT("연성 시차"), TEXT("쌍성의 천구의"),
			 TEXT("첫째 별의 자국에 둘째 별의 도착 시각을 적었다."), T::Strike, {A::Seeker,A::Arc,A::Mine}},
			{{TEXT("유성 성가대"),TEXT("천문 사제"),TEXT("은하의 사도")}, TEXT("별을 잇는 합창"), TEXT("돌아오는 성가대석"),
			 TEXT("두 별 사이 가장 어두운 곳에도 노랫소리는 도착한다."), T::Pair, {A::Salute,A::Ward,A::Chorus}},
			{{TEXT("이명 점술사"),TEXT("흉성 청자"),TEXT("종이 울린 뒤의 별")}, TEXT("흉성 맞이"), TEXT("밤을 듣는 귓바퀴"),
			 TEXT("아직 치지 않은 종이 울렸다. 그 소리를 따라가면 된다."), T::Kill, {A::Hunt,A::Grief,A::Volley}},
			{{TEXT("성도 수리공"),TEXT("궤도 조율사"),TEXT("열두 번째 공전")}, TEXT("복제 오차"), TEXT("멈춘 천동기"),
			 TEXT("어젯밤을 통째로 다시 돌리면 화살은 두 번 꽂힌다."), T::Again, {A::Refire,A::Reset,A::Mirror}}
		}
	},
	{ // 잿빛 성소
		TEXT("재 묻은 장갑이 손을 들 때 누구의 이름을 부를까?"), {
			{{TEXT("도가니 감식자"),TEXT("백열 단조사"),TEXT("불의 첫 원소")}, TEXT("재의 온도"), TEXT("꺼지지 않는 도가니"),
			 TEXT("사라진 불의 온도는 남은 재를 거슬러 잴 수 있다."), T::Hit, {A::Thorn,A::Pulse,A::Fire}},
			{{TEXT("청동 서약병"),TEXT("화로 기사"),TEXT("새벽 점호관")}, TEXT("빈 갑옷의 응답"), TEXT("세 번째 점호종"),
			 TEXT("한 자리가 비었다. 그 자리를 위해 불을 지핀다."), T::Loss, {A::Ward,A::Refire,A::Pledge}},
			{{TEXT("청동 투사"),TEXT("화염 거신병"),TEXT("용광로 거신")}, TEXT("재 먹는 장갑"), TEXT("재로 가득 찬 손"),
			 TEXT("상자 속에서 주먹 하나가 문을 두드린다."), T::Wound, {A::Feast,A::Grief,A::Sweep}},
			{{TEXT("풀무 장인"),TEXT("환류 기갑병"),TEXT("다시 걷는 용광로")}, TEXT("역회전 풀무"), TEXT("거꾸로 도는 화로"),
			 TEXT("식고 있던 철판이 검을 만나자 어제의 불로 돌아왔다."), T::Near, {A::Draw,A::Wall,A::Reset}}
		}
	},
	{ // 심연의 눈
		TEXT("거울에 남은 시선은 누구의 명령을 따르는가?"), {
			{{TEXT("각면 검사"),TEXT("거울 방정사"),TEXT("천면의 검성")}, TEXT("사각 관측"), TEXT("뒤를 비추는 눈"),
			 TEXT("칼끝을 보지 마라. 거울 속 손목은 거짓말을 못 한다."), T::Lone, {A::Mark,A::Seeker,A::Mirror}},
			{{TEXT("눈가린 기사"),TEXT("석상 파수병"),TEXT("시선의 순교자")}, TEXT("대신 본 빛"), TEXT("눈감은 수호상"),
			 TEXT("친구가 저것과 눈을 맞추기 전에 내가 먼저 돌아선다."), T::Aim, {A::Curse,A::Ward,A::Pledge}},
			{{TEXT("심연 기사"),TEXT("흑염 기사"),TEXT("심연의 군주")}, TEXT("눈먼 선고"), TEXT("잠들지 않는 눈꺼풀"),
			 TEXT("네가 본 것은 거울이다. 너를 본 것은 무엇이었지?"), T::Strike, {A::Curse,A::Draw,A::Price}},
			{{TEXT("반사면 검객"),TEXT("배면 잠행자"),TEXT("거울 밖의 제왕")}, TEXT("이면 출구"), TEXT("통과하는 거울"),
			 TEXT("거울에 비친 문으로 들어가 보았다. 적의 등 뒤였다."), T::Bell, {A::Rift,A::Blink,A::Hush}}
		}
	},
	{ // 두루재
		TEXT("산 한 줄을 접으면 저편 마을의 아침은 어디로 갈까?"), {
			{{TEXT("쌍머리제비"),TEXT("화첩공작"),TEXT("천겹봉황")}, TEXT("접힌 수평선"), TEXT("하늘을 접는 서안"),
			 TEXT("산등성이를 맞대면 어제와 오늘의 화살 구멍이 겹친다."), T::Trap, {A::Mark,A::Pierce,A::Mine}},
			{{TEXT("종이학 한 쌍"),TEXT("길잡이 백로"),TEXT("만가의 귀향조")}, TEXT("돌아오는 편지"), TEXT("편지로 지은 둥지"),
			 TEXT("산에 남겨진 이름을 날개 안에 적어 집으로 가져간다."), T::Rescue, {A::Ward,A::Salute,A::Refire}},
			{{TEXT("먹물올빼미"),TEXT("수묵귀조"),TEXT("봉인 풀린 밤산")}, TEXT("번지는 먹"), TEXT("검은 폭포의 벼루"),
			 TEXT("접을 때마다 산은 하나 늘고, 사람은 하나 지워진다."), T::Cluster, {A::Venom,A::Silk,A::Grief}},
			{{TEXT("모서리제비"),TEXT("축지날개"),TEXT("여백을 나는 대붕")}, TEXT("뒷면 항로"), TEXT("백지 너머의 누각"),
			 TEXT("새가 종이를 마주 접자, 앞장의 적이 뒷장에 끼였다."), T::Far, {A::Rift,A::Snare,A::Rewind}}
		}
	},
	{ // 매듭성
		TEXT("결말이 둘인 이야기는 어느 쪽이 거짓인가?"), {
			{{TEXT("깃펜거미"),TEXT("책등거미"),TEXT("천년 이야기거미")}, TEXT("가정과 증명"), TEXT("끝이 둘인 책장"),
			 TEXT("줄을 달리해도 두 목숨은 한 문장에서 끝난다."), T::Trap, {A::Arc,A::Seeker,A::Burst}},
			{{TEXT("비단등거미"),TEXT("요람직조거미"),TEXT("하늘을 꿰맨 어미")}, TEXT("구명의 매듭"), TEXT("어머니의 반짇고리"),
			 TEXT("네가 실을 놓쳐도 내 쪽 끝은 끊어지지 않는다."), T::Rescue, {A::Mercy,A::Wall,A::Pledge}},
			{{TEXT("눈물실거미"),TEXT("상복거미"),TEXT("장송의 꼭두각시")}, TEXT("뒤따른 문상객"), TEXT("이야기를 먹는 수의"),
			 TEXT("거미줄에 걸린 그림자에게 죽는 법을 읽어 주었다."), T::Kill, {A::Grief,A::Curse,A::Reap}},
			{{TEXT("북실거미"),TEXT("톱니북거미"),TEXT("인연의 베틀왕")}, TEXT("잘못 꿴 날실"), TEXT("되감는 북틀"),
			 TEXT("이야기의 끝 한 줄을 빼서 첫 장에 꿰었다."), T::Again, {A::Collapse,A::Mine,A::Refire}}
		}
	},
	{ // 새발궁
		TEXT("집이 주인을 찾아 나가면 누가 돌아올 문을 지키나?"), {
			{{TEXT("자오선 찻집"),TEXT("별길 관측소"),TEXT("긴 다리 천문성")}, TEXT("이삿길 방정식"), TEXT("문턱의 자오선"),
			 TEXT("집을 옮겨도 굴뚝의 그림자는 원래 주소를 기억한다."), T::Near, {A::Snare,A::Mine,A::Dust}},
			{{TEXT("황새방앗간"),TEXT("걸음산채"),TEXT("걷는 겨울궁전")}, TEXT("문 안의 불빛"), TEXT("꺼지지 않는 현관"),
			 TEXT("문밖에 남은 발자국이 하나라도 있으면 집은 잠들지 않는다."), T::Trap, {A::Ward,A::Wall,A::Pledge}},
			{{TEXT("닭발 도깨비집"),TEXT("식인여관"),TEXT("밤을 삼킨 저택")}, TEXT("열쇠 없는 방"), TEXT("지하의 식탁"),
			 TEXT("아침에 문을 열었다. 안에서 손님이 한 명 더 두드렸다."), T::Wound, {A::Draw,A::Feast,A::Price}},
			{{TEXT("외발초소"),TEXT("다리 달린 성루"),TEXT("어제 도착한 궁전")}, TEXT("떠도는 주소"), TEXT("어긋난 문지방"),
			 TEXT("아직 떠나지도 않은 집에 지난겨울의 내가 세 들어 산다."), T::Shift, {A::Refuge,A::Reset,A::Rewind}}
		}
	},
	{ // 손끝나루
		TEXT("구하려고 뻗은 손이 내 발목을 잡을 때 놓을 수 있을까?"), {
			{{TEXT("파문수달"),TEXT("외팔물범"),TEXT("강을 낚는 왕")}, TEXT("물살의 추"), TEXT("심도를 재는 낚싯바늘"),
			 TEXT("몸무게를 속여도 꼬리 끝에 걸린 물결은 속이지 못한다."), T::Trap, {A::Mark,A::Delay,A::Torrent}},
			{{TEXT("백금발수달"),TEXT("나룻배지기"),TEXT("천 명의 뱃사공")}, TEXT("마지막 손잡이"), TEXT("고리로 엮은 뗏목"),
			 TEXT("놓아도 좋다. 손이 하나 더 남아 있다."), T::Rescue, {A::Refuge,A::Wall,A::Mend}},
			{{TEXT("아우이소틀"),TEXT("갈고리발톱"),TEXT("익사자의 오른손")}, TEXT("빠진 손가락"), TEXT("물 아래의 약혼식장"),
			 TEXT("반지를 돌려 달랬더니 손목까지 잡아챘다."), T::Lone, {A::Draw,A::Venom,A::Feast}},
			{{TEXT("집게꼬리족제비"),TEXT("물레꼬리수달"),TEXT("두 강의 낚시꾼")}, TEXT("낚싯줄 되감기"), TEXT("거꾸로 감긴 물레"),
			 TEXT("강물의 양 끝을 같은 실패에 감으면 누가 누구를 낚을까?"), T::Shift, {A::Rift,A::Hush,A::Reset}}
		}
	},
	{ // 고래턱
		TEXT("오늘 닻을 내린 섬이 어제 그 자리에 있었을까?"), {
			{{TEXT("음파아귀"),TEXT("공명뼈고래"),TEXT("심해의 종유섬")}, TEXT("반향 수심도"), TEXT("바다의 소리굽쇠"),
			 TEXT("갈비 두 대를 두드리면 섬보다 큰 빈 곳이 울린다."), T::Cluster, {A::Collapse,A::Burst,A::Mine}},
			{{TEXT("구조등아귀"),TEXT("성당고래"),TEXT("방주를 품은 섬")}, TEXT("피난항"), TEXT("한숨 쉬는 방파제"),
			 TEXT("이 입안에서 폭풍을 난 배들이 등불을 달아 주었다."), T::Rescue, {A::Wall,A::Mercy,A::Dome}},
			{{TEXT("닻아귀"),TEXT("묘지뼈고래"),TEXT("섬고래 하프구파")}, TEXT("섬이 닫힌 날"), TEXT("항구의 마지막 이빨"),
			 TEXT("흰 말뚝이 전부 일어선 뒤에야 선원들은 항구가 배고픈 줄 알았다."), T::Trap, {A::Feast,A::Snare,A::Sweep}},
			{{TEXT("쌍문아귀"),TEXT("갑문고래"),TEXT("해구의 문짝")}, TEXT("수문 뒤집기"), TEXT("바닥 없는 갑문"),
			 TEXT("조수표에서 빈 한 칸을 뽑자 물과 배가 한꺼번에 쏟아졌다."), T::Near, {A::Collapse,A::Hush,A::Ebb}}
		}
	},
	{ // 별돛섬
		TEXT("하늘에 그물을 던지면 바다 밑의 별이 걸릴까?"), {
			{{TEXT("유성가오리"),TEXT("별비늘잉어"),TEXT("은하를 거른 붕")}, TEXT("별무리 관측"), TEXT("천구의 그물"),
			 TEXT("어부는 별이 다시 지나갈 자리만 골라 그물을 쳤다."), T::Far, {A::Snipe,A::Seeker,A::Volley}},
			{{TEXT("등대날치"),TEXT("달돛고래"),TEXT("밤을 건넨 흰날개")}, TEXT("고향 별자리"), TEXT("새벽을 매단 돛대"),
			 TEXT("잠든 아이 대신 별 하나가 돛대 위에서 길을 보았다."), T::Edge, {A::Salute,A::Refire,A::Dome}},
			{{TEXT("심해연"),TEXT("별먹이가오리"),TEXT("북극성을 문 악어연")}, TEXT("뜯긴 밤하늘"), TEXT("매듭 없는 별자리"),
			 TEXT("하늘에 구멍이 나면 그 밑의 바다에서는 비명이 들린다."), T::Lone, {A::Venom,A::Mirror,A::Hunt}},
			{{TEXT("날개잉어"),TEXT("고래꼬리붕"),TEXT("천해곤붕")}, TEXT("수평선 접속"), TEXT("거꾸로 뜬 선착장"),
			 TEXT("하늘 끝을 지나서 돌아보니 내 꼬리가 아래로 솟아올랐다."), T::Edge, {A::Mirror,A::Rift,A::Reset}}
		}
	},
	{ // 쇠울
		TEXT("성문을 먹어 치운 짐승을 문지기로 삼을 수 있을까?"), {
			{{TEXT("자석멧돼지"),TEXT("자철갑웅"),TEXT("천근을 끄는 짐승")}, TEXT("인력 시험"), TEXT("북쪽을 삼킨 자석"),
			 TEXT("바늘을 북쪽으로 놓았다. 짐승이 돌아서자 북쪽이 바뀌었다."), T::Hit, {A::Draw,A::Arc,A::Sweep}},
			{{TEXT("놋종먹이"),TEXT("종루곰"),TEXT("성벽을 진 어미곰")}, TEXT("녹여 만든 방패"), TEXT("첫 숟갈의 종루"),
			 TEXT("성문을 다 먹은 날 짐승은 그 자리에 몸을 웅크렸다."), T::Rescue, {A::Wall,A::Thorn,A::Pledge}},
			{{TEXT("불가사리"),TEXT("화로철웅"),TEXT("성문 먹는 불가살")}, TEXT("허기의 대가"), TEXT("비지 않는 밥그릇"),
			 TEXT("처음에는 바늘 하나면 됐다. 오늘은 성벽을 한 줄 더 달랬다."), T::Trap, {A::Feast,A::Price,A::Reset}},
			{{TEXT("회전톱산저"),TEXT("금속절삭곰"),TEXT("왕국을 간 이빨")}, TEXT("역니바퀴"), TEXT("물리는 톱니성문"),
			 TEXT("마지막 이빨이 돌아가는 동안 먹힌 성문이 밖으로 돋아났다."), T::CloseShot, {A::Shove,A::Rewind,A::Rift}}
		}
	},
	{ // 가시왕관
		TEXT("내일 꽂힐 가시의 방향을 오늘 바꿀 수 있을까?"), {
			{{TEXT("만티코어"),TEXT("밤날개 만티코어"),TEXT("가시관 제왕")}, TEXT("꿰뚫는 성도"), TEXT("전갈자리 관측대"),
			 TEXT("왕관의 구멍으로 보면 두 심장이 한 점에 포개진다."), T::Strike, {A::Mark,A::Pierce,A::Seeker}},
			{{TEXT("백침사자"),TEXT("왕좌지기"),TEXT("후계 없는 왕사자")}, TEXT("왕이 진 가시"), TEXT("가시꽃의 빈 왕좌"),
			 TEXT("왕위에 오르는 날 새 왕은 전우의 등에 박힌 가시를 뽑아 썼다."), T::Pair, {A::Salute,A::Retreat,A::Chorus}},
			{{TEXT("독침인면수"),TEXT("수의날개"),TEXT("죽은 왕의 전갈")}, TEXT("유언의 독"), TEXT("독 오른 가시관"),
			 TEXT("죽은 왕의 마지막 말이 꼬리 끝에 맺혔다."), T::Cull, {A::Venom,A::Reap,A::Hunt}},
			{{TEXT("침반사자"),TEXT("회전익갈기"),TEXT("북쪽 없는 추격자")}, TEXT("비뚤어진 북쪽"), TEXT("스스로 도는 왕관"),
			 TEXT("한 칸 삐뚤어진 왕관은 방패 옆에 숨은 표적을 가리켰다."), T::Far, {A::Mirror,A::Dust,A::Torrent}}
		}
	},
	{ // 아홉목
		TEXT("잘린 목이 산이 된다면 용이 잃은 것은 무엇일까?"), {
			{{TEXT("삼두룡"),TEXT("늪 히드라"),TEXT("화산 히드라")}, TEXT("분열 도식"), TEXT("목이 돋는 분화구"),
			 TEXT("머리가 새로 나올 자리마다 서로 다른 먹이를 매달았다."), T::Cluster, {A::Arc,A::Burst,A::Volley}},
			{{TEXT("샘목수룡"),TEXT("수원지기"),TEXT("아홉 골짜기의 어미")}, TEXT("하나의 심장"), TEXT("아홉 샘의 뿌리"),
			 TEXT("물길은 아홉 갈래지만 첫 물을 길은 심장은 하나다."), T::Loss, {A::Mercy,A::Wall,A::Mend}},
			{{TEXT("무덤목살모사"),TEXT("해골 히드라"),TEXT("목 없는 아홉 왕")}, TEXT("잃은 목의 노래"), TEXT("잘린 머리의 합창단"),
			 TEXT("입 하나가 흙에 떨어지면 땅속에서 합창이 시작된다."), T::Loss, {A::Grief,A::Feast,A::Sweep}},
			{{TEXT("분절삼두룡"),TEXT("경첩히드라"),TEXT("자기 꼬리를 문 산맥")}, TEXT("목뼈 맞물리기"), TEXT("스스로 자라는 다리"),
			 TEXT("머리 하나가 다음 모퉁이를 열면 나머지 여덟이 그곳으로 쏠린다."), T::Heavy, {A::Collapse,A::Reset,A::Hush}}
		}
	},
	{ // 잠장터
		TEXT("남의 악몽을 대신 꾼 밤은 누구의 기억이 될까?"), {
			{{TEXT("무늬기록맥"),TEXT("투명꿈맥"),TEXT("깨어 있는 백일몽")}, TEXT("잠결의 잔상"), TEXT("꿈을 말리는 유리실"),
			 TEXT("악몽의 가장 흐린 자국이 두 번째 칼의 길을 알려 주었다."), T::Trap, {A::Mark,A::Seeker,A::Mine}},
			{{TEXT("베개뿔맥"),TEXT("자장가맥"),TEXT("마지막 잠의 수호자")}, TEXT("빌려준 단잠"), TEXT("잠들지 않는 요람"),
			 TEXT("오늘 밤 내 몫의 좋은 꿈은 저 아이에게 주었다."), T::Rescue, {A::Ward,A::Salute,A::Mend}},
			{{TEXT("바쿠"),TEXT("반달바쿠"),TEXT("영원을 삼킨 바쿠")}, TEXT("꿈값 흥정"), TEXT("아직 깨지 않은 장터"),
			 TEXT("값은 아침 한 번. 내일 해가 뜰 때는 눈을 뜨지 마라."), T::Trap, {A::Curse,A::Price,A::Hunt}},
			{{TEXT("시계코맥"),TEXT("톱니잠맥"),TEXT("새벽을 생략한 꿈")}, TEXT("건너뛴 아침"), TEXT("세 번째 새벽의 문"),
			 TEXT("모래시계에서 잠든 동안의 모래만 한 줌 덜어 냈다."), T::Bell, {A::Delay,A::Refire,A::Reset}}
		}
	},
	{ // 검은 저울
		TEXT("사람 하나의 무게는 함께 사는 사람을 떼고도 잴 수 있을까?"), {
			{{TEXT("백추악어"),TEXT("깃저울아귀"),TEXT("심장을 재는 자")}, TEXT("비중 판독"), TEXT("깃털 한 올의 법정"),
			 TEXT("심장보다 먼저 떨리는 저울판을 보아라. 두 번째 판결이 보인다."), T::Heavy, {A::Mark,A::Pulse,A::Reap}},
			{{TEXT("깃털수문수"),TEXT("무죄의 갈기"),TEXT("심장을 돌려준 자")}, TEXT("보증인"), TEXT("한 쌍의 증인석"),
			 TEXT("내가 저 사람과 보낸 세월을 빈 저울에 올렸다."), T::Wound, {A::Mercy,A::Ward,A::Pledge}},
			{{TEXT("저울아귀"),TEXT("아미트"),TEXT("일몰의 재판관")}, TEXT("판결 집행"), TEXT("해를 삼킨 저울"),
			 TEXT("그날 해가 지지 않은 것은 재판이 아직 끝나지 않아서다."), T::Cull, {A::Reap,A::Feast,A::Grief}},
			{{TEXT("균형륜악어"),TEXT("역추사자"),TEXT("판결을 뒤집은 짐승")}, TEXT("영점 조절"), TEXT("멈춘 저울의 축"),
			 TEXT("접시를 바꾸지 않고도 판결을 뒤집는 축이 있다."), T::Again, {A::Rewind,A::Rift,A::Delay}}
		}
	},
	{ // 눈불숲
		TEXT("불빛이 전부 눈을 감는 순간에도 길이 있을까?"), {
			{{TEXT("홍채살모사"),TEXT("겹눈비룡"),TEXT("낮을 쪼갠 무지개뱀")}, TEXT("불빛 굴절"), TEXT("빛을 접는 숲"),
			 TEXT("비늘의 눈 하나마다 같은 불길이 다른 자리에서 타올랐다."), T::Strike, {A::Fire,A::Arc,A::Mirror}},
			{{TEXT("불씨비단뱀"),TEXT("등불날개"),TEXT("길 잃은 자의 일출")}, TEXT("길잡이 비늘"), TEXT("길 위의 등잔나무"),
			 TEXT("뒤처진 아이가 울자 앞선 등이 하나씩 되돌아왔다."), T::Aim, {A::Ward,A::Refire,A::Mend}},
			{{TEXT("보이타타"),TEXT("눈불비룡"),TEXT("천눈의 태양뱀")}, TEXT("감기지 않는 눈"), TEXT("그림자를 묻은 눈동자"),
			 TEXT("한눈을 감을 때마다 숲길 하나가 불속에서 사라진다."), T::Cluster, {A::Snare,A::Curse,A::Fire}},
			{{TEXT("광륜구렁이"),TEXT("렌즈날개"),TEXT("낮을 훔친 테두리")}, TEXT("불자리 맞추기"), TEXT("한낮을 가둔 고리"),
			 TEXT("원 안에서 꼬리에 닿았던 불이 원 밖의 머리로 옮겨 갔다."), T::Far, {A::Mine,A::Collapse,A::Hush}}
		}
	},
	{ // 뒤꿈치골
		TEXT("숲을 떠나는 발자국이 전부 숲으로 향한 까닭은?"), {
			{{TEXT("역보산양"),TEXT("불볏나침수"),TEXT("발자국을 쓴 산신")}, TEXT("보폭 재기"), TEXT("걸음을 새긴 바위"),
			 TEXT("마지막 발굽 자국에 첫 발을 얹으면 길이 제자리로 온다."), T::Trap, {A::Snare,A::Mine,A::Seeker}},
			{{TEXT("길잡이뿔양"),TEXT("귀향의 흰발"),TEXT("집으로 걷는 숲")}, TEXT("돌아갈 발판"), TEXT("집으로 난 오솔길"),
			 TEXT("숲에 들어온 아이가 돌아갈 때까지 내 발도 거꾸로 두기로 했다."), T::Shift, {A::Ward,A::Refire,A::Mend}},
			{{TEXT("불발굽짐승"),TEXT("혼불갈기"),TEXT("흔적을 먹는 붉은 신")}, TEXT("숲의 실종자"), TEXT("지워진 길의 무덤"),
			 TEXT("뒤돌아본 순간 네 그림자가 앞에서 손짓할 것이다."), T::Lone, {A::Curse,A::Venom,A::Rewind}},
			{{TEXT("두길산양"),TEXT("톱니발굽"),TEXT("어제의 뒤꿈치")}, TEXT("되밟은 내일"), TEXT("숲의 뒷문"),
			 TEXT("마지막 발자국을 지우자 달려오던 병사의 첫발도 지워졌다."), T::Trap, {A::Delay,A::Rewind,A::Rift}}
		}
	},
	{ // 만씨앗정
		TEXT("잃어버린 숲 한 채를 깃털 한 장으로 기를 수 있을까?"), {
			{{TEXT("꽃가루공작"),TEXT("발아조"),TEXT("계절을 부화시킨 새")}, TEXT("바람에 실린 꽃술"), TEXT("네 계절의 온실"),
			 TEXT("정원사는 꽃이 지기도 전에 다음 꽃의 자리를 알았다."), T::Strike, {A::Mine,A::Burst,A::Volley}},
			{{TEXT("구름꼬리새"),TEXT("약초날개"),TEXT("만종수의 시무르그")}, TEXT("치유의 낙종"), TEXT("만 가지 씨앗의 둥지"),
			 TEXT("다친 날개의 빈자리에 처음 보는 꽃이 피었다."), T::Rescue, {A::Mercy,A::Salute,A::Pledge}},
			{{TEXT("찔레부리"),TEXT("잿빛산란조"),TEXT("검은 과수원의 왕모")}, TEXT("새가 물어 온 밤"), TEXT("씨앗을 묻는 석관"),
			 TEXT("도려낸 병을 씨앗으로 심었더니 모르는 목소리가 돋았다."), T::Loss, {A::Grief,A::Venom,A::Feast}},
			{{TEXT("태엽날개"),TEXT("회전꽃새"),TEXT("해를 돌리는 수레새")}, TEXT("두 번째 개화"), TEXT("계절을 건너뛴 과수원"),
			 TEXT("가을을 돌려 끼우자 나무에 지난해 봄의 꽃이 다시 맺혔다."), T::Bell, {A::Refire,A::Salute,A::Chorus}}
		}
	},
	{ // 문지기굴
		TEXT("세 입이 서로 다른 이름을 부르면 누가 문을 통과할까?"), {
			{{TEXT("잔향사냥개"),TEXT("동굴삼두견"),TEXT("메아리를 문 세 입")}, TEXT("세 겹의 짖음"), TEXT("되울리는 세 문"),
			 TEXT("셋이 같은 음으로 짖자 문 안에 숨은 자의 뼈가 울렸다."), T::Near, {A::Pulse,A::Arc,A::Burst}},
			{{TEXT("문턱지기개"),TEXT("열쇠갈기"),TEXT("돌아온 자의 파수견")}, TEXT("귀환의 암호"), TEXT("기다리는 자의 문고리"),
			 TEXT("떠날 때 맡긴 내 이름을 세 입이 고스란히 지키고 있었다."), T::Pair, {A::Wall,A::Salute,A::Pledge}},
			{{TEXT("지하삼두견"),TEXT("망혼을 좇는 개"),TEXT("검은 문 케르베로스")}, TEXT("셋째 입의 삯"), TEXT("지하의 세 밥그릇"),
			 TEXT("첫째는 이름을, 둘째는 숨을. 마지막 입은 네가 놓지 못한 것을 받는다."), T::Trap, {A::Curse,A::Price,A::Sweep}},
			{{TEXT("엇문쌍두견"),TEXT("빗장삼두견"),TEXT("세 갈래의 한 문")}, TEXT("문짝 바꿔 달기"), TEXT("안팎이 뒤섞인 문"),
			 TEXT("셋째 문을 열었더니 첫째 입속이었다."), T::CloseShot, {A::Rift,A::Hush,A::Dust}}
		}
	}
};
static_assert(UE_ARRAY_COUNT(Houses)==Atlas::End && LastTier==FCity::Tiers && Forms==14);

constexpr const TCHAR* Triggers[]={
	TEXT("첫 공격"), // Strike
	TEXT("두 번째 공격"), // Again
	TEXT("다른 아군이 280 안에 있을 때 공격"), // Pair
	TEXT("서로 220 안에 모인 적을 공격"), // Cluster
	TEXT("220 안에 동료가 없는 적을 공격"), // Lone
	TEXT("거리 280 이상에서 사격"), // Far
	TEXT("적이 175 안에 진입"), // Near
	TEXT("본대 체력이 절반 이하로 하락"), // Wound
	TEXT("320 안의 다른 아군이 피격"), // Rescue
	TEXT("본대가 첫 피해를 받음"), // Hit
	TEXT("아군 첫 전사 발생"), // Loss
	TEXT("체력 절반 이하인 적을 공격"), // Cull
	TEXT("첫 적 부대 전멸"), // Kill
	TEXT("전장 위·아래 가장자리에서 공격"), // Edge
	TEXT("250 이상 이동한 뒤 공격"), // Charge
	TEXT("본대 이상으로 수가 많은 적을 공격"), // Heavy
	TEXT("누군가 강제로 자리를 옮김"), // Shift
	TEXT("전투 시작 3초 경과"), // Bell
	TEXT("적이 아군의 후방 사수를 공격"), // Aim
	TEXT("거리 200 안에서 공격"), // CloseShot
	TEXT("260 안에 다른 아군이 없을 때 공격"), // Alone
	TEXT("본대가 고유 기술을 발동"), // Trap
};
static_assert(UE_ARRAY_COUNT(Triggers)==int(ETrigger::Count));

struct FActionText
{
	const TCHAR* Title;
	const TCHAR* Text;
};
constexpr FActionText Actions[]={
	{TEXT("잔광"),TEXT("주 표적에 55% 추가타")}, // Pulse
	{TEXT("파문"),TEXT("표적 반경 155의 적 셋에 35%씩")}, // Burst
	{TEXT("도약"),TEXT("표적의 이웃 하나에 65% 추가타")}, // Arc
	{TEXT("꿰뚫기"),TEXT("표적 뒤 직선상의 적 하나에 90% 관통")}, // Pierce
	{TEXT("시한진"),TEXT("1초 뒤 같은 자리에 85% 폭발")}, // Mine
	{TEXT("대칭점"),TEXT("상하 반대편에 가장 가까운 적에 60%")}, // Mirror
	{TEXT("유성우"),TEXT("모든 적에 25%씩")}, // Volley
	{TEXT("추적"),TEXT("1.2초 뒤 같은 적을 쫓아 80% 타격")}, // Seeker
	{TEXT("약점"),TEXT("표적이 받는 다음 타격 40% 증폭")}, // Mark
	{TEXT("월경"),TEXT("가장 먼 적에 70% 타격")}, // Snipe
	{TEXT("회오리"),TEXT("본대 주변 적 셋에 50%씩")}, // Sweep
	{TEXT("수호"),TEXT("위험한 아군 하나에 공격력의 85%만큼 보호막")}, // Ward
	{TEXT("성벽"),TEXT("본대와 이웃 둘에 45%씩 보호막")}, // Wall
	{TEXT("봉합"),TEXT("가장 다친 아군을 공격력의 80%만큼 치료")}, // Mercy
	{TEXT("응답"),TEXT("모든 아군의 다음 공격을 0.7초 앞당김")}, // Chorus
	{TEXT("불침"),TEXT("아군 하나의 전멸을 한 번 막아 체력 1 유지")}, // Pledge
	{TEXT("축성"),TEXT("이웃 아군의 다음 타격에 본대 공격력의 70% 추가")}, // Salute
	{TEXT("대성역"),TEXT("모든 아군에 45%씩 보호막")}, // Dome
	{TEXT("피난"),TEXT("가장 다친 다른 아군과 위치 교환")}, // Refuge
	{TEXT("귀환"),TEXT("모든 아군을 공격력의 45%만큼 치료")}, // Mend
	{TEXT("반발"),TEXT("표적을 195만큼 밀어냄")}, // Shove
	{TEXT("회수"),TEXT("표적을 본대 쪽으로 225만큼 당김")}, // Draw
	{TEXT("접속"),TEXT("주변 적 둘을 표적 쪽으로 끌어옴")}, // Collapse
	{TEXT("통과"),TEXT("표적 너머로 건너감")}, // Blink
	{TEXT("역행"),TEXT("1.5초 뒤 표적을 배치 지점 쪽으로 최대 345 되돌림")}, // Rewind
	{TEXT("이탈"),TEXT("적에게서 최대 195 물러남")}, // Retreat
	{TEXT("정지"),TEXT("표적의 다음 공격을 1.2초 늦춤")}, // Delay
	{TEXT("무음"),TEXT("표적 주변 적 셋의 공격을 0.8초 늦춤")}, // Hush
	{TEXT("덫"),TEXT("표적 주변 적 셋의 이동을 2초간 반감")}, // Snare
	{TEXT("재가동"),TEXT("본대 공격 대기를 즉시 해제")}, // Reset
	{TEXT("재연"),TEXT("가장 긴 대기 중인 다른 아군의 공격을 재개")}, // Refire
	{TEXT("균열"),TEXT("적 후열의 사수를 최대 310 당겨옴")}, // Rift
	{TEXT("독몽"),TEXT("표적을 1초마다 20%씩 세 번 타격")}, // Venom
	{TEXT("제물"),TEXT("본대 체력 8%를 바쳐 105% 타격, 마지막 체력 보존")}, // Price
	{TEXT("심판"),TEXT("표적 체력 35% 이하면 130%, 그 외 40% 타격")}, // Reap
	{TEXT("악몽"),TEXT("표적의 다음 기본 공격 위력을 절반으로 줄임")}, // Curse
	{TEXT("포식"),TEXT("가장 약한 적을 55%로 물고 입힌 피해만큼 회복")}, // Feast
	{TEXT("만가"),TEXT("양측 전사 수에 따라 35~120% 타격")}, // Grief
	{TEXT("되갚음"),TEXT("본대로 오는 다음 타격의 절반 반사")}, // Thorn
	{TEXT("잔불"),TEXT("표적 발밑에서 1초마다 25%씩 세 번 연소")}, // Fire
	{TEXT("연명"),TEXT("4초간 두 적이 서로 받은 피해의 30%를 추가로 받음")}, // Silk
	{TEXT("추격"),TEXT("가장 다친 적 둘에 50%씩")}, // Hunt
	{TEXT("범람"),TEXT("전장 후방 절반의 적 셋에 55%씩")}, // Torrent
	{TEXT("흩어짐"),TEXT("표적 곁의 적 둘을 바깥으로 190 밀어냄")}, // Dust
	{TEXT("썰물"),TEXT("1초 뒤 모인 적 셋을 수문 중심에서 230 밀어냄")}, // Ebb
};
static_assert(UE_ARRAY_COUNT(Actions)==int(EAction::Count));

bool Known(int Family) { return Family>=0 && Family<Atlas::End; }

FString NativeSpecialty(int Family,int Tier,bool Title)
{
	if (!Known(Family) || Tier<=0 || Tier>=FirstTier) return {};
	FCity City;
	City.Family=Family;
	const FString Full=City.RealmProfile(Tier).Specialty();
	FString Left,Right;
	if (!Full.Split(TEXT("  ·  "),&Left,&Right)) return Full;
	return Title ? Left : Right;
}
}

// EW: DP-UNIT-TIER
const FPath* Path(int Family,int School)
{
	return Known(Family) && Valid(School) ? &Houses[Family].Paths[School] : nullptr;
}

int GuardianSchool(int Family)
{
	if (!Known(Family)) return INDEX_NONE;
	const int Chosen=Atlas::Origin(Family).School;
	if (Valid(Chosen)) return Chosen;
	// Only a shrine with no city doctrine uses its own rite.
	switch (Family)
	{
	case 0: case 5: return 1;
	case 3: case 7: case 19: return 3;
	case 10: case 13: case 16: return 2;
	default: return 0;
	}
}

const TCHAR* Question(int Family)
{
	return Known(Family) ? Houses[Family].Question : TEXT("");
}

const TCHAR* Condition(ETrigger When)
{
	return When<ETrigger::Count ? Triggers[int(When)] : TEXT("");
}

const TCHAR* ActionName(EAction Action)
{
	return Action<EAction::Count ? Actions[int(Action)].Title : TEXT("");
}

const TCHAR* Description(EAction Action)
{
	return Action<EAction::Count ? Actions[int(Action)].Text : TEXT("");
}

FString Name(int Family,int Tier,int School)
{
	if (!Known(Family) || Tier<1 || Tier>LastTier) return {};
	if (Tier<FirstTier)
	{
		FCity City;
		City.Family=Family;
		return City.Unit(Tier).Name;
	}
	const FPath* Branch=Path(Family,School);
	return Branch ? Branch->Names[Tier-FirstTier] : TEXT("");
}

FString Skill(int Family,int Tier,int School)
{
	if (Tier<FirstTier) return NativeSpecialty(Family,Tier,true);
	const FPath* Branch=Path(Family,Bound(Tier,School));
	return Branch ? Branch->Ability : TEXT("");
}

FString Step(int Family,int Tier,int School)
{
	if (Tier<FirstTier) return NativeSpecialty(Family,Tier,false);
	const FPath* Branch=Path(Family,Bound(Tier,School));
	return Branch ? Description(Branch->Actions[Tier-FirstTier]) : TEXT("");
}

FString Effect(int Family,int Tier,int School)
{
	if (Tier<FirstTier) return Step(Family,Tier,School);
	const FPath* Branch=Path(Family,Bound(Tier,School));
	if (!Branch) return {};
	FString Result=Condition(Branch->When);
	for (int I=0;I<=Tier-FirstTier;++I)
	{
		Result+=I ? TEXT(" + ") : TEXT(" · ");
		Result+=Description(Branch->Actions[I]);
	}
	return Result;
}

FString Landmark(int Family,int School)
{
	const FPath* Branch=Path(Family,School);
	return Branch ? Branch->Ark : TEXT("");
}
}
