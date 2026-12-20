#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"
#include "Engine/Texture2D.h"

using namespace EW::Frontier;
using EW::Frontier::HUD::FBattlePanel;

// EW: DP-HUD-BATTLE
void AEWFrontierHUD::BattlePanel(const FBattlePanel& View)
{
	using namespace EW::Frontier::HUD;
	const auto& A=View.Arena;
	const bool Prep=A.Stage==EStage::Formation, Live=A.Stage==EStage::Live;
	Rect(-Left/Scale,-Top/Scale,1600+2*Left/Scale,900+2*Top/Scale,Dark);
	DrawTexture(MiniTerrain,Left,Top,1600*Scale,900*Scale,.16f,.18f,.54f,.59f,Ink(0xffffff,.55f));
	Fade(0,0,420,900,Dark,Mist,true);
	Fade(1180,0,420,900,Mist,Dark,true);
	Fade(0,0,1600,135,Dark,Mist);
	Fade(0,615,1600,285,Mist,Dark);
	Fade(0,0,1600,83,Well,Base);
	Line(0,83,1600,83,Border);
	Label(800,27,A.Title,25,Paper,1);
	Label(800,59,Prep ? TEXT("진형 배치") : Live ? Clock(A.Elapsed)+TEXT("    ×")+Num(A.Speed) : TEXT("전투 종료"),17,Gold,1);
	for (bool Friendly : {true,false})
	{
		const float X=Friendly ? 25 : 1283;
		const auto Tint=Friendly ? Ally : Enemy;
		const int Total=Friendly ? View.Alive : View.Hostile;
		Gem(X+11,42,9,Tint);
		Label(X+36,42,Friendly ? TEXT("아군") : TEXT("적군"),21,Paper);
		Label(X+244,42,Num(Total)+TEXT("명"),24,Tint,1);
		Line(X,83,X+292,83,Tint,2);
		int Row=0;
		for (int I=0; I<A.Units.Num(); ++I)
		{
			const auto& U=A.Units[I];
			if (U.Ally!=Friendly) continue;
			const float Y=128+Row++*66;
			UnitArea(X,Y-29,292,58,EUnitSource::Battle,I);
			const bool Selected=Prep && SelectedFighter==I;
			Fade(X+20,Y-28,270,56,Selected ? Teal : Base,Ink(0x0d1422,.63f),true);
			EntityArt(View.Portraits[I],X+29,Y,25,Selected ? Gold : Tint);
			if (!U.HP) Disc(X+29,Y,25,Ink(0x080e16,.74f));
			Label(X+66,Y-12,U.Hero || U.Tower ? U.Name : U.Name+TEXT(" ×")+Num(U.Count()),U.Name.Len()>5 ? 15 : 17,U.HP ? Paper : Muted);
			Label(X+245,Y-12,U.HP ? Num(U.HP)+TEXT(" HP") : TEXT("전멸"),16,Tint,1);
			Meter(X+66,Y+2,217,3,float(U.HP)/U.MaxHP,Tint);
			const int Attack=U.Attack*U.Count();
			Label(X+66,Y+17,TEXT("공격 ")+Num(Attack+(!U.Hero && A.Commanding(U.Ally) ? (Attack+4)/5 : 0))+TEXT("     사거리 ")+Num(U.Range),15,Muted);
		}
	}
	auto Ring=[&](FVector2D Center,double Radius,FLinearColor Color,float Weight)
	{
		auto Last=Center+FVector2D(Radius,0);
		for (int I=1; I<=64; ++I)
		{
			const auto P=Center+FVector2D(Radius,0).GetRotated(I*360./64);
			Line(Last.X,Last.Y,P.X,P.Y,Color,Weight);
			Last=P;
		}
	};
	const auto Cursor=Mouse-Battlefield;
	if (Prep)
	{
		const float FrontY=Battlefield.Y+A.Front;
		Rect(Battlefield.X,FrontY,A.Width,A.Height-A.Front,Ink(0x1ca98b,.17f));
		Line(Battlefield.X,FrontY,Battlefield.X+A.Width,FrontY,Ally,2);
		int32 SwapWith;
		if (A.Placement(SelectedFighter,Cursor,SwapWith))
		{
			const auto Start=Battlefield+A.Units[SelectedFighter].At, End=Battlefield+A.Bound(Cursor);
			Line(Start.X,Start.Y,End.X,End.Y,Gold,2);
			Ring(End,A.Radius,Gold,2);
		}
	}
	if (Live && A.MeteorTime>0)
	{
		Ring(Battlefield+A.Meteor,A.Area[3],Enemy,3);
		Ring(Battlefield+A.Meteor,A.Area[3]*A.MeteorTime/1.2,Gold,2);
	}
	if (Live && A.CanCast(Aim,Cursor))
	{
		const auto Tint=Aim==0 || Aim==3 ? Enemy : Ally;
		const double Radius=A.Area[Aim];
		Ring(Mouse,Radius+2,Dark,3);
		Ring(Mouse,Radius,Tint,2);
		Ring(Mouse,Radius-7,Tint,1);
		for (int I=0; I<12; ++I)
		{
			const auto Dir=FVector2D(1,0).GetRotated(I*30.);
			const auto P=Mouse+Dir*(Radius-8);
			const auto Q=Mouse+Dir*(Radius-(I%3 ? 13 : 22));
			Line(P.X,P.Y,Q.X,Q.Y,Tint,I%3 ? 1 : 3);
		}
		for (const auto& U : A.Units)
			if (U.HP && U.Ally==(Aim==1 || Aim==2) && (U.At-Cursor).Size()<=Radius)
				Ring(Battlefield+U.At,42,Tint,3);
		Ring(Mouse,7,Tint,2);
	}
	if (Live && A.CastTime>0)
	{
		const auto P=Battlefield+A.LastCast;
		const auto Radius=A.Area[A.LastSpell];
		const double Spread=Radius*(1-A.CastTime*1.9);
		const auto Tint=A.LastSpell==0 || A.LastSpell==3 ? Enemy : Ally;
		Ring(P,Spread,Tint,3);
		Ring(P,Spread*.78,Gold,1);
		for (int I=0; I<18; ++I)
		{
			const auto Ray=FVector2D(1,0).GetRotated(I*20.+A.Elapsed*35);
			const auto Spark=P+Ray*(Spread*(I%2 ? .87 : 1.08));
			Disc(Spark.X,Spark.Y,2+I%3,Tint);
		}
	}
	for (int I=0; I<A.Units.Num(); ++I)
	{
		const auto& U=A.Units[I];
		if (!U.HP) continue;
		const auto P=Battlefield+U.At;
		UnitArea(P.X-32,P.Y-32,64,64,EUnitSource::Battle,I);
		if (Prep && SelectedFighter==I) Ring(P,40,Gold,3);
		if (Live && !U.Velocity.IsNearlyZero())
		{
			const auto Tail=P-U.Velocity.GetSafeNormal()*40;
			Line(Tail.X,Tail.Y,P.X,P.Y,Ink(0xcdb583),2);
		}
		const auto Tint=U.Ally ? Ally : Enemy;
		EntityArt(View.Portraits[I],P.X,P.Y,32,U.Ward>0 ? Schools[0] : U.Haste>0 ? Gold : Tint);
		if (U.Flash>0 && Live) Disc(P.X,P.Y,29,Ink(0xffedd0,.54f));
		Rect(P.X-29,P.Y-37,58,6,Dark);
		Meter(P.X-28,P.Y-36,56,4,float(U.HP)/U.MaxHP,Tint);
		if (U.Tower || U.Hero) Gem(P.X,P.Y+30,6,Gold);
		else
		{
			Disc(P.X+21,P.Y+21,15,Tint);
			Disc(P.X+21,P.Y+21,13,Dark);
			Label(P.X+21,P.Y+21,Num(U.Count()),16,Paper,1);
		}
	}
	if (Live)
		for (const auto& Fx : A.Effects)
		{
			const auto V=Battlefield+Fx.From, W=Battlefield+Fx.To;
			if (Fx.Life>.27f)
			{
				const auto Trail=V+(W-V)*FMath::Clamp((.48-Fx.Life)/.21,0.,1.);
				Line(Trail.X,Trail.Y,W.X,W.Y,Gold,2);
				Disc(Trail.X,Trail.Y,5,Paper);
			}
			Label(W.X,W.Y-65+Fx.Life*50,TEXT("−")+Num(Fx.Value),19,Paper,1);
		}
	Fade(0,743,1600,157,Ink(0x18263a),Well);
	Line(0,743,1600,743,Border);
	Gem(800,743,6,Gold);
	if (Prep)
	{
		Label(800,781,SelectedFighter<0 ? TEXT("배치할 아군 선택") : A.Units[SelectedFighter].Name+TEXT("    ·    녹색 영역에 배치    /    우클릭 취소"),18,Paper,1);
		Button(628,810,344,57,TEXT("전투 시작     [Enter]"),EOrder::Engage,0,{},true);
	}
	else if (Live)
	{
		Label(160,804,A.Commanding() ? TEXT("마나    ")+Num(View.Mana) : A.Kind==EClash::Defense ? TEXT("도시 주둔군") : TEXT("영웅 전투 불능"),22,Schools[0],1);
		Label(160,844,Aim>=0 ? TEXT("우클릭 취소") : TEXT("자동 전투"),17,Muted,1);
		const TCHAR* Names[]={TEXT("화염구"),TEXT("가속"),TEXT("보호막"),TEXT("운석")};
		const TCHAR* Keys[]={TEXT("Q"),TEXT("W"),TEXT("E"),TEXT("R")};
		const TCHAR* Details[]={TEXT("광역 피해 32"),TEXT("4초간 가속"),TEXT("4초간 피해 감소"),TEXT("1.2초 후 피해 95")};
		for (int I=0; I<4; ++I)
		{
			const float X=310+I*246;
			const bool Ready=A.Ready(I);
			const bool Hover=Ready && Hit(X,766,235,113,EOrder::Aim,I,{});
			if (Aim==I || Hover)
			{
				Fade(X,745,235,135,Ink(0xc79347,.27f),Mist);
				Rect(X,743,235,3,Gold);
			}
			Line(X-6,787,X-6,857,Rule);
			Portrait(SpellArt+I,X+50,821,39,Ready ? Gold : Rule);
			if (!Ready) Disc(X+50,821,37,Ink(0x07101d,.74f));
			if (A.Cooldown[I]>0) Label(X+50,819,Num(FMath::CeilToInt(A.Cooldown[I])),24,Paper,1);
			Disc(X+22,849,15,Gold);
			Disc(X+22,849,14,Dark);
			Label(X+22,849,Keys[I],17,Gold,1);
			Label(X+104,804,Names[I],20,Aim==I ? Gold : Ready ? Paper : Muted);
			Label(X+201,804,Num(A.Cost[I]),18,View.Mana>=A.Cost[I] ? Schools[0] : Enemy,1);
			Label(X+104,839,Details[I],15,Muted);
		}
		for (int I=0; I<3; ++I) Tab(1310+I*82,798,72,Num(1<<I)+TEXT("×"),EOrder::Tempo,1<<I,A.Speed==(1<<I));
	}
	else
	{
		Label(229,814,A.Won ? TEXT("승리") : TEXT("패배"),38,A.Won ? Ally : Enemy,1);
		Label(765,800,TEXT("아군 손실  ")+Num(A.Won ? A.Initial-View.Alive : A.Initial)+TEXT("명      적군 손실  ")+Num(A.Hostile-View.Hostile)+TEXT("명"),22,Paper,1);
		const FString Outcome=A.Kind==EClash::Defense ? (A.Won ? TEXT("수성 성공") : TEXT("도시 함락")) :
			!A.Won ? TEXT("군단 전멸  ·  수도 귀환") : A.Commanding() ? TEXT("경험치 +2") : TEXT("경험치 +2  ·  부상 6초");
		Label(765,841,Outcome,19,Gold,1);
		Button(1190,793,337,60,TEXT("월드맵으로    [Enter]"),EOrder::ContinueWorld,0,{},true);
	}
}
