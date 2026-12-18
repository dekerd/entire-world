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
	Label(X+5,112,TEXT("영웅"),18,Ally);
	Line(X+60,112,X+W-54,112,Rule);
	Portrait(H.Id,X+70,207,62,Gold);
	Label(X+155,168,TEXT("Lv. ")+Num(H.Level())+TEXT("     ")+State,17,Gold);
	Label(X+153,209,H.Name(),32,Paper);
	Label(X+155,249,TEXT("경험치    ")+Num(H.XP%3)+TEXT(" / 3"),16,Muted);
	for (int I=0; I<3; ++I) Rect(X+155+I*59,268,55,4,I<H.XP%3 ? Gold : Rule);
	if (View.Other)
	{
		Line(X,297,X+W,297,Rule);
		Label(X+5,330,TEXT("전력  ")+Num(H.Power()),18,Paper);
		Label(X+131,330,TEXT("장비  ")+Num(H.Gear),18,Paper);
		Label(X+248,330,TEXT("군단  ")+Num(H.Retinue),18,Paper);
		Label(X+5,376,TEXT("지도력"),17,Muted);
		Label(X+W-42,376,Num(H.Formation.Total(true))+TEXT(" / ")+Num(H.Capacity()),19,Ally,1);
		Meter(X+4,397,W-8,6,float(H.Formation.Total(true))/H.Capacity(),Ally);
		Section(X,W,447,TEXT("군단 편성"));
		for (int I=0; I<FFormation::Slots; ++I)
		{
			const auto& G=H.Formation.Groups[I];
			const float L=X+(I%2)*173, Y=475+(I/2)*77;
			if (!G.Count)
			{
				Box(L,Y,164,68,Well,Ink(0x263244));
				Label(L+82,Y+34,Num(I+1),17,Rule,1);
				continue;
			}
			const bool Hover=!H.Busy() && Hit(L,Y,164,68,EOrder::Regroup,I,TEXT("클릭해 분할  ·  같은 부대의 뒷칸은 합치기"));
			Box(L,Y,164,68,Hover ? Teal : Ink(0x233248),Hover ? Gold : Rule);
			Portrait(CityArt+G.Origin,L+32,Y+34,25,Border);
			Label(L+66,Y+21,View.Units[I],17,Paper);
			Label(L+66,Y+47,TEXT("T")+Num(G.Tier),15,Gold);
			Label(L+126,Y+47,Num(G.Count)+TEXT("명"),17,Ally,1);
		}
		Button(X,813,W,54,View.ReturnName+TEXT("    병력 관리"),EOrder::Pick,View.ReturnCity,{});
		return;
	}
	Section(X,W,337,TEXT("직속 부대"));
	Stat(X,W,389,12,TEXT("직속대"),Num(H.Retinue)+TEXT(" / ")+Num(View.Capacity)+TEXT("명"));
	Stat(X,W,438,15,TEXT("보유 장비"),Num(H.Gear)+TEXT("개"));
	Stat(X,W,487,14,TEXT("교전 체력"),Num(H.Power()*SoldierHP-H.Wounds)+TEXT(" / ")+Num(H.Power()*SoldierHP));
	const int Count=View.TrainCount, Cost=View.TrainCost;
	const bool Ready=View.CanTrain;
	Button(X,536,W,49,Count ? TEXT("직속대 +")+Num(Count)+TEXT("명     ")+Num(Cost)+TEXT(" G    [R]") : TEXT("직속대 최대 인원"),
		EOrder::Train,-1,{},Ready,Ready);
	Section(X,W,632,TEXT("탐험"));
	Stat(X,W,681,9,TEXT("발견한 야영지"),Num(View.Known)+TEXT("곳"));
	Stat(X,W,730,14,TEXT("토벌 완료"),Num(View.Cleared)+TEXT("곳"));
	if (H.Recovery>0 || H.Fighting>=0)
		Label(X+W/2,780,FString::Printf(TEXT("%.1f초"),H.Recovery>0 ? H.Recovery : H.BattleTime),17,Red,1);
	Button(X,816,W,47,View.ReturnName+TEXT("  도시 정보"),EOrder::Pick,View.ReturnCity,{});
}
