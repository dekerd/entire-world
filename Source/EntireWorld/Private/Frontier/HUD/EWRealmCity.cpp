#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "Engine/Texture2D.h"

using namespace EW::Frontier;
using RA=EW::Frontier::HUD::ERealmAction;
using RP=EW::Frontier::HUD::ERealmPage;

void AEWFrontierHUD::RealmCity()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const int Id=RealmUI.City;
	const auto& C=M.Cities[Id];
	const auto& Work=M.Works[Id];
	RealmArt(Id ? TownViews[Id-1].Get() : BranfordArt[C.Population-1].Get());
	const auto View=RealmUI.Page;
	if (View!=RP::City)
	{
		Rect(0,77,1600,823,Ink(0x060f19,.58f));
		if (View==RP::Exchange) RealmExchange();
		else if (View==RP::Recruit) RealmRecruit();
		else if (View==RP::Tech) RealmTech();
		else RealmTownPage();
		return;
	}
	Fade(0,77,1600,198,Ink(0x071222,.62f),Mist);
	Label(70,143,C.Name,38,Paper);
	Label(73,189,Num(C.Population)+TEXT("단계"),18,Gold);
	Fade(0,477,1600,423,Mist,Dark);
	const bool Building=Work.Building>=0;
	if (Building)
	{
		const auto P=M.Project(Id,Work.Building,FMath::Max(0,C.School));
		Plate(604,489,392,62,Base,Border,9);
		Label(629,514,P.Name,20,Paper);
		Label(920,514,Num(FMath::CeilToInt(Work.BuildLeft))+TEXT("초"),19,Gold,1);
		Meter(628,537,344,4,1.-Work.BuildLeft/P.Seconds,Gold);
		RealmButton(604,489,392,62,{},RA::Tech);
	}
	Sheet(298,574,1004,166,Gold);
	UnitCard(UnitArt(Id,C.Population),380,657,126,Border);
	Label(463,643,C.RecruitName(),23,Paper);
	Label(463,682,TEXT("T")+Num(C.Population),17,Gold);
	RealmButton(308,583,278,147,{},RA::Unit);
	for (float X:{603.f,997.f}) Rect(X,603,1,107,Rule);
	Label(800,603,TEXT("주둔군"),18,Muted,1);
	const float Pulse=FMath::Sin(PI*Work.Flash/.3f);
	Label(800,659,Num(C.Guard)+TEXT("명"),58+6*Pulse,FMath::Lerp(Ally,Paper,Pulse),1);
	if (!Work.Queue.IsEmpty())
	{
		const float Ratio=FMath::Clamp(float(Work.Trained/Work.Queue[0].Duration),0.f,1.f);
		Meter(664,711,272,6,Ratio,Building ? Muted : Ally);
		if (Building) { Rect(644,706,4,15,Muted); Rect(652,706,4,15,Muted); }
		else Gem(664+272*Ratio,714,7,Gold);
	}
	RealmButton(1042,624,211,65,Work.Queue.IsEmpty() ? TEXT("모집") : TEXT("추가 모집"),RA::Recruit,0,0,0,!Building,true);
	RealmMenu();
}

void AEWFrontierHUD::RealmMenu()
{
	using namespace EW::Frontier::HUD;
	auto& M=Board->Realm.GetValue();
	const int Guest=M.Visitor(RealmUI.City,RealmUI.ActiveHero);
	const bool Offering=Guest>=0 && RealmUI.City==0 && M.CanOffer(Guest);
	const int N=Guest<0 ? 3 : Offering ? 6 : 5;
	const float Start=800-(N-1)*54-(Guest>=0 ? 46 : 0);
	const RA Actions[]={RA::Status,RA::Unit,RA::Tech,RA::Exchange,RA::Magic,RA::Offer};
	const TCHAR* const Titles[]={TEXT("도시 상태"),TEXT("유닛 상세"),TEXT("테크트리"),TEXT("병력 교환"),TEXT("마법 학습"),TEXT("성물 봉헌")};
	if (Guest>=0) Portrait(Guest,Start+316,817,31,Ally);
	for (int I=0;I<N;++I)
	{
		const float X=Start+108*I+(I>=3 ? 92 : 0), Y=817;
		const bool Hover=FVector2D::Distance(Mouse,{X,Y})<=45;
		const auto Edge=Hover ? Paper : I>=3 ? Ally : Gold;
		Disc(X,Y,47,Dark);
		Disc(X,Y,44,Edge);
		Disc(X,Y,41,Hover ? Teal : Base);
		if (I==2)
		{
			Line(X,Y-17,X,Y+16,Edge,3);
			Line(X-19,Y-4,X+19,Y-4,Edge,3);
			for (int D:{-1,1}) { Line(X+19*D,Y-4,X+19*D,Y-15,Edge,3); Gem(X+19*D,Y-15,6,Edge); }
			Gem(X,Y+15,8,Edge);
			Gem(X,Y-17,6,Edge);
		}
		else if (I==3)
		{
			for (int D:{-1,1})
			{
				Line(X-22,Y-9*D,X+22,Y-9*D,Edge,3);
				for (int J:{-1,1}) Line(X+22*D,Y-9*D,X+12*D,Y-9*D+9*J,Edge,3);
			}
		}
		else Icon(I==0 ? 10 : I==1 ? 14 : I==4 ? 4 : 0,X,Y,53);
		if (Hover)
		{
			Plate(X-74,Y-89,148,36,Base,Edge,6);
			Label(X,Y-71,Titles[I],17,Paper,1);
		}
		RealmButton(X-45,Y-45,90,90,{},Actions[I],Guest);
	}
}

