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
	Portrait(H.Id,X+46,779,44,Gold);
	Label(X+111,730,TEXT("영웅    Lv. ")+Num(H.Level())+TEXT("    ")+State,16,Ally);
	Label(X+110,768,H.Name(),27,Paper);
	Label(X+111,801,TEXT("경험치    ")+Num(H.XP%3)+TEXT(" / 3"),15,Muted);
	for (int I=0; I<3; ++I) Rect(X+111+I*47,818,42,4,I<H.XP%3 ? Gold : Rule);
	Label(X,854,TEXT("전력  ")+Num(H.Power())+TEXT("       장비  ")+Num(H.Gear)+TEXT("       병력  ")+Num(H.Retinue),17,Paper);
	Line(X+318,720,X+318,868,Rule);
	X+=341;
	W-=341;
	if (!View.Units.IsEmpty())
	{
		Label(X,727,TEXT("군단 편성"),18,Gold);
		Label(X+496,727,TEXT("지도력   ")+Num(H.Formation.Total(true))+TEXT(" / ")+Num(H.Capacity()),17,Ally);
		Meter(X+654,724,147,6,float(H.Formation.Total(true))/H.Capacity(),Ally);
		for (int I=0; I<FFormation::Slots; ++I)
		{
			const auto& G=H.Formation.Groups[I];
			const float L=X+(I%4)*224, Y=747+(I/4)*65;
			if (!G.Count)
			{
				Box(L,Y,214,58,Well,Ink(0x263244));
				Label(L+107,Y+29,Num(I+1),17,Rule,1);
				continue;
			}
			UnitArea(L,Y,214,58,EUnitSource::Company,I);
			const bool Hover=!H.Busy() && Hit(L,Y,214,58,EOrder::Regroup,I,TEXT("좌클릭 분할·합치기    /    우클릭 상세·강화"));
			Box(L,Y,214,58,Hover ? Teal : Ink(0x233248),Hover ? Gold : Rule);
			UnitCard(UnitArt(G.Origin,G.Tier),L+30,Y+29,52,Border);
			Label(L+61,Y+18,View.Units[I],View.Units[I].Len()>5 ? 15 : 17,Paper);
			Label(L+61,Y+41,TEXT("T")+Num(G.Tier)+TEXT("    +")+Num(View.Ranks[I]-1),15,Gold);
			Label(L+180,Y+39,Num(G.Count)+TEXT("명"),17,Ally,1);
		}
		return;
	}
	Section(X,378,728,TEXT("직속 부대"));
	Stat(X,378,765,12,TEXT("직속대"),Num(H.Retinue)+TEXT(" / ")+Num(View.Capacity)+TEXT("명"));
	Stat(X,378,807,14,TEXT("교전 체력"),Num(H.Power()*SoldierHP-H.Wounds)+TEXT(" / ")+Num(H.Power()*SoldierHP));
	const int Count=View.TrainCount, Cost=View.TrainCost;
	const bool Ready=View.CanTrain;
	Button(X,834,378,37,Count ? TEXT("직속대 +")+Num(Count)+TEXT("명     ")+Num(Cost)+TEXT(" G    [R]") : TEXT("직속대 최대 인원"),
		EOrder::Train,-1,{},Ready,Ready);
	X+=450;
	W-=450;
	Section(X,W-60,654,TEXT("탐험"));
	Stat(X,W,707,9,TEXT("발견한 야영지"),Num(View.Known)+TEXT("곳"));
	Stat(X,W,763,14,TEXT("토벌 완료"),Num(View.Cleared)+TEXT("곳"));
	if (H.Recovery>0 || H.Fighting>=0)
		Label(X+W/2,850,FString::Printf(TEXT("%.1f초"),H.Recovery>0 ? H.Recovery : H.BattleTime),17,Red,1);
}
