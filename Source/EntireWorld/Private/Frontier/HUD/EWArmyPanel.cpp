#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"
#include "Engine/Texture2D.h"

using namespace EW::Frontier;
using namespace EW::Frontier::HUD;

// EW: DP-HUD-ARMY
void AEWFrontierHUD::ColumnPanel(float X, float W,const FArmyPanel& View)
{
	const auto& G=View.Group;
	const bool Known=View.SourceKnown;
	const bool Scouting=!View.Target;
	const bool Siege=G.Combat==FColumn::ECombat::Siege;
	const auto Tint = G.Friendly ? Teal : Red;
	const FString State = Siege ? TEXT("공성 중") : G.Attacking() ? TEXT("교전 중") : G.Halted ? TEXT("정지") : Scouting ? TEXT("탐색 중") : TEXT("진군 중");
	Icon(14,X+20,36,38);
	Label(X+48,35,View.Unit,27,Tint);
	if (G.Friendly) Label(X+W-101,36,TEXT("제")+Num(G.Id)+TEXT("부대"),16,Muted,1);
	else Label(X+W-101,36,G.WaveNumber ? TEXT("제")+Num(G.WaveNumber)+TEXT("파") : TEXT("선발대"),16,Red,1);
	const int Picture = View.Picture;
	DrawTexture(CitiesAtlas,Left+X*Scale,Top+61*Scale,W*Scale,156*Scale,
		(Picture%2)*.5f+.002f,(Picture/2)*.25f+.003f,.496f,.244f);
	Rect(X,169,W,48,Base);
	Label(X+16,192,G.Friendly ? TEXT("아군") : TEXT("적군"),18,G.Friendly ? Ally : Enemy);
	Label(X+W/2,192,State,19,Paper,1);
	Label(X+W-42,192,Num(G.Troops)+TEXT("명"),20,Gold,1);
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
	Label(X+W/2,462,View.Origin+TEXT("   →   ")+View.Destination,21,Dark,1);
	if (Scouting)
	{
		Plate(X,501,W,152,Paper,Border);
		Icon(9,X+W/2,539,40);
		Label(X+W/2,582,G.Halted ? TEXT("탐색 정지") : TEXT("미탐험 지역 진군 중"),20,Teal,1);
		Label(X+W/2,620,TEXT("도시 접근 시 수비 정보 공개"),16,Muted,1);
	}
	else
	{
		const auto& Dest=*View.Target;
		Rect(X,489,W,9,Ink(0xd2c1a2));
		Rect(X,489,W*(Siege ? 1.f : Known ? G.Progress : 0.f),9,Tint);
		Label(X+W/2,523,G.Attacking() ? FString::Printf(TEXT("다음 공격까지 %.1f초"),StrikePeriod-G.Swing) :
			G.Halted ? FString(TEXT("명령 대기 중")) : Known ? FString::Printf(TEXT("경로 진행률  %d%%"),FMath::RoundToInt(100*G.Progress)) :
			FString(TEXT("출발지 미확인")),17,Muted,1);
		Plate(X,555,W,122,Paper,Border);
		Label(X+18,581,Dest.Name+TEXT("  수비대"),18,Dark);
		Label(X+W-44,581,Num(Dest.Guard)+TEXT("명"),18,Dest.Friendly ? Teal : Red,1);
		Label(X+18,621,TEXT("성 체력"),18,Dark);
		Label(X+W-66,621,Num(Dest.Health)+TEXT(" / ")+Num(Dest.MaxHealth()),18,Dark,1);
		Rect(X+18,645,W-36,10,Ink(0xd2c1a2));
		Rect(X+18,645,(W-36)*Dest.Health/Dest.MaxHealth(),10,Dest.Friendly ? Teal : Red);
	}
	if (G.Friendly)
	{
		Button(X,707,W,49,G.Halted ? TEXT("진군 재개   [E]") : TEXT("진군 정지   [E]"),G.Halted ? EOrder::Resume : EOrder::Hold,G.Id,
			{},true);
	}
	Button(X,816,W,47,View.ReturnName+TEXT("  도시 정보"),EOrder::Pick,View.ReturnCity,{});
}
