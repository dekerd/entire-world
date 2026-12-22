#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EW/Frontier/EWRealmStories.h"
#include "Engine/Texture2D.h"

using namespace EW::Frontier;
using RA=EW::Frontier::HUD::ERealmAction;
using RP=EW::Frontier::HUD::ERealmPage;

void AEWFrontierHUD::RealmCharacter()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const auto& H=M.Leaders[RealmUI.Hero];
	Sheet(174,135,1252,694,Gold);
	RealmButton(1330,163,54,46,TEXT("×"),RA::Back);
	CommanderPortrait(RealmUI.Hero,357,312,100,Ally);
	Label(357,456,H.Name,34,Paper,1);
	Label(357,509,TEXT("Lv. ")+Num(H.Level),25,Gold,1);
	Label(357,570,TEXT("경험치   ")+Num(H.Experience)+TEXT(" / 3"),18,Muted,1);
	Meter(245,602,224,7,H.Experience/3.f,Gold);
	Label(357,629,TEXT("지도력   ")+Num(H.Total())+TEXT(" / ")+Num(H.Capacity()),20,Ally,1);
	Label(357,664,H.Profile().Title,20,Gold,1);
	Label(357,699,H.Profile().Trait,FString(H.Profile().Trait).Len()>23 ? 13 : 15,Paper,1);
	RealmButton(230,723,254,47,TEXT("여행 수첩   ")+Num(H.Journal.Num()),RA::ReadNote,H.Journal.Num()-1,RealmUI.Hero,0,!H.Journal.IsEmpty());
	Rect(528,194,1,592,Rule);
	const int Pending=H.Growth.Pending.Num();
	RealmButton(581,745,230,51,TEXT("장비   ")+Num(H.WornCount())+TEXT(" / 6"),RA::Armory);
	RealmButton(823,745,235,51,TEXT("특성 · 전투 주문"),RA::HeroBook);
	RealmButton(1070,745,273,51,Pending ? TEXT("보상 선택   ")+Num(Pending) : FString(TEXT("남은 보상 없음")),
		RA::HeroGifts,RealmUI.Hero,0,0,Pending && M.CanOutfit(RealmUI.Hero),true);
	Label(589,192,TEXT("직속 부대"),22,Gold);
	RealmRoster(FRealmObject::Actor(RealmUI.Hero),582,228,764,118,true);
	struct FEntry
	{
		int Id,Art;
		FString Name,Effect,Tale;
	};
	TArray<FEntry,TInlineAllocator<WorldCityCount+int(EDiscovery::None)+2>> Pack,Magic;
	auto AddGear=[&](EHeroGear Item,int Id,int Art)
	{
		if (!H.Owns(Item)) return;
		const auto Card=FHeroCard::Gear(Item);
		Pack.Add({Id,Art,Card.Title(),(H.Wears(Item) ? TEXT("장착 중   ·   ") : TEXT("배낭   ·   "))+Card.Effect(),Stories::Gear(M,Item)});
	};
	AddGear(EHeroGear::Fang,0,FRealm::TreasureIcon+11);
	AddGear(EHeroGear::EchoBell,1,FRealm::BellIcon);
	const auto Power=FString(H.EchoSeconds() ? TEXT("전투당 두 번    ") : TEXT("전투당 한 번    "))+
		H.Profile().Effect;
	Magic.Add({2,SpellArt,H.PowerName(),Power,Stories::Hero(M,RealmUI.Hero)});
	// Keep the original three-city input ids stable. Each added range has its own ids.
	for (int City=0;City<M.Cities.Num();++City)
	{
		const auto& Town=M.Cities[City];
		if (H.Carries(City))
			Pack.Add({FRealmPanel::RelicId(City),M.RelicIcon(City),M.RelicName(City),Town.Friendly || M.Territory.Known(Town.At) ?
				Town.Name+TEXT("에 봉헌해 5단계 건물을 해금") : TEXT("봉헌 도시 미발견"),Stories::City(Town.Family).Finding});
		if (H.Spells & (1<<City))
			Magic.Add({FRealmPanel::SpellId(City),M.SpellIcon(City),M.SpellName(City),M.SpellEffect(City),Stories::City(Town.Family).Ally});
	}
	for (int I=0;I<int(EDiscovery::None);++I)
	{
		const auto Kind=EDiscovery(I);
		AddGear(FHeroCard::Find(Kind),FRealmPanel::GearId(Kind),FRealm::GiftIcon(Kind,true));
	}
	const bool Dense=Pack.Num()>9 || Magic.Num()>8;
	Label(589,396,TEXT("탐험품"),20,Muted);
	Label(589,Dense ? 552 : 490,TEXT("마법"),20,Muted);
	if (!Pack.Num()) Label(741,396,TEXT("—"),18,Muted,1);
	const FEntry* Selected=nullptr;
	const FEntry* Preview=nullptr;
	auto DrawSlots=[&](const auto& List,float TopY,int Cols,float Side,float Gap)
	{
		for (int I=0;I<List.Num();++I)
		{
			const auto& Entry=List[I];
			const float X=692+(Side+Gap)*(I%Cols),Y=TopY+(Side+Gap)*(I/Cols);
			const bool Chosen=RealmUI.Item==Entry.Id;
			const bool Hover=FBox2D({X,Y},{X+Side,Y+Side}).IsInside(Mouse);
			if (Chosen) Selected=&Entry;
			if (Hover) Preview=&Entry;
			Plate(X,Y,Side,Side,Well,Hover ? Ally : Chosen ? Gold : Border,5);
			RealmBadge(Entry.Art,X+.5f*Side,Y+.5f*Side,Side-7);
			RealmButton(X,Y,Side,Side,{},RA::Item,Entry.Id);
		}
	};
	if (Dense)
	{
		const int Columns=FMath::Max(12,FMath::DivideAndRoundUp(Pack.Num(),3));
		const float PackPitch=FMath::Min(49.f,643.f/Columns);
		DrawSlots(Pack,353,Columns,PackPitch-4,4);
		DrawSlots(Magic,508,FMath::Max(12,FMath::DivideAndRoundUp(Magic.Num(),2)),44,5);
	}
	else
	{
		DrawSlots(Pack,369,9,68,5);
		DrawSlots(Magic,464,8,68,10);
	}
	Rect(589,610,751,1,Rule);
	if (Preview) Selected=Preview;
	if (!Selected)
	{
		Label(589,637,H.Name+TEXT("의 말"),22,Gold);
		Label(589,677,Stories::Hero(M,RealmUI.Hero),18,Paper);
		Label(589,716,TEXT("장비나 주문을 선택해 내력과 효과를 살펴보세요."),18,Muted);
		return;
	}
	Label(589,637,Selected->Name,25,Gold);
	Label(589,677,Selected->Tale,19,Paper);
	Label(589,716,Selected->Effect,Selected->Effect.Len()>35 ? 17 : 20,Ally);
}

