#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EW/Frontier/EWRealmStories.h"
#include "Engine/Texture2D.h"

using namespace EW::Frontier;

void AEWFrontierHUD::HeroCardArt(FHeroCard Card,float X,float Y,float Size)
{
	using namespace EW::Frontier::HUD;
	const int I=Card.Index;
	switch (Card.Kind)
	{
	case EHeroGift::Talent: RealmTile(TalentsArt,I,X,Y,Size); break;
	case EHeroGift::Spell: HeroPortrait(EHeroId(I),X,Y,Size*.46f,Ally); break;
	case EHeroGift::Supply: Icon(I==0 ? 8 : I+3,X,Y,Size); break;
	case EHeroGift::Gear:
		if (I<16) RealmTile(ArmoryArt,I,X,Y,Size,4,4);
		else if (I<int(EHeroGear::Discovery)) RealmTile(HeadwearArt,I-16,X,Y,Size,4,2);
		else
		{
			const int Badge=I==int(EHeroGear::EchoBell) ? FRealm::BellIcon : I==int(EHeroGear::Fang) ?
				FRealm::TreasureIcon+11 : FRealm::GiftIcon(EDiscovery(I-int(EHeroGear::Discovery)),true);
			RealmBadge(Badge,X,Y,Size);
		}
		break;
	}
}

// The text is centered on the supplied point. Break on Korean word boundaries
// first, so a two-line description keeps the same center as a short one.
void AEWFrontierHUD::HeroDetail(float X,float Y,const FString& Text,int Limit,float Size,FLinearColor Tint)
{
	if (Text.Len()<=Limit)
	{
		Label(X,Y,Text,Size,Tint,1);
		return;
	}
	int Split=Text.Len()/2;
	for (int D=0;D<Limit/2;++D)
	{
		if (Text[Split+D]==' ') { Split+=D; break; }
		if (Text[Split-D]==' ') { Split-=D; break; }
	}
	Label(X,Y-Size*.7f,Text.Left(Split),Size,Tint,1);
	Label(X,Y+Size*.7f,Text.Mid(Split).TrimStart(),Size,Tint,1);
}

void AEWFrontierHUD::RealmGiftCards()
{
	using namespace EW::Frontier::HUD;
	using A=ERealmAction;
	const auto& M=Board->Realm.GetValue();
	const int Claimant=RealmUI.PrizeHero;
	if (!M.HasHero(Claimant) || M.Leaders[Claimant].Growth.Pending.IsEmpty()) { RealmUI.CloseWindow(); return; }
	const auto& H=M.Leaders[Claimant];
	const auto& G=H.Growth;
	const auto& Claim=G.Pending[0];
	const auto Hand=G.Deal(M.HeroSeed,H.Id);
	const bool Level=Claim.Cause==EHeroSource::Level;
	Sheet(102,110,1396,700,Gold);
	CommanderPortrait(Claimant,199,184,41,Gold);
	Label(264,181,H.Name+TEXT("    /    ")+FHeroCard::Source(Claim.Cause),27,Paper);
	if (Level) Label(585,181,TEXT("Lv. ")+Num(Claim.Level),26,Gold);
	Label(1050,184,TEXT("세 가지 중 하나를 고르세요    ·    남은 보상 ")+Num(G.Pending.Num()),19,Gold,1);
	RealmButton(1321,159,125,48,TEXT("나중에"),A::Back);
	const TCHAR* Glimpse=nullptr;
	for (int I=0;I<Hand.Num();++I)
	{
		const auto& Card=Hand[I];
		const float X=150+I*437, Mid=X+213;
		const bool Over=FBox2D({X,254},{X+426,735}).IsInside(Mouse);
		const bool Gear=Card.Kind==EHeroGift::Gear, Talent=Card.Kind==EHeroGift::Talent;
		if (Over && Gear) Glimpse=Stories::Gear(M,EHeroGear(Card.Index));
		if (Over && Card.Kind==EHeroGift::Spell) Glimpse=Stories::Witness(EHeroId(Card.Index)).First;
		const auto Hue=Talent ? Ally : Card.Kind==EHeroGift::Spell ? Ink(0xbeb5ff) : Gold;
		Plate(X,254,426,481,Over ? Ink(0x192e3e) : Well,Over ? Hue : Border,10);
		FString Category=Card.Category();
		if (Talent) Category+=TEXT("   ·   ")+Num(G.Ranks[Card.Index]+1)+TEXT("단계");
		Label(Mid,291,Category,18,Hue,1);
		HeroCardArt(Card,Mid,389,134);
		Label(Mid,498,Card.Title(),26,Paper,1);
		HeroDetail(Mid,559,Card.Effect(),20,18,Hue);
		FString Note=Card.Hint(), Action=Talent ? TEXT("특성 강화") : TEXT("받기");
		if (Card.Kind==EHeroGift::Spell) Action=H.HasSecondSpell() ? TEXT("주문 배우기") : TEXT("배우고 준비하기");
		if (Gear)
		{
			const auto Current=H.ItemAt(FHeroCard::Slot(EHeroGear(Card.Index)));
			if (Current==EHeroGear::Count) Action=TEXT("바로 장착");
			else
			{
				const auto Worn=FHeroCard::Gear(Current);
				Action=TEXT("배낭에 보관");
				Note=FString(TEXT("현재   "))+Worn.Title()+TEXT("   ·   ")+Worn.Effect();
			}
		}
		HeroDetail(Mid,625,Note,24,15,Muted);
		RealmButton(X+32,665,362,49,Action,A::ChooseGift,I,Claimant,Claim.Number,M.CanOutfit(Claimant),Over);
	}
	Label(800,771,Glimpse ? Glimpse : TEXT("미뤄 둔 보상은 지도와 영웅 화면에서 같은 후보로 다시 열 수 있습니다."),Glimpse ? 19 : 17,Glimpse ? Paper : Muted,1);
}

