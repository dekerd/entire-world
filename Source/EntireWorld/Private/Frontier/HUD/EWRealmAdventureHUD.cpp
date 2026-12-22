#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWRealmLayout.h"
#include "Engine/Texture2D.h"

using namespace EW::Frontier;
using RA=EW::Frontier::HUD::ERealmAction;
using RP=EW::Frontier::HUD::ERealmPage;

void AEWFrontierHUD::RealmCharacter()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const auto& H=M.Leaders[RealmUI.Hero];
	Sheet(174,135,1252,664,Gold);
	RealmButton(1330,163,54,46,TEXT("×"),RA::Back);
	Portrait(RealmUI.Hero,357,312,100,Ally);
	Label(357,456,H.Name,34,Paper,1);
	Label(357,509,TEXT("Lv. ")+Num(H.Level),25,Gold,1);
	Label(357,570,TEXT("경험치   ")+Num(H.Experience)+TEXT(" / 3"),18,Muted,1);
	Meter(245,602,224,7,H.Experience/3.f,Gold);
	Label(357,675,TEXT("지도력   ")+Num(H.Total())+TEXT(" / ")+Num(H.Capacity()),20,Ally,1);
	Rect(528,194,1,537,Rule);
	Label(589,192,TEXT("직속 부대"),22,Gold);
	RealmRoster(FRealmObject::Actor(RealmUI.Hero),582,228,764,118,true);
	struct FEntry
	{
		int Id,Art;
		FString Name,Effect;
	};
	TArray<FEntry,TInlineAllocator<WorldCityCount+int(EDiscovery::None)+2>> Pack,Magic;
	if (H.Fang) Pack.Add({0,FRealm::TreasureIcon+11,TEXT("늑대 송곳니"),TEXT("장착 중   ·   지휘하는 부대 공격력 +1")});
	if (H.EchoBell) Pack.Add({1,FRealm::BellIcon,TEXT("메아리 종"),TEXT("첫 시전 5초 후 지휘 기술을 한 번 더 사용")});
	const auto Power=FString(H.EchoBell ? TEXT("전투당 두 번    ") : TEXT("전투당 한 번    "))+
		(H.Power==FCommander::EPower::Delay ? TEXT("적 공격 3초 지연") : TEXT("공격 간격 35% 감소"));
	Magic.Add({2,SpellArt,H.PowerName(),Power});
	// Keep the original three-city input ids stable. Each added range has its own ids.
	for (int City=0;City<M.Cities.Num();++City)
	{
		const auto& Town=M.Cities[City];
		if (H.Carries(City))
			Pack.Add({FRealmPanel::RelicId(City),M.RelicIcon(City),M.RelicName(City),Town.Friendly || M.Territory.Known(Town.At) ?
				Town.Name+TEXT("에 봉헌해 5단계 건물을 해금") : TEXT("봉헌 도시 미발견")});
		if (H.Spells & (1<<City))
			Magic.Add({FRealmPanel::SpellId(City),M.SpellIcon(City),M.SpellName(City),M.SpellEffect(City)});
	}
	for (int I=0;I<int(EDiscovery::None);++I)
	{
		const auto Kind=EDiscovery(I);
		if (!H.Equipped(Kind)) continue;
		const auto& Info=M.DiscoveryInfo(Kind);
		Pack.Add({FRealmPanel::GearId(Kind),FRealm::GiftIcon(Kind,true),Info.Item,Info.Passive});
	}
	const bool Dense=Pack.Num()>9 || Magic.Num()>8;
	const FEntry* Selected=&Magic[0];
	const FEntry* Hovered=nullptr;
	bool MagicSelected=true, MagicHovered=false;
	auto DrawSlots=[&](const auto& List,bool Spell,float TopY,int Cols,float Side,float Gap)
	{
		for (int I=0;I<List.Num();++I)
		{
			const auto& Entry=List[I];
			const float X=692+(Side+Gap)*(I%Cols),Y=TopY+(Side+Gap)*(I/Cols);
			const bool Chosen=RealmUI.Item==Entry.Id || (RealmUI.Item<0 && Entry.Id==2);
			const bool Over=FBox2D({X,Y},{X+Side,Y+Side}).IsInsideOrOn(Mouse);
			if (Over) { Hovered=&Entry; MagicHovered=Spell; }
			if (Chosen) { Selected=&Entry; MagicSelected=Spell; }
			const auto Tint=Spell ? Ally : Gold;
			Plate(X,Y,Side,Side,Over ? Teal : Chosen ? Ink(0x294258) : Well,Over ? Paper : Chosen ? Tint : Rule,Spell ? 10 : 4);
			RealmBadge(Entry.Art,X+.5f*Side,Y+.5f*Side,Side-9);
			if (Chosen) Rect(X+7,Y+Side-4,Side-14,3,Tint);
			RealmButton(X,Y,Side,Side,{},RA::Item,Entry.Id);
		}
	};
	Label(589,396,TEXT("소지품"),20,Gold);
	Label(589,Dense ? 539 : 498,TEXT("마법"),20,Ally);
	if (Pack.IsEmpty()) Label(693,396,TEXT("없음"),19,Muted);
	if (Dense)
	{
		const int Columns=FMath::Max(12,FMath::DivideAndRoundUp(Pack.Num(),3));
		const float Pitch=FMath::Min(49.f,649.f/Columns);
		DrawSlots(Pack,false,357,Columns,Pitch-4,4);
		DrawSlots(Magic,true,508,FMath::Max(12,FMath::DivideAndRoundUp(Magic.Num(),2)),44,5);
	}
	else
	{
		DrawSlots(Pack,false,365,9,68,5);
		DrawSlots(Magic,true,464,8,68,10);
	}
	const auto& Preview=Hovered ? *Hovered : *Selected;
	const bool IsSpell=Hovered ? MagicHovered : MagicSelected;
	const auto Tint=IsSpell ? Ally : Gold;
	const float TopY=Dense ? 617 : 561;
	Rect(589,TopY,751,1,Rule);
	RealmBadge(Preview.Art,650,TopY+83,91);
	Label(722,TopY+48,Preview.Name,25,Tint);
	Label(1338,TopY+48,Preview.Id==2 ? TEXT("지휘 기술") : IsSpell ? TEXT("마법") : TEXT("소지품"),18,Muted,2);
	RealmCopy(722,TopY+105,616,Preview.Effect,20,Paper);
}

