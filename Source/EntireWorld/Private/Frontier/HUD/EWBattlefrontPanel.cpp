#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"
#include "Engine/Texture2D.h"

using namespace EW::Frontier;
using EW::Frontier::HUD::FFrontView;

// EW: DP-HUD-BATTLEFRONT
void AEWFrontierHUD::FrontButton(const FFrontView& V)
{
	using namespace EW::Frontier::HUD;
	const bool Hover=Hit(562,6,524,55,EOrder::SwitchMap,-1,TEXT("탐험맵과 전장 전환    V"));
	Plate(562,6,524,55,Well,Hover ? Gold : Border,9);
	Label(627,33,bBattlefront ? TEXT("탐험맵  V") : TEXT("전장  V"),18,Gold,1);
	Line(686,16,686,51,Rule);
	const float Edge=707+3.55f*V.Position;
	Rect(707,39,355,7,Red);
	Rect(707,39,Edge-707,7,Ally);
	Gem(Edge,42,7,Paper);
	Label(707,22,Num(V.Power.Allies),16,Ally);
	Label(1060,22,Num(V.Power.Enemies),16,Enemy,2);
	const auto Trend=V.Power.Delta()>0 ? TEXT("전진") : V.Power.Delta()<0 ? TEXT("후퇴") : TEXT("대치");
	Label(884,22,FString::Printf(TEXT("%s   %.1f%%   %s"),Trend,V.Position,V.Surge>0 ? TEXT("·  적 공세") : TEXT("")),
		15,V.Surge>0 ? Enemy : Paper,1);
}

