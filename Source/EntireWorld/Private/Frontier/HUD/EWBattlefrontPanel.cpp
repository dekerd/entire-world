#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"
#include "Engine/Texture2D.h"

using namespace EW::Frontier;
using EW::Frontier::HUD::FFrontView;

// EW: DP-HUD-BATTLEFRONT
void AEWFrontierHUD::FrontButton(const FFrontView& V)
{
	using namespace EW::Frontier::HUD;
	const bool Manage=V.Stage==ERoundStage::Manage;
	const bool Hover=Manage && Hit(562,6,524,55,EOrder::SwitchMap,-1,TEXT("경영 지도와 병력 현황 전환    V"));
	Plate(562,6,524,55,Well,Hover ? Gold : Border,9);
	Label(641,33,Num(V.Wave)+TEXT(" 라운드"),19,Gold,1);
	Line(713,16,713,51,Rule);
	if (Manage)
	{
		Label(815,32,TEXT("경영   ")+Clock(FMath::CeilToInt(V.Next)),21,V.Next<=10 ? Enemy : Ally,1);
		Label(986,32,bBattlefront ? TEXT("지도   V") : TEXT("병력 현황   V"),17,Paper,1);
		Rect(718,55,360*FMath::Clamp(V.Next/FBattlefront::ManagementSeconds,0.f,1.f),3,Ally);
	}
	else if (V.Stage==ERoundStage::Fight)
	{
		Label(898,23,TEXT("방어전    ")+Clock(V.Time),17,Paper,1);
		Button(1424,15,64,42,V.Paused ? TEXT("재개") : TEXT("Ⅱ"),EOrder::Pace,V.Paused ? V.Speed : 0,TEXT("Space"));
		Button(1497,15,64,42,Num(V.Speed)+TEXT("×"),EOrder::Pace,V.Speed==1 ? 2 : 1,TEXT("Tab"));
		Rect(738,41,322,6,Red);
		Rect(738,41,3.22f*V.Position,6,Ally);
	}
	else Label(897,32,V.Stage==ERoundStage::Draft ? TEXT("병력 차출") : TEXT("방어 성공"),21,Ally,1);
}

