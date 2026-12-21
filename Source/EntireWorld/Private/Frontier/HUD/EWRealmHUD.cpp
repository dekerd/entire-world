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
	SetTownMusic(Managing && RealmUI.Page==RP::City ? RealmUI.City : -1);
	if (!Managing) RealmBattle();
	else
	{
		if (RealmUI.Page==RP::Map) RealmMap();
		else if (RealmUI.Page==RP::City) RealmCity();
		else
		{
			DrawFog(M.Territory);
			Rect(0,0,1600,900,Ink(0x050e18,.78f));
			if (RealmUI.Page==RP::Plan) RealmPlan();
			else RealmDialog();
		}
		Rect(0,0,1600,77,Ink(0x0c1c27,.98f));
		Rect(0,75,1600,2,Border);
		Icon(8,45,37,40);
		Label(74,37,Num(M.Wealth),29,Gold);
		Label(145,38,TEXT("+")+Num(M.Income())+TEXT(" / 5초"),16,Ally);
		for (int I=0;I<4;++I)
		{
			const float X=253+I*97;
			Icon(4+I,X,37,29);
			Label(X+17,37,FString(Funds[I])+TEXT(" ")+Num(M.Tokens[I]),16,Paper);
		}
		RealmButton(12,6,614,64,{},RA::Stock);
		Plate(655,-7,290,91,Base,Gold,14);
		Label(684,25,TEXT("제4라운드"),16,Muted);
		Label(684,50,TEXT("침공까지"),17,Gold);
		Label(853,39,Clock(FMath::CeilToInt(M.Remaining)),34,M.Remaining<=10 ? Enemy : Gold,1);
		Label(1110,38,TEXT("영토   ")+Num(M.Owned())+TEXT(" / 7"),19,Paper);
		RealmButton(1245,14,167,47,RealmUI.Page==RP::Map ? TEXT("전선 편성") : TEXT("세계 지도"),RealmUI.Page==RP::Map ? RA::Plan : RA::Map);
		RealmButton(1424,14,138,47,TEXT("다시 시작"),RA::Restart);
	}
	if (M.NoticeTime>0)
	{
		Plate(522,107,556,45,Base,Border,8);
		Label(800,129,M.Notice,18,Gold,1);
	}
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
		const auto P=Screen(C.At);
		const bool Chosen=RealmUI.City==I && RealmUI.Hero<0 && RealmUI.Site<0;
		RealmButton(P.X-78,P.Y-122,156,180,{},RA::SelectCity,I);
		const bool Hover=FMath::Abs(Mouse.X-P.X)<78 && FMath::Abs(Mouse.Y-P.Y+32)<90;
		if (Chosen || Hover) SelectionFrame(P+FVector2D(0,15),76,43,Hover);
		if (Hover)
		{
			Plate(P.X-73,P.Y+48,146,32,Base,C.Friendly ? Ally : Enemy,5);
			Label(P.X,P.Y+64,C.Name,16,Paper,1);
		}
	}
	if (M.Expedition)
	{
		Plate(1325,270,238,40,Base,Gold);
		Label(1444,290,TEXT("달샘 원정  ")+Soldiers(M.Expedition)+TEXT("  ·  ")+SecondsLeft(M.March),17,Gold,1);
	}
	for (int I=0;I<4;++I)
	{
		const auto& S=M.Sites[I];
		const auto P=Screen(S.At);
		if (P.X<0 || P.X>1600 || P.Y<103 || P.Y>665 ||
			(P.X>1250 && P.Y<305) || (P.X<176 && P.Y<371)) continue;
		const int Icons[]={10,11,0,14};
		Disc(P.X,P.Y-19,23,Base);
		Gem(P.X,P.Y-19,31,S.Taken ? Ally : Gold);
		Icon(Icons[I],P.X,P.Y-19,32);
		Plate(P.X-55,P.Y+11,110,31,Base,S.Taken ? Ally : Border,4);
		Label(P.X,P.Y+26,S.Name,16,S.Taken ? Ally : Paper,1);
		const bool Dispatch=RealmUI.Hero>=0 && M.Available(I);
		RealmButton(P.X-55,P.Y-50,110,94,{},Dispatch ? RA::Site : RA::Inspect,Dispatch ? RealmUI.Hero : I,I);
	}
	for (int I=0;I<2;++I)
	{
		const auto& H=M.Leaders[I];
		const auto P=Screen(H.At);
		const auto Edge=RealmUI.Hero==I ? Ally : Gold;
		const float Y=145+I*121;
		Portrait(I,72,Y,37,Edge);
		Plate(23,Y+30,98,33,Base,Edge);
		Label(72,Y+46,H.Name+TEXT("   ")+Num(H.Level),17,Paper,1);
		RealmButton(21,Y-40,102,105,{},RA::Hero,I);
		if (P.Y>97 && P.Y<688 && !(P.X<155 && P.Y<403) && !(P.X>1270 && P.Y<345))
		{
			if (RealmUI.Hero==I) SelectionFrame(P,29,15,false);
			Portrait(I,P.X,P.Y-62,20,Edge);
			RealmButton(P.X-33,P.Y-85,66,99,{},RA::Hero,I);
		}
		const auto& L=M.Lines[I];
		const float T=102+83*I;
		Plate(1304,T,274,73,Ink(0x271820,.94f),Enemy);
		Label(1325,T+22,L.Name,19,Enemy);
		Label(1470,T+22,M.Cities[L.Gate].Name,16,Paper);
		Label(1325,T+51,TEXT("원군 ")+Soldiers(L.Sent()),17,Ally);
		Label(1470,T+51,TEXT("적군 ")+Soldiers(L.Threat),17,Enemy);
		RealmButton(1304,T,274,73,{},RA::Plan);
	}
	FHero First{},Second{};
	First.At=M.Leaders[0].At;
	Second.At=M.Leaders[1].At;
	FWorldMap Markers(M.Territory,First,Second);
	for (const auto& C : M.Cities)
		Markers.Towns.Add({C.Family,C.At,C.Friendly,false,C.Health,C.MaxHealth(),{}});
	const double Home=M.Cities[0].At.X;
	Minimap({Markers,FWaveForecast{},Home,EPhase::Playing});
	for (const auto& S : M.Sites)
	{
		const auto P=MiniCenter+FVector2D(FGlobe::Longitude(S.At.X-Home),S.At.Y)*(MiniWidth/FGlobe::Circumference);
		Disc(P.X,P.Y,3,S.Taken ? Ally : Gold);
	}
	Sheet(313,692,1264,188,RealmUI.Hero>=0 ? Ally : Gold);
	if (RealmUI.Hero>=0)
	{
		const int Id=RealmUI.Hero;
		const auto& H=M.Leaders[Id];
		Portrait(Id,397,784,57,Ally);
		Label(476,735,H.Name+TEXT("   Lv. ")+Num(H.Level),26,Paper);
		const FString Task=H.Site>=0 ? M.Sites[H.Site].Name : H.Delivering ? TEXT("성배 운반") :
			H.Front>=0 ? M.Lines[H.Front].Name : H.Remaining>0 ? TEXT("이동 중") : TEXT("대기 중");
		Label(476,777,Task+(H.Remaining>0 ? TEXT("  ")+SecondsLeft(H.Remaining) : TEXT("")),17,Ally);
		if (H.Chalice) RealmButton(470,809,171,45,TEXT("성배 봉헌"),RA::Offer,Id,0,0,true,true);
		else Label(476,831,Id ? TEXT("마법  ·  가속") : TEXT("마법  ·  위압"),17,Gold);
		for (int I=0;I<4;++I)
		{
			const auto& S=M.Sites[I];
			const FString Status=S.Taken ? TEXT("완료") : M.Available(I) ? SecondsLeft(M.ExploreTime(Id,I)) : TEXT("탐험 중");
			RealmButton(677+230*(I%2),732+60*(I/2),218,49,S.Name+TEXT("   ")+Status,RA::Site,Id,I,0,M.Available(I) && H.Site<0 && !H.Delivering);
		}
		for (int I=0;I<2;++I)
		{
			const auto& L=M.Lines[I];
			const bool Selected=H.Front==I;
			const int Arrival=M.ETA(Id,I);
			const float Y=731+61*I;
			Label(1163,Y+22,L.Name+TEXT("   ")+SecondsLeft(Arrival),18,Arrival>M.Remaining ? Enemy : Paper);
			RealmButton(1370,Y,176,46,Selected ? TEXT("지휘 해제") : TEXT("지휘 예약"),RA::Assign,Id,I,0,!H.Delivering && M.Leaders[1-Id].Front!=I,Selected);
		}
		return;
	}
	if (RealmUI.Site>=0)
	{
		const auto& S=M.Sites[RealmUI.Site];
		Label(363,748,S.Name,28,Gold);
		Label(363,805,S.Benefit,20,Paper);
		Label(770,782,S.Taken ? TEXT("확보 완료") : TEXT("탐험 가능"),22,Ally);
		for (int I=0;I<2;++I)
			RealmButton(1008+270*I,753,242,62,M.Leaders[I].Name+TEXT(" 파견  ")+SecondsLeft(M.ExploreTime(I,RealmUI.Site)),RA::Site,I,RealmUI.Site,0,M.Available(RealmUI.Site) && M.Leaders[I].Site<0 && !M.Leaders[I].Delivering);
		return;
	}
	const int Id=RealmUI.City;
	const auto& C=M.Cities[Id];
	CastleView(Id,336,730,167,114);
	Label(517,749,(C.Friendly ? TEXT("아군 도시   ") : TEXT("적 도시   "))+Num(C.Population)+TEXT("단계"),16,C.Friendly ? Ally : Enemy);
	Label(517,787,C.Name,26,Paper);
	Label(517,827,TEXT("성벽  ")+Num(C.Fort)+TEXT("단계"),16,Muted);
	UnitCard(UnitArt(Id,C.Population),780,788,115,Border);
	Label(848,749,TEXT("생산 유닛"),16,Muted);
	Label(848,783,C.RecruitName(),21,Paper);
	Label(848,815,FString::Printf(TEXT("1명 / %.1f초"),M.Period(Id)),16,Paper);
	Meter(848,835,125,5,C.Production,Ally);
	for (int X : {725,1016,1336}) Rect(X,713,1,145,Rule);
	Label(1042,738,TEXT("주둔군         ")+Soldiers(C.Guard),22,Gold);
	if (C.Friendly)
	{
		Meter(1042,765,260,6,float(C.Guard-M.Reserve(Id))/FMath::Max(1,C.Guard),Ally);
		Label(1042,793,TEXT("원군 ")+Soldiers(C.Guard-M.Reserve(Id))+TEXT("     잔류 ")+Soldiers(M.Reserve(Id)),17,Paper);
		RealmButton(1040,815,269,43,TEXT("전선별 배정"),RA::Plan);
	}
	else Label(1042,793,TEXT("해방 시 유닛 합류"),17,Enemy);
	RealmButton(1359,735,192,54,C.Friendly ? TEXT("도시 열기") : TEXT("달샘 원정"),C.Friendly ? RA::OpenCity : RA::Siege,0,0,0,true,true);
	RealmButton(1359,804,192,42,Id==2 && !M.Cities[1].Friendly ? TEXT("달샘 원정") : TEXT("공유 금고"),Id==2 && !M.Cities[1].Friendly ? RA::Siege : RA::Stock);
}

