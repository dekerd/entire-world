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
		if (!Managing || !RealmUI.EditingArmy()) RealmUI.Split={};
		const bool TownUnit=RealmUI.Page==RP::InspectUnit && (RealmUI.Previous==RP::City || (RealmUI.Previous==RP::Exchange && RealmUI.ReturnTo==RP::City));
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
			Label(150,38,FString::Printf(TEXT("+%.1f / 턴"),M.Income()),16,Ally);
			for (int I=0;I<4;++I)
			{
				const float X=253+I*97;
				Icon(4+I,X,37,29);
				Label(X+17,37,FString(Funds[I])+TEXT(" ")+Num(M.Tokens[I]),16,Paper);
			}
			if (RealmUI.Page==RP::Map || RealmUI.Page==RP::City) RealmButton(12,6,614,64,{},RA::Stock);
			if (RealmUI.Page==RP::Map)
			{
				Icon(5,1010,37,35);
				Label(1036,38,Num(M.Round)+TEXT("일차   낮"),22,Gold);
				RealmMark(1174,38,9,true,Enemy);
				Label(1195,38,M.Cities[M.Defense.Gate].Name,18,Paper);
				RealmButton(1300,14,112,47,TEXT("턴 종료"),RA::Plan,0,0,0,true,true);
			}
			else if (RealmUI.Page==RP::Exchange && !InTown) RealmButton(1245,14,167,47,TEXT("도시 열기"),RA::OpenCity);
			else if (RealmUI.Page!=RP::Encounter && RealmUI.Page!=RP::Plan)
			{
				const bool Child=InTown && RealmUI.Page!=RP::City;
				RealmButton(1245,14,167,47,Child ? TEXT("도시로") : TEXT("세계 지도"),Child ? RA::Back : RA::Map);
			}
			RealmButton(1424,14,138,47,TEXT("메뉴"),RA::Settings);
			if (RealmUI.Page==RP::Map && M.RewardTime>0) RealmLoot();
		}
		if (RealmUI.Split.Amount>0) RealmSplitDialog();
		else if (RealmUI.Split.Dragging())
		{
			const auto& Stack=RealmUI.Split.Source;
			UnitCard(UnitArt(Stack.City,Stack.Tier),Mouse.X+12,Mouse.Y-28,83,Gold);
		}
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
#if !UE_BUILD_SHIPPING
	// Offscreen HUD checks have no OS pointer to hover a distant destination.
	if (M.Round==1 && RealmUI.Hero>=0 && FParse::Param(FCommandLine::Get(),TEXT("EWRealmChecks"))) Mouse={1333,477};
#endif
	TOptional<FVector2D> PreviewGoal;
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
		if (Hover && M.HasHero(RealmUI.Hero)) PreviewGoal=M.Approach(I,M.Leaders[RealmUI.Hero].At);
		if (Chosen || Hover) SelectionFrame(P+FVector2D(0,15),76,43,Hover);
		RealmMark(P.X,P.Y-116,15,I==M.Defense.Gate,C.Friendly ? Ally : Enemy);
		if (Hover)
		{
			Plate(P.X-73,P.Y+48,146,32,Base,C.Friendly ? Ally : Enemy,5);
			Label(P.X,P.Y+64,C.Name,16,Paper,1);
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
			if (M.Available(I)) PreviewGoal=S.At;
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
			H.Assault>=0 ? M.Cities[H.Assault].Name+TEXT(" 공성") : H.Remaining>0 ? TEXT("이동 중") : TEXT("대기 중");
		Label(535,777,Task+(H.Remaining>0 ? TEXT("  ")+SecondsLeft(H.Remaining) : TEXT("")),17,Ally);
		Label(535,818,FString::Printf(TEXT("이동력   %.1f / %.0f"),H.Movement,FCommander::DailyMove),17,H.Movement>0 ? Gold : Enemy);
		Meter(535,842,167,6,H.Movement/FCommander::DailyMove,Gold);
		if (!H.Remaining && Mouse.Y>80 && Mouse.Y<692 && !MiniBounds.IsInside(Mouse) && !bRealmSettings)
		{
			FVector Origin,Ray;
			if (!PreviewGoal && PlayerOwner->DeprojectScreenPositionToWorld(Left+Scale*Mouse.X,Top+Scale*Mouse.Y,Origin,Ray) && Ray.Z<0)
			{
				const auto GroundPoint=Origin-Ray*(Origin.Z/Ray.Z);
				PreviewGoal=FGlobe::Canonical({GroundPoint.Y,-GroundPoint.X});
			}
			if (PreviewGoal)
			{
				const auto Goal=PreviewGoal.GetValue();
				const double Cost=M.MoveCost(H.At,Goal);
				const double LeftOver=FMath::Max(0.,H.Movement-Cost);
				Rect(535+167*LeftOver/FCommander::DailyMove,842,167*(H.Movement-LeftOver)/FCommander::DailyMove,6,Cost>H.Movement ? Enemy : Ally);
				// Trace the same great-circle arc as Travel, including across the seam.
				const int Steps=FMath::Clamp(FMath::CeilToInt(Cost*3),1,96);
				for (int K=1;K<Steps;++K)
				{
					const double Fraction=double(K)/Steps;
					const auto P=Screen(FGlobe::Along(H.At,Goal,Fraction));
					if (P.Y>92 && P.Y<688 && !MiniBounds.IsInside(P))
						Disc(P.X,P.Y,2.5f,Cost*Fraction<=H.Movement ? Ally : Enemy);
				}
				if (H.Movement>0 && Cost>H.Movement)
				{
					const auto Stop=Screen(FGlobe::Along(H.At,Goal,H.Movement/Cost));
					if (Stop.Y>92 && Stop.Y<688 && !MiniBounds.IsInside(Stop)) Gem(Stop.X,Stop.Y,10,Gold);
				}
			}
		}
		Rect(729,719,1,150,Rule);
		Label(755,730,TEXT("직속 부대"),18,Paper);
		Label(1459,725,TEXT("지도력   ")+Num(H.Total())+TEXT(" / ")+Num(H.Capacity()),18,Ally,2);
		RealmRoster(FRealmObject::Actor(Id),745,751,807,112,false);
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

	Label(676,831,(C.Friendly ? TEXT("성 병력   ") : TEXT("수비대   "))+Soldiers(M.Guard(Id)),18,C.Friendly ? Gold : Enemy);
	RealmRoster(FRealmObject::Town(Id),836,729,C.Friendly ? 574 : 713,118,false,!C.Friendly);
	if (C.Friendly) RealmButton(1427,757,129,54,TEXT("도시 열기"),RA::OpenCity,0,0,0,true,true);
}

