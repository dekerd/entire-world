#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"
#include "Engine/Texture2D.h"

using namespace EW::Frontier;
using EW::Frontier::HUD::FArmyPanel;

// EW: DP-HUD-ARMY
void AEWFrontierHUD::ColumnPanel(float X, float W,const FArmyPanel& View)
{
	using namespace EW::Frontier::HUD;
	const auto& G=View.Group;
	const bool Known=View.SourceKnown;
	const bool Scouting=!View.Target;
	const bool Siege=G.Combat==FColumn::ECombat::Siege;
	const auto Tint=G.Friendly ? Ally : Enemy;
	const FString State = Siege ? TEXT("공성 중") : G.Attacking() ? TEXT("교전 중") : G.Halted ? TEXT("정지") : Scouting ? TEXT("탐색 중") : TEXT("진군 중");
	Label(X,112,G.Friendly ? TEXT("아군 부대") : TEXT("적군 정찰"),19,Tint);
	Portrait(G.Friendly ? CityArt+View.Picture : 2,X+55,189,47,Tint);
	Label(X+125,167,View.Unit,21,Paper);
	Label(X+125,207,State+TEXT("    ")+Num(G.Troops)+TEXT("명"),19,Tint);
	if (View.Legion)
	{
		Stat(X,W,253,12,TEXT("침공 영웅"),TEXT("제 ")+Num(G.WaveNumber)+TEXT("파"));
		Stat(X,W,303,14,TEXT("병사 체력"),Num(18+G.WaveNumber));
	}
	else
	{
		Stat(X,W,253,12,TEXT("부대 체력"),Num(G.Health())+TEXT(" / ")+Num(G.MaxHealth()));
		Stat(X,W,303,14,TEXT("초당 공격력"),Num(View.Damage));
	}
	Stat(X,W,353,G.School<0 ? 9 : G.School,TEXT("사상"),View.School);
	Section(X,W,415,TEXT("전선"));
	Label(X+W/2,462,View.Origin+TEXT("   →   ")+View.Destination,21,Paper,1);
	if (Scouting)
	{
		Plate(X,501,W,152,Well,Rule);
		Icon(9,X+W/2,539,40);
		Label(X+W/2,582,G.Halted ? TEXT("탐색 정지") : TEXT("미탐험 지역 진군 중"),20,Ally,1);
		Label(X+W/2,620,TEXT("도시 접근 시 수비 정보 공개"),16,Muted,1);
	}
	else
	{
		const auto& Dest=*View.Target;
		Rect(X,489,W,9,Rule);
		Rect(X,489,W*(Siege ? 1.f : Known ? G.Progress : 0.f),9,Tint);
		Label(X+W/2,523,G.Attacking() ? FString::Printf(TEXT("다음 공격까지 %.1f초"),StrikePeriod-G.Swing) :
			G.Halted ? FString(TEXT("명령 대기 중")) : Known ? FString::Printf(TEXT("경로 진행률  %d%%"),FMath::RoundToInt(100*G.Progress)) :
			FString(TEXT("출발지 미확인")),17,Muted,1);
		Plate(X,555,W,122,Well,Rule);
		Label(X+18,581,Dest.Name+TEXT("  수비대"),18,Paper);
		Label(X+W-44,581,Num(Dest.Guard)+TEXT("명"),18,Dest.Friendly ? Ally : Enemy,1);
		Label(X+18,621,TEXT("성 체력"),18,Paper);
		Label(X+W-66,621,Num(Dest.Health)+TEXT(" / ")+Num(Dest.MaxHealth()),18,Paper,1);
		Rect(X+18,645,W-36,10,Rule);
		Rect(X+18,645,(W-36)*Dest.Health/Dest.MaxHealth(),10,Dest.Friendly ? Ally : Enemy);
	}
	if (G.Friendly)
	{
		Button(X,707,W,49,G.Halted ? TEXT("진군 재개   [E]") : TEXT("진군 정지   [E]"),G.Halted ? EOrder::Resume : EOrder::Hold,G.Id,
			{},true);
	}
	Button(X,816,W,47,View.ReturnName+TEXT("  도시 정보"),EOrder::Pick,View.ReturnCity,{});
}
