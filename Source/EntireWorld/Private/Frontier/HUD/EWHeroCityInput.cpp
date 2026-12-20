#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDViews.h"

using namespace EW::Frontier;

// -1 is the city's stack. Other negative values are outside the transfer surface.
int32 AEWFrontierHUD::TroopSlot(FVector2D P) const
{
	const int I=HitIndexAt(P);
	if (I<MapHitCount) return -2;
	if (Hits[I].Action==EOrder::Transfer) return -1;
	return Hits[I].Action==EOrder::Recipient ? Hits[I].Index : -2;
}

int32 AEWFrontierHUD::DropCount(const HUD::FHeroCity& View,int32 HeroId) const
{
	if (!Troops || !View.Town.Friendly || Troops->City!=View.Source) return 0;
	const auto* R=View.Recipient(HeroId);
	if (!R || !R->Nearby) return 0;
	if (Troops->FromHero<0) return FMath::Clamp(R->Limit,0,Troops->Count);
	return HeroId==Troops->FromHero ? -FMath::Min(Troops->Count,R->Available) : 0;
}

void AEWFrontierHUD::DropTroops(FVector2D P)
{
	const int To=TroopSlot(P);
	const int From=Troops->FromHero;
	if (!InDialog() || InteractionCity!=Board->Session.View().Chosen() || To<-1 || (To<0)==(From<0)) return;
	const int Id=To<0 ? From : To;
	auto& Session=Board->Session;
	const int Delta=DropCount(HUD::ReadInteraction(Session.View(),InteractionCity),Id);
	if (Delta && (Session.View().Leader().Id==Id || Session.Submit(EOrder::Recipient,Id)))
		Session.Submit(EOrder::Transfer,Delta);
}

bool AEWFrontierHUD::BeginTroopPress(FVector2D P)
{
	const int From=TroopSlot(P);
	if (From>=-1)
	{
		const auto View=HUD::ReadInteraction(Board->Session.View(),InteractionCity);
		const auto* R=View.Recipient(From);
		const int Stack=From<0 ? View.Town.Guard : R && R->Nearby ? R->Available : 0;
		const bool Half=PlayerOwner->IsInputKeyDown(EKeys::LeftShift) || PlayerOwner->IsInputKeyDown(EKeys::RightShift);
		if (Stack>0) Troops=FTroopDrag{View.Source,From,Stack,Half ? FMath::Max(1,Stack/2) : Stack};
		return true;
	}
	return false;
}

void AEWFrontierHUD::OpenInteraction(int32 City)
{
	const auto& M=Board->Session.View();
	if (!M.Legions() || !M.Towns().IsValidIndex(City) || !M.Map().Known(M.Towns()[City].At)) return;
	const bool Friendly=M.Towns()[City].Friendly;
	const bool Changed=Friendly && City!=M.Chosen();
	if (Changed && !Board->Session.Submit(EOrder::Pick,City)) return;
	if (Changed && CityOpen()) Deselect();
	InteractionCity=City;
	bExchange=Friendly;
	bMiniDrag=false;
	CancelMapPress();
	Hits.Reset();
	MapHitCount=0;
}

void AEWFrontierHUD::CloseInteraction()
{
	Troops.Reset();
	if (!InDialog()) return;
	InteractionCity=INDEX_NONE;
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
			const int Limit=DropCount(HUD::ReadInteraction(Board->Session.View(),InteractionCity),TroopSlot(Mouse));
			if (Limit>0) Troops->Count=Limit;
			Troops->Count=FMath::Clamp(Troops->Count+(Key==EKeys::MouseScrollUp ? 1 : -1),1,Troops->Stack);
		}
		return;
	}
	if (Key==EKeys::Escape || Key==EKeys::RightMouseButton || Key==EKeys::G) { CloseInteraction(); return; }
	if (Key!=EKeys::LeftMouseButton) return;
	float X,Y;
	if (!Pointer && PlayerOwner->GetMousePosition(X,Y)) Pointer=FVector2D((X-Left)/Scale,(Y-Top)/Scale);
	const auto P=Pointer.Get(Mouse);
	const int I=HitIndexAt(P);
	if (I<0)
	{
		if (!FBox2D({360,238},{1240,662}).IsInsideOrOn(P)) CloseInteraction();
		return;
	}
	const auto& Click=Hits[I];
	if (Click.Action==EOrder::Close) { CloseInteraction(); return; }
	if (Click.Action!=EOrder::Visit) return;
	auto& Session=Board->Session;
	const auto View=HUD::ReadInteraction(Session.View(),InteractionCity);
	const auto* R=View.Recipient(Click.Index);
	if (!R || R->Hero->Busy() || (View.Town.Friendly && R->Nearby)) return;
	if (Session.Submit(EOrder::Recipient,Click.Index) && Session.Submit(EOrder::Visit,-1,View.Town.At)) Deselect();
}
