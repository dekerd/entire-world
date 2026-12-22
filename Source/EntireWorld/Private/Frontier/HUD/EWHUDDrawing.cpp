#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"
#include "CanvasItem.h"
#include "GlobalRenderResources.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Styling/CoreStyle.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Fonts/FontMeasure.h"

using namespace EW::Frontier;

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

namespace
{
FSlateFontInfo HUDLabelFont(float Size,float Scale)
{
	return FCoreStyle::GetDefaultFontStyle(Size>=18 ? "Bold" : "Regular",FMath::Max(7,FMath::RoundToInt(Size*Scale*.75f)));
}
}

float AEWFrontierHUD::LabelWidth(const FString& Text,float Size) const
{
	if (Text.IsEmpty()) return 0;
	const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	return Measure->Measure(FStringView(Text),HUDLabelFont(Size,Scale)).X/Scale;
}

void AEWFrontierHUD::Label(float X,float Y,FString Text,float Size,FLinearColor Tint,float Align)
{
	const auto Font=HUDLabelFont(Size,Scale);
	if (Align==2) X-=LabelWidth(Text,Size);
#if !UE_BUILD_SHIPPING
	// Opt-in layout log for comparing the gameplay captures at each supported window size.
	static const bool Audit=FParse::Param(FCommandLine::Get(),TEXT("EWLayoutAudit"));
	if (Audit && Board.IsValid() && Board->Realm && !Text.IsEmpty())
	{
		const float W=LabelWidth(Text,Size);
		UE_LOG(LogTemp,Display,TEXT("EW-LABEL %llu %d %.1f %.1f %.1f %.1f | %s"),uint64(GFrameCounter),int(RealmUI.Page),
			Align==1 ? X-W/2 : X,Y,W,Size,*Text);
	}
#endif
	FCanvasTextItem Item(FVector2D(FMath::RoundToFloat(Left+X*Scale),FMath::RoundToFloat(Top+Y*Scale)),FText::FromString(Text),GEngine->GetLargeFont(),Tint);
	Item.SlateFontInfo = Font;
	Item.bCentreX = Align == 1;
	Item.bCentreY = true;
	if (Tint.GetLuminance() > .4f) Item.EnableShadow(FLinearColor(0,0,0,.48f),FVector2D(1,1));
	Canvas->DrawItem(Item);
}

void AEWFrontierHUD::Icon(int32 Index,float X,float Y,float W,float Opacity)
{
	DrawTexture(IconsAtlas,Left+(X-W/2)*Scale,Top+(Y-W/2)*Scale,W*Scale,W*Scale,
		(Index%4)*.25f+.002f,(Index/4)*.25f+.002f,.246f,.246f,FLinearColor(1,1,1,Opacity));
}

void AEWFrontierHUD::Fade(float X,float Y,float W,float H,FLinearColor Start,FLinearColor End,bool Horizontal)
{
	const FVector2D A(Left+X*Scale,Top+Y*Scale), D=A+FVector2D(W,H)*Scale;
	TArray<FCanvasUVTri> Quad;
	Quad.SetNum(2);
	for (int I=0; I<2; ++I)
	{
		auto& T=Quad[I];
		T.V0_Pos=A;
		T.V1_Pos=I ? D : FVector2D(D.X,A.Y);
		T.V2_Pos=I ? FVector2D(A.X,D.Y) : D;
		T.V0_Color=Start;
		T.V1_Color=I || Horizontal ? End : Start;
		T.V2_Color=!I || !Horizontal ? End : Start;
	}
	// The convenience triangle call uses opaque blending, including zero-alpha vertices.
	FCanvasTriangleItem Gradient(Quad,GWhiteTexture);
	Gradient.BlendMode=SE_BLEND_Translucent;
	Canvas->DrawItem(Gradient);
}

void AEWFrontierHUD::Sheet(float X,float Y,float W,float H,FLinearColor Accent)
{
	using namespace EW::Frontier::HUD;
	Rect(X-3,Y-3,W+6,H+6,Ink(0x040813,.6f));
	Fade(X,Y,W,H,Ink(0x1b2b41),Base);
	Box(X,Y,W,H,FLinearColor::Transparent,Border);
	Line(X+1,Y+1,X+W-1,Y+1,Accent);
	for (float L : {X+9,X+W-9}) Gem(L,Y+1,4,Accent);
}

