#include "EW/Frontier/EWFrontierBoard.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"

// Separate diorama outside the wrapped exploration map. The projection, terrain
// features and simulation use the same ground coordinates (four cm per unit).
void AEWFrontierBoard::BuildArena()
{
	using namespace EW::Frontier;
	constexpr int N=1024;
	auto* Surface=UTexture2D::CreateTransient(N,N,PF_B8G8R8A8);
	Surface->SRGB=true;
	auto& Bulk=Surface->GetPlatformData()->Mips[0].BulkData;
	auto* P=static_cast<FColor*>(Bulk.Lock(LOCK_READ_WRITE));
	FRandomStream Rand(1933);
	for (int Y=0;Y<N;++Y)
	{
		const float XPos=(Y+.5f-N/2)*2.25f;
		const float Road=70*FMath::Sin(.005f*XPos)-.09f*XPos;
		for (int X=0;X<N;++X)
		{
			const float Depth=(N/2-X-.5f)*2.25f;
			const FVector2D UV(X*.016,Y*.016);
			const float Broad=FMath::PerlinNoise2D(UV*.45);
			const float Fine=FMath::PerlinNoise2D(UV*3.4);
			const float Noise=Rand.FRandRange(-17.f,17.f)+Fine*24;
			const float D=FMath::Abs(Depth-Road+Broad*31);
			const float Trail=FMath::Clamp((130-D+Fine*22)/90,0.f,1.f);
			const float Wear=FMath::Clamp(.48f+Broad*.76f+Fine*.27f+Trail*.55f,0.f,1.f);
			FVector3f Color=FMath::Lerp(FVector3f(64,92,43),FVector3f(143,106,71),Wear);
			Color+=FVector3f(Noise+Broad*20-(FMath::Abs(D-41)<4 ? 13 : 0));
			if (D<41 && Rand.FRand()<.028f) Color+=FVector3f(31);
			P[Y*N+X]=FColor(uint8(Color.X),uint8(Color.Y),uint8(FMath::Max(0.f,Color.Z)));
		}
	}
	Bulk.Unlock();
	Surface->UpdateResource();
	auto* Floor=NewObject<UStaticMeshComponent>(this);
	Floor->SetStaticMesh(TrackMesh);
	auto* Material=UMaterialInstanceDynamic::Create(AtlasMaterial,Floor);
	Material->SetTextureParameterValue(TEXT("Atlas"),Surface);
	Floor->SetMaterial(0,Material);
	Floor->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Floor->SetWorldLocation(FieldPoint({692,0}));
	Floor->SetWorldScale3D(FVector(N*2.25*4/100.));
	Floor->RegisterComponent();

	auto Asset=[](const TCHAR* Name)
	{
		return LoadObject<UStaticMesh>(nullptr,*(FString(TEXT("/Game/Fab/Stylescape/Foliage/"))+Name));
	};
	auto* Pine=Asset(TEXT("Trees/SM_SS_SpruceTree.SM_SS_SpruceTree"));
	auto* Oak=Asset(TEXT("Trees/SM_SS_OakTree01.SM_SS_OakTree01"));
	auto* Stone=Asset(TEXT("Ground/SM_RockLarge_01.SM_RockLarge_01"));
	auto* Bush=Asset(TEXT("Ground/SM_Bush_01.SM_Bush_01"));
	auto Place=[&](UStaticMesh* Mesh,FVector2D At,double Width,double Angle,double Sink)
	{
		if (!Mesh) return;
		const auto B=Mesh->GetBounds();
		const double Scale=Width*2./FMath::Max(B.BoxExtent.X,B.BoxExtent.Y);
		const FRotator Turn(0,Angle,0);
		const FVector Base=B.Origin-FVector(0,0,B.BoxExtent.Z*(1.-Sink));
		auto* Prop=NewObject<UStaticMeshComponent>(this);
		Prop->SetStaticMesh(Mesh);
		Prop->SetCanEverAffectNavigation(false);
		Prop->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Prop->SetWorldTransform(FTransform(Turn,FieldPoint(At)-Turn.RotateVector(Base*Scale),FVector(Scale)));
		Prop->RegisterComponent();
	};
	for (int Side : {-1,1})
	{
		const auto At=FBattlefront::Boulder(Side);
		Place(Stone,At,115,54+Side*41,.28);
		Place(Stone,At+FVector2D(44,21),50,108,.27);
		Place(Bush,At+FVector2D(-37,14),61,17,.18);
		for (int I=0;I<21;++I)
		{
			const double X=I*87-162+Rand.RandRange(-30,30);
			const double Y=Side*(Side<0 ? Rand.RandRange(420,535) : Rand.RandRange(475,580));
			if (Side<0 && (FMath::Abs(X-325)<196 || FMath::Abs(X-1160)<179)) continue;
			Place(Stone,{X,Y},Rand.RandRange(94,224),Rand.RandRange(0,359),.46);
			if (I%3!=0) Place(I%4 ? Pine : Oak,{X+33,Y+Side*28},Rand.RandRange(100,190),I*37,.15);
			Place(Bush,{X-30,Y-Side*65},Rand.RandRange(45,124),I*69,.25);
		}
		for (int I=0;I<10;++I)
		{
			const double Y=I*92-410;
			const double X=692+Side*Rand.RandRange(720,820);
			Place(I%2 ? Pine : Stone,{X,Y},Rand.RandRange(122,237),I*73,.22);
		}
	}
	for (int I=0;I<74;++I)
	{
		const double X=Rand.RandRange(0,1384);
		const double Y=Rand.RandRange(-318,318);
		Place(Stone,{X,Y},Rand.RandRange(5,17),I*73,.78);
	}
	if (CapitalStages.Num()>=4)
	{
		Place(CapitalStages[3],{325,-498},390,180,.05);
		Place(CapitalStages[1],{1160,-480},304,155,.05);
	}
}
