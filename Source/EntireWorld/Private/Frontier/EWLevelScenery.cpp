#include "EW/Frontier/EWFrontierBoard.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace EW::Frontier;

namespace
{
// Draw into the shared terrain atlas when the layout or road network changes. Only visit the narrow
// strip around each segment. The closest segment wins at bends and junctions.
void PaintRoads(FColor* Pixels,int W,int H,TConstArrayView<FRealmRoad> Roads,int Seed,const FRealmTerrain& Terrain)
{
	if (Roads.IsEmpty()) return;
	const double SX=W/double(Terrain.Period()), SY=H/Terrain.ExtentY();
	TArray<float> Distance;
	Distance.Init(12.f,W*H);
	TArray<uint8> Planks;
	Planks.SetNumUninitialized(W*H);
	TArray<int> Touched;
	auto PixelAt=[&](FVector2D P){return FVector2D(P.X*SX+W*.5-.5,P.Y*SY+H*.5-.5);};
	for (const auto& Road:Roads)
	{
		double Along=0;
		for (int I=1;I<Road.Points.Num();++I)
		{
			const auto Start=Road.Points[I-1];
			const auto A=PixelAt(Start), B=PixelAt(FRealmGlobe::Near(Road.Points[I],Start.X));
			const auto D=B-A;
			const double LengthSquared=FMath::Max(D.SizeSquared(),.00001);
			const double Length=FMath::Sqrt(LengthSquared);
			const int X0=FMath::FloorToInt(FMath::Min(A.X,B.X))-11, X1=FMath::CeilToInt(FMath::Max(A.X,B.X))+11;
			const int Y0=FMath::Max(0,FMath::FloorToInt(FMath::Min(A.Y,B.Y))-11);
			const int Y1=FMath::Min(H-1,FMath::CeilToInt(FMath::Max(A.Y,B.Y))+11);
			for (int Y=Y0; Y<=Y1; ++Y) for (int X=X0; X<=X1; ++X)
			{
				const FVector2D V=FVector2D(X,Y)-A;
				const double T=FMath::Clamp(FVector2D::DotProduct(V,D)/LengthSquared,0.,1.);
				const float R=float((V-D*T).Size())*(Road.B<0 ? 1.55f : 1.f);
				const int Id=Y*W+(X+W)%W;
				if (R>=Distance[Id]) continue;
				if (Distance[Id]==12.f) Touched.Add(Id);
				Distance[Id]=R;
				Planks[Id]=uint8(FMath::FloorToInt(Along+Length*T)%8);
			}
			Along+=Length;
		}
	}
	FRandomStream Grain(Seed^0x7f324);
	for (int Id:Touched)
	{
		const FVector2D P(Id%W,Id/W);
		const float Scatter=Grain.FRand()-.5f;
		const float Wear=FMath::PerlinNoise2D(P*.08);
		const float Radius=Distance[Id]+Wear*.9f+Scatter*.95f;
		const float Edge=1.f-FMath::SmoothStep(4.6f,8.6f,Radius);
		const float Rut=1.f-FMath::SmoothStep(.16f,1.18f,FMath::Abs(Radius-2.45f));
		const float Verge=1.f-FMath::SmoothStep(7.f,11.f,Radius);
		const float Fleck=Scatter*29.f+Wear*18.f+(Scatter>.41f ? 19.f : 0.f)-Rut*33.f;
		auto& C=Pixels[Id];
		const auto Soil=FVector3f(177+Fleck,125+Fleck,68+Fleck);
		auto Color=FMath::Lerp(FVector3f(C.R,C.G,C.B),FVector3f(103,93,47),Verge*.58f);
		Color=FMath::Lerp(Color,Soil,Edge);
		const FVector2D At(((P.X+.5)/W-.5)*Terrain.Period(),((P.Y+.5)/H-.5)*Terrain.ExtentY());
		if (!Terrain.Dry(At,90) && Distance[Id]<8.6f)
		{
			const float Lateral=Distance[Id];
			const bool Rail=Lateral>6.3f, Beam=Planks[Id]%4==0;
			const float Stain=Fleck*.48f+(Rail ? -42.f : Beam ? -34.f : 11.f);
			const auto Wood=FVector3f(146+Stain,95+Stain*.78f,53+Stain*.53f);
			Color=FMath::Lerp(Color,Wood,FMath::Clamp(8.6f-Lateral,0.f,1.f));
			if (Rail && Planks[Id]%8<2) Color=FVector3f(205,159,91);
		}
		C=FColor(uint8(Color.X),uint8(Color.Y),uint8(Color.Z));
	}
}

// Furrows appear around an active wheat field, under the road and its marker.
void PaintWheat(FColor* Pixels,int W,int H,FVector2D At,const FRealmTerrain& Terrain)
{
	const int CX=FMath::FloorToInt((At.X/Terrain.Period()+.5)*W);
	const int CY=FMath::FloorToInt((At.Y/Terrain.ExtentY()+.5)*H);
	FRandomStream Grain(CX+CY*W);
	for (int Y=-24;Y<=24;++Y) for (int X=-28;X<=28;++X)
	{
		if (CY+Y<0 || CY+Y>=H) continue;
		const int U=FMath::RoundToInt(X*.94+Y*.34),V=FMath::RoundToInt(Y*.94-X*.34);
		const int A=FMath::Abs(U),B=FMath::Abs(V);
		const int Width=V<0 ? 20 : 24;
		const int Height=U<0 ? 16 : 13;
		if (A>Width || B>Height || A<2 || B<2) continue;
		const auto Ground=Terrain.Ground({((CX+X+.5)/W-.5)*Terrain.Period(),((CY+Y+.5)/H-.5)*Terrain.ExtentY()});
		if (Ground!=ERealmGround::Plain && Ground!=ERealmGround::Forest && Ground!=ERealmGround::Ridge) continue;
		const bool Edge=A==Width || B==Height || A==2 || B==2;
		const int Bright=Grain.RandRange(0,20)+(((U*V>0 ? A : B)%3) ? 31 : 0);
		Pixels[(CY+Y)*W+(CX+X+W)%W]=Edge ? FColor(126,97,54) :
			FColor(182+Bright,(V<0 ? 124 : 142)+Bright,42+Bright/2);
	}
}

bool OnRoad(FVector2D Point,TConstArrayView<FRealmRoad> Roads)
{
	for (const auto& Road:Roads)
		for (const auto P:Road.Points)
			if (FMath::Abs(P.Y-Point.Y)<320 && (FRealmGlobe::Near(P,Point.X)-Point).SizeSquared()<320.*320.) return true;
	return false;
}

UTexture2D* PaintGround(const FMatch& Game, const FRealmTerrain& Terrain,TConstArrayView<FRealmRoad> Roads,
	TConstArrayView<FCity> Towns,TConstArrayView<FRealmSite> Sites)
{
	const int W=2048*Terrain.MapScale(), H=1152*Terrain.MapScale();
	auto* Texture=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8);
	Texture->AddressX=TA_Wrap;
	Texture->AddressY=TA_Clamp;
	Texture->SRGB=true;
	auto& Bulk=Texture->GetPlatformData()->Mips[0].BulkData;
	auto* Pixels=static_cast<FColor*>(Bulk.Lock(LOCK_READ_WRITE));
	// Blend the walkable soil around the tile centres. Cliffs and channels
	// keep an exact, readable boundary at their physical collision edge.
	const int Columns=Terrain.Period()/FRealmTerrain::TileSize, Rows=Columns/2;
	TArray<FVector4f> Soil;
	if (!Terrain.Relief().IsEmpty())
	{
		Soil.SetNumZeroed(Columns*Rows);
		for (int Y=0;Y<Rows;++Y) for (int X=0;X<Columns;++X)
		{
			const auto Tile=Terrain.Tile(FVector2D(X+.5-Columns/2,Y+.5-Rows/2)*FRealmTerrain::TileSize);
			auto& Tint=Soil[Y*Columns+X];
			switch (Tile)
			{
			case ERealmGround::Snow: Tint=FVector4f(179,205,212,1); break;
			case ERealmGround::Ash: Tint=FVector4f(126,93,80,1); break;
			case ERealmGround::Sand: Tint=FVector4f(195,154,89,1); break;
			case ERealmGround::Marsh: Tint=FVector4f(56,100,95,1); break;
			default: break;
			}
		}
	}
	auto MixSoil=[&](double X,double Y)
	{
		const int I=FMath::FloorToInt(X),J=FMath::FloorToInt(Y);
		const int X0=(I+Columns)%Columns, X1=(X0+1)%Columns;
		const int A=FMath::Clamp(J,0,Rows-1)*Columns,B=FMath::Clamp(J+1,0,Rows-1)*Columns;
		const float U=FMath::SmoothStep(.03f,.97f,float(X-I)),V=FMath::SmoothStep(.03f,.97f,float(Y-J));
		return FMath::BiLerp(Soil[A+X0],Soil[A+X1],Soil[B+X0],Soil[B+X1],U,V);
	};
	FRandomStream Grain(Game.SeedValue() ^ 0x69356);
	const double Phase=Grain.FRandRange(0.f,127.f);
	TArray<FVector> Ring;
	for (int X=0; X<W; ++X)
	{
		const double A=(X+.5)*(2.*UE_DOUBLE_PI)/W;
		Ring.Emplace(5*Terrain.MapScale()*FMath::Cos(A),5*Terrain.MapScale()*FMath::Sin(A),0.);
	}
	for (int Y=0; Y<H; ++Y)
	{
		const double South=((Y+.5)/H-.5)*Terrain.ExtentY();
		for (int X=0; X<W; ++X)
		{
			const double East=((X+.5)/W-.5)*Terrain.Period();
			auto P=Ring[X];
			P.Z=South/1250.+Phase;
			const float Broad=FMath::PerlinNoise3D(P);
			const float Fine=FMath::PerlinNoise3D(P*5.7);
			const float Noise=Grain.FRand()-.5f;
			const float Grass=FMath::Clamp(.56f+Broad*.43f+Fine*.20f+Noise*.18f,0.f,1.f);
			const float Cold=FMath::Clamp(float((FMath::Abs(South)/Terrain.MapScale()-5300)/4500+Broad*.4),0.f,1.f);
			auto Color=FMath::Lerp(FVector3f(55,101,69),FVector3f(172,178,80),Grass);
			Color=FMath::Lerp(Color,FVector3f(53,84,79),Cold);
			const auto Surface=Terrain.Surface({East,South});
			const float Patch=Surface.Cover+Fine*.15f+Noise*.065f;
			const float Canopy=FMath::SmoothStep(.15f,.74f,Patch);
			const float Shale=FMath::SmoothStep(.14f,.75f,-Patch);
			const float Leaves=Fine*38+Noise*29+Broad*17;
			Color=FMath::Lerp(Color,FVector3f(43.f+Leaves*.55f,87.f+Leaves,52.f+Leaves*.55f),Canopy);
			const float Rock=Leaves*.68f+FMath::Abs(Fine)*32.f;
			Color=FMath::Lerp(Color,FVector3f(125.f+Rock,108.f+Rock,90.f+Rock),Shale);
			// The same canopy and rock silhouettes carry the movement rules.
			// Snow, soot and cool shadows distinguish the two deeper regions.
			if (Surface.Tone>0)
			{
				const auto Frost=FVector3f(197+Rock,207+Rock,209+Rock);
				Color=FMath::Lerp(Color,Frost,Surface.Tone*(.14f+.63f*Shale));
			}
			else if (Surface.Tone<0)
			{
				const auto Pines=FVector3f(29+Leaves*.4f,61+Leaves*.6f,69+Leaves*.7f);
				const auto Basalt=FVector3f(80+Rock+28*FMath::Abs(Broad),63+Rock,70+Rock);
				const auto Shade=FMath::Lerp(FMath::Lerp(Color*.81f,Pines,Canopy),Basalt,Shale);
				Color=FMath::Lerp(Color,Shade,-Surface.Tone);
			}
			const float Depth=Surface.Water-Fine*36.f-Noise*14.f;
			if (Depth>-164)
			{
				const auto WetGrass=FMath::Lerp(Color,FVector3f(59,113,76),FMath::SmoothStep(-164.f,-68.f,Depth)*.65f);
				const auto Sand=FMath::Lerp(WetGrass,FVector3f(187+Leaves,158+Leaves,99+Leaves),FMath::SmoothStep(-80.f,-24.f,Depth));
				const float Foam=FMath::Clamp(1.f-FMath::Abs(Depth-18)/26,0.f,1.f);
				const auto Pool=FMath::Lerp(FVector3f(80,167,155),FVector3f(19,69,98),FMath::SmoothStep(0.f,240.f,Depth));
				Color=FMath::Lerp(Sand,Pool+FVector3f(32,30,24)*Foam+FVector3f(5,12,16)*(Fine+Noise),FMath::SmoothStep(-18.f,12.f,Depth));
			}
			const auto Tile=Terrain.Tile({East,South});
			const float GrainLight=Fine*20.f+Noise*19.f+Broad*16.f;
			// Keep walkable shallows light. Solid tiles have dark faces
			// with a lit north edge even when the overlay is hidden.
			const float Land=(1.f-FMath::Max(Canopy,Shale))*(1.f-FMath::SmoothStep(-125.f,0.f,Depth));
			const FVector3f GrainColor(GrainLight,GrainLight,GrainLight);
			if (!Soil.IsEmpty() && Land>.02f && FRealmTerrain::Passable(Tile))
			{
				const float Detail=Fine*.29f+Noise*.15f;
				const auto Pigment=MixSoil(East/FRealmTerrain::TileSize+Columns/2-.5+Detail,
					South/FRealmTerrain::TileSize+Rows/2-.5+Broad*.26f-Detail);
				const float Strength=Land*.93f;
				Color=Color*(1.f-Pigment.W*Strength)+
					(FVector3f(Pigment.X,Pigment.Y,Pigment.Z)+GrainColor*Pigment.W)*Strength;
			}
			const auto Under=Color;
			switch (Tile)
			{
			case ERealmGround::DeepWater: Color=FVector3f(13,52,89)+GrainColor*.45f; break;
			case ERealmGround::Lava:
			{
				const float Glow=1.f-FMath::SmoothStep(.008f,.073f,FMath::Abs(Fine+Broad*.45f+Noise*.13f));
				Color=FMath::Lerp(FVector3f(64,41,44)+GrainColor*.74f,FVector3f(239,82,20),Glow);
				break;
			}
			case ERealmGround::Thorns: Color=FVector3f(37,45,57)+GrainColor*.52f; break;
			case ERealmGround::Cliff:
			{
				const float Face=FMath::Abs(Fine+Broad*.37f);
				Color=FVector3f(68,65,72)+FVector3f(69,65,59)*Face+GrainColor*.55f;
				if (Surface.Tone>.4f) Color+=FVector3f(35,48,60);
				break;
			}
			default: break;
			}
			if (!FRealmTerrain::Passable(Tile))
			{
				const float Weather=52.f+Fine*21.f+Noise*12.f;
				if (FRealmTerrain::Passable(Terrain.Tile({East-Weather,South})) ||
					FRealmTerrain::Passable(Terrain.Tile({East+Weather,South}))) Color=FMath::Lerp(Color,Under,.26f);
				if (FRealmTerrain::Passable(Terrain.Tile({East,South-Weather}))) Color+=FVector3f(33,36,37);
				if (FRealmTerrain::Passable(Terrain.Tile({East,South+42}))) Color*=.58f;
			}
			auto Channel=[](float V){return uint8(FMath::Clamp(V,0.f,255.f));};
			Pixels[Y*W+X]=FColor(Channel(Color.X),Channel(Color.Y),Channel(Color.Z));
		}
	}
	PaintRoads(Pixels,W,H,Roads,Game.SeedValue(),Terrain);
	auto Clear=[&](FVector2D P,int R)
	{
		const int CX=FMath::FloorToInt((P.X/Terrain.Period()+.5)*W);
		const int CY=FMath::FloorToInt((P.Y/Terrain.ExtentY()+.5)*H);
		for (int Y=-R; Y<=R; ++Y) for (int X=-R; X<=R; ++X)
		{
			if (CY+Y<0 || CY+Y>=H) continue;
			auto& Pixel=Pixels[(CY+Y)*W+(CX+X+W)%W];
			const float A=FMath::Clamp((R-FMath::Sqrt(float(X*X+Y*Y)))*.20f,0.f,1.f);
			const int GrainValue=Grain.RandRange(0,17);
			Pixel=FColor(uint8(FMath::Lerp(float(Pixel.R),188.f+GrainValue,A)),
				uint8(FMath::Lerp(float(Pixel.G),146.f+GrainValue,A)),uint8(FMath::Lerp(float(Pixel.B),79.f+GrainValue,A)));
		}
	};
	const int SiteCount=Sites.IsEmpty() ? Game.Camps().Num() : FRealm::Landmarks;
	for (const auto& City:Towns) Clear(City.At,28);
	for (int I=0;I<SiteCount;++I) Clear(Sites.IsEmpty() ? Game.Camps()[I].At : Sites[I].At,12);
	Bulk.Unlock();
	Texture->UpdateResource();
	return Texture;
}
}

