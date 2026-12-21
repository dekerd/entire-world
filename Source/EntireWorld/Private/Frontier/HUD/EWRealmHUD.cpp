#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"

using namespace EW::Frontier;
using RA=EW::Frontier::HUD::ERealmAction;
using RP=EW::Frontier::HUD::ERealmPage;

namespace
{
const TCHAR* const Funds[]={TEXT("연구"),TEXT("기적"),TEXT("부적"),TEXT("유물")};
const TCHAR* const Doctrines[]={TEXT("마법"),TEXT("신앙"),TEXT("주술"),TEXT("고대")};
FString SecondsLeft(float T) { return HUD::Num(FMath::CeilToInt(T))+TEXT("초"); }
FString Soldiers(int N) { return HUD::Num(N)+TEXT("명"); }
FString PriceTag(int N) { return HUD::Num(N)+TEXT(" G"); }
}

void AEWFrontierHUD::RealmArt(UTexture2D* Art,float X,float Y,float W,float H)
{
	if (Art) DrawTexture(Art,Left+X*Scale,Top+Y*Scale,W*Scale,H*Scale,0,0,1,1);
}

void AEWFrontierHUD::RealmButton(float X,float Y,float W,float H,FString Text,RA Action,int A,int B,int C,bool Active,bool Primary)
{
	using namespace EW::Frontier::HUD;
	const FBox2D Bounds({X,Y},{X+W,Y+H});
	if (Active) RealmUI.Targets.Add({Bounds,Action,A,B,C});
	if (Text.IsEmpty()) return;
	const bool Over=Active && Bounds.IsInside(Mouse);
	const auto Fill=!Active ? Well : Primary ? (Over ? Paper : Gold) : Over ? Teal : Ink(0x1b3041);
	Plate(X,Y,W,H,Fill,Over ? Paper : Active ? Border : Rule,4);
	Label(X+W/2,Y+H/2,Text,H>=44 ? 19 : 16,!Active ? Muted : Primary ? Dark : Paper,1);
}

void AEWFrontierHUD::RealmObjectHit(float X,float Y,float W,float H,FRealmObject Object,int Id)
{
	RealmUI.Targets.Add({FBox2D({X,Y},{X+W,Y+H}),RA::Object,Id,0,0,Object});
}

