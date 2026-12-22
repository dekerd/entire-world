#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"

using namespace EW::Frontier;

void AEWFrontierHUD::RealmGearIndex()
{
	using namespace EW::Frontier::HUD;
	using A=ERealmAction;
	using G=EHeroGear;
	const auto& M=Board->Realm.GetValue();
	if (!M.HasHero(RealmUI.Hero)) { RealmUI.CloseWindow(true); return; }
	const auto& H=M.Leaders[RealmUI.Hero];
	constexpr int Parts=int(EKitSlot::Count);
	int Totals[Parts]={}, Owned[Parts]={}, Held=0;
	TArray<G,TInlineAllocator<int(G::Count)>> ShownItems;
	for (int I=0;I<int(G::Count);++I)
	{
		const auto Item=G(I);
		const int Part=int(FHeroCard::Slot(Item));
		++Totals[Part];
		if (H.Owns(Item)) { ++Owned[Part]; ++Held; }
		if (Part==RealmUI.PartPick) ShownItems.Add(Item);
	}
	if (ShownItems.IsEmpty()) { RealmUI.CloseWindow(); return; }
	Sheet(97,106,1406,725,Gold);
	CommanderPortrait(RealmUI.Hero,180,166,34,Gold);
	Label(240,165,TEXT("장비 도감"),28,Paper);
	Label(467,165,H.Name+TEXT(" 보유    ")+Num(Held)+TEXT(" / ")+Num(int(G::Count)),20,Ally);
	Label(990,165,TEXT("장비를 누르면 설명이 고정됩니다."),17,Muted,1);
	RealmButton(1251,143,198,46,TEXT("장비로 돌아가기"),A::Back);
	for (int I=0;I<Parts;++I)
	{
		const FString Tab=FString(FHeroCard::SlotName(EKitSlot(I)))+TEXT("    ")+Num(Owned[I])+TEXT(" / ")+Num(Totals[I]);
		RealmButton(145+219*I,211,210,51,Tab,A::GearIndex,I,0,0,true,I==RealmUI.PartPick);
	}

	// Hover only previews. Actions are always bound to an explicitly selected item
	// or to the first item on a newly opened tab.
	if (RealmUI.CatalogPick<0 || RealmUI.CatalogPick>=int(G::Count) || !ShownItems.Contains(G(RealmUI.CatalogPick)))
		RealmUI.CatalogPick=int(ShownItems[0]);
	const auto Pinned=G(RealmUI.CatalogPick);
	G Shown=Pinned;
	Rect(959,290,1,493,Rule);
	for (int I=0;I<ShownItems.Num();++I)
	{
		const auto Item=ShownItems[I];
		const auto Entry=FHeroCard::Gear(Item);
		const float X=145+404*(I%2), Y=289+83*(I/2);
		constexpr float W=392, Height=75;
		const bool Over=FBox2D({X,Y},{X+W,Y+Height}).IsInside(Mouse);
		if (Over) Shown=Item;
		const auto Edge=Over ? Ally : Pinned==Item ? Gold : H.Owns(Item) ? Border : Rule;
		Plate(X,Y,W,Height,Over ? Ink(0x173642) : Pinned==Item ? Ink(0x1b3041) : Well,Edge,6);
		HeroCardArt(Entry,X+43,Y+37,57);
		Label(X+86,Y+37,Entry.Title(),19,H.Owns(Item) ? Paper : Muted);
		Label(X+337,Y+37,H.Wears(Item) ? TEXT("장착 중") : H.Owns(Item) ? TEXT("배낭") : TEXT("미보유"),
			16,H.Wears(Item) ? Ally : H.Owns(Item) ? Gold : Muted,1);
		RealmButton(X,Y,W,Height,{},A::BrowseGear,int(Item));
	}
	constexpr float Mid=1211;
	const auto Card=FHeroCard::Gear(Shown);
	HeroCardArt(Card,Mid,365,137);
	Label(Mid,469,Card.Title(),27,Gold,1);
	HeroDetail(Mid,522,Card.Effect(),22,19,Paper);
	Rect(996,566,429,1,Rule);
	HeroDetail(Mid,609,FHeroCard::FindAt(Shown),23,18,Ally);
	const bool Has=H.Owns(Shown);
	const bool Locate=!Has && M.CanLocateGear(Shown);
	FString Note=Card.Hint();
	if (!Has && Shown>=G::Discovery)
	{
		const int Site=M.GearSite(Shown);
		if (!M.Sites.IsValidIndex(Site)) Note=TEXT("이번 원정에는 이 장소가 없습니다.");
		else if (!M.Territory.Known(M.Sites[Site].At)) Note=TEXT("아직 발견하지 못한 장소입니다.");
		else if (M.Sites[Site].Taken) Note=TEXT("이미 이곳의 보상을 받았습니다.");
		else if (M.Sites[Site].Reopens>M.Round)
			Note=Num(M.Sites[Site].Reopens-M.Round)+TEXT("일 뒤 다시 도전할 수 있습니다.");
		else if (!Locate) Note=TEXT("지금은 이 장소를 방문할 수 없습니다.");
		else if (Shown<G::Fang) Note=TEXT("즉시 보상과 장비 중 하나만 얻을 수 있습니다.");
		for (int I=0;I<M.HeroCount;++I)
			if (M.Leaders[I].Owns(Shown)) { Note=M.Leaders[I].Name+TEXT(" 보유 중"); break; }
	}
	HeroDetail(Mid,669,Note,24,16,Muted);
	const bool Ready=Shown==Pinned && (Has || Locate);
	const FString Action=Shown!=Pinned ? TEXT("장비를 눌러 선택하세요") : Has ? TEXT("내 장비에서 보기") :
		Locate ? TEXT("지도에서 보기") : Shown<G::Discovery ? TEXT("레벨업 또는 전리품에서 등장") : TEXT("표시할 위치 없음");
	RealmButton(1009,716,402,55,Action,Has ? A::InspectOwned : A::LocateGear,int(Shown),RealmUI.Hero,0,Ready,true);
}