void AEWFrontierHUD::RealmCity()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const int Id=RealmUI.City;
	const auto& C=M.Cities[Id];
	RealmArt(Id ? TownViews[Id-1].Get() : BranfordArt[C.Population-1].Get());
	Fade(0,416,1600,269,Mist,Dark);
	Sheet(20,625,1560,254,Gold);
	Label(49,554,C.Name,44,Paper);
	Label(52,599,Num(C.Population)+TEXT("단계    ·    주둔군 ")+Soldiers(C.Guard),22,Gold);
	Label(56,666,TEXT("도시 성장"),23,Gold);
	const FString Options[]={
		TEXT("인구  ")+Num(M.Residents[Id])+TEXT("     ·     모집 가속"),
		TEXT("성벽  ")+Num(C.Fort)+TEXT("     ·     방어 +4"),
		TEXT("유닛 강화  +")+Num(C.UnitRank-1)};
	for (int I=0;I<3;++I)
	{
		const int Price=M.Cost(Id,I);
		RealmButton(54,699+53*I,385,45,Options[I]+TEXT("      ")+(Price ? PriceTag(Price) : TEXT("최고 단계")),RA::Invest,Id,I,0,Price && M.Wealth>=Price);
	}
	UnitCard(UnitArt(Id,C.Population),570,748,168,Gold);
	const auto Stats=C.Recruits();
	Label(670,684,C.RecruitName()+TEXT("   ·   ")+Soldiers(C.Guard),26,Paper);
	Label(670,727,TEXT("공격 ")+Num(Stats.Attack)+TEXT("      체력 ")+Num(Stats.Health)+TEXT("      사거리 ")+Num(Stats.Range),17,Muted);
	Label(670,764,FString::Printf(TEXT("모집  1명 / %.1f초      잔류 %d명"),M.Period(Id),M.Reserve(Id)),18,Ally);
	Meter(670,785,324,6,C.Production,Ally);
	RealmButton(670,805,324,47,TEXT("전선별 배정"),RA::Plan,0,0,0,true,true);
	for (int X : {463,1030}) Rect(X,649,1,203,Rule);
	Label(1065,667,TEXT("도시 사상"),23,Gold);
	Label(1210,668,C.School<0 ? TEXT("30 G  +  해당 자원 1") : FString(Doctrines[C.School])+TEXT(" 채택"),17,Paper);
	const TCHAR* Effects[]={TEXT("공격 +2"),TEXT("체력 +8"),TEXT("공격 가속"),TEXT("모집 가속")};
	for (int I=0;I<4;++I)
	{
		const float X=1116+121*I;
		Icon(I+4,X,732,54);
		Label(X,783,Effects[I],16,Schools[I],1);
		RealmButton(X-53,805,106,46,Doctrines[I],RA::Invest,Id,I+3,0,C.School<0 && M.Tokens[I]>0 && M.Wealth>=30);
	}
}

