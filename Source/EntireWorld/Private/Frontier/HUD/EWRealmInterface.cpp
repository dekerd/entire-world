#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "UnrealClient.h"

using namespace EW::Frontier;
using RA=EW::Frontier::HUD::ERealmAction;
using RP=EW::Frontier::HUD::ERealmPage;

TArray<FString> AEWFrontierHUD::RealmLines(const FString& Text,float Size,float Width) const
{
	TArray<FString> Result,Paragraphs;
	Text.ParseIntoArrayLines(Paragraphs,true);
	for (const auto& Paragraph:Paragraphs)
	{
		if (LabelWidth(Paragraph,Size)<=Width) { Result.Add(Paragraph); continue; }
		TArray<FString> Words;
		Paragraph.ParseIntoArrayWS(Words);
		FString Row;
		for (const auto& Word:Words)
		{
			const FString Next=Row.IsEmpty() ? Word : Row+TEXT(" ")+Word;
			if (LabelWidth(Next,Size)<=Width) { Row=Next; continue; }
			if (!Row.IsEmpty()) Result.Add(MoveTemp(Row));
			Row=Word;
			while (Row.Len()>1 && LabelWidth(Row,Size)>Width)
			{
				int Count=1;
				while (Count<Row.Len() && LabelWidth(Row.Left(Count+1),Size)<=Width) ++Count;
				Result.Add(Row.Left(Count));
				Row=Row.Mid(Count);
			}
		}
		if (!Row.IsEmpty()) Result.Add(MoveTemp(Row));
	}
	return Result;
}

void AEWFrontierHUD::RealmCopy(float X,float Y,float Width,const FString& Text,float Size,FLinearColor Tint,float Align)
{
	const auto Lines=RealmLines(Text,Size,Width);
	const float Pitch=Size+6;
	for (int I=0;I<Lines.Num();++I)
		Label(X,Y+(I-(Lines.Num()-1)*.5f)*Pitch,Lines[I],Size,Tint,Align);
}

void AEWFrontierHUD::RealmLayer()
{
	RealmUI.Targets.Reset();
	RealmTip={};
}

// Hints never take input. Reset them with the layer so a modal hides all hints below it.
void AEWFrontierHUD::RealmTooltip(float X,float Y,float W,float H,FString Title,FString Body,FString Action)
{
	const FBox2D Bounds({X,Y},{X+W,Y+H});
	if (Bounds.IsInsideOrOn(Mouse))
		RealmTip={Bounds,MoveTemp(Title),MoveTemp(Body),MoveTemp(Action)};
}

void AEWFrontierHUD::RealmMapTooltip(const HUD::FRealmHit& Hit)
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const auto& B=Hit.Bounds;
	const int Id=Hit.A;
	FString Title,Body,Action;
	if (Hit.Object==FRealmObject::Actor(Id))
	{
		const auto& H=M.Leaders[Id];
		Title=H.Name+TEXT("   Lv. ")+Num(H.Level);
		Body=FString::Printf(TEXT("병력 %d / %d명    이동력 %d / %d"),H.Total(),H.Capacity(),H.Movement,H.MaxMovement());
		Action=B.Min.Y>=692 ? TEXT("클릭  영웅 찾기     두 번 클릭  영웅 정보") : TEXT("클릭  선택     두 번 클릭  영웅 정보");
	}
	else if (Hit.Object==FRealmObject::Town(Id))
	{
		const auto& C=M.Cities[Id];
		Title=C.Name+(C.Friendly ? TEXT("   ·   아군 도시") : TEXT("   ·   적 도시"));
		Body=FString::Printf(TEXT("성벽 %d / %d    주둔 %d명"),C.Health,C.MaxHealth(),M.Guard(Id));
		if (M.HasHero(RealmUI.Hero))
		{
			const auto& H=M.Leaders[RealmUI.Hero];
			if (C.Friendly) Body+=TEXT("\n")+H.Name+TEXT("에게 인계 가능  ")+Num(M.MaxPickup(Id,RealmUI.Hero))+TEXT("명");
			Action=!C.Friendly ? TEXT("우클릭  공성 준비") : H.Remaining>0 ? TEXT("영웅 이동 중") : TEXT("우클릭  방문 후 병력 교환");
		}
		else if (RealmUI.FocusTown && RealmUI.City!=Id && C.Friendly && M.Cities[RealmUI.City].Friendly)
			Action=TEXT("우클릭  ")+M.Cities[RealmUI.City].Name+TEXT("에서 지원군 보내기");
		else Action=TEXT("클릭  선택     두 번 클릭  도시 열기");
	}
	else if (Hit.Object==FRealmObject::Site(Id))
	{
		const auto& S=M.Sites[Id];
		Title=S.Name;
		if (S.Guards>0) Title+=TEXT("   ·   수비 ")+Num(S.Guards)+TEXT("명");
		Body=S.Benefit;
		if (S.Estate() && S.City>=0) Body=M.Cities[S.City].Name+TEXT(" 영지   ·   ")+Body;
		if (S.Reopens>M.Round) Action=Num(S.Reopens-M.Round)+TEXT("턴 후 다시 방문 가능");
		else if (S.Taken) Action=TEXT("탐사 완료");
		else if (S.Estate() && !S.Guards) Action=TEXT("클릭  영지 정보");
		else if (!M.Available(Id)) Action=TEXT("탐사 중");
		else if (RealmUI.Hero<0) Action=TEXT("클릭  상세 정보     영웅을 선택해 방문");
		else Action=S.Guards ? TEXT("우클릭  이동 후 전투 준비") : TEXT("우클릭  이동 후 탐사");
	}
	RealmTooltip(B.Min.X,B.Min.Y,B.GetSize().X,B.GetSize().Y,MoveTemp(Title),MoveTemp(Body),MoveTemp(Action));
}