void AEWFrontierHUD::RealmJournal()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const int Id=RealmUI.Hero,N=RealmUI.Note;
	if (!M.HasHero(Id) || !M.Leaders[Id].Journal.IsValidIndex(N)) { RealmUI.CloseWindow(true); return; }
	const auto& H=M.Leaders[Id];
	const auto& Entry=H.Journal[N];
	const auto& S=M.Sites[Entry.Site];
	const auto* Tale=S.OffersChoice() ? &Stories::Visit(S.Discovery) : nullptr;
	const bool Kept=Tale && S.ChoseItem;
	Sheet(289,133,1022,663,Gold);
	CommanderPortrait(Id,374,205,36,Ally);
	Label(432,205,H.Name+TEXT("의 여행 수첩"),24,Gold);
	Label(1088,205,Num(Entry.Day)+TEXT("일차"),21,Muted,1);
	RealmButton(1204,181,54,48,TEXT("×"),RA::Back);
	Rect(342,263,916,1,Rule);
	Label(800,305,S.Name,30,Paper,1);
	Label(800,Tale ? 350 : 375,Stories::Site(M,Entry.Site),21,Paper,1);
	if (Tale) Label(800,385,Tale->Turn,21,Paper,1);
	Label(800,426,Stories::Outcome(M,Entry.Site),21,Gold,1);
	if (const auto* Note=Stories::Margin(S,Entry.Site)) Label(800,468,Note,18,Muted,1);
	FString Caption=S.Benefit;
	if (Tale) RealmBadge(FRealm::GiftIcon(S.Discovery,Kept),800,555,115);
	else if (S.Shrine())
	{
		RealmBadge(M.RelicIcon(S.RelicCity),800,555,115);
		Caption=M.RelicName(S.RelicCity)+(M.Works[S.RelicCity].Offered ? TEXT("   ·   봉헌 완료") : TEXT("   ·   소지 중"));
	}
	else if (S.Belfry()) RealmTile(BelfryArt,S.BellFloor==FRealm::BellTop ? 2 : 3,800,555,115,2,2);
	else if (S.Camp()) UnitCard(CompanyArt(S.Company),800,555,106,Ally);
	else if (Entry.Site==FRealm::Den)
	{
		RealmBadge(FRealm::TreasureIcon+11,800,555,115);
		Caption=TEXT("늑대 송곳니");
	}
	else RealmTile(LandmarksArt,Entry.Site,800,555,115,3,2);
	Label(800,641,Caption,22,Ally,1);
	Rect(342,682,916,1,Rule);
	RealmButton(347,708,214,52,TEXT("이전 기록"),RA::ReadNote,N-1,Id,0,N>0);
	Label(800,734,Num(N+1)+TEXT("   /   ")+Num(H.Journal.Num()),19,Muted,1);
	RealmButton(1039,708,214,52,TEXT("다음 기록"),RA::ReadNote,N+1,Id,0,N+1<H.Journal.Num());
}