void AEWFrontierHUD::RealmRecruit()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const int Id=RealmUI.City;
	const auto& C=M.Cities[Id];
	const auto& W=M.Works[Id];
	const int Limit=M.MaxOrder(Id);
	if (!PlayerOwner->IsInputKeyDown(EKeys::LeftMouseButton)) RealmUI.Sliding=false;
	if (RealmUI.Sliding)
		RealmUI.Quantity=FMath::RoundToInt((Mouse.X-335)/930*Limit);
	RealmUI.Quantity=Limit ? FMath::Clamp(RealmUI.Quantity,1,Limit) : 0;
	const int Q=RealmUI.Quantity, Cost=Q*FCityWorks::RecruitGold;
	Sheet(258,151,1084,608,Gold);
	Label(312,206,C.Name+TEXT("   /   ")+(W.Queue.IsEmpty()?TEXT("모집"):TEXT("추가 모집")),29,Gold);
	RealmButton(1248,178,54,47,TEXT("×"),RA::Back);
	Rect(308,250,984,1,Rule);
	UnitCard(UnitArt(Id,C.Population),383,344,128,Border);
	Label(481,310,C.RecruitName(),26,Paper);
	Label(481,354,FString::Printf(TEXT("인구 1    ·    %d G    ·    %.1f초"),FCityWorks::RecruitGold,M.Period(Id)),18,Muted);
	if (!W.Queue.IsEmpty())
	{
		const auto& Head=W.Queue[0];
		Label(481,399,Num(Head.Total-Head.Left)+TEXT(" / ")+Num(Head.Total)+TEXT("명 완료    ·    ")+Num(W.Pending())+TEXT("명 남음"),17,Ally);
	}
	RealmButton(841,305,63,57,TEXT("-"),RA::Quantity,-1,0,0,Q>1);
	RealmButton(1192,305,63,57,TEXT("+"),RA::Quantity,1,0,0,Q<Limit);
	Label(1048,333,Num(Q)+TEXT("명"),39,Paper,1);
	Label(1048,397,TEXT("추가 모집 가능   ")+Num(Limit)+TEXT("명"),19,Limit ? Ally : Enemy,1);
	const float Ratio=Limit ? float(Q)/Limit : 0;
	Meter(335,491,930,8,Ratio,Ally);
	Disc(335+930*Ratio,495,13,Gold);
	RealmButton(335,474,930,45,{},RA::Slider);
	const TCHAR* const Keys[]={TEXT("인구"),TEXT("골드"),TEXT("완료 후 주둔군")};
	const int Current[]={W.Residents,M.Wealth,C.Guard};
	const int After[]={W.Residents-Q,M.Wealth-Cost,C.Guard+W.Pending()+Q};
	for (int I=0;I<3;++I)
	{
		const float X=482+318*I;
		Label(X,552,Keys[I],17,Muted,1);
		Label(X,595,Num(Current[I])+TEXT("   →   ")+Num(After[I]),24,I==2 ? Ally : Paper,1);
	}
	Label(333,682,Q ? FString::Printf(TEXT("훈련  %.1f초"),M.Period(Id)*Q) :
		W.Residents<=FCityWorks::CivilianFloor ? TEXT("인구 부족") : TEXT("골드 부족"),21,Q ? Paper : Enemy);
	RealmButton(776,649,494,64,Num(Q)+TEXT("명 모집      ")+Num(Cost)+TEXT(" G"),RA::Order,Q,0,0,Q>0,true);
}

