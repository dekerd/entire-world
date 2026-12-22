#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"

using namespace EW::Frontier;
using RA=EW::Frontier::HUD::ERealmAction;
using RP=EW::Frontier::HUD::ERealmPage;

#if !UE_BUILD_SHIPPING
// Compare labels within one visible surface. A tooltip or modal can mask a lower layer.
static void TraceRealmLayer()
{
	static const bool Audit=FParse::Param(FCommandLine::Get(),TEXT("EWLayoutAudit"));
	if (Audit) UE_LOG(LogTemp,Display,TEXT("EW-LAYER %llu"),uint64(GFrameCounter));
}
#endif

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
	if (!Text.Contains(TEXT("\n")) && LabelWidth(Text,Size)<=Width)
	{
		Label(X,Y,Text,Size,Tint,Align);
		return;
	}
	const auto Lines=RealmLines(Text,Size,Width);
	const float Pitch=Size+6;
	for (int I=0;I<Lines.Num();++I)
		Label(X,Y+(I-(Lines.Num()-1)*.5f)*Pitch,Lines[I],Size,Tint,Align);
}

void AEWFrontierHUD::RealmLayer()
{
#if !UE_BUILD_SHIPPING
	TraceRealmLayer();
#endif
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
		Body=FString::Printf(TEXT("병력 %d / %d명    이동력 %s / %d"),H.Total(),H.Capacity(),*Tenths(H.Reach()/FCommander::StepDistance),H.MaxMovement());
		Action=B.Min.Y>=692 ? TEXT("클릭  영웅 찾기     두 번 클릭  영웅 정보") : TEXT("클릭  선택     두 번 클릭  영웅 정보");
		if (M.HasHero(RealmUI.Hero) && RealmUI.Hero!=Id)
		{
			const auto& From=M.Leaders[RealmUI.Hero];
			const bool Together=M.Together(RealmUI.Hero,Id);
			if (!M.CanMeet(RealmUI.Hero,Id)) Body+=TEXT("\n이동이 끝나면 만날 수 있습니다.");
			else if (Together) Action=TEXT("우클릭  ")+From.Name+TEXT("과 병력 교환");
			else if (!From.Movement) Body+=TEXT("\n")+From.Name+TEXT("  ·  이동력 소진");
			else
			{
				const auto Path=M.RouteTo(RealmUI.Hero,H.At);
				if (!Path.Reachable) Body+=TEXT("\n통행 불가   ·   다른 곳에서 만나세요.");
				else
				{
					Body+=TEXT("\n합류에 필요한 이동력  ")+Tenths(Path.Cost()/FCommander::StepDistance);
					Action=Path.Cost()<=From.Reach()+.0001 ? TEXT("우클릭  이동 후 병력 교환") : TEXT("우클릭  오늘 갈 수 있는 곳까지 이동");
				}
			}
		}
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
			Action=!C.Friendly ? TEXT("우클릭  공성 준비") : !H.Movement && !M.AtCity(Id,H.At) ?
				TEXT("이동력 소진") : TEXT("우클릭  방문 후 병력 교환");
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
		if (S.Estate() && S.City>=0 && (M.Cities[S.City].Friendly || M.Territory.Known(M.Cities[S.City].At)))
			Body=M.Cities[S.City].Name+TEXT(" 영지   ·   ")+Body;
		if (S.Reopens>M.Round) Action=Num(S.Reopens-M.Round)+TEXT("턴 후 다시 방문 가능");
		else if (S.Taken) Action=TEXT("탐사 완료");
		else if (S.Estate() && !S.Guards) Action=TEXT("클릭  영지 정보");
		else if (!M.Available(Id)) Action=TEXT("탐사 중");
		else if (RealmUI.Hero<0) Action=TEXT("클릭  상세 정보     영웅을 선택해 방문");
		else if (M.Leaders[RealmUI.Hero].Site>=0 || M.Leaders[RealmUI.Hero].Delivering) Action=TEXT("다른 임무 진행 중");
		else if (!M.Leaders[RealmUI.Hero].Movement && !M.ExplorePoint(Id,M.Leaders[RealmUI.Hero].At).Equals(M.Leaders[RealmUI.Hero].At,.0001)) Action=TEXT("이동력 소진");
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
			RealmTip.Bounds=Hit.Bounds;
			if (Hit.Action==RA::Back) RealmTip.Title=TEXT("이전 화면   ·   Esc");
			if (Hit.Action==RA::Map) RealmTip.Title=TEXT("열린 창을 모두 닫고 지도로 돌아가기");
			if (Hit.Action==RA::Settings) RealmTip.Title=TEXT("설정과 조작법");
			if (Hit.Action==RA::Character) RealmTip.Title=TEXT("영웅 정보와 장비");
		}
	}
	if (RealmTip.Title.IsEmpty()) return;
#if !UE_BUILD_SHIPPING
	TraceRealmLayer();
#endif
	const auto Title=RealmLines(RealmTip.Title,21,404);
	const auto Body=RealmLines(RealmTip.Body,18,404);
	const auto Action=RealmLines(RealmTip.Action,18,404);
	float W=164;
	for (const auto& Row:Title) W=FMath::Max(W,LabelWidth(Row,21)+40);
	for (const auto* Rows:{&Body,&Action})
		for (const auto& Row:*Rows) W=FMath::Max(W,LabelWidth(Row,18)+40);
	const float H=26+Title.Num()*30+Body.Num()*26+(Action.IsEmpty() ? 0 : 12+Action.Num()*26);
	// Anchor to the control, so moving within it never moves the panel across the pointer.
	const auto& B=RealmTip.Bounds;
	const auto C=B.GetCenter();
	const bool Above=B.Min.Y-H>=24;
	const bool Vertical=B.GetSize().X>=180 || B.Max.Y<=77 || B.Min.Y>=692;
	const bool Beside=!Vertical || (!Above && B.Max.Y+H+24>900);
	const float X=FMath::Clamp(float(Beside ? (B.Max.X+W+28<=1600 ? B.Max.X+16 : B.Min.X-W-16) : C.X-W/2),12.f,1588-W);
	const float Y=FMath::Clamp(float(Beside ? C.Y-H/2 : Above ? B.Min.Y-H-12 : B.Max.Y+12),12.f,888-H);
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