// EW: DP-HUD-BATTLEFRONT
void AEWFrontierHUD::FrontPanel(const FFrontView& V)
{
	using namespace EW::Frontier::HUD;
	const float T=V.Time;
	const float Edge=108+13.84f*V.Position;
	const int Delta=V.Power.Delta();
	const auto Tint=Delta>0 ? Ally : Delta<0 ? Enemy : Gold;
	Rect(-Left/Scale,-Top/Scale,1600+2*Left/Scale,900+2*Top/Scale,Dark);
	if (BranfordArt.IsValidIndex(3) && BranfordArt[3])
		DrawTexture(BranfordArt[3],Left,Top+68*Scale,1600*Scale,594*Scale,0,.05f,1,.66f);
	Fade(0,68,1600,350,Dark,Ink(0x101928,.25f));
	Fade(0,345,1600,325,Ink(0x0a1929,.24f),Dark);
	Fade(0,68,380,590,Ink(0x053a41,.7f),Mist,true);
	Fade(1220,68,380,590,Mist,Ink(0x4f171e,.75f),true);

	Label(800,129,TEXT("주 전장"),32,Paper,1);
	Label(800,178,Delta>0 ? TEXT("아군 전진") : Delta<0 ? TEXT("아군 후퇴") : TEXT("전선 대치"),22,Tint,1);
	Label(800,214,FString::Printf(TEXT("전력 차이  %+d"),Delta),18,Paper,1);
	for (int S : {-1,1})
	{
		Line(800+S*98,130,800+S*258,130,Border);
		Gem(800+S*98,130,5,Gold);
	}
	Label(108,127,TEXT("연합군"),23,Ally);
	Label(108,187,Num(V.Power.Allies),52,Paper);
	Label(108,245,TEXT("지원 도시  ")+Num(V.Sources.Num())+TEXT("곳"),18,Paper);
	Label(1460,127,TEXT("외부신 군단"),23,Enemy,2);
	Label(1460,187,Num(V.Power.Enemies),52,Paper,2);
	const FString Wave=V.Surge>0 ? FString::Printf(TEXT("공세  +%d    %d초"),V.Power.Assault,FMath::CeilToInt(V.Surge)) :
		V.Watch ? FString::Printf(TEXT("다음 공세   %d초"),FMath::CeilToInt(V.Next)) :
		TEXT("적 도시  ")+Num(V.HostileCities)+TEXT("곳");
	Label(1460,245,Wave,18,V.Surge>0 ? Enemy : Paper,2);

	// Both columns meet at the campaign position. No wall-clock animation runs under pause.
	for (int Sign : {-1,1})
	{
		const bool Friendly=Sign<0;
		if (Friendly && V.Sources.IsEmpty()) continue;
		auto ArtFor=[&](int Index, ERaidKind Kind)
		{
			if (!Friendly) return RaidArt(Kind);
			const auto& C=V.Sources[Index%V.Sources.Num()];
			return UnitArt(C.Family,C.Tier);
		};
		const float Span=Friendly ? Edge-108 : 1492-Edge;
		const auto Color=Friendly ? Ally : Enemy;
		for (int Row=0; Row<2; ++Row)
		{
			const float Y=345+Row*94;
			const float Travel=FMath::Fmod(T*49+Row*60,118.f);
			for (int K=0; K<12; ++K)
			{
				const float Gap=Span-Travel-K*118;
				if (Gap<149) break;
				const float X=Edge+Sign*Gap;
				const int Art=ArtFor(K+Row,V.Surge>0 ? ERaidKind::Breakers : ERaidKind::Infantry);
				UnitCard(Art,X,Y,Row ? 79 : 66,Color);
				Line(X-17,Y+43,X+17,Y+43,Color,3);
			}
		}
		if (Span>75)
		{
			const float X=Edge+Sign*(54+6*FMath::Sin(6*T));
			UnitCard(ArtFor(V.Sources.Num()-1,ERaidKind::Raiders),X,401,112,Color);
		}
	}
	Line(Edge,290,Edge,550,Ink(0xffe7aa,.65f),2);
	const float Flash=FMath::Pow(FMath::Max(0.f,FMath::Sin(T*6)),6.f);
	Gem(Edge,398,10+6*Flash,Paper);
	for (int I=0; I<8; ++I)
	{
		const FVector2D Dir(FMath::Cos(I*.7854),FMath::Sin(I*.7854));
		const auto A=FVector2D(Edge,398)+Dir*16;
		const auto B=A+Dir*(6+Flash*22);
		Line(A.X,A.Y,B.X,B.Y,Gold,2);
	}
	Box(104,531,1392,27,Well,Border);
	Rect(108,535,1384,19,Red);
	Rect(108,535,Edge-108,19,Teal);
	Line(108,535,Edge,535,Ally,3);
	Line(Edge,535,1492,535,Enemy,3);
	for (int I=1; I<10; ++I) Line(108+138.4f*I,535,108+138.4f*I,553,Ink(0xffffff,.52f));
	Gem(Edge,545,14,Paper);
	Plate(Edge-65,485,130,39,Dark,Gold,8);
	Label(Edge,504,FString::Printf(TEXT("%.1f%%"),V.Position),22,Paper,1);
	Label(108,589,TEXT("0%   패배"),17,Muted);
	Label(1460,589,TEXT("승리   100%"),17,Gold,2);
	Label(800,589,TEXT("도시를 점령하면 아군 전력이 늘고 적의 지원이 줄어듭니다"),17,Paper,1);

	Line(48,636,1552,636,Rule);
	Label(62,672,TEXT("도시 지원군"),22,Gold);
	Label(1420,672,FString::Printf(TEXT("기본 전력  %d     도시 지원  +%d"),FFrontPower{}.Allies,V.Power.Allies-FFrontPower{}.Allies),17,Ally,2);
	for (int I=0; I<FCity::Families; ++I)
	{
		const float X=62+I*212;
		if (!V.Sources.IsValidIndex(I))
		{
			Box(X,706,198,155,Well,Rule);
			Gem(X+99,764,9,Border);
			Label(X+99,813,TEXT("미점령"),15,Muted,1);
			continue;
		}
		const auto& C=V.Sources[I];
		CastleView(C.Family,X,706,198,91);
		Fade(X,706,198,91,Mist,Dark);
		Label(X+14,772,C.City,19,Paper);
		Rect(X,797,198,64,Base);
		Label(X+14,829,C.Unit,16,Paper);
		Label(X+172,829,TEXT("+")+Num(C.Power),21,Ally,2);
		Line(X,859,X+198,859,Ally,2);
	}
}
