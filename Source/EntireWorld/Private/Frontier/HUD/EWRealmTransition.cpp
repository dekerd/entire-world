#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "Engine/Texture2D.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "TextureResource.h"
#include "CanvasItem.h"
#include "GlobalRenderResources.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Styling/CoreStyle.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"
#include "Misc/FileHelper.h"

using namespace EW::Frontier;

namespace
{
float Ramp(float Time,float Begin,float End)
{
	return FMath::SmoothStep(Begin,End,Time);
}

// One short drum and a filtered rush of air, with a quieter return stroke.
void PlayStroke(UObject* Owner,bool Impact,bool Returning,float Volume)
{
	if (Volume<=0 || !Owner->GetWorld()->AllowAudioPlayback()) return;
	constexpr int Rate=24000;
	const float Duration=Impact ? 1.32f : .44f;
	auto* Wave=NewObject<USoundWaveProcedural>(Owner);
	Wave->SetSampleRate(Rate);
	Wave->NumChannels=1;
	Wave->Duration=Duration;
	Wave->bLooping=false;
	TArray<int16> Frames;
	Frames.SetNumUninitialized(int(Duration*Rate));
	FRandomStream Noise(3067);
	float Air=0,Low=0;
	for (int I=0;I<Frames.Num();++I)
	{
		const float T=float(I)/Rate;
		Air+=.24f*(Noise.FRandRange(-1.f,1.f)-Air);
		Low+=.038f*(Air-Low);
		float Signal;
		if (Impact)
		{
			const float Phase=2*PI*(62*T+2.1f*(1-FMath::Exp(-32*T)));
			Signal=(.52f*FMath::Sin(Phase)+.24f*FMath::Sin(1.51f*Phase))*FMath::Exp(-4.9f*T);
			Signal+=.24f*Air*FMath::Exp(-19*T)+.09f*FMath::Sin(2*PI*186*T)*FMath::Exp(-2.6f*T);
		}
		else
		{
			const float Envelope=Ramp(T,0,.14f)*(1-Ramp(T,.14f,Duration));
			Signal=(.43f*Air+.6f*Low)*Envelope;
		}
		Frames[I]=int16(30000*Signal*Ramp(T,0,.004f)*(1-Ramp(T,Duration-.055f,Duration)));
	}
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(),TEXT("EWTransitionShots")))
	{
		const auto PCM=MakeArrayView(reinterpret_cast<const uint8*>(Frames.GetData()),int32(Frames.Num()*sizeof(int16)));
		FFileHelper::SaveArrayToFile(PCM,*(FPaths::ProjectSavedDir()/(Impact ? TEXT("RealmDrum.pcm") : TEXT("RealmSweep.pcm"))));
	}
#endif
	Wave->QueueAudio(reinterpret_cast<const uint8*>(Frames.GetData()),Frames.Num()*sizeof(int16));
	if (auto* Audio=UGameplayStatics::SpawnSound2D(Owner,Wave,Volume*(Returning ? .32f : .58f)))
		Audio->StopDelayed(Duration);
}

// The diagonal cut is clipped at the top and bottom, including on the first
// and last frames when only a triangular corner remains.
struct FVeil
{
	UCanvas* Canvas;
	float Left,Top,Scale;
	TArray<FCanvasUVTri> Tris;

	FVector2D ScreenPoint(FVector2D P) const { return P*Scale+FVector2D(Left,Top); }

	void Triangle(FVector2D A,FVector2D B,FVector2D C,FLinearColor Color)
	{
		auto& V=Tris.AddDefaulted_GetRef();
		V.V0_Pos=ScreenPoint(A);
		V.V1_Pos=ScreenPoint(B);
		V.V2_Pos=ScreenPoint(C);
		V.V0_Color=V.V1_Color=V.V2_Color=Color;
	}
	void Flush(const FTexture* Art=GWhiteTexture)
	{
		if (Tris.IsEmpty()) return;
		FCanvasTriangleItem Item(Tris,Art);
		Item.BlendMode=SE_BLEND_Translucent;
		Canvas->DrawItem(Item);
		Tris.Reset();
	}