void AEWFrontierHUD::RealmDiscovery()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const auto& Site=M.Sites[M.EncounterSite];
	const auto& Info=M.DiscoveryInfo(Site.Discovery);
	const auto& H=M.Leaders[M.EncounterHero];
	Sheet(240,166,1120,584,Gold);
	AtlasDiscovery(Site.Discovery,376,251,133);
	Label(479,249,Site.Name,31,Gold);
	Portrait(M.EncounterHero,1090,250,38,Ally);
	Label(1147,250,H.Name,22,Paper);
	RealmButton(1274,190,51,46,TEXT("×"),RA::Withdraw);
	for (int Choice=0;Choice<2;++Choice)
	{
		const float X=537+526*Choice;
		const bool Equip=Choice==1;
		const bool Over=FBox2D({X-166,627},{X+166,675}).IsInsideOrOn(Mouse);
		const auto Tint=Equip ? Gold : Ally;
		Plate(X-248,345,496,350,Over ? Ink(0x1a3b48) : Well,Over ? Paper : Tint,10);
		RealmBadge(FRealm::GiftIcon(Site.Discovery,Equip),X,439,132);
		Label(X,538,Equip ? Info.Item : Info.Immediate,26,Paper,1);
		const FString Benefit=Equip ? FString(Info.Passive) : M.JourneyChoice(M.EncounterHero,M.EncounterSite).Description;
		RealmCopy(X,589,449,Benefit,19,Tint,1);
		Plate(X-166,627,332,48,Over ? Paper : Tint,Tint,4);
		Label(X,651,Equip ? TEXT("영웅에게 장착") : TEXT("즉시 사용"),20,Dark,1);
		RealmButton(X-166,627,332,48,{},RA::Choose,Choice,M.EncounterSite);
		RealmTooltip(X-166,627,332,48,Equip ? TEXT("장비 선택") : TEXT("즉시 보상 선택"),TEXT("하나를 받으면 다른 보상은 사라집니다."));
	}
}

