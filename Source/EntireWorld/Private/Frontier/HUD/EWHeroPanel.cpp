#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"

using namespace EW::Frontier;
using namespace EW::Frontier::HUD;

void AEWFrontierHUD::HeroCard(const FHero& Hero)
{
	Chrome.Emplace(FVector2D(16,781),FVector2D(279,886));
	const bool Hover = Hit(16,781,263,105,EOrder::InspectHero,-1,{});
	const auto Tint = Subject==ESubject::Hero ? Ally : Hover ? Paper : Gold;
	Plate(57,794,217,80,Base,Tint,12);
	Disc(71,833,52,Dark);
	Disc(71,833,50,Tint);
	Disc(71,833,48,Dark);
	Disc(71,833,46,FLinearColor::White,true);
	Label(136,816,Hero.Name()+TEXT("   Lv. ")+Num(Hero.Level()),19,Paper);
	Line(136,833,259,833,Border);
	Icon(14,147,853,22);
	Label(164,853,Num(Hero.Power()),17,Paper);
	Icon(12,213,853,22);
	Label(230,853,Num(Hero.Retinue),17,Paper);
}

// EW: DP-HUD-HERO
void AEWFrontierHUD::HeroPanel(float X, float W,const FHeroPanel& View)
{
	const auto& H = View.Hero;
	if (View.Other)
	{
		Icon(14,X+20,36,36);
		Label(X+49,35,TEXT("영웅  ·  ")+H.Name(),25,Gold);
	}
	else
	{
		Icon(9,X+20,36,38);
		Label(X+48,35,TEXT("영웅"),28,Teal);
	}
	Plate(X,63,W,169,Base,Border,14);
	Disc(X+87,147,73,Gold);
	Disc(X+87,147,71,Dark);
	Disc(X+87,147,68,FLinearColor::White,true);
	const bool Moving = !H.At.Equals(H.Goal,1.);
	const FString State = H.Recovery>0 ? TEXT("회복 중") : H.Busy() ? TEXT("교전 중") : Moving ? TEXT("정찰 중") : TEXT("대기 중");
	Label(X+243,102,TEXT("Lv. ")+Num(H.Level()),29,Gold,1);
	Label(X+243,147,State,20,Paper,1);
	Line(X+181,171,X+W-27,171,Border);
	Label(X+243,194,TEXT("전력  ")+Num(H.Power()),20,Ally,1);
	Label(X,265,TEXT("경험치"),18,View.Other ? Paper : Dark);
	Label(X+W-30,265,Num(H.XP%3)+TEXT(" / 3"),18,View.Other ? Ally : Teal,1);
	for (int I=0; I<3; ++I) Rect(X+I*115,286,110,8,I<H.XP%3 ? (View.Other ? Ally : Teal) : (View.Other ? Ink(0x33566a) : Ink(0xd2c1a2)));
	if (View.Other)
	{
		Label(X+W/2,328,TEXT("지도력  ")+Num(H.Formation.Total(true))+TEXT(" / ")+Num(H.Capacity())+TEXT("    장비 ")+Num(H.Gear),18,Paper,1);
		for (int I=0; I<FFormation::Slots; ++I)
		{
			const auto& G=H.Formation.Groups[I];
			const float Y=360+I*46;
			const bool Hover=G.Count && !H.Busy() && Hit(X,Y,W,40,EOrder::Regroup,I,TEXT("반으로 분할 · 같은 부대의 뒷칸은 합치기"));
			Plate(X,Y,W,40,Hover ? Teal : G.Count ? Ink(0x1f4558) : Ink(0x122e3e),Hover ? Gold : Ink(0x325365));
			Label(X+20,Y+20,Num(I+1),16,Gold,1);
			if (G.Count)
			{
				Icon(G.Origin==1 || G.Origin==4 ? 13 : 12,X+54,Y+20,29);
				Label(X+80,Y+20,View.Units[I]+TEXT("  T")+Num(G.Tier),17,Paper);
				Label(X+W-42,Y+20,Num(G.Count)+TEXT("명"),18,Ally,1);
			}
			else Label(X+80,Y+20,TEXT("빈 슬롯"),16,Ink(0x85a7b5));
		}
		Button(X,747,W,45,View.Other->Name()+TEXT(" 군단으로 전환"),EOrder::Lead,View.Other->Id,{});
		Button(X,816,W,47,View.ReturnName+TEXT("  도시 정보"),EOrder::Pick,View.ReturnCity,{});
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
