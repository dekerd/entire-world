#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"
#include "Engine/Texture2D.h"

using namespace EW::Frontier;
using EW::Frontier::HUD::FSiegePanel;

// EW: DP-HUD-SIEGE
void AEWFrontierHUD::SiegePanel(const FSiegePanel& View)
{
	using namespace EW::Frontier::HUD;
	const auto& C=View.Town;
	const auto& H=View.Hero;
	const auto& B=SiegeBounds;
	constexpr float L=290, R=876, W=434;
	Rect(0,0,1600,900,Ink(0x030916,.78f));
	Sheet(B.Min.X,B.Min.Y,B.GetSize().X,B.GetSize().Y,Gold);
	Line(L,207,690,207,Border);
	Gem(697,207,5,Gold);
	Label(800,207,TEXT("공성 준비"),26,Gold,1);
	Gem(903,207,5,Gold);
	Line(910,207,1258,207,Border);
	Button(1282,187,40,40,TEXT("×"),EOrder::Close,-1,TEXT("닫기   Esc"));

	auto Header=[&](float X,FString Title,int Count,FLinearColor Color)
	{
		Gem(X+7,261,6,Color);
		Label(X+25,261,Title,20,Color);
		Label(X+W-51,261,Num(Count)+TEXT("명"),22,Color,1);
	};
	Header(L,TEXT("아군 공격대"),H.Formation.Total(),Ally);
	Header(R,TEXT("적 수비대"),C.Guard,Enemy);
	Plate(L,287,W,108,Ink(0x10333e),Ink(0x2a736e));
	Portrait(H.Id,L+59,341,44,Ally);
	Label(L+120,322,H.Name(),26,Paper);
	Label(L+228,323,TEXT("Lv. ")+Num(H.Level()),17,Ally);
	Label(L+120,361,TEXT("지도력   ")+Num(H.Formation.Total(true))+TEXT(" / ")+Num(H.Capacity()),16,Muted);
	Meter(L+266,359,138,6,float(H.Formation.Total(true))/H.Capacity(),Ally);

	Plate(R,287,W,108,Ink(0x392331),Ink(0x89404b));
	const int Id=C.Family;
	DrawTexture(CitiesAtlas,Left+(R+7)*Scale,Top+294*Scale,135*Scale,94*Scale,
		(Id%2)*.5f+.04f,(Id/2)*.25f+.025f,.42f,.20f);
	Fade(R+101,294,44,94,Mist,Ink(0x392331),true);
	Label(R+159,321,C.Name,25,Paper);
	Label(R+159,358,TEXT("성벽  ")+Num(C.Health)+TEXT(" / ")+Num(C.MaxHealth()),16,Paper);
	Meter(R+159,377,247,5,float(C.Health)/C.MaxHealth(),Enemy);

	for (int Sign : {-1,1})
	{
		Line(800,443+Sign*66,800,443+Sign*145,Border);
		Gem(800,443+Sign*151,5,Gold);
	}
	Disc(800,443,53,Border);
	Disc(800,443,51,Well);
	Label(800,443,TEXT("VS"),34,Gold,1);

	auto Roster=[&](float X,const auto& Groups,bool Friendly)
	{
		const auto Color=Friendly ? Ally : Enemy;
		const bool Compact=Groups.Num()>3;
		const float Width=Compact ? 213 : W;
		const float Height=Compact ? 49 : 66;
		if (!Groups.Num())
			Label(X+W/2,496,Friendly ? TEXT("영웅 단독 출전") : TEXT("주둔군 없음"),19,Muted,1);
		for (int I=0; I<Groups.Num(); ++I)
		{
			const auto& G=Groups[I];
			const float A=X+(Compact ? I%2*221 : 0);
			const float Y=410+(Compact ? I/2*56 : I*74);
			const bool Hover=FBox2D({A,Y},{A+Width,Y+Height}).IsInsideOrOn(Mouse);
			Box(A,Y,Width,Height,Hover ? Ink(0x23374a) : Well,Hover ? Color : Rule);
			UnitArea(A,Y,Width,Height,Friendly ? EUnitSource::Company : EUnitSource::Garrison,
				Friendly ? G.Index : Id,Friendly ? INDEX_NONE : G.Index);
			Portrait(G.Portrait,A+(Compact ? 26 : 37),Y+Height/2,Compact ? 20 : 27,Color);
			const float TextX=A+(Compact ? 52 : 78);
			Label(TextX,Y+(Compact ? 15 : 21),G.Name,Compact ? 14 : 18,Paper);
			Label(TextX,Y+(Compact ? 35 : 46),TEXT("T")+Num(G.Tier)+(Compact ? FString() : TEXT("    ")+G.Role),15,Muted);
			if (!Compact) Label(A+241,Y+Height/2,TEXT("공 ")+Num(G.Stats.Attack)+TEXT("   체 ")+Num(G.Stats.Health),16,Muted);
			Label(A+Width-(Compact ? 30 : 48),Y+Height/2,Num(G.Count)+TEXT("명"),Compact ? 16 : 21,Color,1);
			if (Hover) Hint=TEXT("우클릭   ·   유닛 상세");
		}
	};
	Roster(L,View.Attackers,true);
	Roster(R,View.Defenders,false);
	Line(L,642,R+W,642,Rule);
	Label(L,684,H.Name()+TEXT("   →   ")+C.Name,20,Paper);
	const bool Ready=!H.Busy() && !View.Paused;
	const FString Action=H.Busy() ? TEXT("전투 또는 회복 중") : View.Paused ? TEXT("일시정지 중") : TEXT("공성 출발");
	Button(1006,658,304,54,Action,EOrder::Visit,H.Id,{},true,Ready);
}