void AEWFrontierHUD::RealmPlan()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const auto& L=M.Defense;
	const auto& Hero=M.Leaders[M.Defender];
	Sheet(212,140,1176,630,Gold);
	Disc(280,201,22,Gold);
	Disc(289,193,20,Base);
	Label(326,201,Num(M.Round)+TEXT("일차   밤"),27,Gold);
	Label(1258,201,M.Owned()==M.Cities.Num() ? TEXT("최후의 공성전") : TEXT("야간 공성전"),22,Paper,1);
	Rect(260,246,1080,1,Rule);
	for (int I=0;I<M.HeroCount;++I)
	{
		const float X=326+I*122;
		const bool Picked=I==M.Defender;
		Portrait(I,X,339,Picked ? 53 : 43,Picked ? Ally : Border);
		Label(X,419,M.Leaders[I].Name,19,Picked ? Ally : Muted,1);
		RealmButton(X-58,273,116,166,{},RA::Assign,I);
	}
	Label(613,330,TEXT("출전 병력"),19,Muted,1);
	Label(613,382,Soldiers(Hero.Total()),36,Hero.Total() ? Ally : Enemy,1);
	Label(800,357,TEXT("VS"),32,Gold,1);
	CastleView(L.Gate,924,280,194,116);
	Label(1021,419,M.Cities[L.Gate].Name,20,Paper,1);
	Label(1247,330,TEXT("침공군"),19,Muted,1);
	Label(1247,382,Soldiers(L.Threat),36,Enemy,1);
	RealmRoster(FRealmObject::Actor(M.Defender),253,463,1094,146,false);
	Rect(260,639,1080,1,Rule);
	RealmButton(257,672,232,58,TEXT("돌아가기"),RA::Map);
	const FString Caption=!M.CanEndTurn() ? TEXT("이동 중") : Hero.Total() ? Hero.Name+TEXT(" 출전   ·   턴 종료") : TEXT("병력 없이 턴 종료");
	RealmButton(877,672,465,58,Caption,RA::Fight,0,0,0,M.CanEndTurn(),Hero.Total()>0);
	if (!Hero.Total()) Label(684,702,M.Cities[L.Gate].Name+TEXT(" 함락 확정"),20,Enemy,1);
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
		Label(425,378,PriceTag(M.Wealth)+FString::Printf(TEXT("     ·     턴당 +%.1f G"),M.Income()),23,Paper);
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
		RealmButton(568,614,464,60,M.CanOffer(Id) ? TEXT("성배 봉헌") : H.Delivering ? TEXT("운반 중   ")+SecondsLeft(H.Remaining) : TEXT("본성으로 운반"),RA::Deliver,0,0,0,!H.Delivering && H.Site<0,true);
		return;
	}
	const int Target=RealmUI.ExpeditionTarget;
	const int From=RealmUI.City;
	if (!M.Cities.IsValidIndex(Target) || !M.Cities[From].Friendly || M.Cities[Target].Friendly) { RealmUI.Page=RP::Map; return; }
	const int Max=M.Guard(From);
	RealmUI.Troops=FMath::Clamp(RealmUI.Troops,0,Max);
	const int Count=RealmUI.Troops;
	Label(345,272,M.Cities[Target].Name+TEXT(" 원정"),29,Gold);
	int Index=0;
	for (int I=0;I<M.Cities.Num();++I)
		if (M.Cities[I].Friendly && M.Guard(I)>0)
			RealmButton(738+Index++*225,249,211,46,M.Cities[I].Name+TEXT("   ")+Soldiers(M.Guard(I)),RA::Origin,I,0,0,true,I==From);
	CastleView(From,374,354,215,138);
	CastleView(Target,1011,354,215,138);
	Label(481,530,M.Cities[From].Name+TEXT("   ·   잔류 ")+Soldiers(Max-Count),20,Ally,1);
	Label(1118,530,M.Cities[Target].Name+TEXT("   ·   수비 ")+Soldiers(M.Guard(Target)),20,Enemy,1);
	Label(800,360,TEXT("원정대   ·   12초"),19,Gold,1);
	RealmButton(669,398,49,52,TEXT("−"),RA::Count,-1,0,0,Count>0);
	Label(800,424,Soldiers(Count),26,Paper,1);
	RealmButton(882,398,49,52,TEXT("+"),RA::Count,1,0,0,Count<Max);
	RealmButton(701,467,198,42,TEXT("잔류 전원"),RA::Count,Max-Count);
	const int Margin=Count-M.Guard(Target);
	Label(800,573,Margin>0 ? TEXT("점령 예상   ·   생존 ")+Soldiers(Margin) : TEXT("수비 예상   ·   적 잔류 ")+Soldiers(-Margin),18,Margin>0 ? Ally : Enemy,1);
	RealmButton(394,612,390,59,TEXT("돌아가기"),RA::Map);
	RealmButton(810,612,390,59,M.Contested(Target) && !M.Expedition ? TEXT("공성 중") : M.Expedition ? TEXT("원정 중   ")+SecondsLeft(M.March) : TEXT("원정 출발"),RA::Attack,0,0,0,!M.Expedition && !M.Contested(Target) && Count,true);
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
	Label(1153,409,TEXT("수비대    ")+Soldiers(M.Guard(J)),21,Enemy);
	RealmRoster(FRealmObject::Actor(I),171,476,559,112,false);
	Label(800,445,TEXT("VS"),31,Gold,1);
	Rect(799,307,1,97,Rule);
	Rect(799,486,1,102,Rule);
	RealmRoster(FRealmObject::Town(J),870,476,559,112,false,true);
	Rect(172,622,1256,1,Rule);
	const double Cost=M.MoveCost(H.At,M.Approach(J,H.At));
	const bool Exhausted=Cost>.0001 && H.Movement<=0;
	const FString Caption=!H.Total() ? TEXT("병력 없음") : M.Contested(J) ? TEXT("공격 진행 중") :
		Exhausted ? TEXT("이동력 소진") : Cost>H.Movement+.0001 ? TEXT("오늘 갈 수 있는 곳까지 이동") :
		Cost>.0001 ? FString::Printf(TEXT("공성 출발   ·   이동력 %.1f"),Cost) : TEXT("공성 시작");
	RealmButton(600,650,400,64,Caption,RA::Assault,0,0,0,!Exhausted && M.CanAssault(I,J),true);
}

