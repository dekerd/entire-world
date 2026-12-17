#include "EW/Frontier/EWFrontierBoard.h"
#include "CanvasItem.h"
#include "EWFrontier.hpp"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Styling/CoreStyle.h"
#include "Sound/SoundBase.h"
#include "UnrealClient.h"
#include "UObject/ConstructorHelpers.h"

using namespace EW::Frontier;
namespace
{
FLinearColor Ink(uint32 RGB, float Alpha = 1)
{
	FLinearColor C = FLinearColor::FromSRGBColor(FColor(RGB>>16,RGB>>8,RGB));
	C.A = Alpha;
	return C;
}
const auto Base = Ink(0x102b2b,.96f), Border = Ink(0x907242), Gold = Ink(0xf0cc81);
const auto Paper = Ink(0xfff5df), Parchment = Ink(0xf9eed9), Dark = Ink(0x142727), Muted = Ink(0x6e5b41);
const auto Ally = Ink(0x50ffe6), Enemy = Ink(0xff9775), Teal = Ink(0x00584f), Red = Ink(0xa03222);
const FLinearColor Schools[] = {Ink(0x8bcaff),Ink(0xffdb91),Ink(0xc8a0fe),Ink(0x96df99)};
FString Num(int32 N) { return FString::FromInt(N); }
FString Clock(float T) { return FString::Printf(TEXT("%02d:%02d"),int32(T)/60,int32(T)%60); }
bool Ended(EPhase P) { return P == EPhase::Won || P == EPhase::Lost; }
}

