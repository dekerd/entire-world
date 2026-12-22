#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"
#include "Engine/Texture2D.h"

using namespace EW::Frontier;
using EW::Frontier::HUD::FMinimap;

void AEWFrontierHUD::NavigateMinimap(FVector2D P,double HomeX)
{
	using namespace EW::Frontier::HUD;
	if (auto* Controller = Cast<AEWFrontierController>(PlayerOwner))
		Controller->LookAtMap(FVector2D(HomeX,0)+(P-MiniCenter)*(Board->WorldWidth()/MiniWidth));
}

// EW: DP-FRONTIERMAP
void AEWFrontierHUD::Minimap(const FMinimap& Mini)
{
	using namespace EW::Frontier::HUD;
	const auto& M = Mini.Markers;
	constexpr float W = MiniWidth, H = W/2;
	const double HomeX = Mini.HomeX;
	const float StartU = HomeX/Board->WorldWidth()+(HomeX<0 ? 1. : 0.);
	const float X = MiniCenter.X-W/2, Y = MiniCenter.Y-H/2;
	Chrome.Add(MiniBounds);
	if (MiniBounds.IsInsideOrOn(Mouse)) Hint.Reset();
	if (bMiniDrag)
	{
		bMiniDrag = !bHelp && !Ended(Mini.Phase) && PlayerOwner->IsInputKeyDown(EKeys::LeftMouseButton);
		if (bMiniDrag && MiniBounds.IsInsideOrOn(Mouse)) NavigateMinimap(Mouse,HomeX);
	}
	Chrome.Emplace(FVector2D(16,DockTop),MiniBounds.Max);
	Sheet(X-7,DockTop,W+14,DockBottom-DockTop,Gold);
	if (Board->Realm)
	{
		const auto& Realm=Board->Realm.GetValue();
		Label(X+10,Y-20,TEXT("세계 지도"),19,Paper);
		Label(X+W-10,Y-20,Num(Realm.Owned())+TEXT(" / ")+Num(Realm.Cities.Num())+TEXT(" 도시"),19,Gold,2);
		RealmTooltip(16,DockTop,282,35,TEXT("점령한 도시"),TEXT("모든 도시를 점령하고 최후의 공세를 막으세요."),TEXT("미니맵 클릭 또는 드래그  시점 이동"));
	}
	else
	{
		const int Degrees=FMath::RoundToInt(360.*Board->Meridian/FGlobe::Circumference);
		Label(X+10,Y-20,TEXT("세계 지도"),16,Paper);
		Label(X+W-47,Y-20,FString::Printf(TEXT("%d° %s"),FMath::Abs(Degrees),Degrees<0 ? TEXT("W") : TEXT("E")),16,Gold,1);
	}
	auto Surface = [&](UTexture2D* Texture, double Height)
	{
		if (!Texture || !Texture->GetResource()) return;
		const float V = FGlobe::Pole/Height;
		// Keep the capital centered even when the atlas wraps within the minimap.
		const float Cut = 1-StartU;
		DrawTexture(Texture,Left+X*Scale,Top+Y*Scale,W*Cut*Scale,H*Scale,StartU,.5f-V,Cut,2*V,FLinearColor::White);
		if (StartU>0)
			DrawTexture(Texture,Left+(X+W*Cut)*Scale,Top+Y*Scale,W*StartU*Scale,H*Scale,0,.5f-V,StartU,2*V,FLinearColor::White);
	};
	Surface(Board->TerrainAtlas() ? Board->TerrainAtlas() : MiniTerrain.Get(),FGlobe::TerrainHeight);
	Surface(Fog,FExploration::Height*FExploration::Cell);
	for (int I=1; I<8; ++I) Rect(X+I*W/8,Y,1,H,Ink(0xccddce,.1f));
	for (int I=1; I<4; ++I) Rect(X,Y+I*H/4,W,1,Ink(0xccddce,.1f));
	auto Pixel = [&](FVector2D P){return MiniCenter+FVector2D(FGlobe::Longitude((P.X-HomeX)/Board->WorldScale())*Board->WorldScale(),P.Y)*(W/Board->WorldWidth());};
	// Clip the continuous projected edges against each copy of the map.
	auto Segment = [&](FVector2D A,FVector2D B,FLinearColor Tint,float Weight)
	{
		const auto Delta = (B-A)*(W/Board->WorldWidth());
		for (int Tile=-1; Tile<=1; ++Tile)
		{
			const auto P = Pixel(A)+FVector2D(Tile*W,0);
			double Begin = 0, End = 1;
			auto Clip = [&](double Origin,double D,double Min,double Max)
			{
				if (FMath::Abs(D)<1.e-8) return Origin>=Min && Origin<=Max;
				double U=(Min-Origin)/D, V=(Max-Origin)/D;
				if (U>V) Swap(U,V);
				Begin=FMath::Max(Begin,U);
				End=FMath::Min(End,V);
				return Begin<End;
			};
			if (!Clip(P.X,Delta.X,X,X+W) || !Clip(P.Y,Delta.Y,Y,Y+H)) continue;
			const auto First=P+Delta*Begin, Last=P+Delta*End;
			Line(First.X,First.Y,Last.X,Last.Y,Tint,Weight);
		}
	};
	for (const auto& Link : M.Links)
	{
		const auto A=Link.From, B=Link.To;
		const bool Built=Link.Built;
		auto Previous=A;
		for (int I=1; I<=FGlobe::Segments; ++I)
		{
			const auto Next=FGlobe::Near(FGlobe::Along(A,B,double(I)/FGlobe::Segments),Previous.X);
			if (Built || I%2) Segment(Previous,Next,Built ? Paper : Gold,Built ? 2.f : 1.f);
			Previous=Next;
		}
	}
	// The perspective camera sees a trapezoid. Exclude the covered right panel.
	auto Corner = [&](float U,float V)
	{
		FVector Origin, Ray;
		if (!PlayerOwner->DeprojectScreenPositionToWorld(Left+Scale*U,Top+Scale*V,Origin,Ray) || Ray.Z>=0)
			return FVector2D(Board->Meridian,Board->CenterY);
		const FVector P = Origin - Ray*(Origin.Z/Ray.Z);
		return FVector2D(P.Y,-P.X);
	};
	const float Right=1600;
	const float Bottom=Board->Realm ? 692.f : SelectionOpen() ? CityTop : 900;
	const FVector2D View[] = {Corner(0,68),Corner(Right,68),Corner(Right,Bottom),Corner(0,Bottom)};
	for (int I=0; I<4; ++I) Segment(View[I],View[(I+1)%4],Paper,1.6f);
	for (const auto& Camp : M.Camps)
	{
		const auto P=Pixel(Camp.Site->At);
		Disc(P.X,P.Y,2.6f,Gold);
	}
	for (const auto& C : M.Towns)
	{
		const auto P=Pixel(C.At);
		Box(P.X-4,P.Y-4,8,8,C.Friendly ? Ally : Enemy,Dark);
		if (C.Besieged) Gem(P.X,P.Y,8,Enemy);
	}
	for (const auto& March : M.Marches)
	{
		if (!March.Group->Friendly && March.Group->WaveNumber>0) continue;
		const auto P=Pixel(March.At);
		Disc(P.X,P.Y,4,Dark);
		Disc(P.X,P.Y,2.8f,March.Group->Friendly ? Ally : Enemy);
	}
	if (M.Deputy)
	{
		const auto P=Pixel(M.Deputy->At);
		Gem(P.X,P.Y,5,Ally);
	}
	const auto Leader=Pixel(M.Hero.At);
	Disc(Leader.X,Leader.Y,5,Dark);
	Gem(Leader.X,Leader.Y,5,Gold);
	const auto Danger=Ink(0xff4939);
	const float Pulse=10+3*FMath::Sin(GetWorld()->GetTimeSeconds()*6);
	for (const auto& Raid : Mini.Wave.Active)
	{
		const auto P=Pixel(Raid.At);
		const auto Dir=FGlobe::Heading(Raid.At,Raid.Target);
		if (Mini.Wave.Watch)
		{
			auto Prev=Raid.At;
			for (int I=1; I<=FGlobe::Segments; ++I)
			{
				const auto Next=FGlobe::Near(FGlobe::Along(Raid.At,Raid.Target,double(I)/FGlobe::Segments),Prev.X);
				Segment(Prev,Next,Danger,2);
				Prev=Next;
			}
		}
		Disc(P.X,P.Y,Pulse,Ink(0xff3228,.28f));
		Disc(P.X,P.Y,7,Dark);
		Disc(P.X,P.Y,5,Danger);
		const auto Tip=P+Dir*10;
		for (int S : {-1,1})
		{
			const auto Tail=P+Dir*2+FVector2D(-Dir.Y,Dir.X)*(S*5);
			Line(Tail.X,Tail.Y,Tip.X,Tip.Y,Dark,5);
			Line(Tail.X,Tail.Y,Tip.X,Tip.Y,Paper,2);
		}
		if (Mini.Wave.Watch)
		{
			const float CX=FMath::Clamp(float(P.X),X+17,X+W-17);
			const float CY=P.Y<Y+26 ? P.Y+18 : P.Y-18;
			Plate(CX-17,CY-9,34,18,Well,Danger,3);
			Label(CX,CY,Num(Raid.Troops),14,Paper,1);
		}
	}
}
