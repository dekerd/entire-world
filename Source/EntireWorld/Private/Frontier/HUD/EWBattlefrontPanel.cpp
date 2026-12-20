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
	Label(707,22,Num(V.Allies),16,Ally);
	Label(1060,22,Num(V.Enemies),16,Enemy,2);
	Label(884,22,FString::Printf(TEXT("전선   %.1f%%   %s"),V.Position,V.Surge>0 ? TEXT("·  적 공세") : TEXT("")),
		15,V.Surge>0 ? Enemy : Paper,1);
}

// EW: DP-HUD-BATTLEFRONT
void AEWFrontierHUD::FrontPanel(const FFrontView& V)
{
	using namespace EW::Frontier::HUD;
	const float Edge=108+13.84f*V.Position;
	Rect(-Left/Scale,-Top/Scale,1600+2*Left/Scale,900+2*Top/Scale,Dark);
	if (BranfordArt.IsValidIndex(3) && BranfordArt[3])
		DrawTexture(BranfordArt[3],Left,Top+68*Scale,1600*Scale,594*Scale,0,.05f,1,.66f);
	Fade(0,68,1600,350,Dark,Ink(0x101928,.25f));
	Fade(0,345,1600,325,Ink(0x0a1929,.24f),Dark);
	Fade(0,68,380,590,Ink(0x053a41,.7f),Mist,true);
	Fade(1220,68,380,590,Mist,Ink(0x4f171e,.75f),true);

	Label(800,129,TEXT("주 전장"),32,Paper,1);
	Label(800,178,V.Surge>0 ? TEXT("외부신 공세") : TEXT("자동 전투"),21,V.Surge>0 ? Enemy : Gold,1);
	Label(800,214,FString::Printf(TEXT("아군 전사  %d     ·     적 처치  %d"),V.AlliedLosses,V.EnemyLosses),17,Paper,1);
	for (int S : {-1,1})
	{
		Line(800+S*98,130,800+S*258,130,Border);
		Gem(800+S*98,130,5,Gold);
	}
	Label(108,127,TEXT("연합군"),23,Ally);
	Label(108,187,Num(V.Allies),52,Paper);
	Label(108,245,TEXT("지원 도시  ")+Num(V.Sources.Num())+TEXT("곳"),18,Paper);
	Label(1460,127,TEXT("외부신 군단"),23,Enemy,2);
	Label(1460,187,Num(V.Enemies),52,Paper,2);
	const FString Wave=V.Surge>0 ? FString::Printf(TEXT("제%d파   %d초"),V.Wave-1,FMath::CeilToInt(V.Surge)) :
		V.Watch ? FString::Printf(TEXT("다음 공세   %d초"),FMath::CeilToInt(V.Next)) :
		TEXT("적 도시  ")+Num(V.HostileCities)+TEXT("곳");
	Label(1460,245,Wave,18,V.Surge>0 ? Enemy : Paper,1);

	auto RowY=[](int Row){return 308.f+Row*86.f;};
	Line(Edge,274,Edge,548,Ink(0xffe7aa,.52f),2);
	for (const auto& U : V.Units)
	{
		const bool AllyUnit=U.Friendly();
		const auto Color=AllyUnit ? Ally : Enemy;
		const float Lunge=FMath::Sin(U.Swing/.22f*UE_PI)*(AllyUnit ? 9.f : -9.f);
		const float X=108+U.X+Lunge;
		const float Y=RowY(U.Row);
		const int Art=AllyUnit ? UnitArt(U.Origin,U.Tier) : RaidArt(U.Kind);
		UnitCard(Art,X,Y,69,U.Flash>0 ? Paper : Color);
		if (U.Flash>0) Rect(X-26,Y-34,52,68,Ink(0xfff0c5,U.Flash*2.5f));
		Rect(X-27,Y+35,54,7,Well);
		Rect(X-26,Y+36,52.f*U.HP/U.Stats.Health,4,Color);
	}
	for (const auto& Hit : V.Strikes)
	{
		const auto Color=Hit.Allied ? Ally : Enemy;
		const float X=108+Hit.To,Y=RowY(Hit.TargetRow);
		const float Life=1-Hit.Age/.46f;
		if ((Hit.Ranged || Hit.Row!=Hit.TargetRow) && Hit.Age<.16f)
		{
			Line(108+Hit.From,RowY(Hit.Row),X,Y,Color,3);
			if (Hit.Ranged) Line(108+Hit.From,RowY(Hit.Row),X,Y,Paper);
		}
		if (Hit.Age<.16f)
		{
			const float Side=Hit.Allied ? -1.f : 1.f;
			Line(X+Side*29,Y-16,X+Side*7,Y+9,Paper,3);
			Gem(X+Side*20,Y-4,7*Life,Gold);
		}
		Label(X,Y-11-65*Hit.Age,TEXT("-")+Num(Hit.Damage),19,Paper,1);
	}
	Box(104,531,1392,27,Well,Border);
	Rect(108,535,1384,19,Red);
	Rect(108,535,Edge-108,19,Teal);
	Line(108,535,Edge,535,Ally,3);
	Line(Edge,535,1492,535,Enemy,3);
	for (int I=1; I<10; ++I) Line(108+138.4f*I,535,108+138.4f*I,553,Ink(0xffffff,.52f));
	Gem(Edge,545,14,Paper);
	Plate(735,568,130,41,Dark,Gold,8);
	Label(800,588,FString::Printf(TEXT("%.1f%%"),V.Position),22,Paper,1);
	Label(108,589,TEXT("0%   패배"),17,Muted);
	Label(1460,589,TEXT("승리   100%"),17,Gold,2);


	Line(48,636,1552,636,Rule);
	Label(62,672,TEXT("도시 지원군"),22,Gold);
	Label(1390,672,TEXT("전장 병력    /    다음 증원"),17,Muted,1);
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
		Label(X+14,815,C.Unit,16,Paper);
		Label(X+171,816,Num(C.Count)+TEXT("명"),16,Ally,1);
		Label(X+14,843,C.Seconds>0 ? FString::Printf(TEXT("증원  %.1f초"),C.Seconds) : TEXT("출전 대기"),15,Muted);
		Rect(X+98,840,88,5,Rule);
		Rect(X+98,840,88*C.Credit,5,Ally);
		Line(X,859,X+198,859,Ally,2);
	}
}