AEWFrontierHUD::AEWFrontierHUD()
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> Cities(TEXT("/Game/Levels/FrontierArt/T_AtlasCities.T_AtlasCities"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> Icons(TEXT("/Game/Levels/FrontierArt/T_AtlasIcons.T_AtlasIcons"));
	CitiesAtlas = Cities.Object;
	IconsAtlas = Icons.Object;
}

void AEWFrontierHUD::Command(FKey Key, TOptional<FVector2D> Pointer)
{
	if (!Board.IsValid() || Board->Session.View().Towns().IsEmpty()) return;
	auto& M = Board->Session.View();
	EOrder Action = EOrder::Close;
	int32 Index = -1;
	FVector2D Point = FVector2D::ZeroVector;
	if (Key == EKeys::LeftMouseButton || Key == EKeys::RightMouseButton)
	{
		float X,Y;
		if (Pointer.IsSet())
		{
			X = Left+Pointer->X*Scale;
			Y = Top+Pointer->Y*Scale;
		}
		else if (!PlayerOwner->GetMousePosition(X,Y)) return;
		FVector2D P((X-Left)/Scale,(Y-Top)/Scale);
		if (Key == EKeys::LeftMouseButton)
		{
			const int32 HitIndex = Hits.FindLastByPredicate([&](const FHit& H){ return H.Box.IsInsideOrOn(P); });
			if (HitIndex == INDEX_NONE) return;
			const auto* Click = &Hits[HitIndex];
			Action = Click->Action;
			Index = Click->Index;
			if (Action == EOrder::Travel) Point = M.Camps()[Index].At;
		}
		else
		{
			if (bHelp || Ended(M.Phase()) || P.Y < 0 || P.Y > 900 || P.X < 0 || P.X > 1600 ||
				Chrome.ContainsByPredicate([&](const FBox2D& B){ return B.IsInsideOrOn(P); })) return;
			FVector Origin, Ray;
			if (!PlayerOwner->DeprojectScreenPositionToWorld(X,Y,Origin,Ray) || Ray.Z >= 0) return;
			const FVector World = Origin - Ray*(Origin.Z/Ray.Z);
			Action = EOrder::Travel;
			Point = FVector2D(World.Y,-World.X);
			for (const auto& S : M.Camps())
				if (M.Map().Known(S.At) && FVector2D::Distance(Screen(S.At),P)<55) Point = S.At;
		}
	}
	else if (Key == EKeys::SpaceBar) { Action = EOrder::Pace; Index = M.Phase()==EPhase::Playing ? 0 : M.Speed(); }
	else if (Key == EKeys::Tab) { Action = EOrder::Pace; Index = M.Speed()==1 ? 2 : 1; }
	else if (Key == EKeys::Q) Action = EOrder::Grow;
	else if (Key == EKeys::W) Action = EOrder::Wall;
	else if (Key == EKeys::E)
	{
		Action = M.Marches().ContainsByPredicate([&](const FColumn& G){return G.Friendly && G.From==M.Chosen() && !G.Halted;})
			? EOrder::Hold : EOrder::Resume;
	}
	else if (Key == EKeys::R) Action = EOrder::Train;
	else if (Key == EKeys::H) Action = EOrder::Help;
	else if (Key == EKeys::Enter && Ended(M.Phase())) Action = EOrder::Restart;
	else
	{
		const TArray<FKey> Keys{EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
		Index = Keys.IndexOfByKey(Key);
		if (Index == -1) return;
		Action = EOrder::School;
	}
	if (Action == EOrder::Help)
	{
		bHelp = !bHelp;
		if (bHelp)
		{
			bResume = M.Phase()==EPhase::Playing;
			if (bResume) Board->Session.Submit(EOrder::Pace,0);
		}
		else if (bResume) Board->Session.Submit(EOrder::Pace,M.Speed());
		return;
	}
	if (Action == EOrder::Restart && (Ended(M.Phase()) || bHelp))
	{
		bHelp = false;
		Board->Restart();
		FogRevision = 0;
		bPanel = true;
		Draft = {};
		LastEvent = 0;
		return;
	}
	if (bHelp || Ended(M.Phase())) return;
	if (Action == EOrder::Close)
	{
		bPanel = false;
		Draft = {};
		return;
	}
	if (Action==EOrder::Target)
	{
		if (M.Towns().IsValidIndex(Index) && M.Adjacent(M.Chosen(),Index) && M.Map().Known(M.Towns()[Index].At))
		{
			bPanel = true;
			Draft = {M.Chosen(),Index,FMath::Max(1,M.Towns()[M.Chosen()].Guard/2)};
		}
		return;
	}
	if (Action==EOrder::Cancel) { Draft = {}; return; }
	if (Action==EOrder::Hold || Action==EOrder::Resume)
	{
		for (const auto& G : M.Marches())
			if (G.Friendly && (Index<0 ? G.From==M.Chosen() : Index==G.Id) && G.Halted==(Action==EOrder::Resume))
				Board->Session.Submit(Action,G.Id);
		return;
	}
	if (Action==EOrder::Adjust)
	{
		const int Max = FMath::Max(1,M.Towns()[M.Chosen()].Guard);
		Draft.Count = Index==0 ? Max : FMath::Clamp(Draft.Count+Index,1,Max);
		return;
	}
	if (Action==EOrder::Dispatch)
	{
		if (Draft.Source!=M.Chosen() || !Board->Session.Dispatch(Draft.Destination,Draft.Count)) return;
	}
	else if (!Board->Session.Submit(Action,Index,Point)) return;
	if (Action==EOrder::Pick || Action==EOrder::Dispatch)
	{
		Draft = {};
		bPanel = true;
	}
	if (Board->Sounds.Num()>=2)
		UGameplayStatics::PlaySound2D(this,Board->Sounds[M.Price(Action) > 0 ? 1 : 0],.32f);
}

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
	const bool Hover = Hit(X,Y,W,H,Action,Index,Tooltip);
	Plate(X,Y,W,H,Active ? Teal : Hover ? Ink(0xffdf9b) : Enabled ? Paper : Ink(0xe8dec9),Hover ? Teal : Border);
	Label(X+W*.5,Y+H*.5,Text,18,Active ? Paper : Enabled ? Dark : Muted,1);
}

void AEWFrontierHUD::DrawRoute(FVector2D From,FVector2D To,bool Marching)
{
	// Project a continuous arc. Clipping the arc at the viewport edges must not
	// join its endpoints across the entire map when looking away from the front.
	const auto A = Board->Display(From);
	for (int Tile : {0, A.X>Board->Meridian ? -1 : 1})
	{
		auto Last = A+FVector2D(Tile*FGlobe::Circumference,0);
		const auto First = ProjectMap(Last);
		const auto End = ProjectMap(FGlobe::Near(To,Last.X));
		auto P = First;
		for (int I=1; I<=FGlobe::Segments; ++I)
		{
			Last = FGlobe::Near(FGlobe::Along(From,To,double(I)/FGlobe::Segments),Last.X);
			const auto Q = ProjectMap(Last);
			const auto D = (Q-P).GetSafeNormal();
			const double Len = (Q-P).Size();
			const double Begin = FMath::Max(0.,74.-(P-First).Size());
			const double Finish = Len-FMath::Max(0.,75.-(Q-End).Size());
			if (Finish>Begin)
			{
				const auto U = P+D*Begin, V = P+D*(Marching ? Finish : (Begin+Finish)*.5);
				Line(U.X,U.Y,V.X,V.Y,Marching ? Paper : Dark,Marching ? 7 : 5);
				Line(U.X,U.Y,V.X,V.Y,Marching ? Ink(0x00ac94) : Gold,Marching ? 4 : 2.5f);
				if (Marching && Finish<Len)
					for (int Sign : {-1,1})
					{
						const auto Wing = V-D*16+FVector2D(-D.Y,D.X)*Sign*10;
						Line(Wing.X,Wing.Y,V.X,V.Y,Paper,7);
						Line(Wing.X,Wing.Y,V.X,V.Y,Teal,4);
					}
			}
			P=Q;
		}
	}
}

void AEWFrontierHUD::DrawFog()
{
	const auto& Territory = Board->Session.View().Map();
	constexpr int W = FExploration::Width, H = FExploration::Height;
	if (!Fog)
	{
		Fog = UTexture2D::CreateTransient(W,H);
		Fog->NeverStream = true;
		Fog->Filter = TF_Bilinear;
		Fog->AddressX = TA_Wrap;
		Fog->UpdateResource();
		Clouds.Reserve(W*H);
		for (int Y=0; Y<H; ++Y) for (int X=0; X<W; ++X)
		{
			const double Angle = (2*UE_DOUBLE_PI*X)/W;
			const FVector UV(FMath::Cos(Angle)*1.2,FMath::Sin(Angle)*1.2,Y*.031);
			const float Noise = FMath::PerlinNoise3D(UV)+.5f*FMath::PerlinNoise3D(UV*2.7)+.22f*FMath::PerlinNoise3D(UV*6.1);
			const float Light = FMath::Clamp(.46f+Noise*.43f,0.f,1.f);
			Clouds.Emplace(11+Light*51,29+Light*62,44+Light*69,255);
		}
	}
	if (FogRevision!=Territory.Revision())
	{
		FogRevision = Territory.Revision();
		auto* Pixels = new FColor[W*H];
		for (int I=0; I<W*H; ++I)
		{
			Pixels[I] = Clouds[I];
			Pixels[I].A = 255-Territory.Clarity()[I];
		}
		static const FUpdateTextureRegion2D Region(0,0,0,0,W,H);
		Fog->UpdateTextureRegions(0,1,&Region,W*sizeof(FColor),sizeof(FColor),reinterpret_cast<uint8*>(Pixels),
			[](uint8* Data,const FUpdateTextureRegion2D*){ delete[] reinterpret_cast<FColor*>(Data); });
	}
	if (!Fog->GetResource()) return;
	// Horizontal strips follow the perspective projection of the ground plane.
	TArray<FCanvasUVTri> Mesh;
	constexpr int Rows = 40;
	Mesh.Reserve(2*Rows);
	const double Shift = Board->Meridian/FGlobe::Circumference;
	auto Project = [&](double U,double V)
	{
		const FVector2D World(Board->Meridian+(U-.5)*W*FExploration::Cell,(V-.5)*H*FExploration::Cell);
		return FVector2D(Left,Top)+ProjectMap(World)*Scale;
	};
	for (int Row=0; Row<Rows; ++Row)
	{
		const double V = double(Row)/Rows, B = double(Row+1)/Rows;
		const auto L0=Project(0,V), R0=Project(1,V), L1=Project(0,B), R1=Project(1,B);
		FCanvasUVTri T;
		T.V0_Color = T.V1_Color = T.V2_Color = FLinearColor::White;
		T.V0_Pos=L0; T.V0_UV={Shift,V};
		T.V1_Pos=R0; T.V1_UV={1+Shift,V};
		T.V2_Pos=L1; T.V2_UV={Shift,B};
		Mesh.Add(T);
		T.V0_Pos=R1; T.V0_UV={1+Shift,B};
		Mesh.Add(T);
	}
	FCanvasTriangleItem Item(Mesh,Fog->GetResource());
	Item.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Item);
}

