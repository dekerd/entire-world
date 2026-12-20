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
		Label(898,23,FString::Printf(TEXT("방어전    %d명    VS    %d명"),V.Selected-V.AlliedLosses,V.Threat-V.EnemyLosses),17,Paper,1);
		Rect(738,41,322,6,Red);
		Rect(738,41,3.22f*V.Position,6,Ally);
	}
	else Label(897,32,V.Stage==ERoundStage::Draft ? TEXT("병력 차출") : TEXT("방어 성공"),21,Ally,1);
}

// EW: DP-HUD-BATTLEFRONT
void AEWFrontierHUD::FrontPanel(const FFrontView& V)
{
	using namespace EW::Frontier::HUD;
	const float Edge=108+13.84f*V.Position;
	Rect(-Left/Scale,-Top/Scale,1600+2*Left/Scale,900+2*Top/Scale,Dark);
	const bool Fighting=V.Stage==ERoundStage::Fight;
	const float Height=Fighting ? 594 : 832;
	if (BranfordArt.IsValidIndex(3) && BranfordArt[3])
		DrawTexture(BranfordArt[3],Left,Top+68*Scale,1600*Scale,Height*Scale,0,.05f,1,Height/900);
	Fade(0,68,1600,Height*.5f,Dark,Ink(0x101928,.25f));
	Fade(0,68+Height*.5f,1600,Height*.5f,Ink(0x0a1929,.25f),Dark);
	Fade(0,68,380,Height,Ink(0x053a41,.7f),Mist,true);
	Fade(1220,68,380,Height,Mist,Ink(0x4f171e,.75f),true);

	if (!Fighting)
	{
		const bool Preview=V.Stage==ERoundStage::Manage;
		const bool Report=V.Stage==ERoundStage::Report;
		const bool Drafting=V.Stage==ERoundStage::Draft;
		const float H=V.Sources.Num()*76.f;
		const float Y=451-H*.5f;
		Sheet(215,Y-136,1170,H+283,Gold);
		Label(800,Y-94,Preview ? TEXT("도시 주둔군") : Report ? TEXT("방어 성공") : TEXT("병력 차출"),32,Gold,1);
		Label(267,Y-29,TEXT("도시"),17,Muted);
		Label(550,Y-29,TEXT("유닛"),17,Muted);
		Label(846,Y-29,Report ? TEXT("출전") : TEXT("주둔군"),17,Muted,1);
		Label(1042,Y-29,Report ? TEXT("전사") : Drafting ? TEXT("차출") : TEXT("도시 단계"),17,Muted,1);
		Label(1260,Y-29,Report ? TEXT("복귀") : Drafting ? TEXT("잔류") : TEXT("공격력"),17,Muted,1);
		for (int I=0;I<V.Sources.Num();++I)
		{
			const auto& C=V.Sources[I];
			const float Mid=Y+I*76+37;
			Box(240,Mid-36,1120,72,Well,Rule);
			CastleView(C.Family,252,Mid-30,99,60);
			Label(370,Mid,C.City,19,Paper);
			UnitCard(UnitArt(C.Family,C.Tier),565,Mid,63,Gold);
			Label(609,Mid,C.Unit,18,Paper);
			Label(846,Mid,Num(Report ? C.Levy : C.Guard)+TEXT("명"),19,Gold,1);
			if (Drafting)
			{
				Button(935,Mid-22,44,44,TEXT("−"),EOrder::LevyLess,C.Index,TEXT("한 명 남기기"),false,C.Levy>0);
				Button(1104,Mid-22,44,44,TEXT("+"),EOrder::LevyMore,C.Index,TEXT("한 명 더 차출"),false,C.Levy<C.Guard);
			}
			Label(1042,Mid,Preview ? Num(C.Tier)+TEXT("단계") : Num(Report ? C.Fallen : C.Levy)+TEXT("명"),21,Report ? Enemy : Ally,1);
			Label(1260,Mid,Preview ? Num(C.Attack) : Num(Report ? C.Levy-C.Fallen : C.Guard-C.Levy)+TEXT("명"),19,Paper,1);
		}
		const float Bottom=Y+H;
		FString Summary=Report ? FString::Printf(TEXT("출전  %d명     전사  %d명     복귀  %d명"),V.Selected,V.AlliedLosses,V.Selected-V.AlliedLosses) :
			FString::Printf(TEXT("%s  %d명     VS     적군  %s"),Preview ? TEXT("주둔") : TEXT("출전"),Preview ? V.Available : V.Selected,
				Preview && !V.Watch ? TEXT("미확인") : *(Num(V.Threat)+TEXT("명")));
		Label(271,Bottom+58,Summary,20,Paper);
		Label(271,Bottom+100,Preview ? TEXT("경영 시간이 끝나면 도시별 차출 인원을 정합니다") :
			Report ? TEXT("생존자는 원래 도시에 복귀했습니다") :
			!V.Available ? TEXT("차출할 주둔군이 없어 방어에 실패합니다") : TEXT("차출한 병력 중 생존자만 도시로 복귀합니다"),16,Muted);
		const FString Title=Preview ? TEXT("경영 종료") : Report ? (V.HostileCities ? TEXT("다음 라운드") : TEXT("세계 통일")) :
			V.Available ? TEXT("방어전 시작") : TEXT("방어 실패");
		Button(1034,Bottom+41,293,65,Title,EOrder::RoundNext,-1,TEXT(""),true,!Drafting || V.Selected>0 || !V.Available);
		return;
	}
	Label(800,129,TEXT("방어전"),32,Paper,1);
	Label(800,178,Clock(V.Time),21,Gold,1);
	Label(800,214,FString::Printf(TEXT("아군 전사  %d     ·     적 처치  %d"),V.AlliedLosses,V.EnemyLosses),17,Paper,1);
	Label(108,127,TEXT("연합군"),23,Ally);
	Label(108,187,Num(V.Selected-V.AlliedLosses),52,Paper);
	Label(108,245,TEXT("교전  ")+Num(V.Allies)+TEXT("명"),18,Paper);
	Label(1460,127,TEXT("외부신 군단"),23,Enemy,1);
	Label(1460,187,Num(V.Threat-V.EnemyLosses),52,Paper,1);
	Label(1460,245,TEXT("교전  ")+Num(V.Enemies)+TEXT("명"),18,Paper,1);

	auto RowY=[](int Row){return 308.f+Row*86.f;};
	Line(Edge,274,Edge,548,Ink(0xffe7aa,.52f),2);
	for (const auto& U : V.Units)
	{
		const bool AllyUnit=U.Friendly();
		const auto Color=AllyUnit ? Ally : Enemy;
		const float Lunge=FMath::Sin(U.Swing/.22f*UE_PI)*(AllyUnit ? 9.f : -9.f);
		const float X=108+U.X+Lunge;
		const float Y=RowY(U.Row);
		const int Art=AllyUnit ? UnitArt(U.Origin,U.Tier) : RaidArt(U.Kind);
		UnitCard(Art,X,Y,69,U.Flash>0 ? Paper : Color);
		if (U.Flash>0) Rect(X-26,Y-34,52,68,Ink(0xfff0c5,U.Flash*2.5f));
		Rect(X-27,Y+35,54,7,Well);
		Rect(X-26,Y+36,52.f*U.HP/U.Stats.Health,4,Color);
	}
	for (const auto& Hit : V.Strikes)
	{
		const auto Color=Hit.Allied ? Ally : Enemy;
		const float X=108+Hit.To,Y=RowY(Hit.TargetRow);
		const float Life=1-Hit.Age/.46f;
		if ((Hit.Ranged || Hit.Row!=Hit.TargetRow) && Hit.Age<.16f)
		{
			Line(108+Hit.From,RowY(Hit.Row),X,Y,Color,3);
			if (Hit.Ranged) Line(108+Hit.From,RowY(Hit.Row),X,Y,Paper);
		}
		if (Hit.Age<.16f)
		{
			const float Side=Hit.Allied ? -1.f : 1.f;
			Line(X+Side*29,Y-16,X+Side*7,Y+9,Paper,3);
			Gem(X+Side*20,Y-4,7*Life,Gold);
		}
		Label(X,Y-11-65*Hit.Age,TEXT("-")+Num(Hit.Damage),19,Paper,1);
	}
	Box(104,531,1392,27,Well,Border);
	Rect(108,535,1384,19,Red);
	Rect(108,535,Edge-108,19,Teal);
	Line(108,535,Edge,535,Ally,3);
	Line(Edge,535,1492,535,Enemy,3);
	for (int I=1; I<10; ++I) Line(108+138.4f*I,535,108+138.4f*I,553,Ink(0xffffff,.52f));
	Gem(Edge,545,14,Paper);
	Plate(735,568,130,41,Dark,Gold,8);
	Label(800,588,FString::Printf(TEXT("%.1f%%"),V.Position),22,Paper,1);
	Label(108,589,TEXT("0%   패배"),17,Muted);
	Label(1460,589,TEXT("승리   100%"),17,Gold,2);


	Line(48,636,1552,636,Rule);
	Label(62,672,TEXT("도시 차출군"),22,Gold);
	Label(1390,672,TEXT("교전 중    /    대기    /    전사"),17,Muted,1);
	for (int I=0; I<FCity::Families; ++I)
	{
		const float X=62+I*212;
		if (!V.Sources.IsValidIndex(I))
		{
			Box(X,706,198,155,Well,Rule);
			Gem(X+99,764,9,Border);
			Label(X+99,813,TEXT("미점령"),15,Muted,1);
			continue;
		}
		const auto& C=V.Sources[I];
		CastleView(C.Family,X,706,198,91);
		Fade(X,706,198,91,Mist,Dark);
		Label(X+14,772,C.City,19,Paper);
		Rect(X,797,198,64,Base);
		Label(X+14,815,C.Unit,16,Paper);
		Label(X+171,816,Num(C.Count)+TEXT("명"),16,Ally,1);
		Label(X+14,843,FString::Printf(TEXT("대기 %d명    전사 %d명"),C.Reserve,C.Fallen),15,Muted);
		Line(X,859,X+198,859,Ally,2);
	}
}