void AEWFrontierHUD::DrawRealm()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	if (!FieldArt)
	{
		const auto Path=FPaths::ProjectDir()/TEXT("Resources/Realm");
		FieldArt=FImageUtils::ImportFileAsTexture2D(Path/TEXT("field.png"));
	}
	RealmUI.Targets.Reset();
	if (M.Phase!=ERoundStage::Manage) Rect(0,0,1600,900,Dark);
	const bool Managing=M.Phase==ERoundStage::Manage;
	if (!Managing && !M.Title)
	{
		bRealmSettings=false;
		RealmConfirm=RA::Cancel;
	}
	if (M.Title || bRealmFinish)
	{
		SetTownMusic(M.Title ? 0 : -1);
		if (M.Title) RealmSystem();
		else RealmEnding();
	}
	else
	{
		if (Managing && M.EncounterHero>=0 && RealmUI.Page!=RP::Encounter)
		{
			RealmUI.Hero=RealmUI.ActiveHero=M.EncounterHero;
			RealmUI.Site=-1;
			RealmUI.Page=RP::Encounter;
			RealmUI.Split={};
		}
		if (RealmUI.VisitCity>=0)
		{
			const int I=RealmUI.VisitHero,J=RealmUI.VisitCity;
			if (!Managing || RealmUI.Page!=RP::Map || RealmUI.Hero!=I || !M.Cities[J].Friendly || !M.AtCity(J,M.Leaders[I].Goal()))
				RealmUI.VisitCity=RealmUI.VisitHero=-1;
			else if (M.Visitor(J,I)==I) RealmUI.OpenExchange(I,J);
		}
		if (!Managing || RealmUI.Page!=RP::Exchange) RealmUI.Split={};
		const bool TownUnit=RealmUI.Page==RP::InspectUnit && RealmUI.Previous==RP::City;
		const bool InTown=Managing && (TownUnit || RealmUI.Page==RP::City || (RealmUI.Page==RP::Exchange && RealmUI.ReturnTo==RP::City) || RealmUI.Page>=RP::Recruit);
		SetTownMusic(InTown ? RealmUI.City : -1);
		if (!Managing) RealmBattle();
		else
		{
			if (RealmUI.Page==RP::Map) RealmMap();
			else if (InTown) RealmCity();
			else
			{
				DrawFog(M.Territory);
				Rect(0,0,1600,900,Ink(0x050e18,.78f));
				if (RealmUI.Page==RP::Plan) RealmPlan();
				else if (RealmUI.Page==RP::Assault) RealmAssault();
				else if (RealmUI.Page==RP::Character) RealmCharacter();
				else if (RealmUI.Page==RP::Encounter) RealmEncounter();
				else if (RealmUI.Page==RP::InspectUnit) RealmUnitInfo();
				else if (RealmUI.Page==RP::Exchange) RealmExchange();
				else RealmDialog();
			}
			Rect(0,0,1600,77,Ink(0x0c1c27,.98f));
			Rect(0,75,1600,2,Border);
			Icon(8,45,37,40);
			Label(74,37,Num(M.Wealth),29,Gold);
			Label(150,38,FString::Printf(TEXT("+%.1f / 분"),M.Income()),16,Ally);
			for (int I=0;I<4;++I)
			{
				const float X=253+I*97;
				Icon(4+I,X,37,29);
				Label(X+17,37,FString(Funds[I])+TEXT(" ")+Num(M.Tokens[I]),16,Paper);
			}
			if (RealmUI.Page==RP::Map || RealmUI.Page==RP::City) RealmButton(12,6,614,64,{},RA::Stock);
			if (RealmUI.Page==RP::Map)
			{
				RealmButton(984,14,152,47,TEXT("전선 편성"),RA::Plan);
				RealmMark(1161,38,10,true,Ally);
				Label(1181,38,(M.Owned()==M.Cities.Num() ? TEXT("최후 · ") : TEXT(""))+M.Cities[M.Defense.Gate].Name,18,Paper);
				Label(1362,38,Clock(FMath::CeilToInt(M.Remaining)),26,M.Remaining<=10 ? Enemy : Gold,1);
			}
			else if (RealmUI.Page==RP::Exchange && !InTown) RealmButton(1245,14,167,47,TEXT("도시 열기"),RA::OpenCity);
			else if (RealmUI.Page!=RP::Encounter)
			{
				const bool Child=InTown && RealmUI.Page!=RP::City;
				RealmButton(1245,14,167,47,Child ? TEXT("도시로") : TEXT("세계 지도"),Child ? RA::Back : RA::Map);
			}
			RealmButton(1424,14,138,47,TEXT("메뉴"),RA::Settings);
			if (RealmUI.Page==RP::Map && M.RewardTime>0) RealmLoot();
		}
		if (RealmUI.Split.Amount>0) RealmSplitDialog();
		if (M.NoticeTime>0)
		{
			Plate(522,107,556,45,Base,Border,8);
			Label(800,129,M.Notice,18,Gold,1);
		}
		if (bRealmSettings || RealmConfirm!=RA::Cancel) RealmSystem();
	}
	if (M.Transition.Active())
	{
		RealmUI.Targets.Reset();
		CancelMapPress();
		bMiniDrag=false;
		DrawRealmTransition();
	}
	else RealmCueStage=0;
	PlayerOwner->CurrentMouseCursor=RealmUI.Targets.ContainsByPredicate([this](const auto& T){return T.Bounds.IsInside(Mouse);}) ?
		EMouseCursor::Hand : EMouseCursor::Default;
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(),TEXT("EWRealmChecks"))) RealmChecks();
#endif
}

