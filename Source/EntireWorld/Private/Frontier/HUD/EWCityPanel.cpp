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
	Icon(Hostile ? 12 : Sel==1 ? 13 : 15,Portrait+18,846,32);
	Label(Portrait+41,846,Hostile ? TEXT("수비대") : C.Unit+TEXT(" 주둔"),16,Muted);
	Label(Portrait+197,846,Num(C.Guard)+TEXT("명"),23,Hostile ? Red : Teal,1);

	Line(580,657,580,866,Border);
}

// EW: DP-HUD-CITY
void AEWFrontierHUD::CityPanel(float X,float W,const FCityPanel& View)
{
	CityFrame(View.Id,View.Town);
	Button(X,653,140,40,View.Legion ? TEXT("병력 편성") : TEXT("병력 출정"),EOrder::Manage,0,{},!bManage);
	Button(X+150,653,140,40,TEXT("도시 관리"),EOrder::Manage,1,{},bManage);
	Label(1012,667,FString::Printf(TEXT("모집  +%.1f명 / 초"),View.Rate),17,Dark,1);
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