	void Wing(int Side,float Gap,float Zoom,const FTexture* Art,FLinearColor Tint)
	{
		auto Distance=[&](FVector2D P){return Side*(P.X-800+(P.Y-450)*.32)-Gap;};
		FVector2D Points[6];
		int N=0;
		FVector2D A(0,900);
		for (auto B : {FVector2D(0,0),FVector2D(1600,0),FVector2D(1600,900),FVector2D(0,900)})
		{
			const double DA=Distance(A), DB=Distance(B);
			if ((DA>=0)!=(DB>=0)) Points[N++]=A+(B-A)*(DA/(DA-DB));
			if (DB>=0) Points[N++]=B;
			A=B;
		}
		auto UV=[&](FVector2D P)
		{
			return FVector2D(.5+((P.X-800)-Side*Gap*.38)/(1600*Zoom),.5+(P.Y-450)/(900*Zoom));
		};
		for (int I=2;I<N;++I)
		{
			Triangle(Points[0],Points[I-1],Points[I],Tint);
			auto& V=Tris.Last();
			V.V0_UV=UV(Points[0]); V.V1_UV=UV(Points[I-1]); V.V2_UV=UV(Points[I]);
		}
		Flush(Art);
	}

	void Crest(float X,float Y,float R,FLinearColor Trim,FLinearColor Enamel,float Alpha)
	{
		auto P=[&](double U,double V){return FVector2D(X+U*R,Y+V*R);};
		auto Fill=[&](FLinearColor Color,std::initializer_list<FVector2D> Vertices)
		{
			const auto* V=Vertices.begin();
			Color.A=Alpha;
			for (int I=2;I<int(Vertices.size());++I) Triangle(V[0],V[I-1],V[I],Color);
		};
		auto Deep=HUD::Ink(0x140e16);
		for (int D:{-1,1})
		{
			Fill(Trim,{P(-.99*D,1),P(-.89*D,1.1),P(.94*D,-.8),P(1.02*D,-1.04),P(.76*D,-.92)});
			Fill(Trim,{P(-1.1*D,.5),P(-.53*D,1.03),P(-.45*D,.95),P(-1.02*D,.42)});
			Fill(Trim,{P(-1.35*D,-.18),P(-.49*D,-.12),P(-.45*D,.05),P(-1.1*D,0)});
			Fill(Trim,{P(-1.08*D,.1),P(-.41*D,.16),P(-.39*D,.3),P(-.9*D,.24)});
		}
		auto Shield=[&](float S,FLinearColor Color)
		{
			Fill(Color,{P(0,-.95*S),P(.74*S,-.58*S),P(.61*S,.36*S),P(0,.96*S),P(-.61*S,.36*S),P(-.74*S,-.58*S)});
		};
		Shield(1,Deep); Shield(.94f,Trim); Shield(.85f,Enamel);
		Fill(Deep,{P(0,-.78),P(.60,-.46),P(.49,.28),P(0,.76)});
		Fill(Trim,{P(-.28,-.18),P(.28,-.18),P(.33,.29),P(-.33,.29)});
		for (double U:{-.22,0.,.22}) Fill(Trim,{P(U-.06,-.35),P(U+.06,-.35),P(U+.06,-.17),P(U-.06,-.17)});
		Fill(Enamel,{P(-.085,.3),P(-.085,.05),P(0,-.02),P(.085,.05),P(.085,.3)});
		Flush();
	}
};
}

