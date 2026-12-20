#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDViews.h"
#include "EWHUDStyle.h"

using namespace EW::Frontier;

// -1 is the city's stack. Other negative values are outside the transfer surface.
int32 AEWFrontierHUD::TroopSlot(FVector2D P) const
{
	const int I=HitIndexAt(P);
	if (I<MapHitCount) return -2;
	if (Hits[I].Action==EOrder::CityStack) return -1;
	return Hits[I].Action==EOrder::HeroStack ? Hits[I].Index : -2;
}

int32 AEWFrontierHUD::DropCount(const HUD::FHeroCity& View,int32 HeroId) const
{
	if (!Troops || !View.Town.Friendly || Troops->City!=View.Source) return 0;
	if (View.Hero.Id!=HeroId || !View.Nearby) return 0;
	if (Troops->FromHero<0) return FMath::Clamp(View.Limit,0,Troops->Count);
	return HeroId==Troops->FromHero ? -FMath::Min(Troops->Count,View.Available) : 0;
}

void AEWFrontierHUD::DropTroops(FVector2D P)
{
	const int To=TroopSlot(P);
	const int From=Troops->FromHero;
	if (!ValidInteraction() || !Interaction || !Interaction->Friendly || To<-1 || (To<0)==(From<0)) return;
	const int Id=To<0 ? From : To;
	auto& Session=Board->Session;
	const int Delta=DropCount(HUD::ReadInteraction(Session.View(),*Interaction),Id);
	if (Delta) Session.Exchange(*Interaction,Delta);
}

bool AEWFrontierHUD::BeginTroopPress(FVector2D P)
{
	const int From=TroopSlot(P);
	if (From>=-1)
	{
		const auto View=HUD::ReadInteraction(Board->Session.View(),*Interaction);
		const int Stack=From<0 ? View.Town.Guard : From==View.Hero.Id ? View.Available : 0;
		const bool Half=PlayerOwner->IsInputKeyDown(EKeys::LeftShift) || PlayerOwner->IsInputKeyDown(EKeys::RightShift);
		if (Stack>0) Troops=FTroopDrag{View.Source,From,Stack,Half ? FMath::Max(1,Stack/2) : Stack};
		return true;
	}
	return false;
}

bool AEWFrontierHUD::ValidInteraction() const
{
	if (!Board.IsValid() || Board->Generation!=InteractionGeneration) return false;
	const auto& M=Board->Session.View();
	if (InTown() && (!M.Towns().IsValidIndex(TownId) || M.Chosen()!=TownId ||
		!M.Towns()[TownId].Friendly || M.Encounter().Active() || HUD::Ended(M.Phase()))) return false;
	return Interaction ? Interaction->Matches(M) : InTown();
}

void AEWFrontierHUD::OpenTown(int32 City)
{
	const auto& M=Board->Session.View();
	if (!M.Legions() || M.Encounter().Active() || HUD::Ended(M.Phase()) ||
		!M.Towns().IsValidIndex(City) || !M.Towns()[City].Friendly || !Board->Session.Submit(EOrder::Pick,City)) return;
	Inspect(ESubject::City,City);
	TownId=City;
	InteractionGeneration=Board->Generation;
	if (M.Leader().Visiting(M.Towns()[City])) Interaction=FHeroCityPair{M.Leader().Id,City,true};
	bMiniDrag=false;
	CancelMapPress();
	Inspecting.Reset();
	UnitHits.Reset();
	Hits.Reset();
	MapHitCount=0;
}

void AEWFrontierHUD::OpenInteraction(int32 City)
{
	const auto& M=Board->Session.View();
	if (!M.Towns().IsValidIndex(City)) return;
	const FHeroCityPair Pair{M.Leader().Id,City,M.Towns()[City].Friendly};
	if (!Pair.Matches(M)) return;
	if (Pair.Friendly)
	{
		OpenTown(City);
		if (TownId!=City) return;
		bVisitRequested=true;
		Interaction=Pair;
		return;
	}
	Interaction=Pair;
	InteractionGeneration=Board->Generation;
	bMiniDrag=false;
	CancelMapPress();
	Inspecting.Reset();
	UnitHits.Reset();
	Hits.Reset();
	MapHitCount=0;
}

void AEWFrontierHUD::CloseInteraction()
{
	Troops.Reset();
	if (!InDialog()) return;
	if (InTown())
	{
		TownId=INDEX_NONE;
		bVisitRequested=false;
		bPanel=false;
		SubjectId=INDEX_NONE;
		SetTownMusic(INDEX_NONE);
	}
	Interaction.Reset();
	Inspecting.Reset();
	UnitHits.Reset();
	Hits.Reset();
	MapHitCount=0;
}

void AEWFrontierHUD::InteractionCommand(FKey Key,TOptional<FVector2D> Pointer)
{
	if (Troops)
	{
		if (Key==EKeys::RightMouseButton || Key==EKeys::Escape) Troops.Reset();
		else if (Key==EKeys::MouseScrollUp || Key==EKeys::MouseScrollDown)
		{
			const int Limit=DropCount(HUD::ReadInteraction(Board->Session.View(),*Interaction),TroopSlot(Mouse));
			if (Limit>0) Troops->Count=Limit;
			Troops->Count=FMath::Clamp(Troops->Count+(Key==EKeys::MouseScrollUp ? 1 : -1),1,Troops->Stack);
		}
		return;
	}
	if (Key==EKeys::Escape || Key==EKeys::RightMouseButton || (!InTown() && Key==EKeys::G)) { CloseInteraction(); return; }
	if (InTown() && Key!=EKeys::LeftMouseButton)
	{
		if (Key==EKeys::G) return;
		if (Key==EKeys::Q || Key==EKeys::B || Key==EKeys::SpaceBar || Key==EKeys::Tab || Key==EKeys::H ||
			Key==EKeys::One || Key==EKeys::Two || Key==EKeys::Three || Key==EKeys::Four)
			WorldCommand(Key,Pointer);
		return;
	}
	if (Key!=EKeys::LeftMouseButton) return;
	float X,Y;
	if (!Pointer && PlayerOwner->GetMousePosition(X,Y)) Pointer=FVector2D((X-Left)/Scale,(Y-Top)/Scale);
	const auto P=Pointer.Get(Mouse);
	const int I=HitIndexAt(P);
	if (I<0)
	{
		if (!InTown() && !HUD::SiegeBounds.IsInsideOrOn(P)) CloseInteraction();
		return;
	}
	const auto Click=Hits[I];
	if (InTown())
	{
		switch (Click.Action)
		{
		case EOrder::TownAudio:
			bTownMuted=!bTownMuted;
			SetTownMusic(Board->Session.View().Towns()[TownId].Family);
			return;
		case EOrder::Assign:
		{
			if (!Interaction) return;
			const auto View=HUD::ReadInteraction(Board->Session.View(),*Interaction);
			if (View.Nearby && View.Limit>0) Board->Session.Exchange(*Interaction,View.Limit);
			return;
		}
		case EOrder::Grow: case EOrder::Wall: case EOrder::Watch: case EOrder::School:
		case EOrder::Pace: case EOrder::Help:
			ExecuteOrder(Click.Action,Click.Index,{});
			return;
		default: break;
		}
	}
	if (Click.Action==EOrder::Close) { CloseInteraction(); return; }
	if (Interaction && Click.Action==EOrder::Visit && Click.Index==Interaction->Hero && Board->Session.Visit(*Interaction)) Deselect();
}