void AEWFrontierHUD::RealmPlan()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	Sheet(82,113,1436,740,Gold);
	Label(130,163,TEXT("전선 편성"),32,Gold);
	Label(130,250,TEXT("도시별 원군"),20,Paper);
	Label(1312,251,TEXT("잔류 병력"),19,Paper,1);
	for (int F=0;F<2;++F)
	{
		const auto& L=M.Lines[F];
		const float X=612+362*F;
		Label(X,187,L.Name+TEXT("   ·   ")+M.Cities[L.Gate].Name,22,Gold,1);
		Label(X,230,TEXT("원군 ")+Soldiers(L.Sent())+TEXT("     /     적군 ")+Soldiers(L.Threat),18,L.Sent()>=L.Threat ? Ally : Enemy,1);
		Meter(X-125,261,250,6,float(L.Sent())/(L.Sent()+L.Threat),Ally);
	}
	int Row=0;
	for (int I : {0,2,1})
	{
		const auto& C=M.Cities[I];
		const float Y=296+104*Row++;
		Rect(118,Y,1356,94,Well);
		UnitCard(UnitArt(I,C.Population),174,Y+47,80,C.Friendly ? Gold : Enemy);
		Label(229,Y+30,C.Name,21,Paper);
		Label(229,Y+63,C.RecruitName()+TEXT("   ")+Soldiers(C.Guard),16,Muted);
		if (!C.Friendly)
		{
			Label(786,Y+46,TEXT("달샘 해방 시 북부 적군의 달빛 술사가 아군으로 합류"),19,Enemy,1);
			RealmButton(1206,Y+24,212,47,M.Expedition ? TEXT("원정 중") : TEXT("원정 준비"),RA::Siege,0,0,0,!M.Expedition);
			continue;
		}
		for (int F=0;F<2;++F)
		{
			const float X=612+362*F;
			const int N=M.Lines[F].Battle.Levy[I];
			Label(X,Y+46,Soldiers(N),24,Ally,1);
			for (int D : {-5,-1,1,5})
			{
				const float Offset=D<0 ? (D==-5 ? -148 : -96) : (D==1 ? 51 : 103);
				RealmButton(X+Offset,Y+24,45,45,(D>0 ? TEXT("+") : TEXT(""))+Num(D),RA::Levy,I,F,D,D<0 ? N>=-D : M.Reserve(I)>=D);
			}
		}
		Label(1312,Y+46,Soldiers(M.Reserve(I)),23,Gold,1);
	}
	Label(135,665,TEXT("지휘관"),22,Paper);
	for (int F=0;F<2;++F)
	{
		for (int I=0;I<2;++I)
		{
			const auto& H=M.Leaders[I];
			const float X=454+362*F+163*I;
			const int Arrival=M.ETA(I,F);
			RealmButton(X,627,152,49,H.Name+(H.Front==F ? TEXT(" 해제") : TEXT(" 예약")),RA::Assign,I,F,0,!H.Delivering && M.Leaders[1-I].Front!=F,H.Front==F);
			Label(X+76,703,Arrival==0 ? TEXT("도착") : SecondsLeft(Arrival)+(Arrival>M.Remaining ? TEXT("  지각") : TEXT(" 후 도착")),16,Arrival>M.Remaining ? Enemy : Muted,1);
		}
	}
	Rect(118,731,1356,1,Rule);
	Label(130,786,M.Expedition ? TEXT("지금 시작하면 원정대가 돌마루로 복귀합니다") : TEXT("지금 시작하면 도착한 지휘관만 참전합니다"),18,Muted);
	RealmButton(925,758,223,57,TEXT("세계 지도"),RA::Map);
	RealmButton(1166,758,288,57,TEXT("지금 방어전 시작"),RA::Fight,0,0,0,true,true);
}