void AEWFrontierHUD::RealmMap()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	DrawFog(M.Territory);
	Fade(0,648,1600,252,Mist,Dark);
	for (const auto& H : M.Leaders)
		if (H.Remaining>0)
		{
			DrawRoute(H.At,H.To,false);
			const auto End=Screen(H.To);
			Gem(End.X,End.Y,12,Ally);
		}
	for (int I=0;I<3;++I)
	{
		const auto& C=M.Cities[I];
		if (!C.Friendly && !M.Territory.Known(C.At)) continue;
		const auto P=Screen(C.At);
		const bool Chosen=RealmUI.FocusTown && RealmUI.City==I && RealmUI.Hero<0 && RealmUI.Site<0;
		RealmObjectHit(P.X-78,P.Y-122,156,180,FRealmObject::Town(I),I);
		const bool Hover=FMath::Abs(Mouse.X-P.X)<78 && FMath::Abs(Mouse.Y-P.Y+32)<90;
		if (Chosen || Hover) SelectionFrame(P+FVector2D(0,15),76,43,Hover);
		RealmMark(P.X,P.Y-116,15,I==M.Defense.Gate,C.Friendly ? Ally : Enemy);
		if (Hover)
		{
			Plate(P.X-73,P.Y+48,146,32,Base,C.Friendly ? Ally : Enemy,5);
			Label(P.X,P.Y+64,RealmUI.Hero>=0 && C.Friendly ? C.RecruitName() : C.Name,16,Paper,1);
			if (RealmUI.Hero>=0 && C.Friendly)
			{
				Plate(P.X-73,P.Y+80,146,32,Base,Ally,5);
				Label(P.X,P.Y+96,TEXT("최대 ")+Soldiers(M.MaxPickup(I,RealmUI.Hero)),16,Ally,1);
			}
		}
	}
	for (int I=0;I<4;++I)
	{
		const auto& S=M.Sites[I];
		if (!M.Territory.Known(S.At)) continue;
		const auto P=Screen(S.At);
		if (P.X<0 || P.X>1600 || P.Y<103 || P.Y>665) continue;
		const int Icons[]={10,11,0,14};
		Disc(P.X,P.Y-19,23,Base);
		Gem(P.X,P.Y-19,31,S.Taken ? Ally : Gold);
		RealmBadge(I==FRealm::Den ? 101 : Icons[I],P.X,P.Y-19,32);
		if (FVector2D::Distance(P,Mouse)<60)
		{
			Plate(P.X-55,P.Y+11,110,31,Base,S.Taken ? Ally : Border,4);
			Label(P.X,P.Y+26,S.Name,16,S.Taken ? Ally : Paper,1);
		}
		RealmObjectHit(P.X-55,P.Y-50,110,94,FRealmObject::Site(I),I);
	}
	for (int I=0;I<M.HeroCount;++I)
	{
		const auto& H=M.Leaders[I];
		const auto P=Screen(H.At);
		const auto Edge=RealmUI.Hero==I ? Ally : Gold;
		const float HX=356+85*I;
		Portrait(I,HX,797,35,Edge);
		Disc(HX+24,823,14,Dark);
		Label(HX+24,823,Num(H.Level),15,Gold,1);
		RealmObjectHit(HX-40,753,80,90,FRealmObject::Actor(I),I);
		if (P.Y>97 && P.Y<688 && P.X>=0 && P.X<1600)
		{
			if (RealmUI.Hero==I) SelectionFrame(P,29,15,false);
			Portrait(I,P.X,P.Y-62,20,Edge);
			RealmObjectHit(P.X-33,P.Y-85,66,99,FRealmObject::Actor(I),I);
		}
	}
	FHero First{},Second{};
	First.At=M.Leaders[0].At;
	Second.At=M.Leaders[1].At;
	FWorldMap Markers(M.Territory,First,Second);
	if (M.HeroCount<2) Markers.Deputy=nullptr;
	for (const auto& C : M.Cities) if (C.Friendly || M.Territory.Known(C.At))
		Markers.Towns.Add({C.Family,C.At,C.Friendly,false,C.Health,C.MaxHealth(),{}});
	const double Home=M.Cities[0].At.X;
	Minimap({Markers,FWaveForecast{},Home,EPhase::Playing});
	const auto Target=M.Cities[M.Defense.Gate].At;
	const auto Pin=MiniCenter+FVector2D(FGlobe::Longitude(Target.X-Home),Target.Y)*(MiniWidth/FGlobe::Circumference);
	RealmMark(Pin.X,Pin.Y,6,true,Ally);
	for (const auto& S : M.Sites)
	{
		if (!M.Territory.Known(S.At)) continue;
		const auto P=MiniCenter+FVector2D(FGlobe::Longitude(S.At.X-Home),S.At.Y)*(MiniWidth/FGlobe::Circumference);
		Disc(P.X,P.Y,3,S.Taken ? Ally : Gold);
	}
	if (M.Expedition) RealmMarch();
	else RealmUI.MarchSelected=false;
	if (RealmUI.MarchSelected || (RealmUI.Hero<0 && RealmUI.Site<0 && !RealmUI.FocusTown)) return;
	Sheet(500,705,1077,175,RealmUI.Hero>=0 ? Ally : Gold);
	if (RealmUI.Hero>=0)
	{
		const int Id=RealmUI.Hero;
		const auto& H=M.Leaders[Id];
		RealmButton(511,714,206,155,{},RA::Character);
		Label(535,735,H.Name+TEXT("   Lv. ")+Num(H.Level),26,Paper);
		const FString Task=H.Site>=0 ? M.Sites[H.Site].Name : H.Delivering ? TEXT("성배 운반") :
			H.Assault>=0 ? M.Cities[H.Assault].Name+TEXT(" 공성") : H.Front>=0 ? M.Defense.Name : H.Remaining>0 ? TEXT("이동 중") : TEXT("대기 중");
		Label(535,777,Task+(H.Remaining>0 ? TEXT("  ")+SecondsLeft(H.Remaining) : TEXT("")),17,Ally);
		Label(535,831,H.Chalice ? TEXT("태양의 성배") : H.PowerName(),17,Gold);
		Rect(729,719,1,150,Rule);
		Label(755,730,TEXT("직속 부대"),18,Paper);
		Label(1459,725,TEXT("지도력   ")+Num(H.Total())+TEXT(" / ")+Num(H.Capacity()),18,Ally,2);
		RealmRoster(Id,745,751,807,false);
		return;
	}
	if (RealmUI.Site>=0)
	{
		const auto& S=M.Sites[RealmUI.Site];
		Label(548,748,S.Name,28,Gold);
		Label(548,805,RealmUI.Site==FRealm::Den ? TEXT("잿빛 늑대    ")+Num(M.Wolves)+TEXT("마리") : S.Benefit,20,Paper);
		Label(1170,782,S.Taken ? (RealmUI.Site==FRealm::Den ? TEXT("토벌 완료") : TEXT("확보 완료")) : TEXT("탐험 가능"),22,Ally);
		return;
	}
	const int Id=RealmUI.City;
	const auto& C=M.Cities[Id];
	CastleView(Id,520,739,140,101);
	Label(676,749,(C.Friendly ? TEXT("아군 도시   ") : TEXT("적 도시   "))+Num(C.Population)+TEXT("단계"),16,C.Friendly ? Ally : Enemy);
	Label(676,787,C.Name,26,Paper);

	UnitCard(UnitArt(Id,C.Population),882,788,115,Border);
	RealmButton(835,721,258,143,{},RA::InspectUnit,Id,C.Population);
	Label(940,749,TEXT("모집 유닛"),16,Muted);
	Label(940,783,C.RecruitName(),21,Paper);
	Label(940,821,Num(C.Population)+TEXT("단계"),16,Muted);
	for (int X : {826,1100,1336}) Rect(X,713,1,145,Rule);
	Label(1218,743,C.Friendly ? TEXT("주둔군") : TEXT("수비대"),18,Muted,1);
	Label(1218,788,Soldiers(C.Guard),36,C.Friendly ? Ally : Enemy,1);
	if (C.Friendly) RealmButton(1359,757,192,54,TEXT("도시 열기"),RA::OpenCity,0,0,0,true,true);
}

