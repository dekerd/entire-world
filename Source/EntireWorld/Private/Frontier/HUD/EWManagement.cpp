#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"

using namespace EW::Frontier;
using EW::Frontier::HUD::FManagement;

// EW: DP-HUD-MANAGEMENT
void AEWFrontierHUD::ManagePanel(float X,float W,const FManagement& View)
{
	using namespace EW::Frontier::HUD;
	const auto& C=View.Town;
	if (!View.Legion)
	{
		Stat(X,290,737,12,TEXT("수비대 체력"),Num(C.Guard*SoldierHP-C.Wounds)+TEXT(" / ")+Num(C.Guard*SoldierHP));
		Stat(X,290,786,14,TEXT("초당 반격 피해"),Num(View.Counter));
		Stat(X,290,835,15,C.RecruitName(),C.Trait);
	}

	const float L = View.Legion ? 40 : X+318;
	const float Span=265;
	if (View.Legion)
	{
		Section(L,Span,661,TEXT("도시 성장"));
		Line(328,649,328,878,Rule);
		Line(1272,649,1272,878,Rule);
	}
	for (int I=0; I<2; ++I)
	{
		const auto A = I ? EOrder::Wall : EOrder::Grow;
		const bool Max = I ? C.Fort>=View.WallLimit : C.Population>=View.PopulationLimit;
		const int Price=I ? View.WallCost : View.GrowCost;
		const FString Cost = Max ? TEXT("최대") : Num(Price)+TEXT(" G");
		const float Y=View.Legion ? 690+I*63 : 715+I*56;
		const FString Name = I ? TEXT("성벽  ")+Num(C.Fort) : TEXT("인구  ")+Num(C.Population);
		Button(L,Y,Span,View.Legion ? 50 : 46,TEXT("    ")+Name+TEXT("     ·     ")+Cost,A,-1,
			I ? TEXT("방어 +3   ·   성 체력 +25") : View.Legion ? TEXT("유닛 등급과 지도력 비용 증가") : TEXT("모집 속도 증가"),false,!Max && View.Gold>=Price);
		Icon(10+I,L+21,Y+(View.Legion ? 25 : 22),24);
	}
	Button(L,View.Legion ? 816 : 823,Span,View.Legion ? 50 : 44,View.HasWatch ? TEXT("정찰망 가동 중") : TEXT("정찰망  ")+Num(View.WatchCost)+TEXT(" G"),
		EOrder::Watch,-1,View.Front ? TEXT("전장에서 다음 적 공세까지 남은 시간 표시") : TEXT("미니맵에 침공군 인원과 진군 경로 표시"),false,!View.HasWatch && View.Gold>=View.WatchCost);

	X=View.Legion ? 1295 : X+615;
	W=View.Legion ? 265 : W-615;
	if (!View.Legion) Section(X,W,711,TEXT("도시 사상"));
	const float TopY=View.Legion ? 698 : 745, Height=View.Legion ? 92 : 92;
	if (View.Legion)
	{
		Section(X,W,661,TEXT("도시 사상"));
		Label(X+W/2,855,C.Trait,17,Ally,1);
	}
	const TCHAR* Effect[] = {TEXT("공격 시 전력 +2"),TEXT("도시 방어력 +3"),TEXT("생산 시간 30% 감소"),TEXT("모집 인원 2배")};
	if (View.Legion) Effect[1]=TEXT("병사 체력 +8");
	for (int I=0; I<4; ++I)
	{
		const float Slot = X+I*W/4;
		const bool Active = C.School==I;
		const bool Enabled = View.Schools[I].Enabled;
		const bool Hover = Hit(Slot,TopY,W/4,Height,EOrder::School,I,Num(I+1)+TEXT("   ·   ")+View.Schools[I].Resource+TEXT(" 1   /   ")+Effect[I]);
		if (Hover || Active) Plate(Slot+1,TopY,W/4-2,Height,Active ? Teal : Rule,Border);
		Icon(I,Slot+W/8,TopY+32,View.Legion ? 45 : 64,Active || Enabled || Hover ? 1.f : .66f);
		Label(Slot+W/8,TopY+77,View.Schools[I].Name,18,Active || Enabled ? Paper : Muted,1);
	}
	Label(X+W/2,View.Legion ? 815 : 855,C.School<0 ? Num(View.SchoolCost)+TEXT(" G + 사상 자원 1") : View.Schools[C.School].Name+TEXT(" 채택"),15,Muted,1);
}
