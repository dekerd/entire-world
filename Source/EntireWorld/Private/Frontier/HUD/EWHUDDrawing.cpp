#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Styling/CoreStyle.h"

using namespace EW::Frontier;
using namespace EW::Frontier::HUD;

FVector2D AEWFrontierHUD::Screen(FVector2D Point)
{
	return ProjectMap(Board->Display(Point));
}

FVector2D AEWFrontierHUD::ProjectMap(FVector2D Point)
{
	FVector2D P;
	PlayerOwner->ProjectWorldLocationToScreen(AEWFrontierBoard::Ground(Point),P,true);
	return (P-FVector2D(Left,Top))/Scale;
}

void AEWFrontierHUD::Rect(float X,float Y,float W,float H,FLinearColor Tint)
{
	DrawRect(Tint,Left+X*Scale,Top+Y*Scale,W*Scale,H*Scale);
}

void AEWFrontierHUD::Line(float X,float Y,float U,float V,FLinearColor Tint,float WidthPx)
{
	DrawLine(Left+X*Scale,Top+Y*Scale,Left+U*Scale,Top+V*Scale,Tint,FMath::Max(1.f,Scale*WidthPx));
}

void AEWFrontierHUD::Box(float X,float Y,float W,float H,FLinearColor Fill,FLinearColor Edge)
{
	Rect(X,Y,W,H,Fill);
	Line(X,Y,X+W,Y,Edge);
	Line(X,Y+H,X+W,Y+H,Edge);
	Line(X,Y,X,Y+H,Edge);
	Line(X+W,Y,X+W,Y+H,Edge);
}

void AEWFrontierHUD::Gem(float X,float Y,float R,FLinearColor Tint)
{
	Line(X-R,Y,X,Y-R,Tint,2);
	Line(X,Y-R,X+R,Y,Tint,2);
	Line(X+R,Y,X,Y+R,Tint,2);
	Line(X,Y+R,X-R,Y,Tint,2);
	Line(X,Y-R*.55f,X,Y+R*.55f,Tint,3);
}

void AEWFrontierHUD::Label(float X,float Y,FString Text,float Size,FLinearColor Tint,float Align)
{
	const auto Font = FCoreStyle::GetDefaultFontStyle(Size>=18 ? "Bold" : "Regular",FMath::Max(7,FMath::RoundToInt(Size*Scale*.75f)));
	FCanvasTextItem Item(FVector2D(FMath::RoundToFloat(Left+X*Scale),FMath::RoundToFloat(Top+Y*Scale)),FText::FromString(Text),GEngine->GetLargeFont(),Tint);
	Item.SlateFontInfo = Font;
	Item.bCentreX = Align > 0;
	Item.bCentreY = true;
	if (Tint.GetLuminance() > .4f) Item.EnableShadow(FLinearColor(0,0,0,.48f),FVector2D(1,1));
	Canvas->DrawItem(Item);
}

void AEWFrontierHUD::Icon(int32 Index,float X,float Y,float W,float Opacity)
{
	DrawTexture(IconsAtlas,Left+(X-W/2)*Scale,Top+(Y-W/2)*Scale,W*Scale,W*Scale,
		(Index%4)*.25f+.002f,(Index/4)*.25f+.002f,.246f,.246f,FLinearColor(1,1,1,Opacity));
}