void AEWFrontierHUD::Map()
{
	const auto& M = Board->Session.View();
	const auto& Cities = M.Towns();
	const auto& Hero = M.Leader();
	const int32 Sel = M.Chosen();
	for (const auto Link : M.Links())
	{
		const auto& A = Cities[Link.X];
		const auto& B = Cities[Link.Y];
		if (A.Friendly==B.Friendly || M.BuiltRoads().Contains(FIntPoint(FMath::Min(Link.X,Link.Y),FMath::Max(Link.X,Link.Y)))) continue;
		DrawRoute(A.At,B.At,false);
	}
	TSet<FIntPoint> Marked;
	for (const auto& G : M.Marches())
	{
		const FIntPoint Link(G.From,G.To);
		if (!G.Friendly || G.Halted || Marked.Contains(Link)) continue;
		Marked.Add(Link);
		DrawRoute(Cities[G.From].At,Cities[G.To].At,true);
	}
	for (int32 I=0; I<Cities.Num(); ++I)
	{
		const auto& C = Cities[I];
		if (!M.Map().Known(C.At)) continue;
		const auto P = Screen(C.At);
		const bool RouteTarget = Draft.Destination==I;
		const bool Hover = Hit(P.X-71,P.Y-79,142,139,C.Friendly ? EOrder::Pick : EOrder::Target,I,
			RouteTarget ? C.Name + TEXT(" 방면 출정 준비") : C.Friendly ? C.Name + TEXT(" 선택   ·   ") + C.Unit + TEXT("   /   ") + C.Trait :
			M.Adjacent(Sel,I) ? C.Name + TEXT(" 출정 준비   ·   승리 시 ") + C.Unit + TEXT("   /   ") + C.Trait : TEXT("연결된 아군 도시를 먼저 선택하세요"));
		const bool Selected = I == Sel;
		if (Selected || Hover || RouteTarget)
		{
			for (int A : {-1,1}) for (int B : {-1,1})
			{
				const auto U = P+FVector2D(A*64,B*35-15);
				for (int Outline : {1,0})
				{
					const auto Tint = Outline ? Teal : Hover ? Gold : FLinearColor::White;
					Line(U.X,U.Y,U.X-A*16,U.Y,Tint,Outline ? 6 : 3);
					Line(U.X,U.Y,U.X,U.Y-B*15,Tint,Outline ? 6 : 3);
				}
			}
		}
		const float X = P.X-66, Y = P.Y+21;
		Plate(X-2,Y-2,135,36,Dark,Paper,10);
		Plate(X,Y,131,32,Hover ? Ink(0xffda84) : Paper,C.Friendly ? Teal : Red,8);
		Label(X+54,Y+16,C.Name,18,Dark,1);
		Badge(X+116,Y+16,C.Guard+M.Defense(I),C.Friendly);
		if (C.Friendly) Rect(X+8,Y+32,90*FMath::Clamp(C.Production/M.Period(I),0.f,1.f),3,Teal);
		if (M.Target()==I && M.UntilWave()<=10)
		{
			Box(P.X-63,P.Y-110,126,27,Ink(0x511d23),Enemy);
			Label(P.X,P.Y-97,TEXT("침공 임박  ")+Num(M.Incoming()),15,Paper,1);
		}

	}
	for (int32 I=0; I<M.Camps().Num(); ++I)
	{
		const auto& S = M.Camps()[I];
		auto P = Screen(S.At);
		if (!M.Map().Known(S.At) || (S.Taken && !S.LostGear)) continue;
		const bool Hover = Hit(P.X-55,P.Y-33,110,67,EOrder::Travel,I,TEXT("영웅 탐험   ·   수호자 전력 ")+Num(S.Danger)+TEXT("   /   내 전력 ")+Num(Hero.Power()));
		const auto Color = Hover ? Paper : S.LostGear ? Gold : S.Known ? Schools[S.Resource] : Gold;
		const FString Title = S.LostGear ? TEXT("유실 장비") : S.Known ? FMatch::ResourceName(S.Resource) : TEXT("?");
		if (!S.Known && !S.LostGear)
		{
			for (int Dot=0; Dot<28; ++Dot)
			{
				const auto D = FVector2D(22,0).GetRotated(360.*Dot/28);
				Rect(P.X+D.X-1,P.Y+D.Y-1,2.5f,2.5f,Hover ? Ally : Paper);
			}
			Disc(P.X,P.Y,16,Base);
			Label(P.X,P.Y,Title,23,Color,1);
		}
		else
		{
			Plate(P.X-46,P.Y-19,92,34,Base,Color);
			Label(P.X,P.Y-3,Title,17,Color,1);
		}
		if (!S.Taken && (Hover || S.Known))
		{
			Disc(P.X,P.Y+26,13,Dark);
			Label(P.X,P.Y+26,Num(S.Danger),16,S.Danger > Hero.Power() ? Enemy : Paper,1);
		}
	}
	if (!Hero.At.Equals(Hero.Goal,1))
	{
		const auto Dest = Screen(Hero.Goal);
		Gem(Dest.X,Dest.Y,13,Ally);
	}
	const auto H = Screen(Hero.At);
	const bool Fighting = Hero.Fighting >= 0;
	const FString Tag = Fighting ? TEXT("교전 중") : Hero.Recovery > 0 ? TEXT("회복 중") : TEXT("Lv. ")+Num(Hero.Level());
	Box(H.X-31,H.Y-67,62,24,Base,Gold);
	Label(H.X,H.Y-56,Tag,15,Gold,1);
	if (Fighting) Rect(H.X-31,H.Y-43,62*Hero.BattleTime/2.5f,3,Enemy);
	for (const auto& G : M.Marches())
	{
		if (!M.Visible(G)) continue;
		const auto P = Screen(M.Location(G));
		const float Y = P.Y-58;
		if (G.Friendly)
		{
			const bool Hover = Hit(P.X-45,Y-17,90,34,G.Halted ? EOrder::Resume : EOrder::Hold,G.Id,
				Cities[G.From].Name+TEXT(" → ")+Cities[G.To].Name+(G.Halted ? TEXT("   ·   클릭해 진군 재개") : TEXT("   ·   클릭해 진군 정지")));
			Plate(P.X-45,Y-17,90,34,G.Halted ? Ink(0x834413) : Teal,Hover ? Gold : Paper);
			Label(P.X-23,Y,Num(G.Troops),18,Paper,1);
			Line(P.X-3,Y-10,P.X-3,Y+10,Paper);
			Label(P.X+20,Y,G.Halted ? TEXT("재개") : TEXT("정지"),15,Paper,1);
		}
		else
		{
			Plate(P.X-28,Y-15,56,30,Red,Paper);
			Icon(15,P.X-12,Y,22);
			Label(P.X+10,Y,Num(G.Troops),18,Paper,1);
		}
	}
}

