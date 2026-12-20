#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"
#include "Engine/Texture2D.h"

using namespace EW::Frontier;
using EW::Frontier::HUD::FCityPanel;

static FString TownStage(const FCity& C)
{
	static const TCHAR* Names[]={TEXT("농촌"),TEXT("장터 마을"),TEXT("성곽 도시"),TEXT("기사령"),TEXT("왕도")};
	static_assert(UE_ARRAY_COUNT(Names)==FMatch::MaxPop);
	return FString::FromInt(C.Population)+TEXT("단계")+(C.Family==0 ? FString(TEXT("  ·  "))+Names[C.Population-1] : FString());
}

void AEWFrontierHUD::GarrisonPanel(const FCityPanel& City)
{
	using namespace EW::Frontier::HUD;
	const auto& C=City.Town;
	const auto Stats=C.Recruits();
	Sheet(344,TownDockTop,912,289,Gold);
	Line(374,623,676,623,Border);
	Line(924,623,1226,623,Border);
	Label(800,623,TEXT("도시 주둔군"),24,Gold,1);
	UnitArea(380,653,840,193,EUnitSource::Garrison,City.Id);
	UnitCard(UnitArt(City.Id,C.Population),480,752,168,Gold);
	Label(604,700,C.RecruitName(),27,Paper);
	Label(604,745,TEXT("T")+Num(C.Population)+TEXT("    ")+C.Role+TEXT("    +")+Num(C.UnitRank-1),18,Ally);
	Label(604,794,TEXT("공격  ")+Num(Stats.Attack)+TEXT("     체력  ")+Num(Stats.Health)+TEXT("     사거리  ")+Num(Stats.Range),18,Paper);
	Line(985,680,985,822,Rule);
	Label(1104,725,Num(C.Guard)+TEXT("명"),32,Gold,1);
	Label(1104,779,TEXT("우클릭 상세"),16,Muted,1);
}

void AEWFrontierHUD::TownScene(const FCityPanel& City)
{
	using namespace EW::Frontier::HUD;
	const auto& C=City.Town;
	const float X=-Left/Scale,Y=-Top/Scale,W=1600-2*X,H=900-2*Y;
	Rect(X,Y,W,H,Dark);
	auto* Picture=C.Family==0 ? BranfordArt[C.Population-1].Get() : TownViews[C.Family-1].Get();
	if (Picture)
	{
		const float Aspect=float(Picture->GetSizeX())/Picture->GetSizeY();
		const float Ratio=W/H;
		const float U=FMath::Min(1.f,Ratio/Aspect),V=FMath::Min(1.f,Aspect/Ratio);
		DrawTexture(Picture,0,0,W*Scale,H*Scale,(1-U)*.5f,(1-V)*.34f,U,V);
	}
	else CastleView(C.Family,X,Y,W,H);
	Fade(X,Y,W,164-Y,Ink(0x051122,.83f),Mist);
	Plate(612,70,376,85,Ink(0x081527,.9f),Border,14);
	Gem(648,111,5,Gold);
	Gem(952,111,5,Gold);
	Label(800,98,C.Name,30,Paper,1);
	Label(800,134,TownStage(C),16,Gold,1);
	Fade(X,465,W,205,Mist,Dark);
	Rect(X,670,W,230-Y,Dark);
	Button(28,91,156,44,TEXT("←  세계 지도"),EOrder::Close,-1,TEXT("지도 복귀   Esc"));
	Button(1440,91,132,44,bTownMuted ? TEXT("음악 켜기") : TEXT("음악 끄기"),EOrder::TownAudio,-1,{});
	Line(0,631,1600,631,Border);
	Label(43,582,TEXT("성벽    ")+Num(C.Health)+TEXT(" / ")+Num(C.MaxHealth()),19,Paper);
	Meter(44,605,253,6,float(C.Health)/C.MaxHealth(),Gold);
	Label(1295,582,FString::Printf(TEXT("모집  1명 / %.1f초"),City.Period),17,Paper);
	Label(1509,582,FString::Printf(TEXT("다음 %.1f초"),City.Remaining),16,Ally,1);
	Meter(1295,605,259,6,1.f-City.Remaining/City.Period,Ally);
}

void AEWFrontierHUD::CityFrame(int Sel,const FCity& C)
{
	using namespace EW::Frontier::HUD;
	const auto Tint=C.Friendly && !C.Besieged ? Gold : Enemy;
	const int Stage=C.Population-1;
	const bool Home=Sel==0 && BranfordArt.IsValidIndex(Stage) && BranfordArt[Stage];
	const FString StageName=TownStage(C);
	if (Home)
	{
		auto* Pic=BranfordArt[Stage].Get();
		DrawTexture(Pic,Left+316*Scale,Top+708*Scale,302*Scale,111*Scale,0,.17f,1,.65f);
		Hit(316,708,302,111,EOrder::Panorama,0,bPanorama ? TEXT("그림 접기") : TEXT("도시 전경 확대"));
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
	else CastleView(C.Family,316,708,302,111);
	Fade(316,721,302,55,Mist,Ink(0x070d1b,.84f));
	Rect(316,776,302,43,Ink(0x070d1b,.84f));
	Label(333,770,C.Friendly ? StageName : TEXT("적 도시    ")+StageName,16,Tint);
	Label(332,798,C.Name,24,Paper);
	if (Home) Label(582,797,bPanorama ? TEXT("접기") : TEXT("확대"),15,Gold,1);
	Label(333,842,TEXT("성벽"),16,Muted);
	Label(410,842,Num(C.Health)+TEXT(" / ")+Num(C.MaxHealth()),18,Paper,1);
	Meter(333,863,123,6,float(C.Health)/C.MaxHealth(),C.Friendly ? Ally : Enemy);
	Line(477,828,477,864,Rule);
	Label(547,835,C.Friendly ? TEXT("주둔군") : TEXT("적 수비대"),16,Muted,1);
	Label(547,860,Num(C.Guard)+TEXT("명"),20,Tint,1);
	Line(623,719,623,868,Rule);
}

void AEWFrontierHUD::RecruitPanel(int Id,const FCity& C)
{
	using namespace EW::Frontier::HUD;
	const auto Unit=C.Recruits();
	UnitArea(633,711,282,163,EUnitSource::Garrison,Id);
	UnitArea(480,822,139,57,EUnitSource::Garrison,Id);
	Label(646,728,C.Friendly ? TEXT("생산 유닛") : TEXT("점령 시 해금"),16,Gold);
	Label(856,728,TEXT("우클릭 상세"),14,Muted,1);
	UnitCard(UnitArt(Id,C.Population),677,784,76,Border);
	Label(725,768,C.RecruitName(),C.RecruitName().Len()>5 ? 17 : 20,Paper);
	Label(725,799,C.Role,16,Ally);
	Label(882,769,TEXT("T")+Num(C.Population),16,Gold,1);
	if (C.Friendly) Label(882,799,TEXT("+")+Num(C.UnitRank-1),16,Gold,1);
	Line(646,827,900,827,Rule);
	Label(646,851,TEXT("공격  ")+Num(Unit.Attack)+TEXT("     체력  ")+Num(Unit.Health)+TEXT("     사거리  ")+Num(Unit.Range),16,Paper);
	Line(922,719,922,868,Rule);
}

// EW: DP-HUD-CITY
void AEWFrontierHUD::CityPanel(float X,float W,const FCityPanel& View)
{
	using namespace EW::Frontier::HUD;
	if (View.Legion)
	{
		TownScene(View);
		return;
	}
	CityFrame(View.Id,View.Town);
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