void AEWFrontierHUD::Meter(float X,float Y,float W,float H,float Ratio,FLinearColor Tint)
{
	using namespace EW::Frontier::HUD;
	Rect(X,Y,W,H,Rule);
	const float Filled=W*FMath::Clamp(Ratio,0.f,1.f);
	if (Filled>0) Rect(X,Y,Filled,H,Tint);
}

void AEWFrontierHUD::Disc(float X,float Y,float R,FLinearColor Fill)
{
	Canvas->K2_DrawPolygon(nullptr,FVector2D(Left+X*Scale,Top+Y*Scale),FVector2D(R*Scale,R*Scale),48,Fill);
}

void AEWFrontierHUD::CastleView(int Family,float X,float Y,float W,float H)
{
	if (EW::Frontier::Atlas::HasArt(Family)) { AtlasView(Family,X,Y,W,H); return; }
	if (!CitiesAtlas || Family<0 || Family>=FCity::Families) return;
	// Keep the skyline when fitting to wide city banners. Avoid neighboring tiles.
	const float Ratio=W/H;
	const float U=.49f*FMath::Min(1.f,Ratio/1.5f);
	const float V=.24f*FMath::Min(1.f,1.5f/Ratio);
	DrawTexture(CitiesAtlas,Left+X*Scale,Top+Y*Scale,W*Scale,H*Scale,
		(Family%2)*.5f+(.5f-U)*.5f,(Family/2)*.25f+(.25f-V)*.31f,U,V);
}

void AEWFrontierHUD::UnitCard(int Id,float X,float Y,float Height,FLinearColor Edge)
{
	using namespace EW::Frontier::HUD;
	if (LegendaryArt(Id))
	{
		const float Width=Height*.76f;
		Box(X-Width*.5f,Y-Height*.5f,Width,Height,Ink(0x06182a),Edge);
		AtlasSprite(Id,X,Y,Width-3,Height-3);
		return;
	}
	if (Id>=CompanyArtStart)
	{
		if (!ensure(Id<=CompanyArt(ECompany::Warlord))) return;
		const auto& Bounds=CompanyTiles[Id-CompanyArtStart];
		const float CardWidth=.76f*Height;
		const float DrawHeight=FMath::Min(Height-4,(CardWidth-4)*(Bounds.Bottom-Bounds.Top)/(Bounds.Right-Bounds.Left));
		Box(X-CardWidth*.5f,Y-Height*.5f,CardWidth,Height,Ink(0x051529),Edge);
		DrawSoldier(Id,X,Y+DrawHeight*.5f,DrawHeight,false,0);
		return;
	}
	if (!ensure(Id>=UnitArtStart && Id<CastleArtStart)) return;
	const int Page=BodySheet(Id);
	if (!BodySheets.IsValidIndex(Page) || !BodySheets[Page]) return;
	const auto& Tile=BodyTiles[Id-UnitArtStart];
	const auto Size=BodySheetSizes[Page];
	const float W=Tile.Right-Tile.Left,H=Tile.Bottom-Tile.Top;
	const float Width=Height*.76f;
	const float Fit=FMath::Min((Height-3)/H,(Width-3)/W);
	Box(X-Width/2,Y-Height/2,Width,Height,Ink(0x021036),Edge);
	DrawTexture(BodySheets[Page],Left+(X-W*Fit/2)*Scale,Top+(Y-H*Fit/2)*Scale,
		W*Fit*Scale,H*Fit*Scale,float(Tile.Left)/Size.X,float(Tile.Top)/Size.Y,W/Size.X,H/Size.Y);
}

void AEWFrontierHUD::EntityArt(int Id,float X,float Y,float Radius,FLinearColor Edge)
{
	using namespace EW::Frontier::HUD;
	if (Id>=CastleArtStart && Id<CompanyArtStart)
	{
		Box(X-Radius,Y-Radius*.7f,Radius*2,Radius*1.4f,Well,Edge);
		CastleView(Id-CastleArtStart,X-Radius+2,Y-Radius*.7f+2,Radius*2-4,Radius*1.4f-4);
	}
	else if (Id>=UnitArtStart) UnitCard(Id,X,Y,Radius*2,Edge);
	else Portrait(Id,X,Y,Radius,Edge);
}