void AEWFrontierHUD::Forecast(float X)
{
	const auto& M = Board->Session.View();
	const int T = FMath::CeilToInt(M.UntilWave());
	const bool Alert = T<=10;
	const auto Tint = Alert ? Enemy : Gold;
	Plate(X,10,426,89,Base,Tint,11);
	Icon(14,X+32,33,28);
	Label(X+60,32,TEXT("제 ")+Num(M.Wave())+TEXT(" 파"),18,Enemy);
	Label(X+200,32,TEXT("외부신의 침공"),20,Paper,1);
	Label(X+365,32,TEXT("전력 ")+Num(Board->Session.Status().attack),18,Paper,1);
	Line(X+16,52,X+410,52,Border);
	// The band expresses the reported time window. The actual spawn and direction stay hidden until the warning.
	const float Start = X+22;
	const float Unit = 5.7f;
	const auto Begin = Start + FMath::Max(0,T-5)*Unit;
	const FString Range = Alert ? Num(T)+TEXT("초 후") : Num(T-5)+TEXT("~")+Num(T+5)+TEXT("초");
	if (Alert)
		Rect(Start,79,T*Unit,9,Tint);
	else
		for (int I=0; I<10; ++I) Line(Begin+I*Unit,89,Begin+(I+1)*Unit,79,Gold,3);
	Line(Start,84,Start+45*Unit,84,Paper,1.f);
	for (int I=0; I<=45; I+=5) Line(Start+I*Unit,80,Start+I*Unit,89,Paper,1.5f);
	const float Mid = Start+FMath::Clamp(T*Unit,45.f,211.f);
	Label(Mid,65,Range,18,Tint,1);
	Label(X+349,73,Alert && M.Target()>=0 ? M.Towns()[M.Target()].Name : TEXT("방향 미상"),17,Alert ? Enemy : Paper,1);
}