void AEWFrontierHUD::RealmDiscovery()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const auto& Site=M.Sites[M.EncounterSite];
	const auto& Info=M.DiscoveryInfo(Site.Discovery);
	const auto& H=M.Leaders[M.EncounterHero];
	const auto& Tale=Stories::Visit(Site.Discovery);
	Sheet(240,124,1120,690,Gold);
	AtlasDiscovery(Site.Discovery,364,216,126);
	Label(466,215,Site.Name,31,Gold);
	CommanderPortrait(M.EncounterHero,1090,215,38,Ally);
	Label(1147,215,H.Name,22,Paper);
	RealmButton(1274,160,51,46,TEXT("×"),RA::Withdraw);
	Rect(292,291,1016,1,Rule);
	Label(800,328,Tale.Opening,22,Paper,1);
	Label(800,365,Tale.Turn,22,Paper,1);
	Label(800,405,Tale.Invitation,22,Gold,1);
	for (int Choice=0;Choice<2;++Choice)
	{
		const float X=537+526*Choice;
		const bool Equip=Choice==1;
		const bool Over=FBox2D({X-248,451},{X+248,774}).IsInside(Mouse);
		const auto Tint=Equip ? Gold : Ally;
		Plate(X-248,451,496,323,Over ? Ink(0x1a3b48) : Well,Over ? Paper : Tint,10);
		RealmBadge(FRealm::GiftIcon(Site.Discovery,Equip),X,532,122);
		Label(X,620,Equip ? Info.Item : Info.Immediate,26,Paper,1);
		const FString Benefit=Equip ? FString(Info.Passive) : M.JourneyChoice(M.EncounterHero,M.EncounterSite).Description;
		Label(X,671,Benefit,Benefit.Len()>24 ? 16 : 19,Tint,1);
		Plate(X-166,706,332,47,Over ? Tint : Base,Tint,4);
		const auto Part=FHeroCard::Slot(FHeroCard::Find(Site.Discovery));
		const auto EquipText=FString(FHeroCard::SlotName(Part))+(H.ItemAt(Part)==EHeroGear::Count ? TEXT(" 장착") : TEXT("  ·  배낭 보관"));
		Label(X,730,Equip ? EquipText : FString(TEXT("지금 사용")),20,Over ? Dark : Paper,1);
		RealmButton(X-248,451,496,323,{},RA::Choose,Choice,M.EncounterSite);
	}
}

void AEWFrontierHUD::RealmShrine()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const auto& Site=M.Sites[M.EncounterSite];
	const auto& H=M.Leaders[M.EncounterHero];
	Sheet(140,122,1320,632,Gold);
	Label(800,168,Site.Belfry() ? Site.Name+TEXT("   1층") : Site.Name,31,Gold,1);
	Label(800,218,Stories::Site(M,M.EncounterSite),20,Paper,1);
	Rect(185,248,1230,1,Rule);
	CommanderPortrait(M.EncounterHero,414,392,80,Ally);
	Label(414,522,H.Name+TEXT("   ")+TEXT("병력 ")+Num(H.Total()),25,Ally,1);
	Label(689,417,TEXT("VS"),29,Gold,1);
	int Order=0;
	const int N=Site.Guardians.Groups();
	for (const auto& U:Site.Guardians.Stacks)
	{
		if (!U.Count) continue;
		const float X=1087+(Order++-(N-1)*.5f)*182;
		UnitCard(UnitArt(M.Cities[U.City].Family,U.Tier,U.Company),X,368,155,Enemy);
		Label(X,483,M.UnitName(U.City,U.Tier,U.Company),18,Paper,1);
		Label(X,519,Num(U.Count)+TEXT("명"),22,Enemy,1);
	}
	Rect(185,568,1230,1,Rule);
	if (Site.Belfry())
	{
		RealmTile(BelfryArt,3,240,655,83,2,2);
		Label(302,633,TEXT("1층   ")+GoldAmount(M.BellGold(1)),21,Gold);
		Label(302,674,TEXT("최상층   메아리 종"),17,Muted);
	}
	else
	{
		RealmBadge(M.RelicIcon(Site.RelicCity),239,656,90);
		Label(310,635,TEXT("승리 보상"),16,Muted);
		Label(310,671,M.RelicName(Site.RelicCity),22,Gold);
	}
	RealmButton(735,624,276,63,TEXT("이탈"),RA::Withdraw);
	RealmButton(1039,624,340,63,H.Total() ? TEXT("교전") : TEXT("병력 없음"),RA::Engage,0,0,0,H.Total()>0,true);
}