void AEWFrontierHUD::RealmPlan()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const auto& L=M.Defense;
	Sheet(125,113,1350,740,Gold);
	CastleView(L.Gate,174,143,135,90);
	RealmMark(322,188,11,true,Ally);
	Label(351,188,M.Owned()==M.Cities.Num() ? TEXT("최후 · ")+L.Name : L.Name,31,Gold);
	RealmButton(171,134,641,107,{},RA::Front);
	Label(840,173,TEXT("아군  ")+Soldiers(L.Sent()),22,Ally);
	Label(1273,173,TEXT("적군  ")+Soldiers(L.Threat),22,Enemy);
	Meter(840,210,527,8,float(L.Sent())/(L.Sent()+L.Threat),Ally);
	Label(202,270,TEXT("도시"),18,Muted);
	Label(615,270,TEXT("주둔군"),18,Muted,1);
	Label(927,270,TEXT("참전"),18,Muted,1);
	Label(1286,270,TEXT("잔류"),18,Muted,1);
	int Row=0;
	for (int I : {0,2,1})
	{
		const auto& C=M.Cities[I];
		if (!C.Friendly) continue;
		const float Y=296+100*Row++;
		Rect(167,Y,1260,90,Well);
		UnitCard(UnitArt(I,C.Population),227,Y+45,74,Gold);
		Label(286,Y+29,C.Name,21,RealmUI.FocusTown && RealmUI.City==I ? Gold : Paper);
		RealmObjectHit(169,Y,487,90,FRealmObject::Town(I),I);
		Label(286,Y+62,C.RecruitName(),16,Muted);
		Label(615,Y+45,Soldiers(C.Guard),21,Paper,1);
		const int N=L.Battle.Levy[I];
		Label(927,Y+45,Soldiers(N),25,Ally,1);
		for (int D : {-5,-1,1,5})
		{
			const float Offset=D<0 ? (D==-5 ? -164 : -105) : (D==1 ? 56 : 115);
			RealmButton(927+Offset,Y+23,49,45,(D>0 ? TEXT("+") : TEXT(""))+Num(D),RA::Levy,I,0,D,D<0 ? N>=-D : M.Reserve(I)>=D);
		}
		Label(1286,Y+45,Soldiers(M.Reserve(I)),23,Gold,1);
	}
	RealmPlanLeader();
	Rect(170,728,1258,1,Rule);
	RealmButton(849,758,223,57,TEXT("세계 지도"),RA::Map);
	RealmButton(1090,758,316,57,TEXT("방어전 시작"),RA::Fight,0,0,0,true,true);
}