void AEWFrontierHUD::Banner()
{
	const auto& M = Board->Session.View();
	const auto Status = Board->Session.Status();
	const float Right = bPanel ? PanelX : 1600;
	Chrome.Emplace(FVector2D(0,0),FVector2D(517,66));
	Chrome.Emplace(FVector2D(16,66),FVector2D(272,122));
	Plate(16,12,495,48,Base,Gold,13);
	Icon(8,46,36,36);
	Label(73,36,Num(M.Stock())+TEXT(" G"),22,Paper);
	for (int I=0; I<4; ++I)
	{
		const float X = 155+I*88;
		Line(X,21,X,51,Border);
		Icon(4+I,X+27,36,30);
		Label(X+57,36,Num(M.Stock(I)),21,Paper,1);
		if (Mouse.X>=X && Mouse.X<X+88 && Mouse.Y>=12 && Mouse.Y<=60) Hint = M.ResourceName(I);
	}
	Plate(28,72,240,44,Base,Gold,9);
	Icon(9,53,94,34);
	Label(81,94,TEXT("대륙 통일    ")+Num(Status.occupied)+TEXT(" / ")+Num(M.Towns().Num()),20,Paper);
	if (Mouse.X>=16 && Mouse.X<155 && Mouse.Y>=12 && Mouse.Y<=60) Hint = TEXT("골드 수입   +")+Num(Status.income)+TEXT(" G / 5초");
	const int Degrees = FMath::RoundToInt(360.*Board->Meridian/FGlobe::Circumference);
	Plate(27,127,240,32,Base,Border);
	Label(147,143,FString::Printf(TEXT("← 서     %d°%s     동 →"),FMath::Abs(Degrees),Degrees<0 ? TEXT("W") : TEXT("E")),16,Paper,1);
	Chrome.Emplace(FVector2D(27,127),FVector2D(267,159));
	if (Mouse.X>=27 && Mouse.X<=267 && Mouse.Y>=127 && Mouse.Y<=159)
		Hint=TEXT("좌우 방향키 또는 휠 드래그로 지구 회전   ·   F 영웅   ·   Home 여명성");
	const float WaveX = (Right-180.f)*.5f;
	Chrome.Emplace(FVector2D(WaveX,0),FVector2D(WaveX+426,99));
	Forecast(WaveX);
	const bool Running = M.Phase()==EPhase::Playing;
	const float X = Right-251;
	Chrome.Emplace(FVector2D(X,0),FVector2D(Right,63));
	Plate(X,13,88,42,Base,Gold);
	Label(X+44,34,Clock(M.Time()),19,Paper,1);
	Button(X+94,13,46,42,Running ? TEXT("II") : TEXT("시작"),EOrder::Pace,Running ? 0 : M.Speed(),TEXT("Space   ·   시작 / 일시정지"),true);
	Button(X+146,13,46,42,Num(M.Speed())+TEXT("×"),EOrder::Pace,M.Speed()==1 ? 2 : 1,TEXT("Tab   ·   진행 속도 변경"),true);
	Button(X+198,13,42,42,TEXT("?"),EOrder::Help,-1,TEXT("H   ·   플레이 방법"),true);
}

void AEWFrontierHUD::HeroCard()
{
	const auto& M = Board->Session.View();
	const auto& Hero = M.Leader();
	Chrome.Emplace(FVector2D(10,755),FVector2D(352,890));
	Plate(56,774,292,99,Paper,Dark,15);
	Plate(59,777,286,93,Parchment,Border,13);
	Disc(80,823,66,Dark);
	Disc(80,823,64,Gold);
	Disc(80,823,62,Dark);
	Disc(80,823,60,FLinearColor::White,true);
	Label(156,796,TEXT("영웅  Lv.")+Num(Hero.Level()),21,Dark);
	Line(156,812,276,812,Border);
	Label(156,828,TEXT("직속대  ")+Num(Hero.Retinue)+TEXT(" / ")+Num(M.MaxRetinue),18,Dark);
	Label(156,852,TEXT("전력 ")+Num(Hero.Power())+TEXT("   장비 ")+Num(Hero.Gear),15,Muted);
	Button(289,797,43,48,TEXT("+"),EOrder::Train,-1,TEXT("R   ·   직속대 +3    /    ")+Num(M.Price(EOrder::Train))+TEXT(" G"),
		Hero.Retinue<M.MaxRetinue && Hero.Recovery<=0 && Hero.Fighting<0 && M.Stock()>=M.Price(EOrder::Train));
}