void AEWFrontierHUD::DrawRealmTransition()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const auto& Cue=M.Transition;
	const auto& City=M.Cities[Cue.City];
	const bool Back=Cue.Returning;
	const float T=Cue.Elapsed, Open=Cue.RevealAt();
	const int Stage=T<.24f ? 1 : T<Open-.04f ? 2 : 3;
	if (Stage!=RealmCueStage)
	{
		if (Stage!=2 || !Back) PlayStroke(this,Stage==2,Back,RealmVolume*.1f);
		RealmCueStage=Stage;
	}

	const float Enter=Ramp(T,0,Cue.Cover), Leave=Ramp(T,Open,Cue.Duration());
	const float Coverage=Enter-Leave;
	const float Gap=950*(1-Coverage);
	const bool Danger=!Back || Cue.Lost;
	const auto Metal=Ink(0xffdb92);
	const auto Accent=Danger ? Ink(0xd9422c) : Ink(0x45d2ad);
	const auto Lacquer=Danger ? Ink(0x801921) : Ink(0x10655d);
	auto* Picture=Cue.City ? TownViews[Cue.City-1].Get() : BranfordArt[City.Population-1].Get();
	auto* Texture=Picture ? Picture->GetResource() : nullptr;
	const float Zoom=1.02f+.055f*T+.05f*Leave;
	const float Opacity=Ramp(T,.28f,.54f)*(1-Ramp(T,Open-.19f,Open));
	FVeil Veil{Canvas,Left,Top,Scale,{}};
	const auto Tint=Danger ? FLinearColor(.49f,.23f,.19f) : FLinearColor(.21f,.40f,.42f);
	for (int Side:{-1,1})
		Veil.Wing(Side,Gap,Zoom,Texture ? static_cast<const FTexture*>(Texture) : GWhiteTexture,Texture ? Tint : Dark);

	if (Gap>.01f)
	{
		const float Glow=FMath::Min(1.f,Gap*.04f);
		for (int D:{-1,1})
		{
			auto Rail=[&](float Offset,FLinearColor Color,float Width)
			{
				const float Mid=800+D*(Gap+Offset);
				const float A=FMath::Clamp(450+(Mid-1600)/.32f,0.f,900.f);
				const float B=FMath::Clamp(450+Mid/.32f,0.f,900.f);
				if (B>A) Line(Mid+(450-A)*.32f,A,Mid+(450-B)*.32f,B,Color.CopyWithNewOpacity(Glow),Width);
			};
			Rail(16,Dark,32); Rail(11,Lacquer,17); Rail(0,Metal,4); Rail(23,Metal,1); Rail(33,Accent,2);
		}
	}
	const float Shade=Coverage*Coverage;
	Rect(0,0,1600,900,Ink(0x060a16,.26f*Shade));
	Fade(0,0,1600,307,Ink(0x080912,.92f*Shade),Mist);
	Fade(0,576,1600,324,Mist,Ink(0x040710,.94f*Shade));
	if (Back)
	{
		const float A=Ramp(T,.12f,.29f)*(1-Ramp(T,.37f,.58f));
		Veil.Crest(800,450,56+14*Enter,Metal,Lacquer,A);
		return;
	}
	if (Opacity<=0) return;
	const float Lift=17*(1-Ramp(T,.28f,.6f))-24*Ramp(T,Open-.19f,Open);
	const auto Clear=Ink(0x100912,0), Deep=Ink(0x130b13,.94f*Opacity);
	Fade(0,248,1600,194,Clear,Deep);
	Fade(0,442,1600,244,Deep,Clear);
	const auto G=Metal.CopyWithNewOpacity(Opacity);
	const float Span=550*Ramp(T,.30f,.80f)*(1-Ramp(T,Open-.23f,Open));
	for (int D:{-1,1})
	{
		const float End=800+D*Span;
		Line(800,563+Lift,End,563+Lift,G,1.5f);
		Gem(End,563+Lift,5,G);
		if (Span>150)
		{
			Line(800+D*122,357+Lift,End,357+Lift,G,1.5f);
			Line(800+D*137,364+Lift,End-D*35,364+Lift,G.CopyWithNewOpacity(.44f*Opacity),1);
			Gem(End,357+Lift,6,G);
		}
	}
	Gem(800,563+Lift,11,G);
	Veil.Crest(800,347+Lift,75+12*(1-Ramp(T,.28f,.59f)),Metal,Lacquer,Opacity);
	const FString Particle=(City.Name[City.Name.Len()-1]-0xac00)%28 ? TEXT("을") : TEXT("를");
	const FString Words[]={TEXT("적군이 "),City.Name,Particle+TEXT(" 침공하였습니다")};
	const auto Font=FCoreStyle::GetDefaultFontStyle("Bold",FMath::RoundToInt(44*Scale));
	const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	float Widths[3],Start=800;
	for (int I=0;I<3;++I)
	{
		Widths[I]=Measure->Measure(Words[I],Font).X/Scale;
		Start-=Widths[I]*.5f;
	}
	for (int I=0;I<3;++I)
	{
		Label(Start+Widths[I]/2,490+Lift,Words[I],44/.75f,(I==1 ? Metal : Paper).CopyWithNewOpacity(Opacity),1);
		Start+=Widths[I];
	}
	for (int I=0;I<54;++I)
	{
		const float X=FMath::Fmod(79+I*373+T*(22+I%12),1600.f);
		const float Y=889-FMath::Fmod(I*137+T*(57+I%10*8),817.f);
		if (Y>410 && Y<555) continue;
		const float A=Opacity*(.43f+.33f*FMath::Sin(T*6+I));
		Line(X,Y,X+2,Y-3-I%6,Accent.CopyWithNewOpacity(A),2);
		Rect(X,Y,2,2,Metal.CopyWithNewOpacity(A));
	}
}