void AEWFrontierHUD::RealmEncounter()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const int Id=M.EncounterHero;
	if (!M.HasHero(Id)) { RealmUI.Page=RP::Map; return; }
	const auto& H=M.Leaders[Id];
	if (M.Sites[M.EncounterSite].OffersChoice()) { RealmDiscovery(); return; }
	if (M.Sites[M.EncounterSite].Shrine() || M.Sites[M.EncounterSite].Belfry()) { RealmShrine(); return; }
	Sheet(171,151,1258,564,Gold);
	const auto& Site=M.Sites[M.EncounterSite];
	Label(800,205,Site.Name,30,Gold,1);
	Label(800,257,Stories::Site(M,M.EncounterSite),20,Paper,1);
	Rect(212,295,1176,1,Rule);
	CommanderPortrait(Id,385,432,79,Ally);
	Label(562,405,H.Name,26,Paper,1);
	Label(562,456,TEXT("병력 ")+Num(H.Total()),28,Ally,1);
	Label(800,431,TEXT("VS"),30,Gold,1);
	const auto Kind=Site.Camp() ? Site.Company : Site.Habitat();
	const bool Wild=M.IsBeast(Kind);
	const int Art=Kind!=ECompany::Regular ? CompanyArt(Kind) : Site.Estate() ? RaidArt(ERaidKind::Raiders) : CompanyArt(ECompany::Wolf);
	UnitCard(Art,1020,423,143,Enemy);
	const auto* Name=Kind!=ECompany::Regular ? M.CompanyInfo(Kind).Name : Site.Estate() ? TEXT("영지 수비대") : TEXT("잿빛 늑대");
	Label(1202,397,Name,24,Paper,1);
	Label(1202,450,M.EncounterSite==FRealm::Den ? Num(M.Wolves)+TEXT("마리") : Num(Site.Guards)+(Wild ? TEXT("마리") : TEXT("명")),28,Enemy,1);
	if (Site.Camp() || Wild)
	{
		Label(475,530,Wild ? Site.Benefit : TEXT("승리 시  ")+Site.Benefit+TEXT(" 해금"),18,Ally,1);
		Label(1132,530,M.CompanyInfo(Kind).Skill,17,Gold,1);
	}
	Rect(212,563,1176,1,Rule);
	RealmButton(361,605,418,61,TEXT("이탈"),RA::Withdraw);
	RealmButton(821,605,418,61,H.Total() ? TEXT("교전") : TEXT("병력 없음"),RA::Engage,0,0,0,H.Total()>0,true);
}

