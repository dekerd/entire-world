#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"

using namespace EW::Frontier;
using EW::Frontier::HUD::FWaveForecast;

// EW: DP-HUD-WAVE
void AEWFrontierHUD::Forecast(const FWaveForecast& Wave)
{
	using namespace EW::Frontier::HUD;
	const double Now=GetWorld()->GetTimeSeconds();
	if (AlertGeneration!=Board->Generation || Wave.Number<LastWave)
	{
		AlertGeneration=Board->Generation;
		LastWave=0;
		AlertUntil=0;
	}
	if (Wave.Active.IsEmpty()) { AlertUntil=0; return; }
	if (Wave.Number>LastWave)
	{
		LastWave=Wave.Number;
		AlertUntil=Now+3.;
	}
	if (Now>=AlertUntil) return;
	const float Y=InDialog() || UnitOpen() ? 169 : 386;
	const auto Crimson=Ink(0xe45949);
	const auto Backdrop=Ink(0x310f1c,.95f);
	Fade(515,Y-38,100,76,Mist,Backdrop,true);
	Rect(615,Y-38,370,76,Backdrop);
	Fade(985,Y-38,100,76,Backdrop,Mist,true);
	for (int S : {-1,1})
	{
		Line(590,Y+S*37,1010,Y+S*37,Crimson,2);
		Gem(800,Y+S*37,5,Gold);
	}
	Portrait(2,645,Y,28,Crimson);
	Label(840,Y,TEXT("적군이 침공중입니다"),27,Paper,1);
}
