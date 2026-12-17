#include "EW/Frontier/EWFrontierBoard.h"
#include "CanvasItem.h"
#include "InputKeyEventArgs.h"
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
constexpr float MiniWidth = 268.f;
const FVector2D MiniCenter(157,702);
const FBox2D MiniBounds(FVector2D(16,628),FVector2D(298,776));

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
FString RouteLabel(const FMatch& M,int32 From,int32 To)
{
	const auto& Dest = M.Towns()[To];
	if (M.Map().Known(Dest.At)) return Dest.Name;
	const auto Heading = FGlobe::Heading(M.Towns()[From].At,Dest.At);
	const int Sector = FMath::RoundToInt(FMath::Atan2(Heading.Y,Heading.X)*4.0/UE_DOUBLE_PI);
	static const TCHAR* Directions[] = {TEXT("동쪽"),TEXT("남동쪽"),TEXT("남쪽"),TEXT("남서쪽"),
		TEXT("서쪽"),TEXT("북서쪽"),TEXT("북쪽"),TEXT("북동쪽")};
	return Directions[(Sector+8)%8];
}
bool Ended(EPhase P) { return P == EPhase::Won || P == EPhase::Lost; }
}

AEWFrontierHUD::AEWFrontierHUD()
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> Cities(TEXT("/Game/Levels/FrontierArt/T_AtlasCities.T_AtlasCities"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> Icons(TEXT("/Game/Levels/FrontierArt/T_AtlasIcons.T_AtlasIcons"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> Terrain(TEXT("/Game/Levels/FrontierArt/T_Frontier.T_Frontier"));
	MiniTerrain = Terrain.Object;
	CitiesAtlas = Cities.Object;
	IconsAtlas = Icons.Object;
}

void AEWFrontierHUD::Deselect()
{
	bPanel = false;
	Draft = {};
	Subject = ESubject::City;
	SubjectId = INDEX_NONE;
}

void AEWFrontierHUD::Inspect(ESubject Next, int32 Id)
{
	bManage = false;
	Subject = Next;
	SubjectId = Id;
	Draft = {};
	bPanel = true;
}

const FColumn* AEWFrontierHUD::SelectedColumn() const
{
	if (Subject!=ESubject::Column) return nullptr;
	const auto& M = Board->Session.View();
	return M.Marches().FindByPredicate([&](const FColumn& G){ return G.Id==SubjectId && M.Visible(G); });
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
		if (!bHelp && !Ended(M.Phase()) && MiniBounds.IsInsideOrOn(P))
		{
			if (Key==EKeys::LeftMouseButton)
			{
				bMiniDrag = !Pointer.IsSet();
				NavigateMinimap(P);
			}
			return;
		}
		if (Key == EKeys::LeftMouseButton)
		{
			const int32 HitIndex = Hits.FindLastByPredicate([&](const FHit& H){ return H.Box.IsInsideOrOn(P); });
			if (!bHelp && !Ended(M.Phase()) && HitIndex<MapHitCount &&
				Chrome.ContainsByPredicate([&](const FBox2D& B){ return B.IsInsideOrOn(P); })) return;
			if (HitIndex==INDEX_NONE)
			{
				if (!bHelp && !Ended(M.Phase())) Deselect();
				return;
			}
			const auto* Click = &Hits[HitIndex];
			Action = Click->Action;
			Index = Click->Index;
			// Repeated clicks cycle overlapping formations without issuing an order.
			if (Action==EOrder::InspectColumn && Subject==ESubject::Column)
			{
				bool Found = false;
				for (int I=HitIndex; I>=0; --I)
				{
					const auto& Candidate = Hits[I];
					if (Candidate.Action!=EOrder::InspectColumn || !Candidate.Box.IsInsideOrOn(P)) continue;
					if (Found) { Index=Candidate.Index; break; }
					Found = Candidate.Index==SubjectId;
				}
			}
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
	else if (Key == EKeys::B) Action = EOrder::Wall;
	else if (Key == EKeys::E)
	{
		if (!bPanel || Subject==ESubject::Hero || Subject==ESubject::EnemyCity) return;
		if (Subject==ESubject::Column)
		{
			const auto* G = SelectedColumn();
			if (!G || !G->Friendly) return;
			Index = G->Id;
			Action = G->Halted ? EOrder::Resume : EOrder::Hold;
		}
		else Action = M.Marches().ContainsByPredicate([&](const FColumn& G){return G.Friendly && G.From==M.Chosen() && !G.Halted;})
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
		Deselect();
		LastEvent = 0;
		return;
	}
	if (bHelp || Ended(M.Phase())) return;
	if (Action==EOrder::Manage)
	{
		if (bPanel && Subject==ESubject::City) bManage = Index!=0;
		return;
	}
	if (Action==EOrder::InspectEnemy)
	{
		if (M.Towns().IsValidIndex(Index) && !M.Towns()[Index].Friendly && M.Map().Known(M.Towns()[Index].At))
			Inspect(ESubject::EnemyCity,Index);
		return;
	}
	if (Action==EOrder::InspectHero) { Inspect(ESubject::Hero); return; }
	if (Action==EOrder::InspectColumn)
	{
		if (M.Marches().ContainsByPredicate([&](const FColumn& G){return G.Id==Index && M.Visible(G);}))
			Inspect(ESubject::Column,Index);
		return;
	}
	if ((!bPanel || Subject!=ESubject::City) && (Action==EOrder::Grow || Action==EOrder::Wall || Action==EOrder::Watch || Action==EOrder::School)) return;
	if (Action == EOrder::Close)
	{
		Deselect();
		return;
	}
	if (Action==EOrder::PrepareFrom)
	{
		if (Subject!=ESubject::EnemyCity || !M.Towns().IsValidIndex(Index) || !M.Towns()[Index].Friendly ||
			M.Towns()[SubjectId].Friendly || !M.Adjacent(Index,SubjectId) || !Board->Session.Submit(EOrder::Pick,Index)) return;
		Index = SubjectId;
		Action = EOrder::Target;
	}
	if (Action==EOrder::Target)
	{
		if (M.CanRoute(M.Chosen(),Index))
		{
			const auto& C = M.Towns()[M.Chosen()];
			const int Count = Draft.Source==M.Chosen() ? Draft.Count :
				C.Repeat.IsSet() ? C.Repeat->Count : FMath::Max(1,C.Guard/2);
			Inspect(ESubject::City);
			Draft = {M.Chosen(),Index,Count};
		}
		return;
	}
	if (Action==EOrder::Hold || Action==EOrder::Resume)
	{
		for (const auto& G : M.Marches())
			if (G.Friendly && (Index<0 ? G.From==M.Chosen() : Index==G.Id) && G.Halted==(Action==EOrder::Resume))
				Board->Session.Submit(Action,G.Id);
		return;
	}
	if (Action==EOrder::Adjust)
	{
		if (Draft.Source!=M.Chosen()) return;
		Draft.Count = Index==0 ? FMath::Max(1,M.Towns()[M.Chosen()].Guard) :
			int32(FMath::Clamp<int64>(int64(Draft.Count)+Index,1,MAX_int32));
		return;
	}
	if (Action==EOrder::Dispatch || Action==EOrder::Repeat)
	{
		if (Draft.Source!=M.Chosen() || !bPanel || Subject!=ESubject::City || bManage) return;
		const bool Ok = Action==EOrder::Dispatch ? Board->Session.Dispatch(Draft.Destination,Draft.Count)
			: Board->Session.SetRepeat(Draft.Destination,Draft.Count);
		if (!Ok) return;
	}
	else if (!Board->Session.Submit(Action,Index,Point)) return;
	if (Action==EOrder::Pick)
	{
		Inspect(ESubject::City);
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
	const bool Hover = Enabled && Hit(X,Y,W,H,Action,Index,Tooltip);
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

void AEWFrontierHUD::SelectionFrame(FVector2D Center, float HalfW, float HalfH, bool Hover)
{
	for (int A : {-1,1}) for (int B : {-1,1})
	{
		const auto U = Center+FVector2D(A*HalfW,B*HalfH);
		for (int Outline : {1,0})
		{
			const auto Tint = Outline ? Teal : Hover ? Gold : FLinearColor::White;
			Line(U.X,U.Y,U.X-A*13,U.Y,Tint,Outline ? 6 : 3);
			Line(U.X,U.Y,U.X,U.Y-B*12,Tint,Outline ? 6 : 3);
		}
	}
}

// EW: DP-FRONTIERHUD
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
	if (const auto* G = SelectedColumn(); G && G->Friendly && !G->Halted && !G->Attacking() && M.Map().Known(Cities[G->To].At))
		DrawRoute(Cities[G->From].At,Cities[G->To].At,true);
	for (int32 I=0; I<Cities.Num(); ++I)
	{
		const auto& C = Cities[I];
		if (!M.Map().Known(C.At)) continue;
		const auto P = Screen(C.At);
		const bool RouteTarget = !bManage && Draft.Destination==I;
		const bool Hover = Hit(P.X-71,P.Y-79,142,128,C.Friendly ? EOrder::Pick : EOrder::InspectEnemy,I,{});
		const bool Selected = bPanel && ((Subject==ESubject::City && I==Sel) ||
			(Subject==ESubject::EnemyCity && I==SubjectId));
		if (Selected || Hover || RouteTarget)
			SelectionFrame(P-FVector2D(0,15),64,35,Hover);
		if (C.Besieged)
		{
			Rect(P.X-55,P.Y+31,110,7,Dark);
			Rect(P.X-54,P.Y+32,108.f*C.Health/C.MaxHealth(),5,C.Friendly ? Ally : Enemy);
		}
		if (const auto Report=M.MainReport(); Report.IsSet() && Report->To==I && M.UntilWave()<=10)
		{
			Box(P.X-98,P.Y-111,196,29,Ink(0x511d23),Enemy);
			Label(P.X,P.Y-97,TEXT("적군 ")+Num(Report->Troops)+TEXT("명 침공 예정"),16,Paper,1);
		}

	}
	for (int32 I=0; I<M.Camps().Num(); ++I)
	{
		const auto& S = M.Camps()[I];
		auto P = Screen(S.At);
		if (!M.Map().Known(S.At) || (S.Taken && !S.LostGear)) continue;
		const bool Hover = Hit(P.X-55,P.Y-33,110,67,EOrder::Travel,I,{});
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
	const bool OverHero = Hit(H.X-32,H.Y-69,64,85,EOrder::InspectHero,-1,{});
	if (OverHero || Subject==ESubject::Hero) SelectionFrame(H-FVector2D(0,14),29,25,OverHero);
	const bool Fighting = Hero.Fighting >= 0 || Hero.Duel>=0;
	const FString Tag = Fighting ? TEXT("교전 중") : Hero.Recovery > 0 ? TEXT("회복 중") : TEXT("Lv. ")+Num(Hero.Level());
	Box(H.X-31,H.Y-67,62,24,Base,Gold);
	Label(H.X,H.Y-56,Tag,15,Gold,1);
	if (Fighting) Rect(H.X-31,H.Y-43,62*(Hero.Duel>=0 ? Hero.Swing/StrikePeriod : Hero.BattleTime/2.5f),3,Enemy);
	for (const auto& G : M.Marches())
	{
		if (!M.Visible(G)) continue;
		const auto P = Screen(M.Location(G));
		const float Y = P.Y-58;
		const bool Hover = Hit(P.X-42,Y-17,84,90,EOrder::InspectColumn,G.Id,{});
		const bool Focused = Hover || (Subject==ESubject::Column && SubjectId==G.Id);
		if (!Focused && !G.Halted)
		{
			if (G.Troops>1)
			{
				const float Width = G.Troops<100 ? 32 : 48;
				Plate(P.X-Width/2,Y-12,Width,25,G.Friendly ? Teal : Red,Paper);
				Label(P.X,Y,Num(G.Troops),16,Paper,1);
			}
			Rect(P.X-15,Y+14,30,7,Dark);
			Rect(P.X-14,Y+15,28.f*G.Health()/G.MaxHealth(),5,G.Friendly ? Ally : Enemy);
			if (G.Attacking()) Icon(14,P.X,Y+(G.Troops>1 ? -22 : 2),18);
			continue;
		}
		if (Focused) SelectionFrame(P-FVector2D(0,12),39,24,Hover);
		if (G.Friendly)
		{
			Plate(P.X-41,Y-16,82,32,G.Halted ? Ink(0x834413) : Teal,Hover ? Gold : Paper);
			Label(P.X-17,Y,Num(G.Troops),18,Paper,1);
			const bool Toggle = Hit(P.X+5,Y-16,36,32,G.Halted ? EOrder::Resume : EOrder::Hold,G.Id,{});
			Line(P.X+5,Y-10,P.X+5,Y+10,Paper);
			Label(P.X+23,Y,G.Halted ? TEXT("재개") : TEXT("정지"),14,Toggle ? Ally : Paper,1);
		}
		else
		{
			Plate(P.X-28,Y-15,56,30,Red,Hover ? Gold : Paper);
			Icon(15,P.X-12,Y,22);
			Label(P.X+10,Y,Num(G.Troops),18,Paper,1);
		}
		if (G.Attacking() || G.Health()<G.MaxHealth())
		{
			Rect(P.X-25,Y+16,50,5,Dark);
			Rect(P.X-25,Y+16,50.f*G.Health()/G.MaxHealth(),5,G.Friendly ? Ally : Enemy);
			if (G.Attacking()) Icon(14,P.X,Y+31,21);
		}
	}
	for (const auto& HitEvent : M.Hits())
	{
		const auto P = Screen(HitEvent.At);
		const auto Color = HitEvent.Friendly ? Gold : Enemy;
		const double T = HitEvent.Age;
		if (T<.2)
		{
			const auto Start = Screen(HitEvent.From);
			if (FMath::Abs(Start.X-P.X)<250)
				Line(Start.X,Start.Y-12,P.X,P.Y-12,Color,3);
			for (int K=0; K<6; ++K)
			{
				const auto D = FVector2D(1,0).GetRotated(K*60.);
				const auto A = P+D*(5+T*60), B = A+D*10;
				Line(A.X,A.Y-12,B.X,B.Y-12,Paper,2);
			}
		}
		Label(P.X+20,P.Y-24-T*55,TEXT("−")+Num(HitEvent.Damage),20,Color,1);
	}
}

// EW: DP-FRONTIERHUD
void AEWFrontierHUD::Forecast(float X)
{
	const auto& M = Board->Session.View();
	const int T = FMath::CeilToInt(M.UntilWave());
	const bool Alert = T<=10;
	const auto Tint = Alert ? Enemy : Gold;
	Plate(X,10,426,89,Base,Tint,11);
	Icon(14,X+32,33,28);
	Label(X+60,32,TEXT("제 ")+Num(M.Wave())+TEXT(" 파"),18,Enemy);
	const auto Report = M.MainReport();
	FString Direction = TEXT("침공 경로 미확인");
	if (Report.IsSet())
		Direction = (Report->From>=0 ? M.Towns()[Report->From].Name : FString(TEXT("?"))) + TEXT(" → ")+M.Towns()[Report->To].Name;
	Label(X+205,32,Direction,17,Paper,1);
	Label(X+365,32,TEXT("총 ")+Num(Board->Session.Status().attack)+TEXT("명"),18,Paper,1);
	Line(X+16,52,X+410,52,Border);
	// Scouting can identify the main attack before its exact timing is known.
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
	FString Intel = M.HasWatch() ? TEXT("정찰망 가동") : TEXT("외부신 집결");
	if (Report.IsSet())
		Intel = (Report->Kind==ERaidKind::Unknown ? FString(TEXT("적군")) : FMatch::UnitName(Report->Kind))
			+TEXT(" ")+Num(Report->Troops)+TEXT("명");
	else if (M.Disrupted()) Intel = TEXT("와해 −")+Num(M.Disrupted())+TEXT("명");
	Label(X+349,73,Intel,17,Alert ? Enemy : Paper,1);
}

void AEWFrontierHUD::Banner()
{
	const auto& M = Board->Session.View();
	const auto Status = Board->Session.Status();
	const float Right = SideOpen() ? PanelX : 1600;
	Chrome.Emplace(FVector2D(0,0),FVector2D(517,66));
	Chrome.Emplace(FVector2D(16,66),FVector2D(298,108));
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
	Plate(16,69,282,39,Base,Border,9);
	Icon(9,39,89,28);
	Label(60,89,TEXT("영토  ")+Num(Status.occupied)+TEXT(" / ")+Num(M.Towns().Num()),17,Paper);
	if (Mouse.X>=16 && Mouse.X<155 && Mouse.Y>=12 && Mouse.Y<=60) Hint = TEXT("골드 수입   +")+Num(Status.income)+TEXT(" G / 5초");
	const int Degrees = FMath::RoundToInt(360.*Board->Meridian/FGlobe::Circumference);
	Line(154,77,154,100,Border);
	Label(226,89,FString::Printf(TEXT("←   %d°%s   →"),FMath::Abs(Degrees),Degrees<0 ? TEXT("W") : TEXT("E")),16,Gold,1);

	const float WaveX = (Right-180.f)*.5f;
	Chrome.Emplace(FVector2D(WaveX,0),FVector2D(WaveX+426,99));
	Forecast(WaveX);
	const bool Running = M.Phase()==EPhase::Playing;
	const float X = Right-251;
	Chrome.Emplace(FVector2D(X,0),FVector2D(Right,63));
	Plate(X,13,88,42,Base,Gold);
	Label(X+44,34,Clock(M.Time()),19,Paper,1);
	Button(X+94,13,46,42,Running ? TEXT("II") : TEXT("시작"),EOrder::Pace,Running ? 0 : M.Speed(),{},true);
	Button(X+146,13,46,42,Num(M.Speed())+TEXT("×"),EOrder::Pace,M.Speed()==1 ? 2 : 1,{},true);
	Button(X+198,13,42,42,TEXT("?"),EOrder::Help,-1,{},true);
}

void AEWFrontierHUD::NavigateMinimap(FVector2D P)
{
	if (auto* Controller = Cast<AEWFrontierController>(PlayerOwner))
		Controller->LookAtMap(FVector2D(Board->Session.View().Towns()[0].At.X,0)+(P-MiniCenter)*(FGlobe::Circumference/MiniWidth));
}

// EW: DP-FRONTIERMAP
void AEWFrontierHUD::Minimap()
{
	const auto& M = Board->Session.View();
	constexpr float W = MiniWidth, H = W/2;
	const double HomeX = M.Towns()[0].At.X;
	const float StartU = HomeX/FGlobe::Circumference+(HomeX<0 ? 1. : 0.);
	const float X = MiniCenter.X-W/2, Y = MiniCenter.Y-H/2;
	Chrome.Add(MiniBounds);
	if (MiniBounds.IsInsideOrOn(Mouse)) Hint.Reset();
	if (bMiniDrag)
	{
		bMiniDrag = !bHelp && !Ended(M.Phase()) && PlayerOwner->IsInputKeyDown(EKeys::LeftMouseButton);
		if (bMiniDrag && MiniBounds.IsInsideOrOn(Mouse)) NavigateMinimap(Mouse);
	}
	Plate(X-7,Y-7,W+14,H+14,Base,Gold,8);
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
	Surface(MiniTerrain,FGlobe::TerrainHeight);
	Surface(Fog,FExploration::Height*FExploration::Cell);
	for (int I=1; I<8; ++I) Rect(X+I*W/8,Y,1,H,Ink(0xccddce,.1f));
	for (int I=1; I<4; ++I) Rect(X,Y+I*H/4,W,1,Ink(0xccddce,.1f));
	auto Pixel = [&](FVector2D P){return MiniCenter+FVector2D(FGlobe::Longitude(P.X-HomeX),P.Y)*(W/FGlobe::Circumference);};
	// Clip the continuous projected edges against each copy of the map.
	auto Segment = [&](FVector2D A,FVector2D B,FLinearColor Tint,float Weight)
	{
		const auto Delta = (B-A)*(W/FGlobe::Circumference);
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
	for (const auto Link : M.Links())
	{
		const auto A=M.Towns()[Link.X].At, B=M.Towns()[Link.Y].At;
		const bool Built = M.BuiltRoads().Contains(FIntPoint(FMath::Min(Link.X,Link.Y),FMath::Max(Link.X,Link.Y)));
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
	const float Right=SideOpen() ? PanelX : 1600;
	const float Bottom=CityOpen() ? CityTop : 900;
	const FVector2D View[] = {Corner(0,0),Corner(Right,0),Corner(Right,Bottom),Corner(0,Bottom)};
	for (int I=0; I<4; ++I) Segment(View[I],View[(I+1)%4],Paper,1.6f);
	for (const auto& Camp : M.Camps())
		if (M.Map().Known(Camp.At) && (!Camp.Taken || Camp.LostGear))
		{
			const auto P=Pixel(Camp.At);
			Disc(P.X,P.Y,2.6f,Gold);
		}
	for (const auto& C : M.Towns())
		if (M.Map().Known(C.At))
		{
			const auto P=Pixel(C.At);
			Box(P.X-4,P.Y-4,8,8,C.Friendly ? Ally : Enemy,Dark);
			if (C.Besieged) Gem(P.X,P.Y,8,Enemy);
		}
	for (const auto& G : M.Marches())
		if (M.Visible(G))
		{
			const auto P=Pixel(M.Location(G));
			Disc(P.X,P.Y,4,Dark);
			Disc(P.X,P.Y,2.8f,G.Friendly ? Ally : Enemy);
		}
	const auto Leader=Pixel(M.Leader().At);
	Disc(Leader.X,Leader.Y,5,Dark);
	Gem(Leader.X,Leader.Y,5,Gold);
}

void AEWFrontierHUD::HeroCard()
{
	const auto& M = Board->Session.View();
	const auto& Hero = M.Leader();
	Chrome.Emplace(FVector2D(16,781),FVector2D(279,886));
	const bool Hover = Hit(16,781,263,105,EOrder::InspectHero,-1,{});
	const auto Tint = Subject==ESubject::Hero ? Ally : Hover ? Paper : Gold;
	Plate(57,794,217,80,Base,Tint,12);
	Disc(71,833,52,Dark);
	Disc(71,833,50,Tint);
	Disc(71,833,48,Dark);
	Disc(71,833,46,FLinearColor::White,true);
	Label(136,816,TEXT("영웅   Lv. ")+Num(Hero.Level()),19,Paper);
	Line(136,833,259,833,Border);
	Icon(14,147,853,22);
	Label(164,853,Num(Hero.Power()),17,Paper);
	Icon(12,213,853,22);
	Label(230,853,Num(Hero.Retinue),17,Paper);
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

void AEWFrontierHUD::HeroPanel(float X, float W)
{
	const auto& M = Board->Session.View();
	const auto& H = M.Leader();
	Icon(9,X+20,36,38);
	Label(X+48,35,TEXT("영웅"),28,Teal);
	Plate(X,63,W,169,Base,Border,14);
	Disc(X+87,147,73,Gold);
	Disc(X+87,147,71,Dark);
	Disc(X+87,147,68,FLinearColor::White,true);
	const bool Moving = !H.At.Equals(H.Goal,1.);
	const FString State = H.Recovery>0 ? TEXT("회복 중") : H.Busy() ? TEXT("교전 중") : Moving ? TEXT("정찰 중") : TEXT("대기 중");
	Label(X+243,102,TEXT("Lv. ")+Num(H.Level()),29,Gold,1);
	Label(X+243,147,State,20,Paper,1);
	Line(X+181,171,X+W-27,171,Border);
	Label(X+243,194,TEXT("전력  ")+Num(H.Power()),20,Ally,1);
	Label(X,265,TEXT("경험치"),18,Dark);
	Label(X+W-30,265,Num(H.XP%3)+TEXT(" / 3"),18,Teal,1);
	for (int I=0; I<3; ++I) Rect(X+I*115,286,110,8,I<H.XP%3 ? Teal : Ink(0xd2c1a2));
	Section(X,W,337,TEXT("직속 부대"));
	Stat(X,W,389,12,TEXT("직속대"),Num(H.Retinue)+TEXT(" / ")+Num(M.MaxRetinue)+TEXT("명"));
	Stat(X,W,438,15,TEXT("보유 장비"),Num(H.Gear)+TEXT("개"));
	Stat(X,W,487,14,TEXT("교전 체력"),Num(H.Power()*SoldierHP-H.Wounds)+TEXT(" / ")+Num(H.Power()*SoldierHP));
	const int Count = FMath::Min(3,M.MaxRetinue-H.Retinue);
	const int Cost = M.Price(EOrder::Train);
	const bool Ready = Count>0 && !H.Busy() && M.Stock()>=Cost;
	Button(X,536,W,49,Count ? TEXT("직속대 +")+Num(Count)+TEXT("명     ")+Num(Cost)+TEXT(" G    [R]") : TEXT("직속대 최대 인원"),
		EOrder::Train,-1,{},Ready,Ready);
	Section(X,W,632,TEXT("탐험"));
	int Known = 0, Cleared = 0;
	for (const auto& Camp : M.Camps())
	{
		Known += M.Map().Known(Camp.At);
		Cleared += Camp.Taken;
	}
	Stat(X,W,681,9,TEXT("발견한 야영지"),Num(Known)+TEXT("곳"));
	Stat(X,W,730,14,TEXT("토벌 완료"),Num(Cleared)+TEXT("곳"));
	if (H.Recovery>0 || H.Fighting>=0)
		Label(X+W/2,780,FString::Printf(TEXT("%.1f초"),H.Recovery>0 ? H.Recovery : H.BattleTime),17,Red,1);
	Button(X,816,W,47,M.Towns()[M.Chosen()].Name+TEXT("  도시 정보"),EOrder::Pick,M.Chosen(),{});
}

// EW: DP-FRONTIERHUD
void AEWFrontierHUD::ColumnPanel(float X, float W, const FColumn& G)
{
	const auto& M = Board->Session.View();
	const auto& Source = M.Towns()[G.From];
	const auto& Dest = M.Towns()[G.To];
	const bool Known = M.Map().Known(Source.At);
	const bool Scouting = !M.Map().Known(Dest.At);
	const bool Siege = G.Combat==FColumn::ECombat::Siege;
	const auto Tint = G.Friendly ? Teal : Red;
	const FString State = Siege ? TEXT("공성 중") : G.Attacking() ? TEXT("교전 중") : G.Halted ? TEXT("정지") : Scouting ? TEXT("탐색 중") : TEXT("진군 중");
	Icon(14,X+20,36,38);
	Label(X+48,35,G.Friendly ? Source.Unit : TEXT("외부신 ")+FMatch::UnitName(G.Kind),27,Tint);
	if (G.Friendly) Label(X+W-101,36,TEXT("제")+Num(G.Id)+TEXT("부대"),16,Muted,1);
	else Label(X+W-101,36,G.WaveNumber ? TEXT("제")+Num(G.WaveNumber)+TEXT("파") : TEXT("선발대"),16,Red,1);
	const int Picture = Known ? G.From : G.To;
	DrawTexture(CitiesAtlas,Left+X*Scale,Top+61*Scale,W*Scale,156*Scale,
		(Picture%2)*.5f+.002f,(Picture/2)*.25f+.003f,.496f,.244f);
	Rect(X,169,W,48,Base);
	Label(X+16,192,G.Friendly ? TEXT("아군") : TEXT("적군"),18,G.Friendly ? Ally : Enemy);
	Label(X+W/2,192,State,19,Paper,1);
	Label(X+W-42,192,Num(G.Troops)+TEXT("명"),20,Gold,1);
	Stat(X,W,253,12,TEXT("부대 체력"),Num(G.Health())+TEXT(" / ")+Num(G.MaxHealth()));
	Stat(X,W,303,14,TEXT("초당 공격력"),Num(M.StrikeDamage(G)));
	Stat(X,W,353,G.School<0 ? 9 : G.School,TEXT("사상"),G.Friendly ? M.SchoolName(G.School) : FString(TEXT("외부신")));
	Section(X,W,415,TEXT("전선"));
	Label(X+W/2,462,(Known ? Source.Name : FString(TEXT("미확인")))+TEXT("   →   ")+RouteLabel(M,G.From,G.To),21,Dark,1);
	if (Scouting)
	{
		Plate(X,501,W,152,Paper,Border);
		Icon(9,X+W/2,539,40);
		Label(X+W/2,582,G.Halted ? TEXT("탐색 정지") : TEXT("미탐험 지역 진군 중"),20,Teal,1);
		Label(X+W/2,620,TEXT("도시 접근 시 수비 정보 공개"),16,Muted,1);
	}
	else
	{
		Rect(X,489,W,9,Ink(0xd2c1a2));
		Rect(X,489,W*(Siege ? 1.f : Known ? G.Progress : 0.f),9,Tint);
		Label(X+W/2,523,G.Attacking() ? FString::Printf(TEXT("다음 공격까지 %.1f초"),StrikePeriod-G.Swing) :
			G.Halted ? FString(TEXT("명령 대기 중")) : Known ? FString::Printf(TEXT("경로 진행률  %d%%"),FMath::RoundToInt(100*G.Progress)) :
			FString(TEXT("출발지 미확인")),17,Muted,1);
		Plate(X,555,W,122,Paper,Border);
		Label(X+18,581,Dest.Name+TEXT("  수비대"),18,Dark);
		Label(X+W-44,581,Num(Dest.Guard)+TEXT("명"),18,Dest.Friendly ? Teal : Red,1);
		Label(X+18,621,TEXT("성 체력"),18,Dark);
		Label(X+W-66,621,Num(Dest.Health)+TEXT(" / ")+Num(Dest.MaxHealth()),18,Dark,1);
		Rect(X+18,645,W-36,10,Ink(0xd2c1a2));
		Rect(X+18,645,(W-36)*Dest.Health/Dest.MaxHealth(),10,Dest.Friendly ? Teal : Red);
	}
	if (G.Friendly)
	{
		Button(X,707,W,49,G.Halted ? TEXT("진군 재개   [E]") : TEXT("진군 정지   [E]"),G.Halted ? EOrder::Resume : EOrder::Hold,G.Id,
			{},true);
	}
	const int ReturnCity = Source.Friendly && G.Friendly ? G.From : M.Chosen();
	Button(X,816,W,47,M.Towns()[ReturnCity].Name+TEXT("  도시 정보"),EOrder::Pick,ReturnCity,{});
}

void AEWFrontierHUD::EnemyPanel(float X, float W, int32 City)
{
	const auto& M = Board->Session.View();
	const auto& C = M.Towns()[City];
	Section(X,290,674,TEXT("방어 전력"));
	Stat(X,290,731,11,TEXT("수비대 체력"),Num(C.Guard*SoldierHP-C.Wounds)+TEXT(" / ")+Num(C.Guard*SoldierHP));
	Stat(X,290,781,14,TEXT("초당 반격 피해"),Num(M.CounterDamage(City)));
	const int Gathered = M.Assembly(City);
	Stat(X,290,831,12,TEXT("적군 집결"),Gathered<0 ? TEXT("미확인") : Num(Gathered)+TEXT("명"));

	const float Reward=X+322;
	Section(Reward,261,674,TEXT("점령 보상"));
	Plate(Reward,710,261,148,Paper,Border);
	Icon(City==1 ? 13 : 15,Reward+36,756,45);
	Label(Reward+73,739,C.Unit,20,Teal);
	Label(Reward+73,773,C.Trait,16,Muted);
	Icon(8,Reward+36,821,29);
	Label(Reward+73,821,TEXT("+")+Num(M.CaptureGold)+TEXT(" G"),18,Dark);

	X+=615;
	W-=615;
	Section(X,W-58,674,TEXT("출정 준비"));
	TArray<int32> Origins;
	for (int I=0; I<M.Towns().Num(); ++I)
		if (M.Towns()[I].Friendly && M.Adjacent(I,City)) Origins.Add(I);
	if (Origins.IsEmpty())
	{
		Label(X+W/2,779,TEXT("연결된 아군 도시 없음"),17,Muted,1);
		return;
	}
	const int Cols=Origins.Num()>3 ? 2 : 1;
	const float Span=(W+8)/Cols;
	for (int N=0; N<Origins.Num(); ++N)
	{
		const int I=Origins[N];
		const auto& Home = M.Towns()[I];
		const float L=X+(N%Cols)*Span, Y=710+(N/Cols)*54;
		const bool Hover=Hit(L,Y,Span-8,47,EOrder::PrepareFrom,I,{});
		Plate(L,Y,Span-8,47,Hover ? Ink(0xffdf9b) : Paper,Border);
		if (Cols==1) Icon(9,L+24,Y+23,25);
		Label(L+(Cols==1 ? 48 : 12),Y+23,Home.Name,18,Dark);
		Label(L+Span-(Cols==1 ? 106 : 47),Y+23,(Cols==1 ? TEXT("주둔 ") : TEXT(""))+Num(Home.Guard)+TEXT("명"),16,Muted,1);
		if (Cols==1) Label(L+Span-30,Y+23,TEXT(">"),19,Teal,1);
	}
}

// EW: DP-FRONTIERHUD
void AEWFrontierHUD::OrdersPanel(float X,float W)
{
	const auto& M = Board->Session.View();
	const int Sel = M.Chosen();
	const auto& C = M.Towns()[Sel];
	TArray<int32> Routes;
	for (int I=0; I<M.Towns().Num(); ++I)
		if (M.CanRoute(Sel,I)) Routes.Add(I);
	if (Routes.IsEmpty())
	{
		Section(X,W,731,TEXT("출정 방향"));
		Label(X+W/2,803,TEXT("연결된 도시 없음"),21,Muted,1);
		return;
	}
	if (Draft.Source!=Sel || !Routes.Contains(Draft.Destination))
	{
		const int32* Known = Routes.FindByPredicate([&](int32 I){ return M.Map().Known(M.Towns()[I].At); });
		Draft = C.Repeat.IsSet() && Routes.Contains(C.Repeat->Destination) ? FDispatchDraft{Sel,C.Repeat->Destination,C.Repeat->Count}
			: FDispatchDraft{Sel,Known ? *Known : Routes[0],FMath::Max(1,C.Guard/2)};
	}
	Section(X,305,731,TEXT("출정 방향"));
	const int Cols=Routes.Num()>3 ? 2 : 1;
	const float Span = (305.f+8)/Cols;
	for (int N=0; N<Routes.Num(); ++N)
	{
		const int I=Routes[N];
		const auto& Other=M.Towns()[I];
		const bool bUnexplored = !M.Map().Known(Other.At);
		const float L=X+(N%Cols)*Span, Y=753+(N/Cols)*40;
		const bool Selected = I==Draft.Destination;
		const bool Hover = Hit(L,Y,Span-8,35,EOrder::Target,I,bUnexplored ? TEXT("진군하며 안개를 밝힙니다") : TEXT(""));
		Plate(L,Y,Span-8,35,Selected ? Teal : Hover ? Ink(0xffdf9b) : Paper,Selected ? Teal : Border);
		Icon(bUnexplored ? 9 : Other.Friendly ? 12 : 14,L+21,Y+17,24);
		Label(L+42,Y+17,RouteLabel(M,Sel,I),18,Selected ? Paper : Dark);
		if (Cols==1) Label(L+Span-50,Y+17,bUnexplored ? TEXT("미탐험") : Other.Friendly ? TEXT("지원") : TEXT("공격"),16,Selected ? Paper : Muted,1);
	}

	const int N = Draft.Count;
	const bool Ready = C.Guard>=N;
	const float CountX=X+338;
	Section(CountX,205,731,TEXT("출정 인원"));
	Button(CountX+217,714,78,34,TEXT("전원"),EOrder::Adjust,0,{},false,C.Guard>0);
	Button(CountX,759,49,46,TEXT("−5"),EOrder::Adjust,-5,{},false,N>1);
	Button(CountX+55,759,42,46,TEXT("−"),EOrder::Adjust,-1,{},false,N>1);
	Label(CountX+147,782,Num(N)+TEXT("명"),N>999 ? 17 : 24,Dark,1);
	Button(CountX+198,759,42,46,TEXT("+"),EOrder::Adjust,1,{});
	Button(CountX+246,759,49,46,TEXT("+5"),EOrder::Adjust,5,{});
	Label(CountX+147,840,Ready ? TEXT("출정 후 주둔  ")+Num(C.Guard-N)+TEXT("명") : Num(N-C.Guard)+TEXT("명 부족"),17,Ready ? Muted : Red,1);

	X+=667;
	W-=667;
	const bool Active = C.Repeat.IsSet() && C.Repeat->Destination==Draft.Destination && C.Repeat->Count==N;
	Button(X,719,W,48,TEXT("지금 ")+Num(N)+TEXT("명 출정"),EOrder::Dispatch,-1,{},Ready,Ready);
	if (!Active)
		Button(X,777,W,46,Num(N)+TEXT("명마다 자동 출정"),EOrder::Repeat,-1,
			C.Repeat.IsSet() ? TEXT("기존 자동 출정 변경") : TEXT("인원이 충분하면 즉시 한 부대 출정"));
	if (C.Repeat.IsSet())
	{
		const auto& Order=C.Repeat.GetValue();
		const float Y=Active ? 779 : 831;
		Label(X,Y+19,RouteLabel(M,Sel,Order.Destination)+TEXT("  ·  ")+Num(Order.Count)+TEXT("명씩 자동"),16,Teal);
		Button(X+W-100,Y,100,38,TEXT("자동 해제"),EOrder::StopRepeat,-1,{});
	}
}

void AEWFrontierHUD::ManagePanel(float X,float W)
{
	const auto& M = Board->Session.View();
	const int Sel = M.Chosen();
	const auto& C = M.Towns()[Sel];
	Stat(X,290,737,12,TEXT("수비대 체력"),Num(C.Guard*SoldierHP-C.Wounds)+TEXT(" / ")+Num(C.Guard*SoldierHP));
	Stat(X,290,786,14,TEXT("초당 반격 피해"),Num(M.CounterDamage(Sel)));
	Stat(X,290,835,15,C.Unit,C.Trait);

	const float L = X+318;
	for (int I=0; I<2; ++I)
	{
		const auto A = I ? EOrder::Wall : EOrder::Grow;
		const bool Max = I ? C.Fort>=M.MaxWall : C.Population>=M.MaxPop;
		const FString Cost = Max ? TEXT("최대") : Num(M.Price(A))+TEXT(" G");
		const float Y=715+I*54;
		const FString Name = I ? TEXT("성벽  ")+Num(C.Fort) : TEXT("인구  ")+Num(C.Population);
		Button(L,Y,265,44,TEXT("    ")+Name+TEXT("     ·     ")+Cost,A,-1,
			I ? TEXT("방어 +3   ·   성 체력 +25") : TEXT("모집 속도 증가"),false,!Max && M.Stock()>=M.Price(A));
		Icon(10+I,L+25,Y+22,26);
	}
	Button(L,823,265,44,M.HasWatch() ? TEXT("정찰망 가동 중") : TEXT("정찰망  ")+Num(M.Price(EOrder::Watch))+TEXT(" G"),
		EOrder::Watch,-1,TEXT("침공 경로 예고 10초 → 20초"),false,!M.HasWatch() && M.Stock()>=M.Price(EOrder::Watch));

	X+=615;
	W-=615;
	Section(X,W,727,TEXT("도시 사상"));
	static const TCHAR* Effect[] = {TEXT("공격 시 전력 +2"),TEXT("도시 방어력 +3"),TEXT("생산 시간 30% 감소"),TEXT("모집 인원 2배")};
	for (int I=0; I<4; ++I)
	{
		const float Slot = X+I*W/4;
		const bool Active = C.School==I;
		const bool Enabled = C.School<0 && M.Stock(I)>0 && M.Stock()>=M.Price(EOrder::School);
		const bool Hover = Hit(Slot,745,W/4,92,EOrder::School,I,Num(I+1)+TEXT("   ·   ")+M.ResourceName(I)+TEXT(" 1   /   ")+Effect[I]);
		if (Hover || Active) Plate(Slot+1,745,W/4-2,92,Active ? Teal : Ink(0xffdfa0),Border);
		Icon(I,Slot+W/8,777,64,Active || Enabled || Hover ? 1.f : .66f);
		Label(Slot+W/8,822,M.SchoolName(I),18,Active ? Paper : Dark,1);
	}
	Label(X+W/2,855,C.School<0 ? Num(M.Price(EOrder::School))+TEXT(" G + 사상 자원 1") : M.SchoolName(C.School)+TEXT(" 채택"),16,Muted,1);
}

void AEWFrontierHUD::Deck()
{
	if (!bPanel) return;
	if (SideOpen())
	{
		const float X = PanelX+18, W = 1600-PanelX-36;
		Chrome.Emplace(FVector2D(PanelX,0),FVector2D(1600,900));
		Rect(PanelX-6,0,6,900,Ink(0x0d1c19,.48f));
		Box(PanelX,0,1600-PanelX,900,Parchment,Dark);
		Box(PanelX+4,4,1600-PanelX-8,892,FLinearColor::Transparent,Border);
		Box(PanelX+7,7,1600-PanelX-14,886,FLinearColor::Transparent,Ink(0xd2b885));
		Button(X+W-36,17,36,36,TEXT("×"),EOrder::Close,-1,{},true);
		if (Subject==ESubject::Hero) HeroPanel(X,W);
		else if (const auto* G = SelectedColumn()) ColumnPanel(X,W,*G);
		return;
	}

	const auto& M = Board->Session.View();
	const bool Hostile = Subject==ESubject::EnemyCity;
	const int32 Sel = Hostile ? SubjectId : M.Chosen();
	const auto& C = M.Towns()[Sel];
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
	const float X=596, W=968;
	if (Hostile) { EnemyPanel(X,W,Sel); return; }
	Button(X,653,140,40,TEXT("병력 출정"),EOrder::Manage,0,{},!bManage);
	Button(X+150,653,140,40,TEXT("도시 관리"),EOrder::Manage,1,{},bManage);
	Label(1012,667,FString::Printf(TEXT("모집  +%.1f명 / 초"),M.RecruitsPerSecond(Sel)),17,Dark,1);
	Rect(916,685,192,6,Ink(0xd2c1a2));
	Rect(916,685,192*C.Production,6,Teal);
	int Moving=0, Stopped=0;
	for (const auto& G : M.Marches())
		if (G.Friendly && G.From==Sel) (G.Halted ? Stopped : Moving) += G.Troops;
	if (Moving || Stopped)
	{
		Label(1244,673,TEXT("진군 ")+Num(Moving)+TEXT("명  ·  정지 ")+Num(Stopped)+TEXT("명"),16,Muted,1);
		Button(1376,653,128,40,Moving ? TEXT("정지 [E]") : TEXT("재개 [E]"),Moving ? EOrder::Hold : EOrder::Resume,-1,{});
	}
	Line(X,704,X+W,704,Border);
	if (bManage) ManagePanel(X,W);
	else OrdersPanel(X,W);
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
			TEXT("영웅은 우클릭으로 정찰합니다. 병력은 미탐험 방향으로 출정해 안개를 밝힙니다."),
			TEXT("영웅과 부대는 클릭해 선택합니다. E로 선택한 부대 또는 도시의 병력을 정지·재개합니다."),
			TEXT("도시에서 방향과 인원을 정해 지금 출정하거나, 그만큼 모일 때마다 자동 출정합니다."),
			TEXT("수비대를 먼저 쓰러뜨린 뒤 성 체력을 0으로 만들면 점령합니다. 정지한 부대도 싸웁니다."),
			TEXT("Q 인구   /   B 성벽   /   R 직속대   /   1~4 사상 선택   /   Space 정지   /   Tab 배속"),
			TEXT("영웅으로 집결지를 정찰하세요. 침공 전 점령하면 집결 병력의 절반이 사라집니다."),
			TEXT("WASD · 방향키 · 휠 드래그 · 미니맵으로 시점 이동    /    F 영웅    /    Home 여명성")
		};
		for (int I=0; I<8; ++I) Label(437,275+I*43,Tips[I],17,I==0 ? Ally : Paper);
		Button(499,635,266,47,TEXT("처음부터 다시 시작"),EOrder::Restart,-1,TEXT(""));
		Button(836,635,266,47,TEXT("닫기    [H]"),EOrder::Help,-1,TEXT(""),true);
		return;
	}
	if (LastEvent != M.Revision())
	{
		LastEvent = M.Revision();
		NoticeUntil = GetWorld()->GetTimeSeconds()+1.8f;
	}
	if (M.Phase()==EPhase::Paused)
	{
		Plate(539,110,152,33,Base,Gold);
		Label(615,126,TEXT("일시정지"),17,Gold,1);
	}
	if (GetWorld()->GetTimeSeconds()<NoticeUntil && LastEvent>0)
	{
		const float Center = SideOpen() ? PanelX*.5f : 800.f;
		const float Width = FMath::Clamp(15.f*M.Notice().Len()+24,200.f,650.f);
		const float Y = CityOpen() ? CityTop-49 : 836;
		Chrome.Emplace(FVector2D(Center-Width/2,Y),FVector2D(Center+Width/2,Y+37));
		Plate(Center-Width/2,Y,Width,37,Base,M.Error() ? Enemy : Gold);
		Label(Center,Y+18,M.Notice(),16,M.Error() ? Enemy : Paper,1);
	}
	if (!Hint.IsEmpty() && Mouse.X>=0 && Mouse.Y>=0)
	{
		const float Width = FMath::Clamp(15.f*Hint.Len()+20,102.f,330.f);
		const float X = FMath::Clamp(float(Mouse.X)-Width/2,10.f,1590.f-Width);
		const float Y = Mouse.Y>62 ? Mouse.Y-55 : Mouse.Y+34;
		Plate(X,Y,Width,31,Base,Border);
		Label(X+Width/2,Y+15,Hint,15,Paper,1);
	}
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
	if (Subject==ESubject::Column && !SelectedColumn()) Deselect();
	if (Subject==ESubject::EnemyCity && Board->Session.View().Towns()[SubjectId].Friendly) Deselect();
	if (Draft.Source!=Board->Session.View().Chosen()) Draft = {};
	DrawFog();
	Hint.Reset();
	if (Left > 0) { Rect(-Left/Scale,0,Left/Scale,900,Dark); Rect(1600,0,Left/Scale,900,Dark); }
	if (Top > 0) { Rect(0,-Top/Scale,1600,Top/Scale,Dark); Rect(0,900,1600,Top/Scale,Dark); }
	Map();
	MapHitCount = Hits.Num();
	if ((SideOpen() && Mouse.X>=PanelX) || (CityOpen() && Mouse.X>=CityLeft && Mouse.Y>=CityTop && Mouse.X<=1584 && Mouse.Y<=886)) Hint.Reset();
	Banner();
	Minimap();
	HeroCard();
	Deck();
	Overlay();
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(),TEXT("EWFogOrders")))
	{
		const auto& M = Board->Session.View();
		static int Step = 0;
		if (Step==0 && GetWorld()->GetTimeSeconds()>1.f)
		{
			Command(EKeys::LeftMouseButton,Screen(M.Towns()[0].At));
			++Step;
		}
		else if (Step==1)
		{
			ensure(M.Links().IsEmpty() && M.Marches().IsEmpty() && RouteLabel(M,0,6)==TEXT("서쪽"));
			Command(EKeys::LeftMouseButton,FVector2D(720,810));
			ensure(Draft.Destination==2 && RouteLabel(M,0,2)==TEXT("남동쪽"));
			++Step;
		}
		else if (Step==2)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("FogOrders.png"),false,false);
			Command(EKeys::LeftMouseButton,FVector2D(1414,743));
			ensure(M.Marches().Num()==1 && M.Marches()[0].To==2 && !M.Map().Known(M.Towns()[2].At));
			Board->Session.Submit(EOrder::Pace,2);
			++Step;
		}
		else if (Step==3 && M.Time()>2.f && !M.Marches().IsEmpty())
		{
			Command(EKeys::LeftMouseButton,Screen(M.Location(M.Marches()[0])));
			ensure(SelectedColumn() && !M.Map().Known(M.Towns()[2].At));
			++Step;
		}
		else if (Step==4)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("FogColumn.png"),false,false);
			Command(EKeys::E);
			ensure(SelectedColumn() && SelectedColumn()->Halted);
			Command(EKeys::LeftMouseButton,FVector2D(1564,34));
			++Step;
		}
		else if (Step==5 && M.UntilWave()<=9.f)
		{
			ensure(M.MainReport().IsSet() && M.MainReport()->From==INDEX_NONE && M.MainReport()->Troops==12);
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("InvasionNotice.png"),false,false);
			Command(EKeys::LeftMouseButton,Screen(M.Location(M.Marches()[0])));
			Command(EKeys::E);
			++Step;
		}
		else if (Step==6 && M.Adjacent(0,2))
		{
			ensure(M.BuiltRoads().IsEmpty() && RouteLabel(M,0,2)==M.Towns()[2].Name);
			UE_LOG(LogTemp,Display,TEXT("Fog dispatch, interception warning and discovery verified"));
			++Step;
		}
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("EWMapOrders")))
	{
		const auto& M = Board->Session.View();
		const float T = GetWorld()->GetTimeSeconds();
		static int Step = 0;
		static FVector2D Before;
		const FVector2D Center(Board->Meridian,Board->CenterY);
		auto Key = [&](FKey K,EInputEvent Event)
		{
			PlayerOwner->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,Event,Event==IE_Pressed ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
		};
		if (T>.8f && Step==0)
		{
			ensure(!bPanel && Center.Equals(M.Towns()[0].At,1.));
			Command(EKeys::LeftMouseButton,Screen(M.Towns()[0].At));
			ensure(bPanel);
			Key(EKeys::W,IE_Pressed);
			Key(EKeys::A,IE_Pressed);
			Before=Center;
			++Step;
		}
		else if (T>1.25f && Step==1)
		{
			ensure(Center.X<Before.X && Center.Y<Before.Y && M.Towns()[0].Fort==0 && M.Stock()==150);
			Key(EKeys::W,IE_Released);
			Key(EKeys::A,IE_Released);
			Key(EKeys::S,IE_Pressed);
			Key(EKeys::D,IE_Pressed);
			Before=Center;
			++Step;
		}
		else if (T>1.8f && Step==2)
		{
			ensure(Center.X>Before.X && Center.Y>Before.Y);
			Key(EKeys::S,IE_Released);
			Key(EKeys::D,IE_Released);
			Command(EKeys::LeftMouseButton,FVector2D(470,425));
			ensure(!bPanel);
			Command(EKeys::RightMouseButton,MiniCenter);
			Command(EKeys::LeftMouseButton,MiniCenter+FVector2D(60,-30));
			++Step;
		}
		else if (T>2.25f && Step==3)
		{
			ensure(Center.Equals(FVector2D(M.Towns()[0].At.X,0)+FVector2D(60,-30)*(FGlobe::Circumference/MiniWidth),1.) && M.Phase()==EPhase::Ready && !bPanel);
			Key(EKeys::Home,IE_Pressed);
			++Step;
		}
		else if (T>2.7f && Step==4)
		{
			Key(EKeys::Home,IE_Released);
			ensure(Screen(M.Towns()[0].At).Equals(FVector2D(800,450),1) && !bPanel);
			UE_LOG(LogTemp,Display,TEXT("Frontier camera, minimap and city dismissal verified"));
			++Step;
		}
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("EWLineOrders")))
	{
		const auto& M = Board->Session.View();
		if (M.Phase()==EPhase::Ready && GetWorld()->GetTimeSeconds()>1)
			Command(EKeys::RightMouseButton,Screen(M.Towns()[1].At));
		if (M.Time()>5 && M.Time()<6.1f && !M.Towns()[0].Repeat.IsSet())
		{
			if (!bPanel) Command(EKeys::LeftMouseButton,Screen(M.Towns()[0].At));
			else
			{
				ensure(Draft.Source==0 && Draft.Destination==1 && Draft.Count==10);
				Command(EKeys::LeftMouseButton,FVector2D(958,782));
				Command(EKeys::LeftMouseButton,FVector2D(1010,782));
				Command(EKeys::LeftMouseButton,FVector2D(1010,782));
				ensure(Draft.Count==3);
				Command(EKeys::LeftMouseButton,FVector2D(1414,800));
				ensure(M.Towns()[0].Repeat.IsSet() && M.Marches().Num()==1 && M.Marches()[0].Troops==3);
			}
		}
		if (M.Time()>6.1f && bPanel && M.Towns()[0].Repeat.IsSet())
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("AutoMuster.png"),false,false);
			const int Sent = M.Marches().Num();
			Command(EKeys::LeftMouseButton,FVector2D(1514,798));
			ensure(!M.Towns()[0].Repeat.IsSet() && Sent==M.Marches().Num());
			Command(EKeys::LeftMouseButton,FVector2D(1548,671));
		}
		static bool bField = false;
		if (!bField && M.Marches().ContainsByPredicate([](const FColumn& G){
			return G.Friendly && G.Combat==FColumn::ECombat::Field && G.Health()<G.MaxHealth();
		}))
		{
			bField = true;
			ensure(!M.Towns()[0].Besieged && !M.Towns()[1].Besieged);
			UE_LOG(LogTemp,Display,TEXT("Recruits trading blows on road at %.1fs"),M.Time());
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Frontline.png"),false,false);
		}
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("EWGlobeOrders")))
	{
		const auto& M = Board->Session.View();
		const auto& West = M.Towns().Last();
		TArray<const FColumn*> Allies;
		for (const auto& G : M.Marches()) if (G.Friendly) Allies.Add(&G);
		if (M.Phase()==EPhase::Ready && GetWorld()->GetTimeSeconds()>1)
		{
			const auto Target = Screen(West.At);
			ensure(Target.X>0 && Target.X<Screen(M.Towns()[0].At).X);
			Command(EKeys::RightMouseButton,Target);
		}
		if (M.Time()>7 && M.Time()<10 && Allies.IsEmpty() && M.Leader().At.Equals(M.Leader().Goal,1.))
		{
			ensureMsgf(M.Adjacent(0,6) && FGlobe::Distance(M.Leader().At,West.At)<10.,TEXT("Scouting at %s expected %s"),*M.Leader().At.ToString(),*West.At.ToString());
			if (Subject==ESubject::EnemyCity) Command(EKeys::LeftMouseButton,FVector2D(1378,733));
			else if (Draft.Source<0) Command(EKeys::LeftMouseButton,Screen(West.At)+FVector2D(46,-10));
			else
			{
				Command(EKeys::LeftMouseButton,FVector2D(1414,743));
				ensure(Board->Session.Dispatch(6,2));
			}
		}
		if (Allies.Num()==2 && !Allies[0]->Halted && Allies[0]->Progress>.6)
		{
			const auto& G = *Allies[0];
			ensure(G.To==6 && M.Location(G).X>8000 && Screen(M.Location(G)).X<Screen(M.Towns()[0].At).X);
			const auto P = Screen(M.Location(G));
			Command(EKeys::LeftMouseButton,P);
			ensure(SelectedColumn()==Allies[1]);
			Command(EKeys::LeftMouseButton,P);
			ensure(SelectedColumn()==&G);
			Command(EKeys::E);
			ensure(G.Halted && !Allies[1]->Halted);
			UE_LOG(LogTemp,Display,TEXT("Globe crossing verified at %.1f"),M.Location(G).X);
		}
	}
	// Optional development smoke run through the same hit regions as player input.
	if (FParse::Param(FCommandLine::Get(),TEXT("EWFrontierOrders")))
	{
		auto& M = Board->Session.View();
		if (M.Phase()==EPhase::Ready && GetWorld()->GetTimeSeconds()>1)
		{
			if (Subject!=ESubject::Hero && !bPanel && GetWorld()->GetTimeSeconds()<1.25f)
			{
				Command(EKeys::LeftMouseButton,Screen(M.Leader().At));
				ensure(Subject==ESubject::Hero && M.Phase()==EPhase::Ready);
				return;
			}
			if (Subject==ESubject::Hero && bPanel)
			{
				if (GetWorld()->GetTimeSeconds()<1.25f) return;
				if (FParse::Param(FCommandLine::Get(),TEXT("EWFrontierPreview")))
					FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("HeroPanel.png"),false,false);
				Command(EKeys::LeftMouseButton,FVector2D(80,823));
				ensure(Subject==ESubject::Hero);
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
			Command(EKeys::RightMouseButton,FVector2D(450,754));
			ensure(M.Phase()==EPhase::Ready);
			if (!bManage)
			{
				Command(EKeys::LeftMouseButton,FVector2D(816,673));
				ensure(bManage);
				return;
			}
			Command(EKeys::LeftMouseButton,FVector2D(1046,737));
			Command(EKeys::LeftMouseButton,FVector2D(450,754));
			ensure(CityOpen() && bManage && Draft.Source==0 && Draft.Destination==1 && M.Marches().IsEmpty());
			Command(EKeys::RightMouseButton,Screen(M.Towns()[1].At)-FVector2D(155,0));
		}
		if (M.Time()>4.f && M.Time()<5.2f && M.Map().Known(M.Towns()[1].At) && (!bPanel || bManage))
		{
			if (!bPanel) Command(EKeys::LeftMouseButton,Screen(M.Towns()[0].At));
			else
			{
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("MusterManage.png"),false,false);
				Command(EKeys::LeftMouseButton,FVector2D(666,673));
			}
			ensure(!bManage && Subject==ESubject::City);
			return;
		}
		static bool bStaged = false;
		if (M.Time()>5.2f && M.Marches().IsEmpty() && !M.Towns()[1].Friendly)
		{
			ensure(M.Map().Known(M.Towns()[1].At));
			if (Subject==ESubject::EnemyCity)
			{
				if (FParse::Param(FCommandLine::Get(),TEXT("EWFrontierPreview")))
					FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("EnemyCity.png"),false,false);
				Command(EKeys::LeftMouseButton,FVector2D(1378,733));
				ensure(Draft.Source==0 && Draft.Destination==1 && M.Marches().IsEmpty());
				bStaged = true;
				UE_LOG(LogTemp,Display,TEXT("Enemy inspection and explicit staging verified"));
			}
			else if (!bStaged)
			{
				if (FParse::Param(FCommandLine::Get(),TEXT("EWFrontierPreview")))
					FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("WaveOrders.png"),false,false);
				ensure(Draft.Source==0 && !M.Towns()[0].Repeat.IsSet());
				const int GoldBefore = M.Stock();
				Command(EKeys::LeftMouseButton,Screen(M.Towns()[1].At));
				ensure(Subject==ESubject::EnemyCity && SubjectId==1 && Draft.Source<0 && M.Chosen()==0);
				Command(EKeys::Q);
				Command(EKeys::B);
				ensure(M.Stock()==GoldBefore && M.Marches().IsEmpty());
			}
			else
			{
				if (FParse::Param(FCommandLine::Get(),TEXT("EWFrontierPreview")))
					FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("ScoutDraft.png"),false,false);
				const int Count = 8;
				const int Available = M.Towns()[0].Guard;
				const int Adjustments = Draft.Count-Count;
				for (int I=0; I<Adjustments; ++I) Command(EKeys::LeftMouseButton,FVector2D(1010,782));
				ensure(Draft.Count==Count && Available>Count);
				Command(EKeys::LeftMouseButton,FVector2D(1414,743));
				ensure(M.Towns()[0].Guard==Available-Count && !M.Towns()[0].Repeat.IsSet());
				ensure(M.Marches().Num()==1 && M.Marches()[0].Troops==Count);
				Command(EKeys::RightMouseButton,Screen(M.Camps()[0].At));
			}
		}
		const auto* March = M.Marches().FindByPredicate([](const FColumn& G){return G.Friendly;});
		if (March && M.Time()>7.4f && M.Time()<8.9f && !March->Halted)
		{
			if (Subject!=ESubject::Column)
			{
				Command(EKeys::LeftMouseButton,Screen(M.Location(*March)));
				ensure(SelectedColumn()==March && !March->Halted);
				return;
			}
			Command(EKeys::LeftMouseButton,FVector2D(1400,732));
			ensure(March->Halted);
		}
		if (March && M.Time()>=8.9f && March->Halted)
		{
			if (FParse::Param(FCommandLine::Get(),TEXT("EWFrontierPreview")))
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("ScoutHalted.png"),false,false);
			Command(EKeys::E);
			ensure(!March->Halted);
		}
		if (M.Towns()[1].Besieged && M.Towns()[1].Health<M.Towns()[1].MaxHealth() && FParse::Param(FCommandLine::Get(),TEXT("EWFrontierPreview")))
		{
			static bool bSiege = false;
			if (!bSiege)
			{
				bSiege = true;
				ensure(SelectedColumn() && SelectedColumn()->Attacking());
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("SiegePanel.png"),false,false);
			}
		}
		if (M.Time()>10 && M.Chosen()==0 && M.Towns()[1].Friendly)
		{
			Command(EKeys::LeftMouseButton,Screen(M.Towns()[1].At)+FVector2D(0,38));
			ensure(bPanel && Subject==ESubject::City && M.Chosen()==1);
			ensure(M.Towns()[0].Population==2 && M.BuiltRoads().Num()==1);
			ensure(M.Marches().IsEmpty());
			ensure(M.Leader().Gear==1 && !M.Map().Known(M.Towns()[3].At));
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