void AEWFrontierHUD::Disc(float X,float Y,float R,FLinearColor Fill,bool Hero)
{
	const FVector2D Center(Left+X*Scale,Top+Y*Scale);
	if (!Hero)
	{
		Canvas->K2_DrawPolygon(nullptr,Center,FVector2D(R*Scale,R*Scale),36,Fill);
		return;
	}
	TArray<FCanvasUVTri> Fan;
	const FVector2D UV(.75,.875);
	for (int I=0; I<48; ++I)
	{
		const auto A = FVector2D(1,0).GetRotated(I*7.5);
		const auto B = FVector2D(1,0).GetRotated((I+1)*7.5);
		auto& T = Fan.AddDefaulted_GetRef();
		T.V0_Pos = Center;
		T.V1_Pos = Center+A*R*Scale;
		T.V2_Pos = Center+B*R*Scale;
		T.V0_UV = UV;
		T.V1_UV = UV+A*.123;
		T.V2_UV = UV+B*.123;
		T.V0_Color = T.V1_Color = T.V2_Color = Fill;
	}
	Canvas->K2_DrawTriangle(CitiesAtlas,MoveTemp(Fan));
}

void AEWFrontierHUD::Plate(float X,float Y,float W,float H,FLinearColor Fill,FLinearColor Edge,float Cut)
{
	const FVector2D Points[] = {{X+Cut,Y},{X+W-Cut,Y},{X+W,Y+Cut},{X+W,Y+H-Cut},
		{X+W-Cut,Y+H},{X+Cut,Y+H},{X,Y+H-Cut},{X,Y+Cut}};
	TArray<FCanvasUVTri> Fan;
	for (int I=0; I<8; ++I)
	{
		auto& T = Fan.AddDefaulted_GetRef();
		const FVector2D Offset(Left,Top);
		T.V0_Pos = Offset+FVector2D(X+W/2,Y+H/2)*Scale;
		T.V1_Pos = Offset+Points[I]*Scale;
		T.V2_Pos = Offset+Points[(I+1)%8]*Scale;
		T.V0_Color = T.V1_Color = T.V2_Color = Fill;
	}
	Canvas->K2_DrawTriangle(nullptr,MoveTemp(Fan));
	for (int I=0; I<8; ++I)
	{
		const auto A = Points[I], B = Points[(I+1)%8];
		Line(A.X,A.Y,B.X,B.Y,Edge,1.5f);
	}
}

void AEWFrontierHUD::Badge(float X,float Y,int32 Strength,bool Friendly)
{
	Disc(X,Y,19,Dark);
	Disc(X,Y,18,Paper);
	Disc(X,Y,16.5f,Friendly ? Teal : Red);
	Label(X,Y,Num(Strength),19,Paper,1);
}

bool AEWFrontierHUD::Hit(float X,float Y,float W,float H,EOrder Action,int32 Index,FString Tooltip)
{
	FBox2D Bounds(FVector2D(X,Y),FVector2D(X+W,Y+H));
	Hits.Add(FHit{Bounds,Action,Index});
	if (!Bounds.IsInsideOrOn(Mouse)) return false;
	Hint = MoveTemp(Tooltip);
	return true;
}

void AEWFrontierHUD::Button(float X,float Y,float W,float H,FString Text,EOrder Action,int32 Index,FString Tooltip,bool Active,bool Enabled)
{
	const bool Hover = Enabled && Hit(X,Y,W,H,Action,Index,Tooltip);
	Plate(X,Y,W,H,Active ? Teal : Hover ? Ink(0xffdf9b) : Enabled ? Paper : Ink(0xe8dec9),Hover ? Teal : Border);
	Label(X+W*.5,Y+H*.5,Text,18,Active ? Paper : Enabled ? Dark : Muted,1);
}

void AEWFrontierHUD::Section(float X, float W, float Y, const TCHAR* Name)
{
	Gem(X+10,Y,8,Border);
	Label(X+30,Y,Name,21,Dark);
	Line(X+147,Y,X+W-11,Y,Border);
	Gem(X+W-6,Y,5,Border);
}

void AEWFrontierHUD::Stat(float X, float W, float Y, int32 Symbol, FString Name, FString Value)
{
	Icon(Symbol,X+18,Y,29);
	Label(X+44,Y,Name,17,Muted);
	Label(X+W-80,Y,Value,18,Dark,1);
	Line(X+4,Y+21,X+W-4,Y+21,Ink(0xdccbaf));
}
