#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"

using namespace EW::Frontier;
using namespace EW::Frontier::HUD;

// EW: DP-HUD-RESOURCES
void AEWFrontierHUD::Banner(const FResourceBar& M)
{
	const float Right = SideOpen() ? PanelX : 1600;
	Chrome.Emplace(FVector2D(0,0),FVector2D(517,66));
	Chrome.Emplace(FVector2D(16,66),FVector2D(298,108));
	Plate(16,12,495,48,Base,Gold,13);
	Icon(8,46,36,36);
	Label(73,36,Num(M.Gold)+TEXT(" G"),22,Paper);
	for (int I=0; I<4; ++I)
	{
		const float X = 155+I*88;
		Line(X,21,X,51,Border);
		Icon(4+I,X+27,36,30);
		Label(X+57,36,Num(M.Tokens[I]),21,Paper,1);
		if (Mouse.X>=X && Mouse.X<X+88 && Mouse.Y>=12 && Mouse.Y<=60) Hint = M.Names[I];
	}
	Plate(16,69,282,39,Base,Border,9);
	Icon(9,39,89,28);
	Label(60,89,TEXT("영토  ")+Num(M.Occupied)+TEXT(" / ")+Num(M.Total),17,Paper);
	if (Mouse.X>=16 && Mouse.X<155 && Mouse.Y>=12 && Mouse.Y<=60) Hint = TEXT("골드 수입   +")+Num(M.Income)+TEXT(" G / 5초");
	const int Degrees = FMath::RoundToInt(360.*Board->Meridian/FGlobe::Circumference);
	Line(154,77,154,100,Border);
	Label(226,89,FString::Printf(TEXT("←   %d°%s   →"),FMath::Abs(Degrees),Degrees<0 ? TEXT("W") : TEXT("E")),16,Gold,1);

	const bool Running = M.Phase==EPhase::Playing;
	const float X = Right-251;
	Chrome.Emplace(FVector2D(X,0),FVector2D(Right,63));
	Plate(X,13,88,42,Base,Gold);
	Label(X+44,34,Clock(M.Time),19,Paper,1);
	Button(X+94,13,46,42,Running ? TEXT("II") : TEXT("시작"),EOrder::Pace,Running ? 0 : M.Speed,{},true);
	Button(X+146,13,46,42,Num(M.Speed)+TEXT("×"),EOrder::Pace,M.Speed==1 ? 2 : 1,{},true);
	Button(X+198,13,42,42,TEXT("?"),EOrder::Help,-1,{},true);
}
