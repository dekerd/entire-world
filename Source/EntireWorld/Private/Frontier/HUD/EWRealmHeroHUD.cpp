#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EW/Frontier/EWRealmStories.h"
#include "Engine/Texture2D.h"

using namespace EW::Frontier;

void AEWFrontierHUD::HeroPortrait(EHeroId Id,float X,float Y,float Radius,FLinearColor Edge)
{
	if (int(Id)<2) Portrait(int(Id),X,Y,Radius,Edge);
	else Portrait(int(Id)-2,X,Y,Radius,Edge,HeroFaces.Get());
}

void AEWFrontierHUD::CommanderPortrait(int Hero,float X,float Y,float Radius,FLinearColor Edge)
{
	const auto& M=Board->Realm.GetValue();
	if (M.HasHero(Hero)) HeroPortrait(M.Leaders[Hero].Id,X,Y,Radius,Edge);
}

void AEWFrontierHUD::RealmTavern()
{
	using namespace EW::Frontier::HUD;
	using A=ERealmAction;
	const auto& M=Board->Realm.GetValue();
	const int City=RealmUI.City;
	const auto& Slate=M.Taverns[City];
	Sheet(110,111,1380,699,Gold);
	Label(164,165,TEXT("영웅 모집소"),30,Gold);
	Label(373,166,M.Cities[City].Name+TEXT("    /    ")+Num(Slate.Week)+TEXT("주차"),20,Paper);
	Label(1060,166,Num(M.TurnsToWave())+TEXT("턴 뒤 새 명단    ·    고용하면 빈자리만 교체"),18,Muted,1);
	RealmButton(1381,141,58,47,TEXT("×"),A::Back);
	Rect(154,211,1292,1,Rule);
	const TCHAR* Introduction=nullptr;
	for (int I=0;I<FTavern::SeatCount;++I)
	{
		const int Id=Slate.Seats[I];
		const float X=156+I*434, Mid=X+210;
		const bool Ready=M.CanHire(City,Id);
		const bool Hover=FBox2D({X,236},{X+420,722}).IsInside(Mouse) && Id>=0;
		Plate(X,234,420,495,Hover ? Ink(0x152d38) : Ink(0x101e30),Hover ? Gold : Border,11);
		if (Id<0)
		{
			Gem(Mid,427,10,Border);
			Label(Mid,488,TEXT("남은 후보가 없습니다"),20,Muted,1);
			continue;
		}
		const auto& P=FHeroProfile::Get(EHeroId(Id));
		if (Hover) Introduction=Stories::Witness(EHeroId(Id)).First;
		HeroPortrait(EHeroId(Id),Mid,337,80,Hover ? Gold : Ally);
		Label(Mid,451,P.Name,29,Paper,1);
		Label(Mid,494,P.Title,19,Gold,1);
		Label(Mid,529,P.Trait,FString(P.Trait).Len()>26 ? 15 : 17,Paper,1);
		Rect(X+38,554,344,1,Rule);
		Label(Mid,583,FString(TEXT("주문   "))+P.Spell,19,Ally,1);
		Label(Mid,618,P.Effect,FString(P.Effect).Len()>30 ? 14 : 16,Paper,1);
		RealmButton(X+32,655,356,52,Ready ? TEXT("고용  ")+GoldCost(M.HireGold) : GoldAmount(M.HireGold)+TEXT(" 필요"),
			A::Hire,Id,City,Slate.Week,Ready,Hover);
	}
	Label(165,766,Introduction ? Introduction : TEXT("1레벨로 합류합니다. 도시에서 병력을 건네 주세요."),18,Introduction ? Paper : Muted);
	const FString Tip=M.HeroCount==1 ? TEXT("영웅이 한 명이면 첫 점령 때 세린이 합류합니다.") :
		FString(TEXT("합류한 영웅   "))+Num(M.HeroCount)+TEXT(" / ")+Num(FHeroProfile::Count);
	Label(1150,766,Tip,17,Gold,1);
}

void AEWFrontierHUD::RealmHeroList()
{
	using namespace EW::Frontier::HUD;
	using A=ERealmAction;
	const auto& M=Board->Realm.GetValue();
	const bool Assign=RealmUI.ReturnTo==ERealmPage::Plan;
	const int Current=Assign ? M.Defender : RealmUI.ActiveHero;
	const bool Meet=!Assign && RealmUI.ReturnTo==ERealmPage::Map && M.HasHero(RealmUI.Hero);
	Sheet(94,110,1412,708,Gold);
	const bool Filtered=!Assign && M.Cities.IsValidIndex(RealmUI.ListTown);
	const FString Caption=Filtered ? M.Cities[RealmUI.ListTown].Name+TEXT(" 방문 영웅") :
		FString(Assign ? TEXT("방어 지휘관 선택") : TEXT("영웅 명단"));
	Label(138,164,Caption,28,Gold);
	Label(935,165,Assign ? FString(TEXT("병력과 주둔군을 확인하려면 지휘관을 선택하세요")) :
		Meet ? M.Leaders[RealmUI.Hero].Name+TEXT(" 선택 중   ·   좌클릭으로 위치 확인   ·   우클릭으로 만나서 병력 교환") :
		FString(TEXT("영웅을 선택하면 지도로 돌아가 위치를 표시합니다")),18,Muted,1);
	RealmButton(1405,139,55,48,TEXT("×"),A::Back);
	Rect(134,211,1332,1,Rule);
	int Shown=0;
	for (int I=0;I<M.HeroCount;++I)
	{
		if (Filtered && !M.IsVisitor(RealmUI.ListTown,I)) continue;
		const auto& H=M.Leaders[I];
		const float X=133+(Shown%3)*448,Y=233+(Shown/3)*94;
		++Shown;
		const bool Picked=I==Current;
		const bool Hover=FBox2D({X,Y},{X+432,Y+84}).IsInside(Mouse);
		Plate(X,Y,432,84,Picked ? Ink(0x153333) : Well,Hover ? Gold : Picked ? Ally : Border,8);
		CommanderPortrait(I,X+49,Y+42,33,Picked ? Ally : Muted);
		Label(X+101,Y+25,H.Name+TEXT("    Lv. ")+Num(H.Level),19,Picked ? Ally : Paper);
		Label(X+101,Y+57,H.PowerName(),16,Gold);
		Label(X+269,Y+25,TEXT("병력  ")+Num(H.Total())+TEXT(" / ")+Num(H.Capacity()),16,Paper);
		const bool Local=!H.Remaining && M.AtCity(M.Defense.Gate,H.At);
		FString Status=Assign ? Local ? TEXT("방어 목표 주둔") : TEXT("원정 중") : TEXT("이동력  ")+Num(H.Movement);
		bool Ready=Assign && Local;
		if (Meet && I!=RealmUI.Hero && Hover)
		{
			const auto& From=M.Leaders[RealmUI.Hero];
			if (!M.CanMeet(RealmUI.Hero,I)) Status=TEXT("이동 중");
			else if (M.Together(RealmUI.Hero,I)) { Status=TEXT("바로 교환"); Ready=true; }
			else if (!From.Movement) Status=TEXT("이동력 소진");
			else
			{
				const auto Path=M.RouteTo(RealmUI.Hero,H.At);
				Ready=Path.Reachable && Path.Cost()<=From.Reach()+.0001;
				Status=!Path.Reachable ? TEXT("통행 불가") : Ready ? TEXT("오늘 합류") : TEXT("도중까지 이동");
			}
		}
		Label(X+269,Y+57,Status,16,Ready ? Ally : Muted);
		RealmButton(X,Y,432,84,{},A::FocusHero,I);
	}
}