void AEWFrontierHUD::RealmArmory()
{
	using namespace EW::Frontier::HUD;
	using A=ERealmAction;
	using G=EHeroGear;
	const auto& M=Board->Realm.GetValue();
	const auto& H=M.Leaders[RealmUI.Hero];
	Sheet(97,106,1406,725,Gold);
	CommanderPortrait(RealmUI.Hero,181,170,36,Gold);
	Label(244,167,H.Name+TEXT("의 장비"),28,Paper);
	Label(533,168,TEXT("장착   ")+Num(H.WornCount())+TEXT(" / 6"),20,Ally);
	Label(826,168,TEXT("최대 이동력   ")+Num(H.MaxMovement())+TEXT("      지도력   ")+Num(H.Capacity()),18,Muted,1);
	const int FocusPart=RealmUI.GearPick>=0 ? int(FHeroCard::Slot(G(RealmUI.GearPick))) : 0;
	RealmButton(1142,144,218,46,TEXT("부위별 장비 도감"),A::GearIndex,FocusPart);
	RealmButton(1392,144,57,46,TEXT("×"),A::Back);
	Rect(147,221,1303,1,Rule);
	Rect(965,247,1,529,Rule);
	G Hover=G::Count;
	const G Pinned=RealmUI.GearPick>=0 ? G(RealmUI.GearPick) : G::Count;
	auto ItemTile=[&](G Item,float X,float Y,int Part)
	{
		const bool Slot=Part>=0, Empty=Item==G::Count;
		const float W=Slot ? 253 : 70, Height=Slot ? 93 : 70;
		const bool Over=FBox2D({X,Y},{X+W,Y+Height}).IsInside(Mouse);
		if (Over && !Empty) Hover=Item;
		const auto Edge=Over ? Ally : Empty ? Rule : Pinned==Item ? Gold : Border;
		Plate(X,Y,W,Height,Over ? Ink(0x173642) : Well,Edge,6);
		if (Slot)
		{
			Label(X+91,Y+28,FHeroCard::SlotName(EKitSlot(Part)),16,Empty ? Muted : Gold);
			Label(X+91,Y+61,Empty ? FString(TEXT("획득처 보기")) : FHeroCard::Gear(Item).Title(),17,Empty ? Muted : Paper);
		}
		if (Empty)
		{
			Gem(X+45,Y+46,9,Rule);
			RealmButton(X,Y,W,Height,{},A::GearIndex,Part);
			return;
		}
		HeroCardArt(FHeroCard::Gear(Item),X+(Slot ? 45 : 35),Y+Height/2,Slot ? 68 : 59);
		RealmButton(X,Y,W,Height,{},A::PickGear,int(Item));
	};
	for (int I=0;I<int(EKitSlot::Count);++I)
		ItemTile(H.ItemAt(EKitSlot(I)),149+(I%3)*262,245+(I/3)*103,I);
	int Count=0;
	for (int I=0;I<int(G::Count);++I)
	{
		const G Item=G(I);
		if (!H.Owns(Item) || H.Wears(Item)) continue;
		ItemTile(Item,149+78*(Count%10),493+75*(Count/10),INDEX_NONE);
		++Count;
	}
	Label(151,466,TEXT("배낭    ")+Num(Count),19,Gold);
	Label(347,466,TEXT("한 부위에 한 개씩 착용합니다. 성물은 별도로 운반합니다."),16,Muted);
	if (!Count)
	{
		Label(536,586,TEXT("비어 있는 배낭"),21,Muted,1);
		Label(536,638,TEXT("이미 착용 중인 부위의 장비는 여기에 보관합니다."),18,Muted,1);
		Label(536,683,TEXT("늑대 소굴이나 검은 종탑에서 전리품을 찾아보세요."),17,Gold,1);
	}
	const G Shown=Hover!=G::Count ? Hover : Pinned;
	constexpr float Mid=1210;
	if (Shown==G::Count || !H.Owns(Shown))
	{
		CommanderPortrait(RealmUI.Hero,Mid,379,90,Ally);
		Label(Mid,526,H.Profile().Title,24,Gold,1);
		Label(Mid,587,TEXT("마우스를 올리면 효과를 비교합니다."),19,Paper,1);
		Label(Mid,634,TEXT("빈 부위를 누르면 획득처가 보입니다."),18,Muted,1);
		return;
	}
	const auto Card=FHeroCard::Gear(Shown);
	const auto Current=H.ItemAt(FHeroCard::Slot(Shown));
	const bool Equipped=Shown==Current;
	const bool Blocked=H.OverCapacityWithout(Shown);
	const bool Can=M.CanOutfit(RealmUI.Hero);
	Label(Mid,267,Card.Category()+(Equipped ? TEXT("   /   장착 중") : TEXT("   /   배낭")),18,Ally,1);
	HeroCardArt(Card,Mid,357,133);
	Label(Mid,463,Card.Title(),27,Gold,1);
	HeroDetail(Mid,519,Card.Effect(),22,19,Paper);
	Rect(1000,565,414,1,Rule);
	if (Current!=G::Count && !Equipped)
	{
		const auto Other=FHeroCard::Gear(Current);
		Label(Mid,597,FString(TEXT("현재 장착   ·   "))+Other.Title(),18,Muted,1);
		HeroDetail(Mid,640,Other.Effect(),23,17,Muted);
	}
	else HeroDetail(Mid,618,Card.Hint(),24,17,Muted);
	HeroDetail(Mid,687,Stories::Gear(M,Shown),27,15,Gold);
	const FString Action=Blocked ? TEXT("병력을 줄여야 해제할 수 있습니다") : !Can ? TEXT("이동을 마친 뒤 변경하세요") :
		Shown!=Pinned ? TEXT("장비를 클릭해 선택하세요") : Equipped ? TEXT("장착 해제") : Current==G::Count ? TEXT("장착") : TEXT("교체");
	RealmButton(1010,717,397,56,Action,A::WearGear,int(Shown),RealmUI.Hero,0,Can && !Blocked && Shown==Pinned,true);
}

