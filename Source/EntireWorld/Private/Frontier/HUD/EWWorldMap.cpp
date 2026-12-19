#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"

using namespace EW::Frontier;
using EW::Frontier::HUD::FWaveForecast;
using EW::Frontier::HUD::FWorldMap;

void AEWFrontierHUD::DrawRoute(FVector2D From,FVector2D To,bool Marching)
{
	using namespace EW::Frontier::HUD;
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

void AEWFrontierHUD::DrawFog(const FExploration& Territory)
{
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
			Clouds.Emplace(10+Light*47,17+Light*69,36+Light*78,255);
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
	using namespace EW::Frontier::HUD;
	const auto Tint=Hover ? Paper : Gold;
	for (int Outline : {1,0})
	for (int I=-4; I<36; ++I)
	{
		const auto A=Center+FVector2D(HalfW*1.18,HalfH)*FVector2D(1,0).GetRotated(I*360./64);
		const auto B=Center+FVector2D(HalfW*1.18,HalfH)*FVector2D(1,0).GetRotated((I+1)*360./64);
		Line(A.X,A.Y,B.X,B.Y,Outline ? Dark : Tint,Outline ? 4 : 2);
	}
	Gem(Center.X,Center.Y+HalfH,5,Tint);
}

// EW: DP-HUD-WORLD
void AEWFrontierHUD::Map(const FWorldMap& M,const FWaveForecast& Wave)
{
	using namespace EW::Frontier::HUD;
	const auto& Hero=M.Hero;
	const int Sel=M.Selected;
	for (const auto& Link : M.Links)
		if (Link.Contested && !Link.Built) DrawRoute(Link.From,Link.To,false);
	if (M.SelectedRoute.IsSet()) DrawRoute(M.SelectedRoute->From,M.SelectedRoute->To,true);
	for (const auto& C : M.Towns)
	{
		const int I=C.Id;
		const auto P = Screen(C.At);
		const bool RouteTarget = !bRoadManagement && Draft.Destination==I;
		// The top of the fifth-stage keep extends above the original city marker.
		FVector2D Roof;
		float RoofY=P.Y-79;
		if (I==0 && PlayerOwner->ProjectWorldLocationToScreen(
			AEWFrontierBoard::Ground(Board->Display(C.At),Board->CapitalHeight()),Roof,true))
		{
			RoofY=FMath::Min(RoofY,float((Roof.Y-Top)/Scale)-18);
		}
		const bool Hover = Hit(P.X-75,RoofY,150,P.Y+64-RoofY,C.Friendly ? EOrder::Pick : EOrder::InspectEnemy,I,{});
		const bool Selected = bPanel && ((Subject==ESubject::City && I==Sel) ||
			(Subject==ESubject::EnemyCity && I==SubjectId));
		if (Hover && !C.Recruit.IsEmpty())
			Hint=(C.Friendly ? TEXT("생산  ·  ") : TEXT("점령 후 생산  ·  "))+C.Recruit;
		if (Selected || Hover || RouteTarget)
			SelectionFrame(P+FVector2D(0,19),I==0 ? 76 : 73,I==0 ? 48 : 39,Hover);
		if (C.Besieged)
		{
			Rect(P.X-55,P.Y+31,110,7,Dark);
			Rect(P.X-54,P.Y+32,108.f*C.Health/C.Maximum,5,C.Friendly ? Ally : Enemy);
		}
		if (Wave.Target==I && Wave.Remaining<=10)
		{
			Box(P.X-98,RoofY-32,196,29,Ink(0x511d23),Enemy);
			Label(P.X,RoofY-18,TEXT("적군 ")+Num(Wave.Troops)+TEXT("명 침공 예정"),16,Paper,1);
		}

	}
	for (const auto& Camp : M.Camps)
	{
		const auto& S = *Camp.Site;
		auto P = Screen(S.At);
		const bool Hover = Hit(P.X-55,P.Y-33,110,67,EOrder::Travel,Camp.Id,{});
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
	if (M.Deputy)
	{
		const auto P=Screen(M.Deputy->At);
		Hit(P.X-34,P.Y-78,68,100,EOrder::Lead,M.Deputy->Id,M.Deputy->Name());
		Portrait(M.Deputy->Id,P.X,P.Y-57,19,Muted);
	}
	if (!Hero.At.Equals(Hero.Goal,1))
	{
		const auto Dest = Screen(Hero.Goal);
		Gem(Dest.X,Dest.Y,13,Ally);
	}
	const auto H = Screen(Hero.At);
	const bool OverHero = Hit(H.X-32,H.Y-78,64,94,EOrder::InspectHero,-1,{});
	if (OverHero || Subject==ESubject::Hero) SelectionFrame(H+FVector2D(0,1),23,12,OverHero);
	const bool Fighting = Hero.Fighting >= 0 || Hero.Duel>=0;
	const FString Tag = Fighting ? TEXT("교전 중") : Hero.Recovery > 0 ? TEXT("회복 중") : M.Deputy ? Hero.Name() : TEXT("Lv. ")+Num(Hero.Level());
	Portrait(Hero.Id,H.X,H.Y-54,21,Gold);
	if (OverHero || Hero.Busy()) Hint=Tag;
	if (Fighting) Rect(H.X-31,H.Y-43,62*(Hero.Duel>=0 ? Hero.Swing/StrikePeriod : Hero.BattleTime/2.5f),3,Enemy);
	for (const auto& March : M.Marches)
	{
		const auto& G = *March.Group;
		const auto P = Screen(March.At);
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
	for (const auto& HitEvent : M.Impacts)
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