void AEWFrontierHUD::RealmTech()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const int Id=RealmUI.City, Selected=RealmUI.Node, Path=RealmUI.School;
	const auto& C=M.Cities[Id];
	const auto& W=M.Works[Id];
	Sheet(68,121,1464,700,Gold);
	Label(116,182,C.Name+TEXT("    /    건물 계통도"),28,Gold);
	const TCHAR* const Paths[]={TEXT("마법"),TEXT("신앙"),TEXT("주술"),TEXT("고대")};
	for (int S=0;S<4;++S) RealmButton(837+161*S,157,145,50,Paths[S],RA::School,S,0,0,true,S==Path);
	for (int T=0;T<5;++T)
	{
		const float X=232+T*284;
		Label(X,267,Num(T+1)+TEXT("단계"),18,C.Population==T+1 ? Ally : Muted,1);
		if (T)
		{
			Line(X-142,351,X-142,487,Border,2);
			if (T==1) Line(X-183,419,X-142,419,Border,2);
			for (int Y:{351,487}) { Line(X-(T==1 ? 142 : 183),Y,X-104,Y,Border,2); Gem(X-110,Y,5,Gold); }
		}
		for (int J=0;J<(T ? 2 : 1);++J)
		{
			const int Node=T ? T*2-1+J : 0;
			const float Y=T ? 351+136*J : 419;
			const bool Built=W.Has(Node) && (Node<4 || Node%2 || Path==C.School);
			const auto P=M.Project(Id,Node,Path);
			const bool Highlight=Node==Selected;
			Plate(X-104,Y-38,208,76,Highlight ? Ink(0x533c26) : Built ? Teal : Well,Highlight ? Gold : Built ? Ally : Border,9);
			Label(X,Y-9,P.Name,21,Paper,1);
			Label(X,Y+19,Built ? TEXT("완공") : Node==W.Building ? TEXT("건설 중") : Num(P.Gold)+TEXT(" G    ")+Num(P.Seconds)+TEXT("초"),15,Built ? Ally : Gold,1);
			RealmButton(X-104,Y-38,208,76,{},RA::Node,Node);
		}
		Label(X,575,C.Unit(T+1).Name,19,C.Population==T+1 ? Ally : Muted,1);
	}
	const auto P=M.Project(Id,Selected,Path);
	const FString Block=M.BuildBlock(Id,Selected,Path);
	Rect(105,618,1390,1,Border);
	Label(133,669,P.Name,26,Paper);
	Label(396,670,Num(P.Gold)+TEXT(" G    ·    ")+Num(P.Seconds)+TEXT("초"),20,Gold);
	if (P.School>=0) { Icon(4+Path,658,670,36); Label(684,670,TEXT("1"),19,Paper); }
	const TCHAR* const Effects[]={TEXT("도시 설립"),TEXT("인구 증가"),TEXT("경비병 훈련"),TEXT("시장 개설"),TEXT("사상 채택"),TEXT("상단 설립"),TEXT("4단계 유닛 해금"),TEXT("인구 증가량   +6 → +12명 / 분"),TEXT("전설 유닛 해금")};
	Label(133,737,Effects[Selected],19,Ally);
	if (W.Building>=0) Label(609,736,TEXT("완공까지   ")+Num(FMath::CeilToInt(W.BuildLeft))+TEXT("초"),18,Gold);
	else if (!W.Queue.IsEmpty() && Block.IsEmpty()) Label(609,736,Num(W.Pending())+TEXT("명 훈련   ")+Num(P.Seconds)+TEXT("초 정지"),19,Enemy);
	RealmButton(1107,667,339,72,Block.IsEmpty() ? TEXT("건설 시작") : Block,RA::Build,Selected,Path,0,Block.IsEmpty(),true);
}

