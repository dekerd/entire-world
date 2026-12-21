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
	RealmRoster(RealmUI.Hero,582,228,764,false);
	Label(589,396,TEXT("장비"),20,Muted);
	Label(781,396,TEXT("성물"),20,Muted);
	Label(965,396,TEXT("마법"),20,Muted);
	const int Item=RealmUI.Item;
	int Column=0;
	for (int I=0;I<6;++I)
	{
		const bool Has=I==0 ? H.Fang : I==1 ? H.Chalice : I==2 || (H.Spells & (1<<(I-3)));
		if (!Has && I>=2) continue;
		const float X=I<2 ? 586+190*I : 960+100*Column++;
		Plate(X,432,83,86,Well,Item==I ? Gold : Has ? Ally : Rule,6);
		if (!Has) { Label(X+41,475,TEXT("—"),19,Muted,1); continue; }
		RealmBadge(I==0 ? 100 : I==1 ? 0 : I==2 ? SpellArt : I+1,X+41,475,57);
		RealmButton(X,432,83,86,{},RA::Item,I);
	}
	Rect(589,568,751,1,Rule);
	if (Item<0) return;
	const FString Name=Item==0 ? TEXT("늑대 송곳니") : Item==1 ? TEXT("태양의 성배") : Item==2 ? H.PowerName() : FRealm::SpellName(Item-3);
	const FString Effect=Item==0 ? TEXT("장착 중   ·   지휘하는 부대 공격력 +1") : Item==1 ? TEXT("브랜포드에 봉헌하면 전설 건물의 성물 조건 충족") :
		Item==2 ? (H.Power==FCommander::EPower::Delay ? TEXT("전투당 한 번   ·   적 공격 3초 지연") : TEXT("전투당 한 번   ·   공격 간격 35% 감소")) : FRealm::SpellEffect(Item-3);
	Label(589,629,Name,25,Gold);
	Label(589,694,Effect,20,Paper);
}

void AEWFrontierHUD::RealmEncounter()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const int Id=M.EncounterHero;
	if (!M.HasHero(Id)) { RealmUI.Page=RP::Map; return; }
	const auto& H=M.Leaders[Id];
	Sheet(171,184,1258,531,Gold);
	Label(800,249,M.Sites[FRealm::Den].Name,30,Gold,1);
	Rect(212,295,1176,1,Rule);
	Portrait(Id,385,432,79,Ally);
	Label(562,405,H.Name,26,Paper,1);
	Label(562,456,Num(H.Total())+TEXT("명"),28,Ally,1);
	Label(800,431,TEXT("VS"),30,Gold,1);
	RealmBadge(101,1020,432,123);
	Label(1194,405,TEXT("잿빛 늑대"),26,Paper,1);
	Label(1194,456,Num(M.Wolves)+TEXT("마리"),28,Enemy,1);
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
		const int Token=M.RewardIcon==100 ? 6 : M.RewardIcon==0 ? 7 : -1;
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
	const auto Stats=C.Profile(Tier,Tier>=3 ? C.School : -1,1);
	Sheet(385,213,830,484,Gold);
	RealmButton(1122,234,52,46,TEXT("×"),RA::Back);
	Label(449,269,C.Name+TEXT("    ·    ")+Num(Tier)+TEXT("단계"),21,Gold);
	Rect(444,312,706,1,Rule);
	UnitCard(UnitArt(Id,Tier),598,461,205,Border);
	Label(598,613,C.Unit(Tier).Name,27,Paper,1);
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
	DrawRoute(A.At,Here,false);
	DrawRoute(Here,B.At,false);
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
	Label(1030,758,TEXT("원정대   ")+Num(M.Expedition)+TEXT("명     ·     ")+Num(FMath::CeilToInt(M.March))+TEXT("초"),21,Gold,1);
	Meter(740,818,603,7,1-M.March/12,Ally);
}

void AEWFrontierHUD::RealmPlanLeader()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	Label(192,659,TEXT("지휘관"),23,Paper);
	int Current=-1;
	for (int I=0;I<M.HeroCount;++I) if (M.Leaders[I].Front==0) Current=I;
	if (RealmUI.PickingCommander)
	{
		for (int I=0;I<M.HeroCount;++I)
		{
			const float X=362+106*I;
			Portrait(I,X,657,34,RealmUI.Hero==I ? Ally : Border);
			RealmObjectHit(X-41,617,82,82,FRealmObject::Actor(I),I);
			if (Current==I) Gem(X,699,7,Gold);
		}
	}
	else
	{
		if (Current>=0) Portrait(Current,362,656,35,Ally);
		else { Disc(362,656,35,Well); Label(362,656,TEXT("+"),33,Gold,1); }
		RealmButton(316,611,96,95,{},RA::Commander);
	}
	const int Id=RealmUI.PickingCommander ? RealmUI.Hero : Current;
	if (!M.HasHero(Id)) return;
	const auto& H=M.Leaders[Id];
	Label(612,659,H.Name,21,Paper);
	if (M.ETA(Id,0)>M.Remaining) Label(742,659,TEXT("도착까지 ")+Num(M.ETA(Id,0))+TEXT("초"),17,Enemy);
	if (RealmUI.PickingCommander) RealmButton(1030,630,339,58,H.Front==0 ? TEXT("지휘 해제") : TEXT("지휘 배정"),RA::Assign,0,0,0,!H.Delivering,true);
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