void AEWFrontierHUD::RealmDrawTooltip()
{
	using namespace EW::Frontier::HUD;
	const int Index=RealmUI.HitIndex(Mouse);
	if (Index>=0)
	{
		const auto& Hit=RealmUI.Targets[Index];
		if (Hit.Action==RA::Object) RealmMapTooltip(Hit);
		else if (RealmTip.Title.IsEmpty())
		{
			if (Hit.Action==RA::Back) RealmTip.Title=TEXT("이전 화면   ·   Esc");
			if (Hit.Action==RA::Map && Hit.Bounds.GetSize().X<80) RealmTip.Title=TEXT("세계 지도로 돌아가기");
			if (Hit.Action==RA::Settings) RealmTip.Title=TEXT("설정과 조작법");
			if (Hit.Action==RA::Character) RealmTip.Title=TEXT("영웅 정보와 장비");
		}
	}
	if (RealmTip.Title.IsEmpty()) return;
	const auto Title=RealmLines(RealmTip.Title,21,404);
	const auto Body=RealmLines(RealmTip.Body,18,404);
	const auto Action=RealmLines(RealmTip.Action,18,404);
	float W=164;
	for (const auto& Row:Title) W=FMath::Max(W,LabelWidth(Row,21)+40);
	for (const auto* Rows:{&Body,&Action})
		for (const auto& Row:*Rows) W=FMath::Max(W,LabelWidth(Row,18)+40);
	const float H=26+Title.Num()*30+Body.Num()*26+(Action.IsEmpty() ? 0 : 12+Action.Num()*26);
	// Prefer the side facing the board, leaving the cursor and the hovered icon visible.
	const float X=FMath::Clamp(float(Mouse.X+(Mouse.X+22+W<1588 ? 22 : -22-W)),12.f,1588-W);
	const float Y=FMath::Clamp(float(Mouse.Y+(Mouse.Y+18+H<888 ? 18 : -18-H)),12.f,888-H);
	Plate(X+4,Y+6,W,H,Ink(0x03070e,.55f),Ink(0x03070e,.3f),8);
	Plate(X,Y,W,H,Base,Border,8);
	float RowY=Y+28;
	for (const auto& Row:Title) { Label(X+20,RowY,Row,21,Gold); RowY+=30; }
	for (const auto& Row:Body) { Label(X+20,RowY,Row,18,Paper); RowY+=26; }
	if (Action.IsEmpty()) return;
	Rect(X+20,RowY-10,W-40,1,Rule);
	RowY+=12;
	for (const auto& Row:Action) { Label(X+20,RowY,Row,18,Ally); RowY+=26; }
}

