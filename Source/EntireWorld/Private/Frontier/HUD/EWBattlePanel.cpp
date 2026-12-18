#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"
#include "Engine/Texture2D.h"

using namespace EW::Frontier;
using namespace EW::Frontier::HUD;

// EW: DP-HUD-BATTLE
void AEWFrontierHUD::BattlePanel(const FBattlePanel& View)
{
	const auto& A=View.Arena;
	const bool Prep=A.Stage==EStage::Formation, Live=A.Stage==EStage::Live;
	const auto Ground=Ink(0x102321);
	Rect(-Left/Scale,-Top/Scale,1600+2*Left/Scale,900+2*Top/Scale,Ground);
	DrawTexture(MiniTerrain,Left,Top,1600*Scale,900*Scale,.16f,.18f,.54f,.59f,Ink(0xffffff,.43f));
	Rect(0,0,1600,86,Base);
	Line(0,86,1600,86,Border,2);
	Label(800,31,A.Title,26,Paper,1);
	Label(800,64,Prep ? TEXT("진형 배치") : Live ? Clock(A.Elapsed)+TEXT("   ×")+Num(A.Speed) : TEXT("전투 종료"),17,Gold,1);
	for (bool Friendly : {true,false})
	{
		const float X=Friendly ? 24 : 1280;
		const auto Tint=Friendly ? Ally : Enemy;
		const int Total=Friendly ? View.Alive : View.Hostile;
		Label(X+148,42,(Friendly ? TEXT("아군    ") : TEXT("적군    "))+Num(Total)+TEXT("명"),24,Tint,1);
		int Row=0;
		for (const auto& U : A.Units)
		{
			if (U.Ally!=Friendly) continue;
			const float Y=111+Row++*66;
			Plate(X,Y,296,57,Base,U.HP ? Border : Dark);
			Icon(U.Hero ? (U.Ally ? 9 : 14) : U.Tower ? 11 : U.Range>200 ? 13 : 12,X+28,Y+27,35,U.HP ? 1 : .38f);
			Label(X+55,Y+19,U.Hero || U.Tower ? U.Name : U.Name+TEXT(" ×")+Num(U.Count()),17,U.HP ? Paper : Muted);
			Label(X+240,Y+19,U.HP ? Num(U.HP)+TEXT(" HP") : TEXT("전멸"),16,Tint,1);
			Label(X+55,Y+40,TEXT("공격 ")+Num(U.Attack*U.Count()+(!U.Hero && A.Commanding(U.Ally) ? (U.Attack*U.Count()+4)/5 : 0))+TEXT("    사거리 ")+Num(U.Range),15,Gold);
			Rect(X+10,Y+53,276.f*U.HP/U.MaxHP,3,Tint);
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
		if (A.Units.IsValidIndex(SelectedFighter) && A.Valid(Cursor) && Cursor.Y>=A.Front)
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
	if (Live && Aim>=0 && A.Commanding() && A.Valid(Cursor))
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
		if (Prep && SelectedFighter==I) Ring(P,40,Gold,3);
		if (Live && !U.Velocity.IsNearlyZero())
		{
			const auto Tail=P-U.Velocity.GetSafeNormal()*48;
			Line(Tail.X,Tail.Y,P.X,P.Y,Ink(0xffeecd,.3f),5);
		}
		const auto Tint=U.Ally ? Ally : Enemy;
		Disc(P.X,P.Y+3,35,Dark);
		Rect(P.X-29,P.Y-37,58,6,Dark);
		Rect(P.X-28,P.Y-36,56.f*U.HP/U.MaxHP,4,Tint);
		Disc(P.X,P.Y,34,U.Ward>0 ? Schools[0] : U.Haste>0 ? Gold : Tint);
		Disc(P.X,P.Y,30,U.Flash>0 && Live ? Paper : U.Ally ? Teal : Red);
		if (U.Hero && U.Ally) Disc(P.X,P.Y,28,Paper,true);
		else Icon(U.Hero ? 14 : U.Tower ? 11 : U.Range>200 ? 13 : 12,P.X,P.Y-4,45);
		Plate(P.X-25,P.Y+14,50,24,Dark,Tint);
		Label(P.X,P.Y+25,U.Hero ? TEXT("영웅") : U.Tower ? TEXT("성") : Num(U.Count()),15,Paper,1);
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
	Rect(0,731,1600,169,Base);
	Line(0,731,1600,731,Gold,2);
	if (Prep)
	{
		Label(800,774,TEXT("아군 선택 후 초록 영역에 배치    ·    우클릭 취소"),19,Paper,1);
		Button(640,809,320,59,TEXT("전투 시작     [Enter]"),EOrder::Engage,0,{},true);
	}
	else if (Live)
	{
		Label(175,789,A.Commanding() ? TEXT("마나   ")+Num(View.Mana) : A.Kind==EClash::Defense ? TEXT("도시 주둔군") : TEXT("영웅 전투 불능"),21,Ally,1);
		Label(175,834,Aim>=0 ? TEXT("우클릭 취소") : TEXT("자동 전투"),16,Gold,1);
		const TCHAR* Names[]={TEXT("Q  화염구"),TEXT("W  가속"),TEXT("E  보호막"),TEXT("R  운석")};
		const TCHAR* Details[]={TEXT("광역 피해 32"),TEXT("4초간 가속"),TEXT("4초간 피해 감소"),TEXT("1.2초 후 피해 95")};
		for (int I=0; I<4; ++I)
		{
			const float X=338+I*231;
			const bool Allowed=A.Commanding() && View.Mana>=A.Cost[I] && A.Cooldown[I]<=0;
			Button(X,763,217,57,FString(Names[I])+TEXT("    ")+Num(A.Cost[I]),EOrder::Aim,I,{},Aim==I,Allowed);
			Label(X+108,848,A.Cooldown[I]>0 ? Num(FMath::CeilToInt(A.Cooldown[I]))+TEXT("초") : FString(Details[I]),16,Paper,1);
		}
		for (int I=0; I<3; ++I) Button(1310+I*82,785,72,48,Num(1<<I)+TEXT("×"),EOrder::Tempo,1<<I,{},A.Speed==(1<<I));
	}
	else
	{
		Label(229,814,A.Won ? TEXT("승리") : TEXT("패배"),38,A.Won ? Ally : Enemy,1);
		Label(765,787,TEXT("아군 손실  ")+Num(A.Won ? A.Initial-View.Alive : A.Initial)+TEXT("명      적군 손실  ")+Num(A.Hostile-View.Hostile)+TEXT("명"),22,Paper,1);
		const FString Outcome=A.Kind==EClash::Defense ? (A.Won ? TEXT("수성 성공") : TEXT("도시 함락")) :
			!A.Won ? TEXT("군단 전멸  ·  수도 귀환") : A.Commanding() ? TEXT("경험치 +2") : TEXT("경험치 +2  ·  부상 6초");
		Label(765,837,Outcome,19,Gold,1);
		Button(1190,783,337,60,TEXT("월드맵으로    [Enter]"),EOrder::ContinueWorld,0,{},true);
	}
}