void AEWFrontierHUD::RealmBattle()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	RealmArt(FieldArt);
	if (!M.Siege)
	{
		Rect(0,0,1600,900,Ink(0x061443,.42f));
		Fade(0,0,1600,415,Ink(0x040a27,.64f),Mist);
	}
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
			Target.Name+TEXT(" 방어 성공");
		Label(800,504,CityResult,23,L.CityLost ? Enemy : Paper,1);
		Label(800,557,M.Leaders[L.Leader].Name+TEXT("    참전  ")+Soldiers(L.Sent())+TEXT("      전사  ")+Soldiers(L.Battle.AlliedLosses)+TEXT("      귀환  ")+Soldiers(L.Survivors(true)),20,Muted,1);
		const bool Over=M.Ending!=ERealmEnding::None;
		RealmButton(598,610,404,60,Over ? TEXT("최종 결과") : TEXT("다음 날"),Over ? RA::Finish : RA::Next,0,0,0,true,true);
		return;
	}
	auto Field=ReadField(L.Battle,M.Cities);
	Field.Siege=M.Siege.IsSet();
	DrawField(Field);
	Plate(408,13,784,78,Base,Gold);
	RealmMark(434,45,9,true,M.Siege ? Enemy : Ally);
	Label(452,45,M.Siege ? L.Name : (M.FinalWave ? TEXT("최후 · ") : TEXT("밤 · "))+L.Name,23,Paper);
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
