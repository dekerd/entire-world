#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Layout/SSpacer.h"

void AEWFrontierHUD::EndPlay(const EEndPlayReason::Type Reason)
{
	SetTownMusic(INDEX_NONE);
	if (bCustomPointer)
	{
		if (PlayerOwner) PlayerOwner->CurrentMouseCursor=EMouseCursor::Default;
		if (auto* Viewport=GetWorld()->GetGameViewport())
			Viewport->SetSoftwareCursorWidget(EMouseCursor::Custom,TSharedPtr<SWidget>());
	}
	Super::EndPlay(Reason);
}

void AEWFrontierHUD::DrawPointer(EPointer Shape)
{
	using namespace EW::Frontier::HUD;
	auto Type=EMouseCursor::Custom;
	switch (Shape)
	{
	case EPointer::Default: Type=EMouseCursor::Default; break;
	case EPointer::Button: Type=EMouseCursor::Hand; break;
	case EPointer::Grab: Type=EMouseCursor::GrabHand; break;
	case EPointer::Pan: Type=EMouseCursor::GrabHandClosed; break;
	case EPointer::Move: Type=EMouseCursor::CardinalCross; break;
	case EPointer::Blocked: Type=EMouseCursor::SlashedCircle; break;
	default: break;
	}
	// The HUD paints the glyph at the same projected point used by HitIndexAt.
	// Keep a mapped software cursor so Slate preserves absolute coordinates during capture.
	if (Type==EMouseCursor::Custom && !bCustomPointer)
	{
		auto* Viewport=GetWorld()->GetGameViewport();
		if (Viewport && Viewport->GetIsUsingSoftwareCursorWidgets() && !Viewport->HasSoftwareCursor(EMouseCursor::Custom))
		{
			Viewport->SetSoftwareCursorWidget(EMouseCursor::Custom,SNew(SSpacer));
			bCustomPointer=true;
		}
		else Type=EMouseCursor::Hand;
	}
	if (PlayerOwner->CurrentMouseCursor!=Type)
	{
		PlayerOwner->CurrentMouseCursor=Type;
		if (FSlateApplication::IsInitialized()) FSlateApplication::Get().QueryCursor();
	}
	if (Type!=EMouseCursor::Custom) return;
	const float X=Mouse.X, Y=Mouse.Y;
	auto Stroke=[&](float A,float B,float C,float D,FLinearColor Color,float Weight)
	{
		Line(X+A,Y+B,X+C,Y+D,Dark,Weight+3);
		Line(X+A,Y+B,X+C,Y+D,Color,Weight);
	};
	if (Shape==EPointer::AimSpell)
	{
		for (int S : {-1,1})
		{
			Stroke(0,6*S,0,16*S,Paper,2);
			Stroke(6*S,0,16*S,0,Paper,2);
		}
		Disc(X,Y,3,Dark);
		Disc(X,Y,1.6f,Gold);
		return;
	}
	if (Shape==EPointer::Attack)
	{
		Stroke(16,16,29,29,Enemy,4);
		Stroke(3,3,20,20,Paper,6);
		Line(X,Y,X+18,Y+18,Gold,2);
		Stroke(12,25,25,12,Gold,4);
		Disc(X+29,Y+29,5,Dark);
		Gem(X+29,Y+29,3,Enemy);
		return;
	}
	Stroke(1,1,6,18,Paper,3);
	Stroke(1,1,18,6,Paper,3);
	Line(X+3,Y+3,X+13,Y+13,Gold,5);
	Disc(X+22,Y+22,15,Dark);
	Disc(X+22,Y+22,13,Shape==EPointer::Hero ? Ally : Gold);
	Disc(X+22,Y+22,11.5f,Base);
	if (Shape==EPointer::Hero)
	{
		Line(X+15,Y+20,X+17,Y+26,Gold,3);
		Line(X+17,Y+26,X+22,Y+17,Gold,3);
		Line(X+22,Y+17,X+27,Y+26,Gold,3);
		Line(X+27,Y+26,X+29,Y+20,Gold,3);
		Line(X+16,Y+28,X+28,Y+28,Ally,2);
	}
	else if (Shape==EPointer::City)
	{
		Rect(X+15,Y+19,14,10,Gold);
		for (int I=0; I<3; ++I) Rect(X+15+I*5,Y+15,4,5,Gold);
		Disc(X+22,Y+25,3,Dark);
		Rect(X+19,Y+25,6,5,Dark);
	}
	else if (Shape==EPointer::Drop)
	{
		Line(X+15,Y+22,X+20,Y+27,Ally,3);
		Line(X+20,Y+27,X+29,Y+17,Ally,3);
	}
	else Gem(X+22,Y+22,8,Ally);
}