void AEWFrontierHUD::RealmExchange()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const int Id=RealmUI.City, V=RealmUI.Visitor;
	const auto& C=M.Cities[Id];
	const auto& H=M.Leaders[V];
	const int Give=M.MaxPickup(Id,V), Back=H.Retinue[Id].Count();
	const bool Here=M.Visitor(Id,V)==V;
	const bool EnRoute=H.Remaining>0 && H.To.Equals(M.Gate(Id),1.);
	Sheet(262,211,1076,481,Gold);
	Label(309,261,TEXT("병력 교환"),26,Gold);
	RealmButton(1245,236,50,47,TEXT("×"),RA::Back);
	Rect(307,306,986,1,Rule);
	for (int X:{611,989}) Rect(X,334,1,211,Rule);
	CastleView(Id,365,335,186,106);
	Label(458,471,C.Name,25,Paper,1);
	Label(458,518,TEXT("주둔군 ")+Num(C.Guard)+TEXT("명   ·   원군 예약 ")+Num(M.Defense.Battle.Levy[Id])+TEXT("명"),17,Muted,1);
	Portrait(V,1142,388,54,Ally);
	Label(1142,471,H.Name,25,Paper,1);
	Label(1142,518,TEXT("지도력   ")+Num(H.Total())+TEXT(" / ")+Num(H.Capacity()),19,Ally,1);
	Label(800,360,TEXT("받을 수 있는 병력"),20,Muted,1);
	Label(800,424,Num(Give)+TEXT("명"),54,Give ? Ally : Paper,1);
	if (Give)
	{
		const int Tier=M.Works[Id].ReadyTier();
		if (M.Works[Id].Garrison[Tier-1]>=Give)
		{
			UnitCard(UnitArt(Id,Tier),730,511,65,Border);
			Label(831,511,C.Unit(Tier).Name,19,Paper,1);
		}
		else
		{
			int LeftToShow=Give;
			float X=650;
			for (int I=FCity::Tiers-1;I>=0 && LeftToShow;--I)
			{
				const int N=FMath::Min(LeftToShow,M.Works[Id].Garrison[I]);
				if (!N) continue;
				UnitCard(UnitArt(Id,I+1),X+30,497,48,Border);
				Label(X+30,537,Num(N)+TEXT("명"),15,Paper,1);
				LeftToShow-=N;
				X+=60;
			}
		}
	}
	else Label(800,511,H.Total()>=H.Capacity() ? TEXT("지도력 한도 도달") : TEXT("배정 가능한 주둔군 없음"),18,Gold,1);
	Rect(307,569,986,1,Rule);
	if (!Here)
	{
		const FString Move=EnRoute ? TEXT("이동 중   ")+Num(FMath::CeilToInt(H.Remaining))+TEXT("초") : TEXT("도시로 이동");
		RealmButton(630,595,340,64,Move,RA::Visit,0,0,0,!EnRoute,true);
		return;
	}
	RealmButton(Back ? 810 : 630,595,340,64,Num(Give)+TEXT("명 받기"),RA::Transfer,Give,0,0,Give>0,true);
	if (Back) RealmButton(450,595,340,64,Num(Back)+TEXT("명 돌려보내기"),RA::Transfer,-Back);
}

void AEWFrontierHUD::RealmTownPage()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const int Id=RealmUI.City;
	const auto& C=M.Cities[Id];
	const auto& W=M.Works[Id];
	const int V=RealmUI.Visitor;
	Sheet(335,222,930,440,Gold);
	RealmButton(1171,246,54,47,TEXT("×"),RA::Back);
	const auto Page=RealmUI.Page;
	const auto Title=Page==RP::Unit ? TEXT("유닛 상세") : Page==RP::Status ? TEXT("도시 상태") : TEXT("마법 학습");
	Label(385,275,C.Name+TEXT("   /   ")+Title,27,Gold);
	Rect(376,325,848,1,Rule);
	if (Page==RP::Unit || Page==RP::Status)
	{
		const bool Status=Page==RP::Status;
		if (Status) CastleView(Id,397,388,270,184);
		else { UnitCard(UnitArt(Id,C.Population),527,460,167,Border); Label(527,587,C.RecruitName(),24,Paper,1); }
		const auto Stats=C.Recruits();
		const TCHAR* const Names[]={TEXT("인구"),TEXT("골드 생산량"),TEXT("인구 증가량"),TEXT("공격력"),TEXT("체력"),TEXT("사거리")};
		const FString Values[]={Num(W.Residents)+TEXT("명"),FString::Printf(TEXT("+%.1f G / 분"),W.Residents*.1),Num(W.Rate())+TEXT("명 / 분"),Num(Stats.Attack),Num(Stats.Health),Num(Stats.Range)};
		for (int J=0;J<3;++J)
		{
			const int I=J+(Status ? 0 : 3);
			Label(748,397+84*J,Names[I],20,Muted);
			Label(1079,397+84*J,Values[I],23,Paper,1);
		}
		return;
	}
	if (V<0 || M.Visitor(Id,V)!=V) { RealmUI.Page=RP::City; return; }
	const auto& H=M.Leaders[V];
	Portrait(V,519,443,70,Ally);
	Label(519,560,H.Name,24,Paper,1);
	{
		const bool Known=H.Spells & (1<<Id);
		Icon(4+Id,779,422,65);
		Label(955,421,Id==0 ? TEXT("수호의 빛") : Id==1 ? TEXT("달의 칼날") : TEXT("진군"),27,Paper,1);
		Label(925,483,Id==0 ? TEXT("방어전 지휘 시 아군 체력 +10%") : Id==1 ? TEXT("방어전 지휘 시 공격력 +2") : TEXT("방어전 지휘 시 공격 간격 -10%"),18,Muted,1);
		RealmButton(742,532,359,58,Known ? TEXT("습득함") : TEXT("배우기     30 G"),RA::Learn,0,0,0,!Known && M.Wealth>=30,true);
	}
}