void AEWFrontierHUD::RealmDialog()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	Sheet(290,218,1020,497,Gold);
	RealmButton(1237,239,48,42,TEXT("×"),RA::Back);
	Rect(333,318,934,1,Rule);
	if (RealmUI.Page==RP::Stock)
	{
		Label(345,272,TEXT("공유 금고"),29,Gold);
		Icon(8,378,376,49);
		Label(425,378,PriceTag(M.Wealth)+FString::Printf(TEXT("     ·     분당 +%.1f G"),M.Income()),23,Paper);
		for (int I=0;I<4;++I)
		{
			const float X=445+235*I;
			Icon(I+4,X,460,51);
			Label(X,509,FString(Funds[I])+TEXT("   ")+Num(M.Tokens[I]),20,Schools[I],1);
			Label(X,544,FString(Doctrines[I])+TEXT(" 사상"),16,Muted,1);
		}
		for (int I=0;I<2;++I)
		{
			const auto& S=M.Sites[I];
			if (S.Taken) Label(350,608+42*I,S.Name+TEXT("      ")+S.Benefit,18,Ally);
		}
		return;
	}
	if (RealmUI.Page==RP::Offer)
	{
		const int Id=RealmUI.Visitor;
		const auto& H=M.Leaders[Id];
		Label(345,272,TEXT("전설 성물 봉헌"),29,Gold);
		Portrait(Id,503,433,76,Ally);
		Label(503,558,H.Name,24,Ally,1);
		Label(800,427,TEXT("태양의 성배   →"),23,Gold,1);
		CastleView(RealmUI.City,980,359,222,149);
		Label(1091,558,M.Cities[RealmUI.City].Name,20,Paper,1);
		RealmButton(568,614,464,60,M.CanOffer(Id) ? TEXT("성배 봉헌") : H.Delivering ? TEXT("운반 중   ")+SecondsLeft(H.Remaining) : TEXT("지휘 예약 해제 후 운반"),RA::Deliver,0,0,0,!H.Delivering && H.Site<0,true);
		return;
	}
	const int Target=RealmUI.ExpeditionTarget;
	const int From=RealmUI.City;
	if (!M.Cities.IsValidIndex(Target) || !M.Cities[From].Friendly || M.Cities[Target].Friendly) { RealmUI.Page=RP::Map; return; }
	const int Max=M.Reserve(From);
	RealmUI.Troops=FMath::Clamp(RealmUI.Troops,0,Max);
	const int Count=RealmUI.Troops;
	Label(345,272,M.Cities[Target].Name+TEXT(" 원정"),29,Gold);
	int Index=0;
	for (int I=0;I<M.Cities.Num();++I)
		if (M.Cities[I].Friendly && M.Reserve(I)>0)
			RealmButton(738+Index++*225,249,211,46,M.Cities[I].Name+TEXT("   ")+Soldiers(M.Reserve(I)),RA::Origin,I,0,0,true,I==From);
	CastleView(From,374,354,215,138);
	CastleView(Target,1011,354,215,138);
	Label(481,530,M.Cities[From].Name+TEXT("   ·   잔류 ")+Soldiers(Max-Count),20,Ally,1);
	Label(1118,530,M.Cities[Target].Name+TEXT("   ·   수비 ")+Soldiers(M.Cities[Target].Guard),20,Enemy,1);
	Label(800,360,TEXT("원정대   ·   12초"),19,Gold,1);
	RealmButton(669,398,49,52,TEXT("−"),RA::Count,-1,0,0,Count>0);
	Label(800,424,Soldiers(Count),26,Paper,1);
	RealmButton(882,398,49,52,TEXT("+"),RA::Count,1,0,0,Count<Max);
	RealmButton(701,467,198,42,TEXT("잔류 전원"),RA::Count,Max-Count);
	const int Margin=Count-M.Cities[Target].Guard;
	Label(800,573,Margin>0 ? TEXT("점령 예상   ·   생존 ")+Soldiers(Margin) : TEXT("수비 예상   ·   적 잔류 ")+Soldiers(-Margin),18,Margin>0 ? Ally : Enemy,1);
	RealmButton(394,612,390,59,TEXT("전선 편성 변경"),RA::Plan);
	RealmButton(810,612,390,59,M.Contested(Target) && !M.Expedition ? TEXT("공성 중") : M.Expedition ? TEXT("원정 중   ")+SecondsLeft(M.March) : M.Remaining<12 ? TEXT("시간 부족") : TEXT("원정 출발"),RA::Attack,0,0,0,!M.Expedition && !M.Contested(Target) && Count && M.Remaining>=12,true);
}

