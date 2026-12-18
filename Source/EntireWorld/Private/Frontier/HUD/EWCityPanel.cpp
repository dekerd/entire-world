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
	Icon(Hostile ? 14 : 9,Portrait+17,674,34);
	Label(Portrait+42,674,C.Name,24,Hostile ? Red : Teal);
	if (Hostile) Label(Portrait+204,674,TEXT("외부신"),16,Red,1);
	DrawTexture(CitiesAtlas,Left+Portrait*Scale,Top+699*Scale,236*Scale,121*Scale,
		(Sel%2)*.5f+.002f,(Sel/2)*.25f+.003f,.496f,.244f);
	Rect(Portrait,785,236,35,Base);
	Label(Portrait+12,800,C.Besieged ? TEXT("공성 중") : TEXT("성 체력"),17,C.Besieged ? Enemy : Paper);
	Label(Portrait+178,800,Num(C.Health)+TEXT(" / ")+Num(C.MaxHealth()),17,Paper,1);
	Rect(Portrait,815,236*C.Health/C.MaxHealth(),5,Hostile || C.Besieged ? Enemy : Ally);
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
		Button(906,653,135,40,TEXT("병력 편성"),EOrder::Manage,0,{},!bManage);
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
