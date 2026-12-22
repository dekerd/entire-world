#include "EW/Frontier/EWFrontierBoard.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace EW::Frontier;

namespace
{
struct FRiver
{
	double Longitude, Phase;

	double East(double Y) const
	{
		return Longitude+490*FMath::Sin(Y/850.+Phase)+170*FMath::Sin(Y/313.);
	}
};

FRiver FindRiver(const FMatch& Game,TConstArrayView<FRealmRoad> Roads,TConstArrayView<FRealmSite> Estates)
{
	TArray<double> X;
	for (const auto& C : Game.Towns()) X.Add(C.At.X);
	for (const auto& S : Game.Camps()) X.Add(S.At.X);
	for (const auto& S:Estates) X.Add(S.At.X);
	for (const auto& Road:Roads) if (Road.B>=0) for (const auto P:Road.Points) X.Add(P.X);
	X.Sort();
	X.Add(X[0]+FGlobe::Circumference);
	double Width=0, East=0;
	for (int I=1; I<X.Num(); ++I)
		if (X[I]-X[I-1]>Width)
		{
			Width=X[I]-X[I-1];
			East=(X[I]+X[I-1])*.5;
		}
	return {FGlobe::Longitude(East), (Game.SeedValue() & 255)*.02454};
}

// Draw into the shared terrain atlas when the layout or road network changes. Only visit the narrow
// strip around each segment. The closest segment wins at bends and junctions.
void PaintRoads(FColor* Pixels,int W,int H,TConstArrayView<FRealmRoad> Roads,int Seed)
{
	if (Roads.IsEmpty()) return;
	const double SX=W/double(FGlobe::Circumference), SY=H/FGlobe::TerrainHeight;
	TArray<float> Distance;
	Distance.Init(12.f,W*H);
	TArray<int> Touched;
	auto PixelAt=[&](FVector2D P){return FVector2D(P.X*SX+W*.5-.5,P.Y*SY+H*.5-.5);};
	for (const auto& Road:Roads)
	{
		for (int I=1;I<Road.Points.Num();++I)
		{
			const auto Start=Road.Points[I-1];
			const auto A=PixelAt(Start), B=PixelAt(FGlobe::Near(Road.Points[I],Start.X));
			const auto D=B-A;
			const double LengthSquared=FMath::Max(D.SizeSquared(),.00001);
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
			}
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
		C=FColor(uint8(Color.X),uint8(Color.Y),uint8(Color.Z));
	}
}

// Furrows appear around an active wheat field, under the road and its marker.
void PaintWheat(FColor* Pixels,int W,int H,FVector2D At)
{
	const int CX=FMath::FloorToInt((At.X/FGlobe::Circumference+.5)*W);
	const int CY=FMath::FloorToInt((At.Y/FGlobe::TerrainHeight+.5)*H);
	FRandomStream Grain(CX+CY*W);
	for (int Y=-24;Y<=24;++Y) for (int X=-28;X<=28;++X)
	{
		if (CY+Y<0 || CY+Y>=H) continue;
		const int U=FMath::RoundToInt(X*.94+Y*.34),V=FMath::RoundToInt(Y*.94-X*.34);
		const int A=FMath::Abs(U),B=FMath::Abs(V);
		const int Width=V<0 ? 20 : 24;
		const int Height=U<0 ? 16 : 13;
		if (A>Width || B>Height || A<2 || B<2) continue;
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
			if (FMath::Abs(P.Y-Point.Y)<320 && (FGlobe::Near(P,Point.X)-Point).SizeSquared()<320.*320.) return true;
	return false;
}

UTexture2D* PaintGround(const FMatch& Game, FRiver River,TConstArrayView<FRealmRoad> Roads)
{
	constexpr int W=2048, H=1152;
	auto* Texture=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8);
	Texture->AddressX=TA_Wrap;
	Texture->AddressY=TA_Clamp;
	Texture->SRGB=true;
	auto& Bulk=Texture->GetPlatformData()->Mips[0].BulkData;
	auto* Pixels=static_cast<FColor*>(Bulk.Lock(LOCK_READ_WRITE));
	FRandomStream Grain(Game.SeedValue() ^ 0x69356);
	const double Phase=Grain.FRandRange(0.f,127.f);
	TArray<FVector> Ring;
	for (int X=0; X<W; ++X)
	{
		const double A=(X+.5)*(2.*UE_DOUBLE_PI)/W;
		Ring.Emplace(5*FMath::Cos(A),5*FMath::Sin(A),0.);
	}
	for (int Y=0; Y<H; ++Y)
	{
		const double South=((Y+.5)/H-.5)*FGlobe::TerrainHeight;
		const double Bank=River.East(South);
		for (int X=0; X<W; ++X)
		{
			const double East=((X+.5)/W-.5)*FGlobe::Circumference;
			auto P=Ring[X];
			P.Z=South/1250.+Phase;
			const float Broad=FMath::PerlinNoise3D(P);
			const float Fine=FMath::PerlinNoise3D(P*5.7);
			const float Noise=Grain.FRand()-.5f;
			const float Grass=FMath::Clamp(.56f+Broad*.43f+Fine*.20f+Noise*.18f,0.f,1.f);
			const float Cold=FMath::Clamp(float((FMath::Abs(South)-5300)/4500+Broad*.4),0.f,1.f);
			auto Color=FMath::Lerp(FVector3f(55,101,69),FVector3f(172,178,80),Grass);
			Color=FMath::Lerp(Color,FVector3f(53,84,79),Cold);
			const float Water=FMath::Abs(FGlobe::Longitude(East-Bank))+Fine*50+Noise*16;
			if (Water<220)
			{
				const auto Stream=FMath::Lerp(FVector3f(25,91,111),FVector3f(100,191,168),FMath::Min(Water/150,1.f));
				const auto Shore=FMath::Lerp(Stream,FVector3f(185,158,104),FMath::Clamp((Water-133)/26,0.f,1.f));
				Color=FMath::Lerp(Shore,Color,FMath::Clamp((Water-158)/62,0.f,1.f));
			}
			Pixels[Y*W+X]=FColor(uint8(Color.X),uint8(Color.Y),uint8(Color.Z));
		}
	}
	PaintRoads(Pixels,W,H,Roads,Game.SeedValue());
	auto Clear=[&](FVector2D P,int R)
	{
		const int CX=FMath::FloorToInt((P.X/FGlobe::Circumference+.5)*W);
		const int CY=FMath::FloorToInt((P.Y/FGlobe::TerrainHeight+.5)*H);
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
	const int TownCount=Roads.IsEmpty() ? Game.Towns().Num() : 3;
	const int SiteCount=Roads.IsEmpty() ? Game.Camps().Num() : 4;
	for (int I=0;I<TownCount;++I) Clear(Game.Towns()[I].At,28);
	for (int I=0;I<SiteCount;++I) Clear(Game.Camps()[I].At,12);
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
	const FRiver River=FindRiver(Game,Roads,Estates);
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
			if (Site.Kind==EEstate::Wheat) PaintWheat(Pixels,Atlas->GetSizeX(),Atlas->GetSizeY(),Site.At);
		}
		PaintRoads(Pixels,Atlas->GetSizeX(),Atlas->GetSizeY(),Added,Game.SeedValue());
		Bulk.Unlock();
		Atlas->UpdateResource();
	}
	else
	{
		Atlas=PaintGround(Game,River,Roads);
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
			Point=Game.Towns()[Prop.City].At;
			if (Realm && !Realm->Cities.IsValidIndex(Prop.City)) Visible=false;
			++Cities;
		}
		else if (Prop.Camp!=INDEX_NONE)
		{
			if (Realm && Prop.Camp>=FRealm::Landmarks) Visible=false;
			Point=FGlobe::Canonical(Game.Camps()[Prop.Camp].At+(Rest-Sites[Prop.Camp]));
			++Stones;
		}
		else
		{
			// Stable local clusters are independent of actor iteration order.
			const double U=FMath::FloorToDouble(Rest.X/1300.);
			const double V=FMath::FloorToDouble(Rest.Y/1300.);
			FRandomStream Cluster(Game.SeedValue() ^ (int32(U)*7001) ^ (int32(V)*103723));
			Point.X=FGlobe::Longitude(Rest.X+Cluster.FRandRange(-780.f,780.f));
			Point.Y+=Cluster.FRandRange(-680.f,680.f);
			Visible=FMath::Abs(Point.Y)<FGlobe::Pole && FMath::Abs(FGlobe::Longitude(Point.X-River.East(Point.Y)))>360 &&
				!Game.Towns().ContainsByPredicate([&](const FCity& C){return FGlobe::Distance(Point,C.At)<700;}) &&
				!Game.Camps().ContainsByPredicate([&](const FSite& S){return FGlobe::Distance(Point,S.At)<460;}) &&
				FGlobe::Distance(Point,Game.Leader().At)>380 && !OnRoad(Point,Roads) &&
				!Estates.ContainsByPredicate([&](const FRealmSite& S){return FGlobe::Distance(Point,S.At)<(S.Kind==EEstate::Wheat ? 565 : 310);});
		}
		Original->SetVisibility(Visible);
		Twin->SetVisibility(Visible);
		if (Prop.City==0) continue;
		Original->SetWorldLocation(Ground(Point,Prop.Location.Z));
		Point.X+=Point.X<0 ? FGlobe::Circumference : -FGlobe::Circumference;
		Twin->SetWorldLocation(Ground(Point,Prop.Location.Z));
	}
	ensure(Cities==Game.Towns().Num() && Stones==Game.Camps().Num()*5 && TerrainTiles.Num()==3);
	UE_LOG(LogTemp,Display,TEXT("Frontier seed %d, %d cities and %d sites, first approach %s"),
		Game.SeedValue(),Cities,Game.Camps().Num(),*Game.Towns()[1].At.ToString());
}