// EW: DP-HUD-BATTLEFRONT
void AEWFrontierHUD::FrontPanel(const FFrontView& V)
{
	using namespace EW::Frontier::HUD;
	if (V.Stage==ERoundStage::Fight) { DrawField(V); return; }
	Rect(-Left/Scale,-Top/Scale,1600+2*Left/Scale,900+2*Top/Scale,Dark);
	constexpr float Height=832;
	if (BranfordArt.IsValidIndex(3) && BranfordArt[3])
		DrawTexture(BranfordArt[3],Left,Top+68*Scale,1600*Scale,Height*Scale,0,.05f,1,Height/900);
	Fade(0,68,1600,Height*.5f,Dark,Ink(0x101928,.25f));
	Fade(0,68+Height*.5f,1600,Height*.5f,Ink(0x0a1929,.25f),Dark);
	Fade(0,68,380,Height,Ink(0x053a41,.7f),Mist,true);
	Fade(1220,68,380,Height,Mist,Ink(0x4f171e,.75f),true);

	{
		const bool Preview=V.Stage==ERoundStage::Manage;
		const bool Report=V.Stage==ERoundStage::Report;
		const bool Drafting=V.Stage==ERoundStage::Draft;
		const float H=V.Sources.Num()*76.f;
		const float Y=451-H*.5f;
		Sheet(215,Y-136,1170,H+283,Gold);
		Label(800,Y-94,Preview ? TEXT("도시 주둔군") : Report ? TEXT("방어 성공") : TEXT("병력 차출"),32,Gold,1);
		if (Drafting)
		{
			Label(1148,Y-29,TEXT("부대 수"),17,Muted,1);
			Label(1260,Y-93,FString::Printf(TEXT("편성  %d / 8"),V.Slots),18,Ally,1);
		}
		Label(267,Y-29,TEXT("도시"),17,Muted);
		Label(550,Y-29,TEXT("유닛"),17,Muted);
		Label(Drafting ? 785 : 846,Y-29,Report ? TEXT("출전") : TEXT("주둔군"),17,Muted,1);
		Label(Drafting ? 949 : 1042,Y-29,Report ? TEXT("전사") : Drafting ? TEXT("차출") : TEXT("도시 단계"),17,Muted,1);
		Label(Drafting ? 1330 : 1260,Y-29,Report ? TEXT("복귀") : Drafting ? TEXT("잔류") : TEXT("공격력"),17,Muted,1);
		for (int I=0;I<V.Sources.Num();++I)
		{
			const auto& C=V.Sources[I];
			const float Mid=Y+I*76+37;
			Box(240,Mid-36,1120,72,Well,Rule);
			CastleView(C.Family,252,Mid-30,99,60);
			Label(370,Mid,C.City,19,Paper);
			UnitCard(UnitArt(C.Family,C.Tier),565,Mid,63,Gold);
			Label(600,Mid,C.Unit,16,Paper);
			Label(Drafting ? 785 : 846,Mid,Num(Report ? C.Levy : C.Guard)+TEXT("명"),19,Gold,1);
			if (Drafting)
			{
				Button(852,Mid-22,44,44,TEXT("−"),EOrder::LevyLess,C.Index,TEXT("한 명 남기기"),false,C.Levy>0);
				Button(1002,Mid-22,44,44,TEXT("+"),EOrder::LevyMore,C.Index,TEXT("한 명 더 차출"),false,C.Levy<C.Guard && (C.Levy>0 || V.Slots<FBattlefront::Slots));
				Button(1062,Mid-22,44,44,TEXT("−"),EOrder::MergeRank,C.Index,TEXT("부대 합치기"),false,C.Ranks>1);
				Label(1148,Mid,Num(C.Ranks),21,Gold,1);
				Button(1190,Mid-22,44,44,TEXT("+"),EOrder::SplitRank,C.Index,TEXT("병력을 균등하게 나누기"),false,C.Ranks<C.Levy && V.Slots<FBattlefront::Slots);
			}
			Label(Drafting ? 949 : 1042,Mid,Preview ? Num(C.Tier)+TEXT("단계") : Num(Report ? C.Fallen : C.Levy)+TEXT("명"),21,Report ? Enemy : Ally,1);
			Label(Drafting ? 1330 : 1260,Mid,Preview ? Num(C.Attack) : Num(Report ? C.Levy-C.Fallen : C.Guard-C.Levy)+TEXT("명"),19,Paper,1);
		}
		const float Bottom=Y+H;
		FString Summary=Report ? FString::Printf(TEXT("출전  %d명     전사  %d명     복귀  %d명"),V.Selected,V.AlliedLosses,V.Selected-V.AlliedLosses) :
			FString::Printf(TEXT("%s  %d명     VS     적군  %s"),Preview ? TEXT("주둔") : TEXT("출전"),Preview ? V.Available : V.Selected,
				Preview && !V.Watch ? TEXT("미확인") : *(Num(V.Threat)+TEXT("명")));
		Label(271,Bottom+58,Summary,20,Paper);
		FString Distribution;
		if (Drafting)
		{
			for (const auto& C : V.Sources)
				for (int K=0;K<C.Ranks;++K)
				{
					if (!Distribution.IsEmpty()) Distribution+=TEXT("  ·  ");
					Distribution+=Num(C.Levy/C.Ranks+(K<C.Levy%C.Ranks));
				}
		}
		Label(271,Bottom+100,Preview ? TEXT("경영 시간이 끝나면 도시별 차출 인원을 정합니다") :
			Report ? TEXT("생존자는 원래 도시에 복귀했습니다") :
			!V.Available ? TEXT("차출할 주둔군이 없어 방어에 실패합니다") : !V.Selected ? TEXT("출전 병력을 선택하세요") : TEXT("칸별 인원     ")+Distribution,16,Muted);
		const FString Title=Preview ? TEXT("경영 종료") : Report ? (V.HostileCities ? TEXT("다음 라운드") : TEXT("세계 통일")) :
			V.Available ? TEXT("방어전 시작") : TEXT("방어 실패");
		Button(1034,Bottom+41,293,65,Title,EOrder::RoundNext,-1,TEXT(""),true,!Drafting || V.Selected>0 || !V.Available);
		return;
	}
}
