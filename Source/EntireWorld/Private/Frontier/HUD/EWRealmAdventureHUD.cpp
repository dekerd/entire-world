#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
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
	Label(589,404,TEXT("소지품"),20,Muted);
	Label(589,498,TEXT("마법"),20,Muted);
	const int Item=RealmUI.Item;
	int Items=0,Spells=0;
	auto Slot=[&](int Id,int IconId,bool Magic)
	{
		const float X=Magic ? 706+79*Spells++ : 692+74*Items++;
		const float Y=Magic ? 463 : 369;
		Plate(X,Y,70,70,Well,Item==Id ? Gold : Border,6);
		RealmBadge(IconId,X+35,Y+35,60);
		RealmButton(X,Y,70,70,{},RA::Item,Id);
	};
	if (H.Fang) Slot(0,FRealm::TreasureIcon+11,false);
	if (H.EchoBell) Slot(1,FRealm::BellIcon,false);
	for (int City=0;City<M.Cities.Num();++City)
		if (H.Carries(City)) Slot(10+City,M.RelicIcon(City),false);
	for (int I=0;I<int(EDiscovery::None);++I)
		if (H.Equipped(EDiscovery(I))) Slot(6+I,FRealm::TreasureIcon+I,false);
	if (!Items) Label(741,404,TEXT("—"),18,Muted,1);
	Slot(2,SpellArt,true);
	for (int I=0;I<3;++I) if (H.Spells & (1<<I)) Slot(3+I,I+4,true);
	Rect(589,568,751,1,Rule);
	if (Item<0) return;
	if (Item==1)
	{
		if (!H.EchoBell) return;
		Label(589,629,TEXT("메아리 종"),25,Gold);
		Label(589,694,TEXT("첫 시전 5초 후 지휘 기술을 한 번 더 사용"),20,Paper);
		return;
	}
	if (Item>=10)
	{
		const int City=Item-10;
		if (!H.Carries(City) || !M.Cities.IsValidIndex(City)) return;
		const auto& Town=M.Cities[City];
		Label(589,629,M.RelicName(City),25,Gold);
		Label(589,694,Town.Friendly || M.Territory.Known(Town.At) ? Town.Name+TEXT("에 봉헌해 5단계 건물을 해금") : TEXT("봉헌 도시 미발견"),20,Paper);
		return;
	}
	if (Item>=6)
	{
		const auto& Info=M.DiscoveryInfo(EDiscovery(Item-6));
		Label(589,629,Info.Item,25,Gold);
		Label(589,694,Info.Passive,20,Paper);
		return;
	}
	const FString Name=Item==0 ? TEXT("늑대 송곳니") : Item==2 ? H.PowerName() : M.SpellName(Item-3);
	const FString Effect=Item==0 ? TEXT("장착 중   ·   지휘하는 부대 공격력 +1") :
		Item==2 ? FString(H.EchoBell ? TEXT("전투당 두 번    ") : TEXT("전투당 한 번    "))+
			(H.Power==FCommander::EPower::Delay ? TEXT("적 공격 3초 지연") : TEXT("공격 간격 35% 감소")) : M.SpellEffect(Item-3);
	Label(589,629,Name,25,Gold);
	Label(589,694,Effect,20,Paper);
}

void AEWFrontierHUD::RealmDiscovery()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const auto& Site=M.Sites[M.EncounterSite];
	const auto& Info=M.DiscoveryInfo(Site.Discovery);
	const auto& H=M.Leaders[M.EncounterHero];
	Sheet(240,166,1120,584,Gold);
	PlaceArt(4+int(Site.Discovery),376,251,133);
	Label(479,249,Site.Name,31,Gold);
	Portrait(M.EncounterHero,1090,250,38,Ally);
	Label(1147,250,H.Name,22,Paper);
	RealmButton(1274,190,51,46,TEXT("×"),RA::Withdraw);
	for (int Choice=0;Choice<2;++Choice)
	{
		const float X=537+526*Choice;
		const bool Equip=Choice==1;
		const bool Over=FBox2D({X-248,345},{X+248,695}).IsInside(Mouse);
		const auto Tint=Equip ? Gold : Ally;
		Plate(X-248,345,496,350,Over ? Ink(0x1a3b48) : Well,Over ? Paper : Tint,10);
		RealmBadge(FRealm::TreasureIcon+int(Site.Discovery)+(Equip ? 0 : 4),X,439,132);
		Label(X,538,Equip ? Info.Item : Info.Immediate,26,Paper,1);
		Label(X,590,Equip ? Info.Passive : Info.Benefit,19,Tint,1);
		Plate(X-166,627,332,47,Over ? Tint : Base,Tint,4);
		Label(X,651,Equip ? TEXT("장착") : TEXT("사용"),20,Over ? Dark : Paper,1);
		RealmButton(X-248,345,496,350,{},RA::Choose,Choice,M.EncounterSite);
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
		UnitCard(UnitArt(U.City,U.Tier,U.Company),X,368,155,Enemy);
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
	const FVector2D Destination(356+85*M.RewardHero,797);
	const auto At=FMath::Lerp(P,Destination,double(T));
	if (T<1)
	{
		RealmBadge(M.RewardIcon,At.X,At.Y-180*T*(1-T),46);
		const int Token=M.RewardIcon==100 ? 6 : (M.RewardIcon>=FRealm::TreasureIcon+8 && M.RewardIcon<=FRealm::TreasureIcon+10) || (M.RewardIcon>=Atlas::RelicBase && M.RewardIcon<Atlas::RelicBase+Atlas::End-3) ? 7 : -1;
		if (Token>=0) Icon(Token,FMath::Lerp(P.X,253.+97*(Token-4),double(T)),FMath::Lerp(P.Y,37.,double(T)),32);
	}
	Plate(479,570,642,73,Base,Gold,8);
	RealmBadge(M.RewardIcon,524,607,43);
	Label(568,606,M.Reward,18,Paper);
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
	const auto Stats=RealmUI.ViewingColumn && M.Column.Count ? M.ColumnStats :
		M.UnitStats(Id,Tier,!RealmUI.ViewingColumn && (C.Friendly || RealmUI.Previous==RP::Character),Kind);
	Sheet(385,213,830,484,Gold);
	RealmButton(1122,234,52,46,TEXT("×"),RA::Back);
	Label(449,269,RealmUI.ViewingColumn ? TEXT("적 출병 부대") : TEXT("유닛 상세"),27,Gold);
	if (!RealmUI.InCity() || Id!=RealmUI.City) Label(860,269,C.Name,19,Muted,1);
	Label(1036,269,Num(Tier)+TEXT("단계"),19,Paper,1);
	Rect(444,312,706,1,Rule);
	UnitCard(UnitArt(Id,Tier,Kind),598,461,205,Border);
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
	const auto Pin=MiniCenter+FVector2D(FGlobe::Longitude(Here.X-M.Cities[0].At.X),Here.Y)*(MiniWidth/FGlobe::Circumference);
	Gem(Pin.X,Pin.Y,5,Gold);
	if (!RealmUI.MarchSelected) return;
	Sheet(500,705,1077,175,Ally);
	CastleView(M.Source,534,731,155,102);
	CastleView(M.Destination,1388,731,155,102);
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