void AEWFrontierHUD::RealmAssault()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const int I=RealmUI.Hero,J=RealmUI.City;
	const auto& C=M.Cities[J];
	if (C.Friendly || I<0 || !M.Territory.Known(C.At)) { RealmUI.Page=RP::Map; return; }
	const auto& H=M.Leaders[I];
	Sheet(122,169,1356,577,Gold);
	Label(179,226,TEXT("공성 준비"),28,Gold);
	RealmButton(1381,201,50,46,TEXT("×"),RA::Map);
	Rect(172,277,1256,1,Rule);
	Portrait(I,255,382,64,Ally);
	Label(354,359,H.Name,30,Paper);
	Label(354,409,TEXT("직속 부대    ")+Soldiers(H.Total()),21,Ally);
	CastleView(J,907,316,210,132);
	Label(1153,359,C.Name,30,Paper);
	Label(1153,409,TEXT("수비대    ")+Soldiers(C.Guard),21,Enemy);
	RealmRoster(I,171,476,559,false);
	Label(800,445,TEXT("VS"),31,Gold,1);
	Rect(799,307,1,97,Rule);
	Rect(799,486,1,102,Rule);
	int Groups=0;
	for (int Count:M.Works[J].Garrison) if (Count) ++Groups;
	float X=1155-55*(Groups-1);
	if (!Groups) Label(1155,532,TEXT("수비대 없음"),20,Muted,1);
	for (int Tier=FCity::Tiers;Tier>0;--Tier)
	{
		const int Count=M.Works[J].Garrison[Tier-1];
		if (!Count) continue;
		UnitCard(UnitArt(J,Tier),X,507,73,Enemy);
		RealmButton(X-45,461,90,141,{},RA::InspectUnit,J,Tier);
		Label(X,562,C.Unit(Tier).Name,15,Paper,1);
		Label(X,589,Soldiers(Count),17,Enemy,1);
		X+=110;
	}
	Rect(172,622,1256,1,Rule);
	const int Seconds=M.ApproachSeconds(J,H.At);
	const FString Caption=!H.Total() ? TEXT("병력 없음") : M.Contested(J) ? TEXT("공격 진행 중") :
		Seconds ? TEXT("공성 출발     ")+SecondsLeft(Seconds) : TEXT("공성 시작");
	RealmButton(600,650,400,64,Caption,RA::Assault,0,0,0,M.CanAssault(I,J),true);
}