void AEWFrontierHUD::Deck()
{
	if (!bPanel) return;
	const auto& M = Board->Session.View();
	const int32 Sel = M.Chosen();
	const auto& C = M.Towns()[Sel];
	const float X = PanelX+18, W = 1600-PanelX-36;
	Chrome.Emplace(FVector2D(PanelX,0),FVector2D(1600,900));
	Rect(PanelX-6,0,6,900,Ink(0x0d1c19,.48f));
	Box(PanelX,0,1600-PanelX,900,Parchment,Dark);
	Box(PanelX+4,4,1600-PanelX-8,892,FLinearColor::Transparent,Border);
	Box(PanelX+7,7,1600-PanelX-14,886,FLinearColor::Transparent,Ink(0xd2b885));
	Icon(9,X+20,36,38);
	Label(X+48,35,C.Name,28,Teal);
	Button(X+W-36,17,36,36,TEXT("×"),EOrder::Close,-1,TEXT("도시 패널 닫기   ·   아군 도시를 누르면 다시 열립니다"),true);
	DrawTexture(CitiesAtlas,Left+X*Scale,Top+61*Scale,W*Scale,156*Scale,
		(Sel%2)*.5f+.002f,(Sel/2)*.25f+.003f,.496f,.244f);

	Plate(X,225,W,41,Paper,Border);
	for (int I=0; I<3; ++I)
	{
		const float L = X+I*W/3;
		if (I) Line(L,231,L,260,Border);
		Icon(I==0 ? 12 : I==1 ? 10 : 11,L+20,246,25);
		Label(L+39,245,I==0 ? TEXT("주둔 ")+Num(C.Guard) : I==1 ? TEXT("인구 ")+Num(C.Population) : TEXT("성벽 ")+Num(C.Fort),17,Dark);
	}
	const float Period = M.Period(Sel);
	Icon(Sel==1 ? 13 : 15,X+18,298,35);
	Label(X+46,288,C.Unit+TEXT("  +")+Num(C.School==3 ? 2 : 1),18,Dark);
	Label(X+W-39,288,FString::Printf(TEXT("%.1f초"),Period),18,Dark,1);
	Rect(X+46,306,W-46,8,Ink(0xc3b698));
	Rect(X+46,306,(W-46)*FMath::Clamp(C.Production/Period,0.f,1.f),8,Ink(0x009682));
	Label(X+46,331,C.Trait+TEXT("    ·    도시 방어 +")+Num(M.Defense(Sel)),15,Muted);

	auto Section = [&](float Y,const TCHAR* Name)
	{
		Gem(X+10,Y,8,Border);
		Label(X+30,Y,Name,21,Dark);
		Line(X+137,Y,X+W-11,Y,Border);
		Gem(X+W-6,Y,5,Border);
	};
	Section(366,TEXT("병력 배치"));
	if (Draft.Source==Sel)
	{
		const auto& Target = M.Towns()[Draft.Destination];
		Label(X,404,Target.Name + (Target.Friendly ? TEXT("  지원") : TEXT("  공격")),19,Teal);
		Badge(X+W-106,404,Target.Guard+M.Defense(Draft.Destination),Target.Friendly);
		Button(X+W-74,386,74,36,TEXT("취소"),EOrder::Cancel,-1,TEXT("출정 준비를 취소합니다"));
		Button(X,436,48,41,TEXT("−"),EOrder::Adjust,-1,TEXT("1명 줄이기"));
		Label(X+110,456,Num(Draft.Count)+TEXT(" 명"),22,Dark,1);
		Button(X+172,436,48,41,TEXT("+"),EOrder::Adjust,1,TEXT("1명 늘리기"));
		Button(X+230,436,110,41,TEXT("전원"),EOrder::Adjust,0,TEXT("병력을 모두 보내면 도시가 비게 됩니다"));
		const int32 Remain = C.Guard-Draft.Count;
		Label(X,503,Remain<0 ? TEXT("병력 부족") : TEXT("잔류 ")+Num(Remain)+TEXT("명"),18,Remain>0 ? Dark : Red);
		Label(X+129,503,TEXT("신병은 도시에 주둔"),16,Muted);
		Button(X,536,W,48,Num(Draft.Count)+TEXT("명 출정"),EOrder::Dispatch,-1,
			TEXT("지금 지정한 인원만 한 번 출발합니다"),Remain>=0,Remain>=0);
	}
	else
	{
		int Moving=0, Stopped=0;
		for (const auto& G : M.Marches())
			if (G.Friendly && G.From==Sel) (G.Halted ? Stopped : Moving) += G.Troops;
		if (Moving || Stopped)
		{
			Label(X,403,TEXT("진군 ")+Num(Moving)+TEXT("명  ·  정지 ")+Num(Stopped)+TEXT("명"),16,Teal);
			Button(X+205,385,135,36,Moving ? TEXT("정지 [E]") : TEXT("재개 [E]"),Moving ? EOrder::Hold : EOrder::Resume,-1,
				TEXT("이 도시에서 출발한 부대에 적용합니다   ·   지도에서 개별 부대도 조작할 수 있습니다"),true);
		}
		else Label(X,403,TEXT("주둔 중   ·   신병은 도시에 모입니다"),17,Muted);
		TArray<int32> Routes;
		for (int32 I=0; I<M.Towns().Num(); ++I)
			if (M.Adjacent(Sel,I) && M.Map().Known(M.Towns()[I].At)) Routes.Add(I);
		if (Routes.IsEmpty())
		{
			Plate(X,434,W,142,Paper,Border,9);
			Icon(9,X+W/2,468,43);
			Label(X+W/2,512,TEXT("정찰이 필요한 전선입니다"),18,Dark,1);
			Label(X+W/2,547,TEXT("안개 속을 우클릭해 영웅으로 정찰하세요"),16,Muted,1);
		}
		const float Step = 164.f/FMath::Max(3,Routes.Num());
		for (int N=0; N<Routes.Num(); ++N)
		{
			const int I = Routes[N];
			const auto& Other = M.Towns()[I];
			const float Y = 427+N*Step, Mid = Y+(Step-5)/2;
			const bool Hover = Hit(X,Y,W,Step-5,EOrder::Target,I,Other.Name + TEXT(" 방면 출정 인원을 정합니다"));
			Plate(X,Y,W,Step-5,Hover ? Ink(0xffdf9b) : Paper,Border,5);
			Icon(Other.Friendly ? 12 : 14,X+25,Mid,26);
			Label(X+50,Mid,Other.Name,18,Dark);
			Badge(X+W-112,Mid,Other.Guard+M.Defense(I),Other.Friendly);
			Label(X+W-51,Mid,Other.Friendly ? TEXT("지원  >") : TEXT("공격  >"),16,Muted,1);
		}
	}
	Section(612,TEXT("도시 성장"));
	for (int I=0; I<2; ++I)
	{
		const auto A = I ? EOrder::Wall : EOrder::Grow;
		const bool Max = I ? C.Fort>=M.MaxWall : C.Population>=M.MaxPop;
		const FString Cost = Max ? TEXT("최대") : Num(M.Price(A))+TEXT(" G");
		const float L = X+I*175;
		Button(L,637,165,51,(I ? TEXT("     성벽  ") : TEXT("     인구  "))+Cost,A,-1,
			I ? TEXT("W   ·   방어력 +3   /   최대 3단계") : TEXT("Q   ·   병력 생산 속도 증가   /   인구 최대 5"),false,!Max && M.Stock()>=M.Price(A));
		Icon(10+I,L+23,662,26);
	}
	Section(719,TEXT("도시 사상"));
	static const TCHAR* Effect[] = {TEXT("공격 시 전력 +2"),TEXT("도시 방어력 +3"),TEXT("생산 시간 30% 감소"),TEXT("주기마다 2명 생산")};
	for (int I=0; I<4; ++I)
	{
		const float L = X+I*85;
		const bool Active = C.School==I;
		const bool Enabled = C.School<0 && M.Stock(I)>0 && M.Stock()>=M.Price(EOrder::School);
		const bool Hover = Hit(L,739,84,106,EOrder::School,I,Num(I+1)+TEXT("   ·   ")+M.ResourceName(I)+TEXT(" 1   /   ")+Effect[I]);
		if (Hover || Active) Plate(L+1,739,82,106,Active ? Teal : Ink(0xffdfa0),Border);
		Icon(I,L+42,779,77,Active || Enabled || Hover ? 1.f : .66f);
		Label(L+42,829,M.SchoolName(I),18,Active ? Paper : Dark,1);
	}
	Label(X+W/2,864,C.School<0 ? Num(M.Price(EOrder::School))+TEXT(" G + 사상 자원 1") : M.SchoolName(C.School)+TEXT(" 채택"),16,Muted,1);
}