void AEWFrontierHUD::RealmShrine()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const auto& Site=M.Sites[M.EncounterSite];
	const auto& H=M.Leaders[M.EncounterHero];
	Sheet(140,145,1320,609,Gold);
	Label(800,201,Site.Belfry() ? Site.Name+TEXT("   1층") : Site.Name,31,Gold,1);
	Rect(185,248,1230,1,Rule);
	Portrait(M.EncounterHero,414,392,80,Ally);
	Label(414,522,H.Name+TEXT("   ")+TEXT("병력 ")+Num(H.Total()),25,Ally,1);
	Label(689,417,TEXT("VS"),29,Gold,1);
	int Order=0;
	const int N=Site.Guardians.Groups();
	for (const auto& U:Site.Guardians.Stacks)
	{
		if (!U.Count) continue;
		const float X=1087+(Order++-(N-1)*.5f)*182;
		UnitCard(UnitArt(M.Cities[U.City].Family,U.Tier,U.Company,U.School),X,368,155,Enemy);
		Label(X,483,M.UnitName(U.City,U.Tier,U.Company,U.School),18,Paper,1);
		Label(X,519,Num(U.Count)+TEXT("명"),22,Enemy,1);
	}
	Rect(185,568,1230,1,Rule);
	if (Site.Belfry())
	{
		RealmTile(BelfryArt,3,240,655,83,2,2);
		Label(302,633,TEXT("1층   ")+GoldAmount(M.BellGold(1)),21,Gold);
		Label(302,674,TEXT("최상층   메아리 종"),18,Muted);
	}
	else
	{
		RealmBadge(M.RelicIcon(Site.RelicCity),239,656,90);
		Label(310,635,TEXT("승리 보상"),18,Muted);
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
	Sheet(171,184,1258,531,Gold);
	const auto& Site=M.Sites[M.EncounterSite];
	Label(800,249,Site.Name,30,Gold,1);
	Rect(212,295,1176,1,Rule);
	Portrait(Id,385,432,79,Ally);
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
		RealmCopy(1132,524,495,M.CompanyInfo(Kind).Skill,18,Gold,1);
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
	const auto Destination=RealmHeroPortrait(M.RewardHero,M.HeroCount);
	const auto At=FMath::Lerp(P,Destination,double(T));
	if (T<1)
	{
		RealmBadge(M.RewardIcon,At.X,At.Y-180*T*(1-T),46);
		const int Token=M.RewardIcon==100 ? 6 : (M.RewardIcon>=FRealm::TreasureIcon+8 && M.RewardIcon<=FRealm::TreasureIcon+10) || (M.RewardIcon>=Atlas::RelicBase && M.RewardIcon<Atlas::RelicBase+Atlas::End-3) ? 7 : -1;
		if (Token>=0) Icon(Token,FMath::Lerp(P.X,double(RealmTokenX(Token-4)),double(T)),FMath::Lerp(P.Y,37.,double(T)),32);
	}
	Plate(479,570,642,73,Base,Gold,8);
	RealmBadge(M.RewardIcon,524,607,43);
	RealmCopy(568,606,529,M.Reward,19,Paper);
	RealmTooltip(479,570,642,73,TEXT("획득한 보상"),M.Reward,TEXT("클릭  영웅 정보"));
	Meter(484,637,632,3,M.RewardTime/3,Gold);
	RealmButton(479,570,642,73,{},RA::Reward);
}

void AEWFrontierHUD::RealmUnitInfo()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const int Id=RealmUI.UnitCity,Tier=RealmUI.UnitTier;
	const auto& C=M.Cities[Id];
	const auto Kind=RealmUI.UnitCompany;
	if (Kind==ECompany::Regular) { RealmLineage(); return; }
	const auto Stats=RealmUI.ViewingColumn && M.Column.Count ? M.ColumnStats :
		M.UnitStats(Id,Tier,!RealmUI.ViewingColumn && (C.Friendly || RealmUI.Previous==RP::Character),Kind);
	Sheet(385,213,830,484,Gold);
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