void AEWFrontierHUD::RealmDialog()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	Sheet(290,218,1020,497,Gold);
	RealmButton(1237,239,48,42,TEXT("×"),RA::Map);
	Rect(333,318,934,1,Rule);
	if (RealmUI.Page==RP::Stock)
	{
		Label(345,272,TEXT("공유 금고"),29,Gold);
		Icon(8,378,376,49);
		Label(425,378,PriceTag(M.Wealth)+TEXT("     ·     5초마다 +")+PriceTag(M.Income()),23,Paper);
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
			Label(350,608+42*I,S.Name+TEXT("      ")+S.Benefit+(S.Taken ? TEXT("      적용 중") : TEXT("      미확보")),18,S.Taken ? Ally : Muted);
		}
		return;
	}
	if (RealmUI.Page==RP::Offer)
	{
		const int Id=RealmUI.Hero;
		const auto& H=M.Leaders[Id];
		Label(345,272,TEXT("전설 성물 봉헌"),29,Gold);
		Portrait(Id,503,433,76,Ally);
		Label(503,558,H.Name,24,Ally,1);
		Label(800,427,TEXT("태양의 성배   →"),23,Gold,1);
		CastleView(0,980,359,222,149);
		Label(1091,558,TEXT("브랜포드   ·   태양 성기사"),20,Paper,1);
		RealmButton(568,614,464,60,M.CanOffer(Id) ? TEXT("봉헌하고 전설 승급") : H.Delivering ? TEXT("운반 중   ")+SecondsLeft(H.Remaining) : TEXT("지휘 예약 해제 후 운반"),RA::Deliver,Id,0,0,!H.Delivering && H.Site<0,true);
		return;
	}
	const int Max=M.Reserve(2);
	RealmUI.Troops=FMath::Clamp(RealmUI.Troops,0,Max);
	const int Count=RealmUI.Troops;
	Label(345,272,TEXT("달샘 원정"),29,Gold);
	CastleView(2,374,354,215,138);
	CastleView(1,1011,354,215,138);
	Label(481,530,TEXT("돌마루   ·   잔류 ")+Soldiers(Max),20,Ally,1);
	Label(1118,530,TEXT("달샘   ·   수비 ")+Soldiers(M.Cities[1].Guard),20,Enemy,1);
	Label(800,360,TEXT("원정대   ·   12초"),19,Gold,1);
	RealmButton(669,398,49,52,TEXT("−"),RA::Count,-1,0,0,Count>0);
	Label(800,424,Soldiers(Count),26,Paper,1);
	RealmButton(882,398,49,52,TEXT("+"),RA::Count,1,0,0,Count<Max);
	RealmButton(701,467,198,42,TEXT("잔류 전원"),RA::Count,Max-Count);
	Label(800,573,TEXT("도착 시 수비군보다 많아야 해방됩니다. 적도 계속 모집합니다."),17,Muted,1);
	RealmButton(394,612,390,59,TEXT("전선 편성 변경"),RA::Plan);
	RealmButton(810,612,390,59,M.Expedition ? TEXT("원정 중   ")+SecondsLeft(M.March) : M.Remaining<12 ? TEXT("시간 부족") : TEXT("원정 출발"),RA::Attack,0,0,0,!M.Expedition && Count && M.Remaining>=12,true);
}

