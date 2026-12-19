#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"

using namespace EW::Frontier;
using EW::Frontier::HUD::FHeroPanel;

void AEWFrontierHUD::HeroCard(const FHero& Hero,bool Selected,bool Multi)
{
	using namespace EW::Frontier::HUD;
	const float Y=139+Hero.Id*97;
	Chrome.Emplace(FVector2D(10,Y-41),FVector2D(192,Y+41));
	const bool Hover=Hit(10,Y-41,182,82,Multi ? EOrder::Lead : EOrder::InspectHero,Multi ? Hero.Id : -1,{});
	const auto Tint=Selected ? Gold : Hover ? Paper : Muted;
	Fade(42,Y-34,173,68,Hover ? Ink(0x294461) : Base,Mist,true);
	Line(61,Y+34,170,Y+34,Selected ? Gold : Rule);
	Portrait(Hero.Id,57,Y,38,Tint);
	Disc(30,Y+25,13,Tint);
	Disc(30,Y+25,12,Dark);
	Label(30,Y+25,Num(Hero.Id+1),16,Paper,1);
	Label(107,Y-13,Hero.Name(),19,Tint);
	Label(108,Y+13,Hero.Busy() ? TEXT("회복 중") : Num(Hero.Retinue)+TEXT("명"),17,Paper);
	if (Selected) Gem(174,Y+34,4,Gold);
}

// EW: DP-HUD-HERO
void AEWFrontierHUD::HeroPanel(float X,float W,const FHeroPanel& View)
{
	using namespace EW::Frontier::HUD;
	const auto& H=View.Hero;
	const bool Moving=!H.At.Equals(H.Goal,1.);
	const FString State=H.Recovery>0 ? TEXT("회복 중") : H.Busy() ? TEXT("교전 중") : Moving ? TEXT("이동 중") : TEXT("대기 중");
	Label(X,653,TEXT("영웅"),18,Ally);
	Portrait(H.Id,X+65,750,58,Gold);
	Label(X+148,707,TEXT("Lv. ")+Num(H.Level())+TEXT("    ")+State,17,Gold);
	Label(X+147,749,H.Name(),31,Paper);
	Label(X+148,790,TEXT("경험치    ")+Num(H.XP%3)+TEXT(" / 3"),16,Muted);
	for (int I=0; I<3; ++I) Rect(X+148+I*47,810,42,4,I<H.XP%3 ? Gold : Rule);
	Label(X,846,TEXT("전력  ")+Num(H.Power())+TEXT("       장비  ")+Num(H.Gear)+TEXT("       병력  ")+Num(H.Retinue),17,Paper);
	Line(X+318,641,X+318,868,Rule);
	X+=341;
	W-=341;
	if (!View.Units.IsEmpty())
	{
		Label(X,653,TEXT("군단 편성"),18,Gold);
		Label(X+496,653,TEXT("지도력   ")+Num(H.Formation.Total(true))+TEXT(" / ")+Num(H.Capacity()),17,Ally);
		Meter(X+654,650,147,6,float(H.Formation.Total(true))/H.Capacity(),Ally);
		for (int I=0; I<FFormation::Slots; ++I)
		{
			const auto& G=H.Formation.Groups[I];
			const float L=X+(I%4)*224, Y=679+(I/4)*74;
			if (!G.Count)
			{
				Box(L,Y,214,65,Well,Ink(0x263244));
				Label(L+107,Y+33,Num(I+1),17,Rule,1);
				continue;
			}
			const bool Hover=!H.Busy() && Hit(L,Y,214,65,EOrder::Regroup,I,TEXT("클릭해 분할  ·  같은 부대의 뒷칸은 합치기"));
			Box(L,Y,214,65,Hover ? Teal : Ink(0x233248),Hover ? Gold : Rule);
			Portrait(CityArt+G.Origin,L+32,Y+34,25,Border);
			Label(L+66,Y+21,View.Units[I],17,Paper);
			Label(L+66,Y+47,TEXT("T")+Num(G.Tier),15,Gold);
			Label(L+173,Y+47,Num(G.Count)+TEXT("명"),17,Ally,1);
		}
		Button(X+W-245,831,245,40,View.ReturnName+TEXT("    병력 관리"),EOrder::Pick,View.ReturnCity,{});
		return;
	}
	Section(X,378,654,TEXT("직속 부대"));
	Stat(X,378,707,12,TEXT("직속대"),Num(H.Retinue)+TEXT(" / ")+Num(View.Capacity)+TEXT("명"));
	Stat(X,378,763,14,TEXT("교전 체력"),Num(H.Power()*SoldierHP-H.Wounds)+TEXT(" / ")+Num(H.Power()*SoldierHP));
	const int Count=View.TrainCount, Cost=View.TrainCost;
	const bool Ready=View.CanTrain;
	Button(X,817,378,49,Count ? TEXT("직속대 +")+Num(Count)+TEXT("명     ")+Num(Cost)+TEXT(" G    [R]") : TEXT("직속대 최대 인원"),
		EOrder::Train,-1,{},Ready,Ready);
	X+=450;
	W-=450;
	Section(X,W-60,654,TEXT("탐험"));
	Stat(X,W,707,9,TEXT("발견한 야영지"),Num(View.Known)+TEXT("곳"));
	Stat(X,W,763,14,TEXT("토벌 완료"),Num(View.Cleared)+TEXT("곳"));
	if (H.Recovery>0 || H.Fighting>=0)
		Label(X+W/2,798,FString::Printf(TEXT("%.1f초"),H.Recovery>0 ? H.Recovery : H.BattleTime),17,Red,1);
	Button(X,816,W,47,View.ReturnName+TEXT("  도시 정보"),EOrder::Pick,View.ReturnCity,{});
}
