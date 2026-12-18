#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"

using namespace EW::Frontier;
using namespace EW::Frontier::HUD;

// EW: DP-HUD-WAVE
void AEWFrontierHUD::Forecast(const FWaveForecast& Wave)
{
	const float X = ((SideOpen() ? PanelX : 1600.f)-180.f)*.5f;
	Chrome.Emplace(FVector2D(X,0),FVector2D(X+426,99));
	const int T=Wave.Remaining;
	const bool Alert = T<=10;
	const auto Tint = Alert ? Enemy : Gold;
	Plate(X,10,426,89,Base,Tint,11);
	Icon(14,X+32,33,28);
	Label(X+60,32,TEXT("제 ")+Num(Wave.Number)+TEXT(" 파"),18,Enemy);
	Label(X+205,32,Wave.Direction,17,Paper,1);
	Label(X+365,32,TEXT("총 ")+Num(Wave.Total)+TEXT("명"),18,Paper,1);
	Line(X+16,52,X+410,52,Border);
	// Scouting can identify the main attack before its exact timing is known.
	const float Start = X+22;
	const float Unit = 5.7f;
	const auto Begin = Start + FMath::Max(0,T-5)*Unit;
	const FString Range = Alert ? Num(T)+TEXT("초 후") : Num(T-5)+TEXT("~")+Num(T+5)+TEXT("초");
	if (Alert)
		Rect(Start,79,T*Unit,9,Tint);
	else
		for (int I=0; I<10; ++I) Line(Begin+I*Unit,89,Begin+(I+1)*Unit,79,Gold,3);
	Line(Start,84,Start+45*Unit,84,Paper,1.f);
	for (int I=0; I<=45; I+=5) Line(Start+I*Unit,80,Start+I*Unit,89,Paper,1.5f);
	const float Mid = Start+FMath::Clamp(T*Unit,45.f,211.f);
	Label(Mid,65,Range,18,Tint,1);
	FString Intel = Wave.Watch ? TEXT("정찰망 가동") : TEXT("외부신 집결");
	if (Wave.Target>=0) Intel = Wave.Unit+TEXT(" ")+Num(Wave.Troops)+TEXT("명");
	else if (Wave.Disrupted) Intel = TEXT("와해 −")+Num(Wave.Disrupted)+TEXT("명");
	Label(X+349,73,Intel,17,Alert ? Enemy : Paper,1);
}