void AEWFrontierHUD::RealmBattle()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	RealmArt(FieldArt);
	if (M.Phase==ERoundStage::Report)
	{
		Rect(0,0,1600,900,Ink(0x06121c,.73f));
		Sheet(181,106,1238,679,Gold);
		Label(800,176,TEXT("제4라운드   ·   방어전 결과"),34,Gold,1);
		for (int I=0;I<2;++I)
		{
			const auto& L=M.Lines[I];
			const float X=227+595*I;
			Box(X,235,549,360,Well,Rule);
			const auto& Gate=M.Cities[L.Gate];
			CastleView(L.Gate,X+25,263,170,116);
			Label(X+222,286,L.Name+TEXT("   ·   ")+Gate.Name,22,Paper);
			Label(X+222,343,L.Held ? TEXT("전선 사수") : L.Breached ? TEXT("도시 함락") : TEXT("주둔군 방어 성공"),23,L.Breached ? Enemy : Ally);
			Label(X+30,426,TEXT("원군 ")+Soldiers(L.Sent())+TEXT("      전사 ")+Soldiers(L.Battle.AlliedLosses)+TEXT("      귀환 ")+Soldiers(L.Survivors(true)),19,Paper);
			Label(X+30,473,TEXT("적군 ")+Soldiers(L.Threat)+TEXT("      처치 ")+Soldiers(L.Battle.EnemyLosses),19,Muted);
			Label(X+30,545,Gate.Name+TEXT("   ·   ")+Gate.RecruitName()+TEXT("   ")+Soldiers(Gate.Guard),20,Gate.Friendly ? Gold : Enemy);
		}
		Label(800,638,TEXT("지배 도시   ")+Num(M.Owned())+TEXT(" / 7"),20,Paper,1);
		RealmButton(584,685,432,61,TEXT("제4라운드 다시 시작"),RA::Restart,0,0,0,true,true);
		return;
	}
	const int Id=RealmUI.Focus;
	const auto& L=M.Lines[Id];
	DrawField(ReadField(L.Battle,M.Cities));
	Plate(605,13,390,78,Base,Gold);
	Label(800,39,L.Name+TEXT("    ·    ")+Clock(L.Battle.FightSeconds),21,Paper,1);
	Meter(641,68,318,7,L.Battle.Position*.01,Ally);
	for (int I=0;I<2;++I)
	{
		const auto& F=M.Lines[I];
		const FString Status=F.Battle.Stage==ERoundStage::Report ? (F.Held ? TEXT("방어 성공") : TEXT("돌파됨")) :
			Soldiers(F.Survivors(true))+TEXT("   VS   ")+Soldiers(F.Survivors(false));
		RealmButton(41+1127*I,27,391,59,F.Name+TEXT("      ")+Status,RA::Focus,I,0,0,true,Id==I);
	}
	if (L.Leader>=0)
	{
		Portrait(L.Leader,89,828,43,Ally);
		Label(158,813,M.Leaders[L.Leader].Name,22,Paper);
		Label(158,845,TEXT("지휘 중"),16,Ally);
		RealmButton(1333,800,239,64,L.SpellUsed ? TEXT("시전 완료") : L.Leader ? TEXT("가속  ·  공격 속도") : TEXT("위압  ·  적 지연"),RA::Cast,Id,0,0,!L.SpellUsed && L.Battle.Stage==ERoundStage::Fight,true);
	}
	else Label(138,831,TEXT("지휘관 없음"),19,Paper,1);
	if (L.Battle.Stage==ERoundStage::Report)
		RealmButton(591,395,418,70,TEXT("교전 종료   ·   다른 전선 보기"),RA::Focus,1-Id,0,0,true,true);
}