#if !UE_BUILD_SHIPPING
void AEWFrontierHUD::RealmInterfaceChecks()
{
	using namespace EW::Frontier::HUD;
	static int Frame=0;
	auto& M=Board->Realm.GetValue();
	auto Capture=[](const TCHAR* Name)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name,false,false);
	};
	auto Center=[this](RA Action,int Id=INDEX_NONE)
	{
		for (const auto& Hit:RealmUI.Targets)
			if (Hit.Action==Action && (Id<0 || Hit.A==Id)) return Hit.Bounds.GetCenter();
		ensureAlwaysMsgf(false,TEXT("Interface action %d unavailable on frame %d"),int(Action),Frame);
		return FVector2D(-1,-1);
	};
	auto Click=[&](RA Action,int Id=INDEX_NONE)
	{
		RealmInput(EKeys::LeftMouseButton,Center(Action,Id));
		Mouse={-1,-1};
	};
	auto Pixel=[&](FVector2D At) { return FVector2D(Left,Top)+At*Scale; };
	if (M.Transition.Active()) return;
	switch (++Frame)
	{
	case 5:
		ensureAlways(M.Title);
		Click(RA::NewRun);
		break;
	case 9:
	{
		ensureAlways(!M.Title && RealmUI.Hero==0 && RealmUI.Page==RP::Map && M.Round==1);
		ensureAlways(!BeginMapPress(Pixel({1300,38})) && !BeginMapPress(Pixel({800,785})));
		ensureAlways(BeginMapPress(Pixel({810,410})));
		CancelMapPress();
		for (const auto& LineText:RealmLines(TEXT("브랜포드 왕립 연합군    전투 마법과 장비\n아주긴빈칸없는유닛명도보입니다"),19,137))
			ensureAlways(LabelWidth(LineText,19)<=137);
		Capture(TEXT("InterfaceStart.png"));
		Mouse={270,37};
		break;
	}
	case 10:
		ensureAlways(RealmTip.Title==TEXT("연구"));
		Capture(TEXT("InterfaceResources.png"));
		RealmInput(EKeys::Escape);
		break;
	case 11:
		ensureAlways(bRealmSettings && RealmTip.Title.IsEmpty() && RealmUI.HitIndex(Mouse)<0);
		RealmInput(EKeys::RightMouseButton,Mouse);
		break;
	case 12:
		ensureAlways(!bRealmSettings && RealmTip.Title==TEXT("연구"));
		Mouse=Screen(M.Cities[0].At);
		break;
	case 13:
		ensureAlways(RealmTip.Title.Contains(M.Cities[0].Name));
		Capture(TEXT("InterfaceTownHint.png"));
		Mouse=Center(RA::VisitTown);
		break;
	case 14:
		Capture(TEXT("InterfaceVisit.png"));
		Click(RA::VisitTown);
		M.Tick(3);
		break;
	case 15:
		ensureAlways(RealmUI.Page==RP::Exchange && M.Visitor(0,0)==0);
		Capture(TEXT("InterfaceExchange.png"));
		Mouse=Center(RA::GarrisonCard,0);
		break;
	case 16:
		Capture(TEXT("InterfaceTroops.png"));
		RealmInput(EKeys::LeftMouseButton,Mouse);
		RealmRelease(Pixel(Mouse));
		ensureAlways(RealmUI.Split.Picked);
		Mouse=Center(RA::ArmySlot,0);
		break;
	case 17:
		Capture(TEXT("InterfacePick.png"));
		RealmInput(EKeys::RightMouseButton,Mouse);
		ensureAlways(RealmUI.Split.Amount>0);
		Mouse={-1,-1};
		break;
	case 18:
		Capture(TEXT("InterfaceSplit.png"));
		RealmInput(EKeys::Escape);
		ensureAlways(!RealmUI.Split.Active() && !M.Leaders[0].Total());
		break;
	case 19:
		RealmInput(EKeys::LeftMouseButton,Center(RA::GarrisonCard,0));
		RealmRelease(Pixel(Center(RA::ArmySlot,0)));
		ensureAlways(RealmUI.Split.Amount>0);
		break;
	case 20: Click(RA::Transfer); break;
	case 21:
		ensureAlways(M.Leaders[0].Total()>0);
		Capture(TEXT("InterfaceTransferred.png"));
		Click(RA::Back); break;
	case 22:
		ensureAlways(RealmUI.Hero==0 && RealmUI.Page==RP::Map);
		Mouse={1188,492};
		break;
	case 23:
		Capture(TEXT("InterfaceHero.png"));
		RealmInput(EKeys::Tab);
		ensureAlways(RealmUI.Hero==0 && RealmUI.Site<0 && !RealmUI.FocusTown);
		Mouse={-1,-1};
		break;
	case 24: Click(RA::Character); break;
	case 25: Capture(TEXT("InterfaceCharacter.png")); Click(RA::Back); break;
	case 26: Click(RA::Forecast); break;
	case 27: Capture(TEXT("InterfaceForecast.png")); RealmInput(EKeys::Escape); break;
	case 28:
		ensureAlways(RealmUI.Page==RP::Map);
		RealmInput(EKeys::LeftMouseButton,Screen(M.Cities[0].At));
		Mouse={-1,-1};
		break;
	case 29: Capture(TEXT("InterfaceSelectTown.png")); Click(RA::OpenCity); break;
	case 30: Capture(TEXT("InterfaceCity.png")); Click(RA::Recruit); break;
	case 31:
		ensureAlways(RealmUI.Page==RP::Recruit);
		Capture(TEXT("InterfaceRecruit.png")); RealmInput(EKeys::Escape); break;
	case 32: ensureAlways(RealmUI.Page==RP::City); RealmInput(EKeys::Escape); break;
	case 33:
		ensureAlways(RealmUI.Page==RP::Map && RealmUI.FocusTown);
		UE_LOG(LogTemp,Display,TEXT("INTERFACE-CHECKS map, modal, first visit, selection, drag, cancellation, transfer and return verified"));
		break;
	case 34: FPlatformMisc::RequestExit(false); break;
	}
}
#endif