void AEWFrontierHUD::RealmHeroBook()
{
	using namespace EW::Frontier::HUD;
	using A=ERealmAction;
	const auto& M=Board->Realm.GetValue();
	const auto& H=M.Leaders[RealmUI.Hero];
	const auto& G=H.Growth;
	Sheet(92,106,1416,724,Gold);
	CommanderPortrait(RealmUI.Hero,171,169,38,Ally);
	Label(235,167,H.Name+TEXT("의 특성과 주문"),27,Gold);
	Label(771,167,FString(TEXT("고유   "))+H.Profile().Spell,20,Paper,1);
	Label(1082,167,FString(TEXT("준비   "))+(H.HasSecondSpell() ? FHeroProfile::Get(G.Prepared).Spell : TEXT("비어 있음")),20,Ally,1);
	RealmButton(1396,141,55,48,TEXT("×"),A::Back);
	Rect(140,220,1311,1,Rule);
	Label(147,260,TEXT("특성     /     각 2단계"),20,Gold);
	Label(820,260,TEXT("전투 주문     /     배운 주문 중 하나를 준비"),20,Gold);
	int Over=INDEX_NONE;
	auto Button=[&](int Entry,float X,float Y,float W,float Height,bool Active)
	{
		const bool Hover=FBox2D({X,Y},{X+W,Y+Height}).IsInside(Mouse);
		if (Hover) Over=Entry;
		const auto Edge=Hover ? Ally : Entry==RealmUI.Lesson ? Gold : Active ? Border : Rule;
		Plate(X,Y,W,Height,Hover ? Ink(0x173642) : Well,Edge,6);
		RealmButton(X,Y,W,Height,{},A::PickLesson,Entry);
	};
	for (int I=0;I<int(EHeroTalent::Count);++I)
	{
		const float X=146+I%2*316, Y=293+I/2*59;
		const auto Card=FHeroCard{EHeroGift::Talent,I};
		const int Rank=G.Ranks[I];
		Button(I+FHeroProfile::Count,X,Y,306,53,Rank>0);
		HeroCardArt(Card,X+30,Y+26,41);
		Label(X+66,Y+26,Card.Title(),18,Rank>0 ? Paper : Muted);
		for (int N=0;N<FHeroGrowth::MaxRank;++N) Gem(X+253+N*24,Y+26,7,N<Rank ? Gold : Rule);
	}
	for (int I=0;I<FHeroProfile::Count;++I)
	{
		const float X=817+I%6*107, Y=292+I/6*119;
		const auto Id=EHeroId(I);
		const auto& P=FHeroProfile::Get(Id);
		const bool Active=Id==H.Id || G.Knows(Id);
		Button(I,X,Y,100,111,Active);
		HeroPortrait(Id,X+50,Y+41,31,Id==H.Id ? Gold : G.Prepared==Id ? Ally : Active ? Paper : Rule);
		if (!Active) Rect(X+4,Y+5,92,71,Ink(0x0b1421,.65f));
		Label(X+50,Y+89,P.Spell,16,Id==H.Id ? Gold : G.Prepared==Id ? Ally : Active ? Paper : Muted,1);
	}
	const int Picked=Over!=INDEX_NONE ? Over : RealmUI.Lesson;
	if (Picked<0 || Picked>=FHeroProfile::Count+int(EHeroTalent::Count)) return;
	const bool Spell=Picked<FHeroProfile::Count;
	const auto Card=FHeroCard{Spell ? EHeroGift::Spell : EHeroGift::Talent,Spell ? Picked : Picked-FHeroProfile::Count};
	Rect(144,669,1311,1,Rule);
	HeroCardArt(Card,194,740,84);
	Label(266,713,Card.Title(),22,Gold);
	Label(266,757,Card.Effect(),Card.Effect().Len()>34 ? 16 : 18,Paper);
	if (!Spell)
	{
		HeroDetail(1210,721,Card.Hint(),24,16,Muted);
		Label(1210,770,TEXT("현재   ")+Num(G.Ranks[Card.Index])+TEXT(" / 2단계"),17,Ally,1);
		return;
	}
	const auto Id=EHeroId(Picked);
	const bool Known=G.Knows(Id);
	const bool Ready=M.CanOutfit(RealmUI.Hero) && RealmUI.Lesson==Picked && Known && G.Prepared!=Id;
	FString Action=H.Id==Id ? TEXT("고유 주문") : !Known ? TEXT("레벨업 보상으로 습득") : G.Prepared==Id ? TEXT("준비 중인 주문") :
		RealmUI.Lesson!=Picked ? TEXT("클릭해 선택") : TEXT("이 주문 준비");
	RealmButton(1052,697,364,50,Action,A::PrepareSpell,Picked,RealmUI.Hero,0,Ready,true);
	const int Echo=H.EchoSeconds();
	Label(1234,777,Echo ? Num(Echo)+TEXT("초 후 재시전    ·    총 두 번") : FString(TEXT("두 주문 중 전투당 한 번 시전")),17,Muted,1);
}