void AEWFrontierBoard::ApplyLayout()
{
	const auto& Game=Session.View();
	if (!Game.Generated()) return;
	TConstArrayView<FRealmRoad> Roads;
	TConstArrayView<FRealmSite> Estates;
	if (Realm) { Roads=Realm->Roads; Estates=Realm->Sites; }
	TOptional<FRealmTerrain> Wilderness;
	if (!Realm)
	{
		TArray<FVector2D> Land;
		for (const auto& Camp:Game.Camps()) Land.Add(Camp.At);
		Wilderness.Emplace(FRealmTerrain::Build(Game.SeedValue(),Game.Towns(),Land,Roads));
	}
	const auto& Terrain=Realm ? Realm->Terrain : Wilderness.GetValue();
	const TConstArrayView<FCity> Towns=Realm ? TConstArrayView<FCity>(Realm->Cities) : TConstArrayView<FCity>(Game.Towns());
	auto Distance=[&](FVector2D A,FVector2D B){return Realm ? FRealmGlobe::Distance(A,B) : FGlobe::Distance(A,B);};
	// Settlement only appends roads. Keep the base landscape and update the
	// shared map/minimap texture with the new strips. A restart rebuilds it.
	if (Atlas && PaintedRoads>0 && Roads.Num()>PaintedRoads && Roads[PaintedRoads].B<0)
	{
		auto& Bulk=Atlas->GetPlatformData()->Mips[0].BulkData;
		auto* Pixels=static_cast<FColor*>(Bulk.Lock(LOCK_READ_WRITE));
		const auto Added=Roads.Slice(PaintedRoads,Roads.Num()-PaintedRoads);
		for (const auto& Road:Added)
		{
			const auto& Site=Estates[-1-Road.B];
			if (Site.Kind==EEstate::Wheat) PaintWheat(Pixels,Atlas->GetSizeX(),Atlas->GetSizeY(),Site.At,Terrain);
		}
		PaintRoads(Pixels,Atlas->GetSizeX(),Atlas->GetSizeY(),Added,Game.SeedValue(),Terrain);
		Bulk.Unlock();
		Atlas->UpdateResource();
	}
	else
	{
		Atlas=PaintGround(Game,Terrain,Roads,Towns,Estates);
		auto* Material=UMaterialInstanceDynamic::Create(AtlasMaterial,this);
		Material->SetTextureParameterValue(TEXT("Atlas"),Atlas);
		for (UStaticMeshComponent* Tile : TerrainTiles) Tile->SetMaterial(0,Material);
	}
	PaintedRoads=Roads.Num();
	int Cities=0, Stones=0;
	for (const auto& Prop : Scenery)
	{
		auto* Original=Prop.Original.Get();
		auto* Twin=Prop.Twin.Get();
		if (!Original || !Twin) continue;
		const FVector2D Rest(Prop.Location.Y,-Prop.Location.X);
		FVector2D Point=Rest;
		bool Visible=true;
		if (Prop.City!=INDEX_NONE)
		{
			Point=Towns[Prop.City].At;
			if (Realm && (!Realm->Cities.IsValidIndex(Prop.City) || EW::Frontier::Atlas::HasArt(Realm->Cities[Prop.City].Family))) Visible=false;
			++Cities;
		}
		else if (Prop.Camp!=INDEX_NONE)
		{
			if (Realm && Prop.Camp>=FRealm::Landmarks) Visible=false;
			const auto P=Realm && Visible ? Estates[Prop.Camp].At : Game.Camps()[Prop.Camp].At;
			const auto Position=P+(Rest-Sites[Prop.Camp]);
			Point=Realm ? FRealmGlobe::Canonical(Position) : FGlobe::Canonical(Position);
			++Stones;
		}
		else
		{
			const bool Rock=Original->GetStaticMesh()->GetName().Contains(TEXT("Rock"));
			const auto Key=FIntPoint(FMath::RoundToInt(Rest.X*8.),FMath::RoundToInt(Rest.Y*8.));
			FRandomStream R(Game.SeedValue()^GetTypeHash(Key));
			const float Tiny=Original->GetStaticMesh()->GetName().Contains(TEXT("Bush")) ? .24f : .08f;
			float Best=-1.f;
			for (int I=0;I<12;++I)
			{
				const double X=R.FRandRange(-WorldWidth()*.5f,WorldWidth()*.5f);
				const FVector2D P(X,R.FRandRange(-8700.f*WorldScale(),8700.f*WorldScale()));
				const auto Cover=Terrain.Surface(P);
				const float Score=(Rock ? -Cover.Cover : Cover.Cover)+R.FRand()*Tiny;
				if (Score>Best && Cover.Water<-190.f) { Point=P; Best=Score; }
				if (Best>.66f) break;
			}
			Visible=Best>0.f && Terrain.Dry(Point,190) &&
				!Towns.ContainsByPredicate([&](const FCity& C){return Distance(Point,C.At)<700;}) &&
				(Realm || !Game.Camps().ContainsByPredicate([&](const FSite& S){return FGlobe::Distance(Point,S.At)<460;})) &&
				Distance(Point,Game.Leader().At)>380 && !OnRoad(Point,Roads) &&
				!Estates.ContainsByPredicate([&](const FRealmSite& S){return Distance(Point,S.At)<(S.Kind==EEstate::Wheat ? 565 : S.Estate() ? 310 : 460);});
		}
		Original->SetVisibility(Visible);
		Twin->SetVisibility(Visible);
		if (Prop.City==0) continue;
		Original->SetWorldLocation(Ground(Point,Prop.Location.Z));
		Point.X+=Point.X<0 ? WorldWidth() : -WorldWidth();
		Twin->SetWorldLocation(Ground(Point,Prop.Location.Z));
	}
	ensure(Cities==Game.Towns().Num() && Stones==Game.Camps().Num()*5 && TerrainTiles.Num()==3);
	UE_LOG(LogTemp,Display,TEXT("Frontier seed %d, %d cities and %d sites, first approach %s"),
		Game.SeedValue(),Towns.Num(),Estates.IsEmpty() ? Game.Camps().Num() : Estates.Num(),*Towns[1].At.ToString());
}