void AEWFrontierHUD::Overlay()
{
	const auto& M = Board->Session.View();
	if (Ended(M.Phase()))
	{
		bHelp = false;
		Hits.Reset();
		Rect(0,0,1600,900,Ink(0x061017,.67f));
		Box(498,274,604,302,Base,Gold);
		Gem(800,318,17,Gold);
		Label(800,375,M.Phase()==EPhase::Won ? TEXT("대륙 통일") : TEXT("여명성 함락"),38,Paper,1);
		Label(800,436,Clock(M.Time())+TEXT("    /    점령 ")+Num(M.Owned())+TEXT("개    /    침공 ")+Num(M.Wave()-1)+TEXT("회"),19,Gold,1);
		Button(653,486,294,52,TEXT("새 판 시작     [Enter]"),EOrder::Restart,-1,TEXT(""),true);
		return;
	}
	if (bHelp)
	{
		Hits.Reset();
		Rect(0,0,1600,900,Ink(0x061017,.65f));
		Box(403,162,794,550,Base,Gold);
		Label(800,212,TEXT("여명성 전선   /   작전 지침"),26,Gold,1);
		const TCHAR* Tips[] = {
			TEXT("여명성을 지키고 일곱 도시를 모두 점령하세요. 첫 명령부터 시간이 흐릅니다."),
			TEXT("안개를 우클릭해 정찰하세요. 점선을 따라 출정할 수 있고 점령하면 길이 생깁니다."),
			TEXT("신병은 도시에 남습니다. 지도에서 부대별 정지·재개, E로 선택 도시의 부대를 제어하세요."),
			TEXT("우클릭으로 영웅을 움직이세요. ?를 누르면 표시된 전력의 수호자와 자동 교전합니다."),
			TEXT("패배하면 직속대를 잃습니다. 중립 지점에서 유실 장비를 회수하세요."),
			TEXT("Q 인구   /   W 성벽   /   R 직속대   /   1~4 사상 선택   /   Space 정지   /   Tab 배속"),
			TEXT("서부 세 도시를 점령하면 수입 +4, 중앙 세 도시는 공격 +2, 사상 두 종류는 공격 +1"),
			TEXT("좌우 방향키 또는 휠 드래그로 지구를 돌립니다. F 영웅 보기   /   Home 여명성 보기")
		};
		for (int I=0; I<8; ++I) Label(437,275+I*43,Tips[I],17,I==0 ? Ally : Paper);
		Button(499,635,266,47,TEXT("처음부터 다시 시작"),EOrder::Restart,-1,TEXT(""));
		Button(836,635,266,47,TEXT("닫기    [H]"),EOrder::Help,-1,TEXT(""),true);
		return;
	}
	if (LastEvent != M.Revision())
	{
		LastEvent = M.Revision();
		NoticeUntil = GetWorld()->GetTimeSeconds()+3;
	}
	const bool Toast = GetWorld()->GetTimeSeconds()<NoticeUntil && LastEvent>1;
	FString Info;
	if (M.Phase()==EPhase::Ready) Info = TEXT("여명성에서 시작합니다   ·   안개 속을 우클릭해 영웅으로 정찰하세요");
	if (Toast) Info = M.Notice();
	if (Draft.Source==M.Chosen() && !(Toast && M.Error())) Info = TEXT("출정할 인원과 도시에 남을 인원을 확인하세요");
	if (!Hint.IsEmpty() && !(Toast && M.Error())) Info = Hint;
	if (M.Phase()==EPhase::Paused) Info = TEXT("일시정지    ·    Space 키로 계속");
	if (Info.IsEmpty()) return;
	const float Center = bPanel ? 785 : 900;
	Chrome.Emplace(FVector2D(Center-363,833),FVector2D(Center+363,872));
	Plate(Center-363,833,726,39,Base,Gold);
	Label(Center,852,Info,16,Toast && M.Error() ? Enemy : Paper,1);
}

