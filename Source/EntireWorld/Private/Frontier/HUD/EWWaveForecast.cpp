#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"

using namespace EW::Frontier;
using EW::Frontier::HUD::FWaveForecast;

// EW: DP-HUD-WAVE
void AEWFrontierHUD::Forecast(const FWaveForecast& Wave)
{
	using namespace EW::Frontier::HUD;
	const int T=Wave.Remaining;
	const bool Alert=T<=10;
	const auto Tint=Alert ? Enemy : Gold;
	const FString Time=Alert ? Num(T)+TEXT("초 후") : Num(T-5)+TEXT("~")+Num(T+5)+TEXT("초 후");
	const FBox2D Header({558,0},{1042,82});
	Chrome.Add(Header);
	Fade(558,0,484,81,Ink(0x101729),Alert ? Ink(0x512631) : Ink(0x22324b));
	for (int I : {-1,1})
	{
		const float X=800+I*242;
		Line(X,0,X,81,Border);
		Line(X,81,800+I*5,81,Tint);
		Gem(X,67,5,Tint);
	}
	Gem(800,81,5,Tint);
	Portrait(2,610,40,29,Alert ? Enemy : Border);
	Label(661,25,TEXT("제")+Num(Wave.Number)+TEXT("파    ·    적군 ")+Num(Wave.Total)+TEXT("명 침공"),20,Paper);
	Label(965,25,Time,21,Tint,1);
	FString Intel=Wave.Target>=0 ? Wave.Unit+TEXT(" ")+Num(Wave.Troops)+TEXT("명") :
		Wave.Disrupted ? TEXT("와해 −")+Num(Wave.Disrupted)+TEXT("명") :
		Wave.Watch ? TEXT("정찰망 가동") : TEXT("");
	Label(661,55,Wave.Direction,16,Alert ? Enemy : Muted);
	Label(958,55,Intel,16,Gold,1);
	if (Header.IsInsideOrOn(Mouse)) Hint=Wave.Watch ? TEXT("정찰망 가동 중  ·  경로 20초 전 공개") : TEXT("침공 경로는 10초 전에 공개됩니다");
}