void AEWFrontierHUD::RealmLoot()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	if (!M.HasHero(M.RewardHero)) return;
	const auto P=Screen(M.Leaders[M.RewardHero].At);
	const float T=1.f-FMath::Square(FMath::Clamp((M.RewardTime-2.2f)/.8f,0.f,1.f));
	const FVector2D Destination(M.RewardHero/2==RealmUI.ActiveHero/2 ? 356+85*(M.RewardHero%2) : 397,
		M.RewardHero/2==RealmUI.ActiveHero/2 ? 797 : 726);
	const auto At=FMath::Lerp(P,Destination,double(T));
	if (T<1)
	{
		RealmBadge(M.RewardIcon,At.X,At.Y-180*T*(1-T),46);
		const int Token=M.RewardIcon==100 ? 6 : (M.RewardIcon>=FRealm::TreasureIcon+8 && M.RewardIcon<=FRealm::TreasureIcon+10) || (M.RewardIcon>=Atlas::RelicBase && M.RewardIcon<Atlas::RelicBase+Atlas::End-3) ? 7 : -1;
		if (Token>=0) Icon(Token,FMath::Lerp(P.X,253.+97*(Token-4),double(T)),FMath::Lerp(P.Y,37.,double(T)),32);
	}
	const auto& Notes=M.Leaders[M.RewardHero].Journal;
	const bool Recorded=!Notes.IsEmpty();
	if (Recorded)
	{
		Plate(393,515,814,133,Base,Gold,8);
		Label(800,550,Stories::Outcome(M,Notes.Last().Site),19,Paper,1);
	}
	else Plate(393,570,814,78,Base,Gold,8);
	RealmBadge(M.RewardIcon,444,607,52);
	Label(487,606,M.Reward,18,Gold);
	Meter(400,640,800,3,M.RewardTime/3,Gold);
	RealmButton(393,Recorded ? 515 : 570,814,Recorded ? 133 : 78,{},RA::Reward);
	if (Recorded) RealmButton(1022,581,155,51,TEXT("수첩 읽기"),RA::ReadNote,Notes.Num()-1,M.RewardHero);
}

void AEWFrontierHUD::RealmUnitInfo()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const int Id=RealmUI.UnitCity,Tier=RealmUI.UnitTier;
	const auto& C=M.Cities[Id];
	const auto Kind=RealmUI.UnitCompany;
	const auto Stats=RealmUI.ViewingColumn && M.Column.Count ? M.ColumnStats :
		M.UnitStats(Id,Tier,!RealmUI.ViewingColumn && (C.Friendly || RealmUI.Previous==RP::Character),Kind);
	Sheet(385,199,830,579,Gold);
	const auto& Tale=Stories::City(C.Family);
	const auto* Voice=Kind!=ECompany::Regular ? Stories::Company(Kind) :
		RealmUI.ViewingColumn || (!C.Friendly && RealmUI.Previous!=RP::Character) ? Tale.Warning : Tale.Ally;
	Rect(432,694,736,1,Rule);
	Label(800,733,Voice,18,Gold,1);
	RealmButton(1122,234,52,46,TEXT("×"),RA::Back);
	Label(449,269,RealmUI.ViewingColumn ? TEXT("적 출병 부대") : TEXT("유닛 상세"),27,Gold);
	if (!RealmUI.InCity() || Id!=RealmUI.City) Label(860,269,C.Name,19,Muted,1);
	Label(1036,269,Num(Tier)+TEXT("단계"),19,Paper,1);
	Rect(444,312,706,1,Rule);
	UnitCard(UnitArt(C.Family,Tier,Kind),598,461,205,Border);
	Label(598,613,M.UnitName(Id,Tier,Kind),27,Paper,1);
	Label(800,659,Kind==ECompany::Regular ? Stats.Specialty() : M.CompanyInfo(Kind).Skill,19,Ally,1);
	if (Kind==ECompany::Regular)
	{
		const auto How=C.Friendly ? C.Name+TEXT("에서 모집 가능") : C.Name+TEXT(" 점령 후 모집");
		Label(1000,Stats.Skill==ECitySkill::Moonfall ? 633 : 606,How,17,Gold,1);
	}
	if (Stats.Skill==ECitySkill::Moonfall)
		Label(1000,603,FString::Printf(TEXT("주문 주기 %.1f초"),Stats.AttackSeconds()),16,Gold,1);
	const int StatsList[]={Stats.Attack,Stats.Health,Stats.Range};
	const TCHAR* const TitleList[]={TEXT("공격력"),TEXT("체력"),TEXT("사거리")};
	for (int I=0;I<3;++I)
	{
		Label(818,393+91*I,TitleList[I],21,Muted);
		Label(1074,393+91*I,Num(StatsList[I]),24,Paper,2);
	}
}

