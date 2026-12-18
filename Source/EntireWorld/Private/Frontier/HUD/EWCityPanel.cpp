#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"
#include "Engine/Texture2D.h"

using namespace EW::Frontier;
using namespace EW::Frontier::HUD;

void AEWFrontierHUD::CityFrame(int Sel,const FCity& C)
{
	const bool Hostile=!C.Friendly;
	Chrome.Emplace(FVector2D(CityLeft,CityTop),FVector2D(1584,886));
	Box(CityLeft,CityTop,1584-CityLeft,886-CityTop,Parchment,Dark);
	Box(CityLeft+4,CityTop+4,1576-CityLeft,878-CityTop,FLinearColor::Transparent,Border);
	Button(1530,653,36,36,TEXT("×"),EOrder::Close,-1,{},true);
	const float Portrait=CityLeft+16;
	const auto Title=Hostile ? Red : Teal;
	Label(Portrait,673,(Hostile ? TEXT("적 도시  ·  ") : TEXT("도시  ·  "))+C.Name,21,Title);
	const int Stage=C.Population-1;
	const bool Home=Sel==0 && BranfordArt.IsValidIndex(Stage) && BranfordArt[Stage];
	if (Home)
	{
		static const TCHAR* Names[]={TEXT("농촌"),TEXT("장터 마을"),TEXT("성곽 도시"),TEXT("기사령"),TEXT("왕도")};
		static_assert(UE_ARRAY_COUNT(Names)==FMatch::MaxPop);
		auto* Pic=BranfordArt[Stage].Get();
		const FString Caption=Num(Stage+1)+TEXT("단계  ·  ")+Names[Stage];
		DrawTexture(Pic,Left+Portrait*Scale,Top+693*Scale,236*Scale,133*Scale,0,0,1,1);
		Rect(Portrait,797,236,29,Base);
		Label(Portrait+9,811,Caption,16,Paper);
		Label(Portrait+207,811,bPanorama ? TEXT("접기") : TEXT("확대"),15,Gold,1);
		if (Hit(Portrait,693,236,133,EOrder::Panorama,0,{}))
			Box(Portrait,693,236,133,FLinearColor::Transparent,Gold);
		if (bPanorama)
		{
			Chrome.Emplace(FVector2D(364,118),FVector2D(1236,622));
			Plate(364,118,872,504,Dark,Gold,8);
			DrawTexture(Pic,Left+372*Scale,Top+126*Scale,856*Scale,482*Scale,0,0,1,1);
			Rect(372,566,856,48,Base);
			Label(397,590,C.Name+TEXT("     /     ")+Caption,22,Gold);
			Label(1170,590,TEXT("접기   ×"),17,Paper,1);
			Hit(364,118,872,504,EOrder::Panorama,0,{});
		}
	}
	else
	{
		DrawTexture(CitiesAtlas,Left+Portrait*Scale,Top+693*Scale,236*Scale,133*Scale,
			(Sel%2)*.5f+.002f,(Sel/2)*.25f+.003f,.496f,.244f);
	}
	Label(Portrait+190,674,Num(C.Health)+TEXT(" / ")+Num(C.MaxHealth()),15,Title,1);
	Rect(Portrait,826,236,4,Border);
	Rect(Portrait,826,236*C.Health/C.MaxHealth(),4,Hostile || C.Besieged ? Red : Teal);
	Icon(C.Range>200 ? 13 : 12,Portrait+18,846,32);
	Label(Portrait+41,846,Hostile ? TEXT("수비대") : TEXT("주둔군"),16,Muted);
	Label(Portrait+197,846,Num(C.Guard)+TEXT("명"),23,Hostile ? Red : Teal,1);

	Line(580,657,580,866,Border);
}

void AEWFrontierHUD::RecruitPanel(const FCity& C)
{
	const auto Unit=C.Recruits();
	const auto Tint=C.Friendly ? Ally : Gold;
	Plate(595,653,288,215,Base,Border,12);
	Label(614,677,C.Friendly ? TEXT("생산 병종") : TEXT("점령 후 생산"),17,Tint);
	Label(837,677,TEXT("등급 ")+Num(C.Population),16,Gold,1);
	Line(613,695,865,695,Border);
	Disc(640,739,32,Dark);
	Icon(Unit.Range>200 ? 13 : Unit.Attack>=6 ? 14 : 12,640,739,54);
	Label(686,723,C.Unit,26,Paper);
	Label(686,755,C.Role,17,Tint);
	Line(613,782,865,782,Border);
	Label(616,807,TEXT("공격  ")+Num(Unit.Attack),17,Paper);
	Label(747,807,TEXT("체력  ")+Num(Unit.Health),17,Paper);
	Label(616,840,TEXT("사거리  ")+Num(Unit.Range),16,Paper);
	Label(747,840,FString::Printf(TEXT("%.2f초 / 타"),Unit.Interval),16,Paper);
}

// EW: DP-HUD-CITY
void AEWFrontierHUD::CityPanel(float X,float W,const FCityPanel& View)
{
	CityFrame(View.Id,View.Town);
	if (View.Legion)
	{
		RecruitPanel(View.Town);
		Button(906,653,135,40,TEXT("병력 배정"),EOrder::Manage,0,{},!bManage);
		Button(1051,653,135,40,TEXT("도시 관리"),EOrder::Manage,1,{},bManage);
		Label(1210,666,FString::Printf(TEXT("%.1f초마다 1명"),View.Period),17,Dark);
		Label(1443,666,FString::Printf(TEXT("다음 %.1f초"),View.Remaining),17,Teal,1);
		Rect(1210,685,300,7,Ink(0xd2c1a2));
		Rect(1210,685,300*(1.f-View.Remaining/View.Period),7,Teal);
		Line(905,704,1563,704,Border);
		return;
	}
	Button(X,653,140,40,TEXT("병력 출정"),EOrder::Manage,0,{},!bManage);
	Button(X+150,653,140,40,TEXT("도시 관리"),EOrder::Manage,1,{},bManage);
	Label(1012,667,FString::Printf(TEXT("모집  +%.1f명 / 초"),1.f/View.Period),17,Dark,1);
	Rect(916,685,192,6,Ink(0xd2c1a2));
	Rect(916,685,192*View.Town.Production,6,Teal);
	const int Moving=View.Moving, Stopped=View.Halted;
	if (Moving || Stopped)
	{
		Label(1244,673,TEXT("진군 ")+Num(Moving)+TEXT("명  ·  정지 ")+Num(Stopped)+TEXT("명"),16,Muted,1);
		Button(1376,653,128,40,Moving ? TEXT("정지 [E]") : TEXT("재개 [E]"),Moving ? EOrder::Hold : EOrder::Resume,-1,{});
	}
	Line(X,704,X+W,704,Border);
}
