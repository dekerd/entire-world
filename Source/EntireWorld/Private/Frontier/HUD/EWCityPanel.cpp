#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"
#include "Engine/Texture2D.h"

using namespace EW::Frontier;
using EW::Frontier::HUD::FCityPanel;

void AEWFrontierHUD::CityFrame(int Sel,const FCity& C)
{
	using namespace EW::Frontier::HUD;
	const auto Tint=C.Friendly && !C.Besieged ? Gold : Enemy;
	const int Stage=C.Population-1;
	const bool Home=Sel==0 && BranfordArt.IsValidIndex(Stage) && BranfordArt[Stage];
	FString StageName=Num(C.Population)+TEXT("단계");
	if (Home)
	{
		static const TCHAR* Names[]={TEXT("농촌"),TEXT("장터 마을"),TEXT("성곽 도시"),TEXT("기사령"),TEXT("왕도")};
		static_assert(UE_ARRAY_COUNT(Names)==FMatch::MaxPop);
		StageName+=TEXT("  ·  ");
		StageName+=Names[Stage];
		auto* Pic=BranfordArt[Stage].Get();
		DrawTexture(Pic,Left+316*Scale,Top+628*Scale,302*Scale,170*Scale,0,0,1,1);
		Hit(316,628,302,170,EOrder::Panorama,0,bPanorama ? TEXT("그림 접기") : TEXT("도시 전경 확대"));
		if (bPanorama)
		{
			Chrome.Emplace(FVector2D(348,98),FVector2D(1252,610));
			Sheet(348,98,904,512,Gold);
			DrawTexture(Pic,Left+352*Scale,Top+102*Scale,896*Scale,504*Scale,0,0,1,1);
			Fade(352,490,896,116,Mist,Dark);
			Label(380,574,C.Name+TEXT("    ·    ")+StageName,22,Paper);
			Label(1180,574,TEXT("접기    ×"),17,Gold,1);
			Hit(348,98,904,512,EOrder::Panorama,0,{});
		}
	}
	else DrawTexture(CitiesAtlas,Left+316*Scale,Top+628*Scale,302*Scale,170*Scale,
		(Sel%2)*.5f+.002f,(Sel/2)*.25f+.003f,.496f,.244f);
	Fade(316,675,302,78,Mist,Ink(0x070d1b,.84f));
	Rect(316,753,302,45,Ink(0x070d1b,.84f));
	Label(333,747,C.Friendly ? StageName : TEXT("적 도시    ")+StageName,16,Tint);
	Label(332,776,C.Name,28,Paper);
	if (Home) Label(582,777,bPanorama ? TEXT("접기") : TEXT("확대"),15,Gold,1);
	Label(333,823,TEXT("성벽"),16,Muted);
	Label(407,823,Num(C.Health)+TEXT(" / ")+Num(C.MaxHealth()),18,Paper,1);
	Meter(333,849,123,6,float(C.Health)/C.MaxHealth(),C.Friendly ? Ally : Enemy);
	Line(477,815,477,864,Rule);
	Label(547,821,C.Friendly ? TEXT("주둔군") : TEXT("적 수비대"),16,Muted,1);
	Label(547,851,Num(C.Guard)+TEXT("명"),24,Tint,1);
	Line(623,641,623,868,Rule);
}

void AEWFrontierHUD::RecruitPanel(int Id,const FCity& C)
{
	using namespace EW::Frontier::HUD;
	const auto Unit=C.Recruits();
	Label(649,653,C.Friendly ? TEXT("생산 병종") : TEXT("점령 시 해금"),17,Gold);
	for (int I=0; I<FMatch::MaxPop; ++I) Gem(817+I*17,653,5,I<C.Population ? Gold : Rule);
	Portrait(CityArt+Id,692,726,45,Border);
	Label(755,711,C.Unit,24,Paper);
	Label(756,744,C.Role,17,Ally);
	Line(648,784,899,784,Rule);
	Label(649,809,TEXT("공격  ")+Num(Unit.Attack)+TEXT("    체력  ")+Num(Unit.Health),17,Paper);
	Label(649,842,TEXT("사거리  ")+Num(Unit.Range)+FString::Printf(TEXT("    %.2f초 / 타"),Unit.Interval),16,Muted);
	Line(922,641,922,868,Rule);
}

// EW: DP-HUD-CITY
void AEWFrontierHUD::CityPanel(float X,float W,const FCityPanel& View)
{
	using namespace EW::Frontier::HUD;
	CityFrame(View.Id,View.Town);
	if (View.Legion)
	{
		const auto& C=View.Town;
		const auto Unit=C.Recruits();
		Label(904,652,TEXT("도시 주둔군"),18,Gold);
		for (int I=0; I<FMatch::MaxPop; ++I) Gem(1080+I*18,652,5,I<C.Population ? Gold : Rule);
		Box(904,677,266,163,Well,Border);
		Portrait(CityArt+View.Id,946,718,32,Gold);
		Label(987,703,C.Unit,21,Paper);
		Label(988,731,C.Role,16,Ally);
		Label(1122,740,FString::Printf(TEXT("%.2f초/타"),Unit.Interval),14,Muted,1);
		Line(918,752,1155,752,Rule);
		Label(919,772,TEXT("공격 ")+Num(Unit.Attack)+TEXT("    체력 ")+Num(Unit.Health)+TEXT("    사거리 ")+Num(Unit.Range),16,Paper);
		Label(918,804,FString::Printf(TEXT("모집  1명 / %.1f초"),View.Period),15,Muted);
		Label(1115,804,FString::Printf(TEXT("다음 %.1f초"),View.Remaining),15,Ally,1);
		Meter(918,821,237,5,1.f-View.Remaining/View.Period,Ally);
		return;
	}
	Button(X,653,140,40,TEXT("병력 출정"),EOrder::Manage,0,{},!bRoadManagement);
	Button(X+150,653,140,40,TEXT("도시 관리"),EOrder::Manage,1,{},bRoadManagement);
	Label(1012,667,FString::Printf(TEXT("모집  +%.1f명 / 초"),1.f/View.Period),17,Paper,1);
	Rect(916,685,192,6,Ink(0xd2c1a2));
	Rect(916,685,192*View.Town.Production,6,Ally);
	const int Moving=View.Moving, Stopped=View.Halted;
	if (Moving || Stopped)
	{
		Label(1244,673,TEXT("진군 ")+Num(Moving)+TEXT("명  ·  정지 ")+Num(Stopped)+TEXT("명"),16,Muted,1);
		Button(1376,653,128,40,Moving ? TEXT("정지 [E]") : TEXT("재개 [E]"),Moving ? EOrder::Hold : EOrder::Resume,-1,{});
	}
	Line(X,704,X+W,704,Border);
}