void AEWFrontierHUD::RealmMarch()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const auto& A=M.Cities[M.Source];
	const auto& B=M.Cities[M.Destination];
	const auto Here=M.MarchPoint();
	const auto P=Screen(Here);
	if (!M.MarchRoad())
	{
		DrawRoute(A.At,Here,false);
		DrawRoute(Here,B.At,false);
	}
	if (P.X>0 && P.X<1600 && P.Y>115 && P.Y<660)
	{
		Plate(P.X-40,P.Y-113,80,36,Base,Ally,5);
		Label(P.X,P.Y-96,Num(M.Expedition)+TEXT("명"),18,Ally,1);
		RealmButton(P.X-42,P.Y-115,84,144,{},RA::March);
	}
	const auto Pin=MiniCenter+FVector2D(FRealmGlobe::Longitude(Here.X-M.Cities[0].At.X),Here.Y)*(MiniWidth/FRealmGlobe::Circumference);
	Gem(Pin.X,Pin.Y,5,Gold);
	if (!RealmUI.MarchSelected) return;
	Sheet(500,705,1077,175,Ally);
	CastleView(A.Family,534,731,155,102);
	CastleView(B.Family,1388,731,155,102);
	Label(735,765,A.Name,24,Paper);
	Label(1344,765,B.Name,24,Paper,2);
	Label(1030,758,TEXT("증원군   ")+Num(M.Expedition)+TEXT("명     ·     ")+Num(FMath::CeilToInt(M.March))+TEXT("초"),21,Gold,1);
	Meter(740,818,603,7,1-M.March/12,Ally);
}

void AEWFrontierHUD::RealmMark(float X,float Y,float Radius,bool Target,FLinearColor Team)
{
	using namespace EW::Frontier::HUD;
	if (!Target)
	{
		Line(X-Radius*.55f,Y+Radius,X-Radius*.55f,Y-Radius,Dark,5);
		Line(X-Radius*.55f,Y+Radius,X-Radius*.55f,Y-Radius,Gold,2);
		for (int I=0;I<=8;++I)
			Line(X-Radius*.5f,Y-Radius+I*Radius*.13f,X+Radius*(1.f-.135f*I),Y-Radius+I*Radius*.13f,Team,Radius*.17f);
		return;
	}
	Disc(X,Y,Radius+2,Dark);
	Disc(X,Y,Radius,Enemy);
	Disc(X,Y,Radius*.74f,Dark);
	Disc(X,Y,Radius*.35f,Team);
	for (int D:{-1,1})
	{
		Line(X+Radius*.62f*D,Y,X+Radius*1.45f*D,Y,Enemy,2);
		Line(X,Y+Radius*.62f*D,X,Y+Radius*1.45f*D,Enemy,2);
	}
}

void AEWFrontierHUD::RealmBadge(int Index,float X,float Y,float Size)
{
	using namespace EW::Frontier::HUD;
	if (Index>=Atlas::RelicBase) { AtlasSprite(Index,X,Y,Size,Size); return; }
	if (Index==FRealm::BellIcon) { RealmTile(BelfryArt,2,X,Y,Size,2,2); return; }
	if (Index>=FRealm::TreasureIcon)
	{
		RealmTile(TreasuresArt,Index-FRealm::TreasureIcon,X,Y,Size);
		return;
	}
	if (Index<100) { Icon(Index,X,Y,Size); return; }
	const float S=Size/100;
	auto Stroke=[&](float A,float B,float C,float D,FLinearColor Tint,float Weight)
	{
		Line(X+A*S,Y+B*S,X+C*S,Y+D*S,Tint,FMath::Max(1.f,Weight*S));
	};
	if (Index==100)
	{
		Stroke(0,-24,-8,-43,Gold,4);
		Stroke(-8,-43,-24,-38,Gold,4);
		Stroke(-24,-38,-22,-20,Gold,4);
		for (int I=0;I<32;++I)
		{
			const float T=I/32.f;
			const float A=30*T*T-11, W=21*(1-T*T);
			Stroke(A-W,-24+2*T*32,A+W,-24+2*T*32,I<5 ? Gold : Paper,3);
		}
		Stroke(-29,-12,7,-12,Border,4);
		return;
	}
	Disc(X,Y,Size*.48f,Border);
	Disc(X,Y,Size*.46f,Well);
	for (int D:{-1,1})
	{
		Stroke(0,-22,13*D,-19,Paper,5);
		Stroke(13*D,-19,27*D,-32,Paper,5);
		Stroke(27*D,-32,23*D,-7,Paper,5);
		Stroke(23*D,-7,32*D,6,Paper,5);
		Stroke(32*D,6,22*D,5,Paper,5);
		Stroke(22*D,5,8*D,27,Paper,5);
		Stroke(8*D,27,0,32,Paper,5);
		Stroke(18*D,-6,7*D,1,Enemy,6);
		Stroke(9*D,8,6*D,17,Muted,4);
	}
	Stroke(-6,19,6,19,Paper,5);
}