// EW: DP-FRONTIERHUD
void AEWFrontierHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Board.IsValid())
	{
		for (TActorIterator<AEWFrontierBoard> It(GetWorld()); It; ++It) { Board = *It; break; }
	}
	if (!Board.IsValid() || Board->Session.View().Towns().IsEmpty() || !Canvas || !Canvas->SizeX || !Canvas->SizeY) return;
	Scale = FMath::Min(Canvas->SizeX/1600.f,Canvas->SizeY/900.f);
	Left = (Canvas->SizeX-1600*Scale)*.5f;
	Top = (Canvas->SizeY-900*Scale)*.5f;
	float X=-1,Y=-1;
	PlayerOwner->GetMousePosition(X,Y);
	Mouse = FVector2D((X-Left)/Scale,(Y-Top)/Scale);
	Hits.Reset();
	Chrome.Reset();
	if (Draft.Source!=Board->Session.View().Chosen()) Draft = {};
	DrawFog();
	Hint.Reset();
	if (Left > 0) { Rect(-Left/Scale,0,Left/Scale,900,Dark); Rect(1600,0,Left/Scale,900,Dark); }
	if (Top > 0) { Rect(0,-Top/Scale,1600,Top/Scale,Dark); Rect(0,900,1600,Top/Scale,Dark); }
	Map();
	Banner();
	HeroCard();
	Deck();
	Overlay();
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(),TEXT("EWGlobeOrders")))
	{
		const auto& M = Board->Session.View();
		const auto& West = M.Towns().Last();
		if (M.Phase()==EPhase::Ready && GetWorld()->GetTimeSeconds()>1)
		{
			const auto Target = Screen(West.At);
			ensure(Target.X>0 && Target.X<Screen(M.Towns()[0].At).X);
			Command(EKeys::RightMouseButton,Target);
		}
		if (M.Time()>5 && M.Time()<7 && M.Marches().IsEmpty() && M.Leader().At.Equals(M.Leader().Goal,1.))
		{
			ensureMsgf(M.Adjacent(0,6) && FGlobe::Distance(M.Leader().At,West.At)<10.,TEXT("Scouting at %s expected %s"),*M.Leader().At.ToString(),*West.At.ToString());
			if (Draft.Source<0) Command(EKeys::LeftMouseButton,Screen(West.At));
			else Command(EKeys::LeftMouseButton,FVector2D(1380,560));
		}
		if (M.Marches().Num()==1 && !M.Marches()[0].Halted && M.Marches()[0].Progress>.6)
		{
			const auto& G = M.Marches()[0];
			ensure(G.To==6 && M.Location(G).X>5000 && Screen(M.Location(G)).X<Screen(M.Towns()[0].At).X);
			Command(EKeys::E);
			ensure(G.Halted);
			UE_LOG(LogTemp,Display,TEXT("Globe crossing verified at %.1f"),M.Location(G).X);
		}
	}
	// Optional development smoke run through the same hit regions as player input.
	if (FParse::Param(FCommandLine::Get(),TEXT("EWFrontierOrders")))
	{
		auto& M = Board->Session.View();
		if (M.Phase()==EPhase::Ready && GetWorld()->GetTimeSeconds()>1)
		{
			if (bPanel && GetWorld()->GetTimeSeconds()<1.6f)
			{
				Command(EKeys::LeftMouseButton,FVector2D(1564,34));
				ensure(!bPanel);
				return;
			}
			if (!bPanel)
			{
				if (GetWorld()->GetTimeSeconds()<1.6f) return;
				ensure(Screen(M.Towns()[0].At).Equals(FVector2D(800,450),1));
				Command(EKeys::LeftMouseButton,Screen(M.Towns()[0].At));
				ensure(bPanel);
				return;
			}
			ensure(Screen(M.Towns()[0].At).Equals(FVector2D(800,450),1));
			Command(EKeys::RightMouseButton,FVector2D(1430,565));
			ensure(M.Phase()==EPhase::Ready);
			Command(EKeys::LeftMouseButton,FVector2D(1300,660));
			Command(EKeys::LeftMouseButton,Screen(M.Towns()[1].At));
			ensure(Draft.Source==INDEX_NONE && M.Marches().IsEmpty());
			Command(EKeys::RightMouseButton,Screen(M.Towns()[1].At));
		}
		if (M.Time()>2.9f && M.Marches().IsEmpty() && !M.Towns()[1].Friendly)
		{
			ensure(M.Map().Known(M.Towns()[1].At));
			if (Draft.Source<0)
			{
				Command(EKeys::LeftMouseButton,Screen(M.Towns()[1].At));
				ensure(Draft.Source==0 && Draft.Destination==1 && M.Marches().IsEmpty());
			}
			else
			{
				if (FParse::Param(FCommandLine::Get(),TEXT("EWFrontierPreview")))
					FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("ScoutDraft.png"),false,false);
				const int Count = Draft.Count;
				Command(EKeys::LeftMouseButton,FVector2D(1380,560));
				ensure(M.Marches().Num()==1 && M.Marches()[0].Troops==Count);
				Command(EKeys::RightMouseButton,Screen(M.Camps()[0].At));
			}
		}
		if (M.Marches().Num()==1 && M.Time()>5 && M.Time()<6.5f && !M.Marches()[0].Halted)
		{
			const auto Flag = Screen(M.Location(M.Marches()[0]))-FVector2D(0,58);
			Command(EKeys::LeftMouseButton,Flag);
			ensure(M.Marches()[0].Halted);
		}
		if (M.Marches().Num()==1 && M.Time()>=6.5f && M.Marches()[0].Halted)
		{
			if (FParse::Param(FCommandLine::Get(),TEXT("EWFrontierPreview")))
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("ScoutHalted.png"),false,false);
			Command(EKeys::E);
			ensure(!M.Marches()[0].Halted);
		}
		if (M.Time()>10 && M.Chosen()==0 && M.Towns()[1].Friendly)
		{
			Command(EKeys::LeftMouseButton,Screen(M.Towns()[1].At));
			ensure(M.Chosen()==1 && M.Towns()[0].Population==2 &&
				M.Marches().IsEmpty() && M.BuiltRoads().Num()==1 && M.Leader().Gear==1 && !M.Map().Known(M.Towns()[3].At));
			UE_LOG(LogTemp,Display,TEXT("Frontier HUD scouting and manual dispatch verified"));
		}
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("EWFrontierPreview")) && GetWorld()->GetTimeSeconds()>13.f)
	{
		static bool bRequested = false;
		if (!bRequested)
		{
			bRequested = true;
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Frontier.png"),false,false);
		}
	}
#endif
}