void AEWFrontierHUD::Portrait(int Id,float X,float Y,float Radius,FLinearColor Edge,UTexture2D* Page)
{
	using namespace EW::Frontier::HUD;
	if (!ensure(Id>=0 && Id<UnitArtStart) || (!Page && !ArtAtlas)) return;
	Disc(X,Y,Radius+2,Dark);
	Disc(X,Y,Radius,Edge);
	Disc(X,Y,Radius-1.5f,Dark);
	auto* Atlas=Page ? Page : ArtAtlas.Get();
	constexpr int Columns=4, Rows=4;
	const int Tile=Id;
	const float R=Radius-3;
	const FVector2D Center(Left+X*Scale,Top+Y*Scale);
	const FVector2D UV((Tile%Columns+.5)/Columns,(Tile/Columns+.5)/Rows);
	const FVector2D Span(.48/Columns,.48/Rows);
	TArray<FCanvasUVTri> Fan;
	Fan.Reserve(48);
	for (int I=0; I<48; ++I)
	{
		const auto A = FVector2D(1,0).GetRotated(I*7.5);
		const auto B = FVector2D(1,0).GetRotated((I+1)*7.5);
		auto& T = Fan.AddDefaulted_GetRef();
		T.V0_Pos = Center;
		T.V1_Pos = Center+A*R*Scale;
		T.V2_Pos = Center+B*R*Scale;
		T.V0_UV = UV;
		T.V1_UV = UV+A*Span;
		T.V2_UV = UV+B*Span;
		T.V0_Color = T.V1_Color = T.V2_Color = FLinearColor::White;
	}
	Canvas->K2_DrawTriangle(Atlas,MoveTemp(Fan));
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
	using namespace EW::Frontier::HUD;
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
	using namespace EW::Frontier::HUD;
	const bool Hover = Enabled && Hit(X,Y,W,H,Action,Index,Tooltip);
	const bool Primary=Active && Enabled;
	const auto TopColor=Primary ? (Hover ? Paper : Gold) : Hover ? Ink(0x39506b) : Ink(0x243449);
	Fade(X,Y,W,H,Enabled ? TopColor : Well,Primary ? Ink(0xd39f53) : Well);
	Box(X,Y,W,H,FLinearColor::Transparent,Hover || Primary ? Gold : Enabled ? Ink(0x57677a) : Rule);
	Label(X+W*.5,Y+H*.5,Text,Primary ? 19 : 17,Primary ? Dark : Enabled ? Paper : Muted,1);
}

void AEWFrontierHUD::Tab(float X,float Y,float W,FString Title,EOrder Action,int Id,bool Selected)
{
	using namespace EW::Frontier::HUD;
	const bool Hover=Hit(X,Y,W,42,Action,Id,{});
	if (Selected || Hover)
	{
		Fade(X,Y,W,42,Mist,Ink(0xd9a54d,Selected ? .22f : .1f));
		Rect(X,Y+40,W,2,Selected ? Gold : Border);
	}
	Label(X+W/2,Y+20,Title,18,Selected ? Gold : Hover ? Paper : Muted,1);
}

void AEWFrontierHUD::Section(float X, float W, float Y, const TCHAR* Name)
{
	using namespace EW::Frontier::HUD;
	Gem(X+10,Y,8,Border);
	Label(X+30,Y,Name,20,Gold);
	Line(X+147,Y,X+W-11,Y,Border);
	Gem(X+W-6,Y,5,Border);
}

void AEWFrontierHUD::Stat(float X, float W, float Y, int32 Symbol, FString Name, FString Value)
{
	using namespace EW::Frontier::HUD;
	Icon(Symbol,X+18,Y,29);
	Label(X+44,Y,Name,17,Muted);
	Label(X+W-80,Y,Value,18,Paper,1);
	Line(X+4,Y+21,X+W-4,Y+21,Rule);
}
