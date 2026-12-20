#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"

using namespace EW::Frontier;
using EW::Frontier::HUD::FResourceBar;

// EW: DP-HUD-RESOURCES
void AEWFrontierHUD::Banner(const FResourceBar& M)
{
	using namespace EW::Frontier::HUD;
	Chrome.Emplace(FVector2D(0,0),FVector2D(1600,68));
	Fade(0,0,1600,68,Ink(0x0a0f1b),Ink(0x172336,.95f));
	Line(0,67,1600,67,Border);
	Icon(8,42,34,40);
	Label(70,33,Num(M.Gold),25,Gold);
	Label(155,34,TEXT("+")+Num(M.Income),17,Ally);
	if (Mouse.Y<=67 && Mouse.X<212) Hint=TEXT("금 수입   +")+Num(M.Income)+TEXT(" / 5초");
	Line(206,18,206,50,Rule);
	for (int I=0; I<4; ++I)
	{
		const float X=218+I*81;
		Icon(4+I,X+19,34,33);
		Label(X+53,34,Num(M.Tokens[I]),20,Paper,1);
		if (Mouse.X>=X && Mouse.X<X+81 && Mouse.Y<=67) Hint=M.Names[I];
	}

	Icon(9,1136,34,33);
	Label(1163,34,TEXT("영토"),16,Muted);
	Label(1210,34,Num(M.Occupied)+TEXT(" / ")+Num(M.Total),19,Paper);
	Line(1277,18,1277,50,Rule);
	Label(1338,34,Clock(M.Time),22,Paper,1);
	if (M.Waiting) Label(1454,34,TEXT("결정 대기"),18,Gold,1);
	else
	{
		const bool Running=M.Phase==EPhase::Playing;
		const bool Hover=Hit(1390,9,72,50,EOrder::Pace,Running ? 0 : M.Speed,TEXT("시간 정지 / 재개    Space"));
		if (Running)
		{
			for (int I : {-1,1}) Rect(1423+I*5,25,6,18,Hover ? Paper : Gold);
		}
		else Label(1426,34,M.Phase==EPhase::Ready ? TEXT("시작") : TEXT("재개"),19,Hover ? Paper : Gold,1);
		const bool Fast=Hit(1464,9,56,50,EOrder::Pace,M.Speed==1 ? 2 : 1,TEXT("배속 전환    Tab"));
		Label(1492,34,Num(M.Speed)+TEXT("×"),21,Fast || M.Speed==2 ? Gold : Paper,1);
	}
	Line(1530,18,1530,50,Rule);
	const bool HelpHover=Hit(1536,9,60,50,EOrder::Help,-1,TEXT("조작법    H"));
	Label(1566,34,TEXT("?"),23,HelpHover ? Gold : Muted,1);
}
