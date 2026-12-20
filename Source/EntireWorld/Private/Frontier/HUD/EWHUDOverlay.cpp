#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"

using namespace EW::Frontier;
using EW::Frontier::HUD::FOverlay;

void AEWFrontierHUD::Overlay(const FOverlay& M)
{
	using namespace EW::Frontier::HUD;
	if (Ended(M.Phase))
	{
		bHelp = false;
		Hits.Reset();
		Rect(0,0,1600,900,Ink(0x061017,.67f));
		Sheet(498,274,604,302,M.Phase==EPhase::Won ? Gold : Enemy);
		Gem(800,318,17,Gold);
		const FString End=M.Front ? (M.Phase==EPhase::Won ? TEXT("세계 통일") : TEXT("전선 붕괴")) :
			(M.Phase==EPhase::Won ? TEXT("대륙 통일") : TEXT("브랜포드 함락"));
		Label(800,375,End,38,Paper,1);
		Label(800,436,Clock(M.Time)+TEXT("    /    점령 ")+Num(M.Owned)+TEXT("개    /    침공 ")+Num(M.Front ? M.Wave : M.Wave-1)+TEXT("회"),19,Gold,1);
		Button(653,486,294,52,TEXT("새 판 시작     [Enter]"),EOrder::Restart,-1,TEXT(""),true);
		return;
	}
	if (bHelp)
	{
		Hits.Reset();
		Rect(0,0,1600,900,Ink(0x061017,.65f));
		Sheet(403,162,794,550,Gold);
		Line(438,246,1162,246,Border);
		Label(800,M.Generated ? 194 : 212,TEXT("Entire World     ·     조작법"),26,Gold,1);
		if (M.Generated) Label(800,228,FString::Printf(TEXT("지도 시드   %d"),M.Seed),15,Muted,1);
		const TCHAR* Tips[] = {
			TEXT("브랜포드를 지키고 일곱 도시를 모두 점령하세요. 첫 명령부터 시간이 흐릅니다."),
			TEXT("영웅은 우클릭으로 정찰합니다. 병력은 미탐험 방향으로 출정해 안개를 밝힙니다."),
			TEXT("영웅과 부대는 클릭해 선택합니다. E로 선택한 부대 또는 도시의 병력을 정지·재개합니다."),
			TEXT("도시에서 방향과 인원을 정해 지금 출정하거나, 그만큼 모일 때마다 자동 출정합니다."),
			TEXT("수비대를 먼저 쓰러뜨린 뒤 성 체력을 0으로 만들면 점령합니다. 정지한 부대도 싸웁니다."),
			TEXT("Q 인구   /   B 성벽   /   R 직속대   /   1~4 사상 선택   /   Space 정지   /   Tab 배속"),
			TEXT("영웅으로 집결지를 정찰하세요. 침공 전 점령하면 집결 병력의 절반이 사라집니다."),
			TEXT("WASD · 왼쪽 / 휠 드래그 · 미니맵    /    F 영웅    /    Home 브랜포드")
		};
		if (M.Legion)
		{
			Tips[1]=TEXT("아군 도시 클릭은 관리, 우클릭은 방문입니다. 적 도시 우클릭은 공성을 준비합니다.");
			Tips[2]=TEXT("도시 하단에서 병력을 끌어 옮깁니다. 휠로 인원을 조절하고 Esc로 나갑니다.");
			Tips[7]=TEXT("우클릭 이동    /    WASD 시점 이동    /    미니맵의 붉은 화살표는 침공군입니다.");
			Tips[3]=TEXT("적과 마주치면 두 군단만 전투에 들어갑니다. 성에 도달한 적은 주둔군과 싸웁니다.");
			Tips[4]=TEXT("아군을 선택해 진형을 바꾸고 Enter로 시작합니다. 전투가 끝날 때까지 월드는 멈춥니다.");
			Tips[5]=TEXT("Q 화염구  /  W 가속  /  E 보호막  /  R 운석     전장 클릭으로 시전, 우클릭으로 취소");
			Tips[6]=TEXT("조준 중에도 전투가 진행됩니다. 영웅이 쓰러지면 살아남은 병사들만 계속 싸웁니다.");
		}
		if (M.Front)
		{
			Tips[0]=TEXT("경영 60초 동안 도시를 키우고 점령하세요. V로 차출할 병력을 미리 봅니다.");
			Tips[3]=TEXT("도시별 차출 인원을 정하고 방어전을 시작하세요. 영웅의 병력은 남습니다.");
			Tips[6]=TEXT("생존자는 출신 도시로 복귀합니다. 모든 도시를 점령한 뒤 방어에 성공하면 승리합니다.");
			Tips[7]=TEXT("우클릭 이동    /    WASD 시점 이동    /    Space 일시정지    /    Tab 배속");
		}
		for (int I=0; I<8; ++I) Label(437,275+I*43,Tips[I],17,I==0 ? Ally : Paper);
		Button(499,635,266,47,M.Generated ? TEXT("새 지도 시작") : TEXT("처음부터 다시 시작"),EOrder::Restart,-1,TEXT(""));
		Button(836,635,266,47,TEXT("닫기    [H]"),EOrder::Help,-1,TEXT(""),true);
		return;
	}
	if (LastEvent != M.Revision)
	{
		LastEvent = M.Revision;
		NoticeUntil = GetWorld()->GetTimeSeconds()+1.8f;
	}
	if (M.Phase==EPhase::Paused)
	{
		const float Y=bBattlefront ? 249 : InTown() ? 195 : 101;
		Sheet(724,Y,152,36,Gold);
		Label(800,Y+18,TEXT("일시정지"),17,Gold,1);
	}
	if (!bBattlefront && GetWorld()->GetTimeSeconds()<NoticeUntil && LastEvent>0)
	{
		const float Center = 800.f;
		const float Width = FMath::Clamp(15.f*M.Notice.Len()+24,200.f,650.f);
		const float Y = InTown() ? 529.f : SelectionOpen() ? CityTop-49 : 836;
		Chrome.Emplace(FVector2D(Center-Width/2,Y),FVector2D(Center+Width/2,Y+37));
		Fade(Center-Width/2,Y,Width,37,Base,Well);
		Rect(Center-Width/2,Y,3,37,M.Error ? Enemy : Gold);
		Label(Center,Y+18,M.Notice,16,M.Error ? Enemy : Paper,1);
	}
	if (!Hint.IsEmpty() && Mouse.X>0 && Mouse.Y>0)
	{
		const float Width = FMath::Clamp(15.f*Hint.Len()+20,102.f,460.f);
		const float X = FMath::Clamp(float(Mouse.X)-Width/2,10.f,1590.f-Width);
		const float Y = Mouse.Y<=82 ? 91.f : Mouse.Y-55;
		Box(X,Y,Width,31,Well,Border);
		Label(X+Width/2,Y+15,Hint,15,Paper,1);
	}
}