void AEWFrontierHUD::RealmBattle()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	RealmArt(FieldArt);
	const auto& L=M.Engagement();
	if (M.Phase==ERoundStage::Report)
	{
		Rect(0,0,1600,900,Ink(0x06121c,.73f));
		Sheet(385,166,830,564,Gold);
		CastleView(L.Gate,642,217,316,190);
		if (M.Siege)
		{
			Label(800,460,M.Cities[L.Gate].Name+(L.Won ? TEXT(" 점령") : TEXT(" 공성 실패")),35,L.Won ? Ally : Enemy,1);
			Label(800,531,M.Leaders[L.Leader].Name+TEXT("   ·   생존 ")+Soldiers(L.Survivors(true))+TEXT("    전사 ")+Soldiers(L.Battle.AlliedLosses)+TEXT("    적 처치 ")+Soldiers(L.Battle.EnemyLosses),21,Paper,1);
			RealmButton(598,610,404,60,TEXT("세계 지도로"),RA::Next,0,0,0,true,true);
			return;
		}
		const auto& Target=M.Cities[L.Gate];
		const auto ResultColor=L.Won ? Ally : Enemy;
		RealmMark(800,211,20,false,ResultColor);
		Label(800,448,L.Won ? TEXT("방어전 승리") : TEXT("방어전 패배"),35,ResultColor,1);
		const FString CityResult=L.CityLost ? Target.Name+TEXT(" 함락") :
			Target.Name+(L.Won ? TEXT("   ·   주둔군 ") : TEXT(" 유지   ·   주둔군 "))+Soldiers(Target.Guard);
		Label(800,504,CityResult,23,L.CityLost ? Enemy : Paper,1);
		Label(800,557,TEXT("참전  ")+Soldiers(L.Sent())+TEXT("      전사  ")+Soldiers(L.Battle.AlliedLosses)+TEXT("      귀환  ")+Soldiers(L.Survivors(true)),20,Muted,1);
		const bool Over=M.Ending!=ERealmEnding::None;
		RealmButton(598,610,404,60,Over ? TEXT("최종 결과") : TEXT("다음 라운드"),Over ? RA::Finish : RA::Next,0,0,0,true,true);
		return;
	}
	auto Field=ReadField(L.Battle,M.Cities);
	Field.Siege=M.Siege.IsSet();
	DrawField(Field);
	Plate(408,13,784,78,Base,Gold);
	RealmMark(434,45,9,true,M.Siege ? Enemy : Ally);
	Label(452,45,!M.Siege && M.FinalWave ? TEXT("최후 · ")+L.Name : L.Name,23,Paper);
	Label(819,45,Soldiers(L.Survivors(true))+TEXT("   VS   ")+Soldiers(L.Survivors(false)),22,Paper,1);
	Label(1090,45,Clock(L.Battle.FightSeconds),21,Gold,1);
	Meter(451,72,698,6,L.Battle.Position*.01,Ally);
	if (L.Leader>=0)
	{
		const auto& H=M.Leaders[L.Leader];
		Portrait(L.Leader,89,828,43,Ally);
		Label(153,821,H.Name,22,Paper);
		RealmButton(1333,800,239,64,L.SpellUsed ? TEXT("시전 완료") : H.PowerName(),RA::Cast,0,0,0,!L.SpellUsed,true);
	}
	else Label(138,831,TEXT("지휘관 없음"),19,Paper,1);
}
