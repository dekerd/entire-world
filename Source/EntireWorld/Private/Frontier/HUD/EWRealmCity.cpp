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
		if (View==RP::InspectUnit) RealmUnitInfo();
		else if (View==RP::Exchange) RealmExchange();
		else if (View==RP::Offer || View==RP::Stock) RealmDialog();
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
		Plate(604,471,392,62,Base,Border,9);
		Label(629,496,P.Name,20,Paper);
		Label(920,496,Num(Work.BuildLeft)+TEXT("턴"),19,Gold,1);
		Meter(628,519,344,4,1.-double(Work.BuildLeft)/P.Turns,Gold);
		RealmButton(604,471,392,62,{},RA::Tech);
	}
	Sheet(198,551,1204,201,Gold);
	Label(242,580,TEXT("성 병력"),21,Gold);
	Label(357,580,Num(M.Guard(Id))+TEXT("명"),24,Paper);
	RealmRoster(FRealmObject::Town(Id),220,606,1160,133,true);
	RealmMenu();
}

void AEWFrontierHUD::RealmMenu()
{
	using namespace EW::Frontier::HUD;
	auto& M=Board->Realm.GetValue();
	const int Guest=M.Visitor(RealmUI.City,RealmUI.ActiveHero);
	const bool Offering=Guest>=0 && RealmUI.City==0 && M.CanOffer(Guest);
	constexpr int CityActions=4;
	const int N=CityActions+(Guest<0 ? 0 : Offering ? 3 : 2);
	const float Start=800-(N-1)*54-(Guest>=0 ? 46 : 0);
	const RA Actions[]={RA::Status,RA::Recruit,RA::Tech,RA::Tavern,RA::Exchange,RA::Magic,RA::Offer};
	const TCHAR* const Titles[]={TEXT("도시 상태"),TEXT("병력 모집"),TEXT("테크트리"),TEXT("영웅 모집"),TEXT("병력 교환"),TEXT("마법 학습"),TEXT("성물 봉헌")};
	if (Guest>=0)
	{
		const float GuestX=Start+CityActions*108-8;
		Portrait(Guest,GuestX,817,31,Ally);
		const int Other=1-Guest;
		if (M.HasHero(Other) && M.Visitor(RealmUI.City,Other)==Other)
		{
			Portrait(Other,GuestX+20,842,16,Border);
			RealmButton(GuestX-40,779,84,80,{},RA::PickVisitor,Other);
		}
	}
	for (int I=0;I<N;++I)
	{
		const float X=Start+108*I+(I>=CityActions ? 92 : 0), Y=817;
		const bool Hover=FVector2D::Distance(Mouse,{X,Y})<=45;
		const auto Edge=Hover ? Paper : I>=CityActions ? Ally : Gold;
		Disc(X,Y,47,Dark);
		Disc(X,Y,44,Edge);
		Disc(X,Y,41,Hover ? Teal : Base);
		if (Actions[I]==RA::Tech)
		{
			Line(X,Y-17,X,Y+16,Edge,3);
			Line(X-19,Y-4,X+19,Y-4,Edge,3);
			for (int D:{-1,1}) { Line(X+19*D,Y-4,X+19*D,Y-15,Edge,3); Gem(X+19*D,Y-15,6,Edge); }
			Gem(X,Y+15,8,Edge);
			Gem(X,Y-17,6,Edge);
		}
		else if (Actions[I]==RA::Exchange)
		{
			for (int D:{-1,1})
			{
				Line(X-22,Y-9*D,X+22,Y-9*D,Edge,3);
				for (int J:{-1,1}) Line(X+22*D,Y-9*D,X+12*D,Y-9*D+9*J,Edge,3);
			}
		}
		else if (Actions[I]==RA::Tavern)
		{
			// A plumed helm and a plus remain independent of the available candidate.
			Disc(X-5,Y-5,18,Edge);
			Rect(X-23,Y-4,36,14,Edge);
			Rect(X-23,Y-7,36,4,Base);
			Rect(X-7,Y-8,4,20,Edge);
			Rect(X-15,Y+1,5,16,Base);
			Rect(X,Y+1,5,16,Base);
			Gem(X-5,Y-22,7,Ally);
			Disc(X+20,Y+16,15,Dark);
			Disc(X+20,Y+16,12,Ally);
			Rect(X+13,Y+14,14,4,Dark);
			Rect(X+18,Y+9,4,14,Dark);
		}
		else if (Actions[I]==RA::Recruit)
		{
			const int Id=RealmUI.City;
			UnitCard(UnitArt(Id,M.Cities[Id].Population),X-4,Y,56,Border);
			Disc(X+20,Y+16,15,Dark);
			Disc(X+20,Y+16,12,Ally);
			Rect(X+13,Y+14,14,4,Dark);
			Rect(X+18,Y+9,4,14,Dark);
		}
		else Icon(Actions[I]==RA::Status ? 10 : Actions[I]==RA::Magic ? 4 : 0,X,Y,53);
		if (Hover)
		{
			Plate(X-74,Y-89,148,36,Base,Edge,6);
			Label(X,Y-71,Titles[I],17,Paper,1);
		}
		RealmButton(X-45,Y-45,90,90,{},Actions[I]);
	}
}

void AEWFrontierHUD::RealmRecruit()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const int Id=RealmUI.City;
	const auto& C=M.Cities[Id];
	const auto& W=M.Works[Id];
	const int Slot=M.RecruitSlot(Id,RealmUI.RecruitAt);
	const int Limit=M.MaxOrder(Id,RealmUI.RecruitAt);
	if (!PlayerOwner->IsInputKeyDown(EKeys::LeftMouseButton)) RealmUI.Sliding=false;
	constexpr int BarX=FRealmPanel::RecruitBarLeft, BarWidth=FRealmPanel::RecruitBarWidth;
	if (RealmUI.Sliding) RealmUI.Quantity=FRealmPanel::SliderCount(Mouse.X,Limit);
	RealmUI.Quantity=Limit ? FMath::Clamp(RealmUI.Quantity,1,Limit) : 0;
	const int Q=RealmUI.Quantity, Cost=Q*FCityWorks::RecruitGold;
	Sheet(256,144,1088,628,Gold);
	Label(314,201,C.Name+TEXT("   /   병력 모집"),28,Gold);
	RealmButton(1246,177,54,47,TEXT("×"),RA::Back);
	Rect(308,248,984,1,Rule);
	Label(476,287,TEXT("현재 모집 가능한 유닛"),20,Muted,1);
	UnitCard(UnitArt(Id,C.Population),476,427,221,Gold);
	Label(476,579,C.RecruitName(),32,Paper,1);
	Label(476,621,Num(C.Population)+TEXT("단계"),18,Gold,1);
	const auto Stats=C.Recruits();
	Label(476,688,FString::Printf(TEXT("공격 %d     체력 %d     사거리 %d"),Stats.Attack,Stats.Health,Stats.Range),18,Paper,1);
	if (Slot>=0) Label(1176,201,Num(Slot+1)+TEXT("번 칸"),19,Ally,2);
	Rect(651,282,1,437,Rule);

	Label(710,308,TEXT("총 모집 가능"),23,Muted);
	Label(1139,308,Num(Limit)+TEXT("명"),43,Limit ? Ally : Enemy,1);
	Rect(706,358,565,1,Rule);
	Label(710,418,TEXT("모집 인원"),23,Paper);
	RealmButton(927,389,61,58,TEXT("−"),RA::Quantity,-1,0,0,Q>1);
	Label(1099,417,Num(Q)+TEXT("명"),42,Paper,1);
	RealmButton(1210,389,61,58,TEXT("+"),RA::Quantity,1,0,0,Q<Limit);
	const float Ratio=Limit>1 ? float(Q-1)/(Limit-1) : float(Limit);
	Meter(BarX,505,BarWidth,8,Ratio,Ally);
	Disc(BarX+BarWidth*Ratio,509,13,Limit ? Gold : Border);
	RealmButton(BarX-13,485,BarWidth+26,48,{},RA::Slider,0,0,0,Limit>1);
	RealmButton(1198,485,74,48,TEXT("최대"),RA::Quantity,0,0,0,Q<Limit);
	if (Limit)
	{
		Icon(10,730,589,34);
		Label(760,589,Num(W.Residents)+TEXT("  →  ")+Num(W.Residents-Q),21,Muted);
		Icon(8,1018,589,34);
		Label(1049,589,Num(M.Wealth)+TEXT("  →  ")+Num(M.Wealth-Cost),21,Muted);
	}
	else
	{
		const FString Why=Slot<0 ? TEXT("빈칸 없음") : W.Building>=0 ? TEXT("건설 중   ·   ")+Num(W.BuildLeft)+TEXT("턴") :
			W.Residents<=FCityWorks::CivilianFloor ? TEXT("주민 ")+Num(FCityWorks::CivilianFloor)+TEXT("명 유지") : TEXT("골드 부족");
		Label(990,589,Why,21,Enemy,1);
	}
	RealmButton(705,648,567,70,Q ? Num(Q)+TEXT("명 모집     ·     ")+Num(Cost)+TEXT(" G") : TEXT("모집 불가"),RA::Order,Q,0,0,Q>0,true);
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
	for (int S=0;S<4;++S) RealmButton(759+161*S,157,145,50,Paths[S],RA::School,S,0,0,true,S==Path);
	RealmButton(1420,158,54,47,TEXT("×"),RA::Back);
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
			Label(X,Y+19,Built ? TEXT("완공") : Node==W.Building ? TEXT("건설 중") : Num(P.Gold)+TEXT(" G    ")+Num(P.Turns)+TEXT("턴"),15,Built ? Ally : Gold,1);
			RealmButton(X-104,Y-38,208,76,{},RA::Node,Node);
		}
		Label(X,575,C.Unit(T+1).Name,19,C.Population==T+1 ? Ally : Muted,1);
	}
	const auto P=M.Project(Id,Selected,Path);
	const FString Block=M.BuildBlock(Id,Selected,Path);
	Rect(105,618,1390,1,Border);
	Label(133,669,P.Name,26,Paper);
	Label(396,670,Num(P.Gold)+TEXT(" G    ·    ")+Num(P.Turns)+TEXT("턴"),20,Gold);
	if (P.School>=0) { Icon(4+Path,658,670,36); Label(684,670,TEXT("1"),19,Paper); }
	const TCHAR* const Effects[]={TEXT("도시 설립"),TEXT("인구 증가"),TEXT("경비병 훈련"),TEXT("시장 개설"),TEXT("사상 채택"),TEXT("상단 설립"),TEXT("4단계 유닛 해금"),TEXT("인구 증가량   +6 → +12명 / 턴"),TEXT("전설 유닛 해금")};
	Label(133,737,Effects[Selected],19,Ally);
	if (W.Building>=0) Label(609,736,TEXT("완공까지   ")+Num(W.BuildLeft)+TEXT("턴"),18,Gold);
	else if (Block.IsEmpty()) Label(609,736,TEXT("건설 중 모집 불가"),18,Muted);
	const int Guest=M.Visitor(Id,RealmUI.ActiveHero);
	if (Selected==8 && Id==0 && Guest>=0 && M.CanOffer(Guest))
		RealmButton(1107,667,339,72,TEXT("성물 봉헌"),RA::Offer,0,0,0,true,true);
	else RealmButton(1107,667,339,72,Block.IsEmpty() ? TEXT("건설 시작") : Block,RA::Build,Selected,Path,0,Block.IsEmpty(),true);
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
	const auto Title=Page==RP::Tavern ? TEXT("주점") : Page==RP::Status ? TEXT("도시 상태") : TEXT("마법 학습");
	Label(385,275,C.Name+TEXT("   /   ")+Title,27,Gold);
	Rect(376,325,848,1,Rule);
	if (Page==RP::Tavern)
	{
		const int Candidate=M.Candidate();
		if (Candidate==INDEX_NONE)
		{
			for (int I=0;I<M.HeroCount;++I)
			{
				const float X=800+190*(I-(M.HeroCount-1)*.5f);
				Portrait(I,X,433,65,Ally);
				Label(X,534,M.Leaders[I].Name,21,Paper,1);
			}
			Label(800,590,TEXT("모든 영웅 모집 완료"),20,Ally,1);
			return;
		}
		const auto& Guest=M.Leaders[Candidate];
		Portrait(Candidate,521,478,105,Gold);
		Label(696,394,Guest.Name,33,Paper);
		Label(913,397,TEXT("Lv. ")+Num(Guest.Level),21,Gold);
		Label(696,471,TEXT("지도력"),18,Muted);
		Label(784,471,Num(Guest.Capacity()),22,Paper);
		Label(913,471,TEXT("마법"),18,Muted);
		Label(982,471,Guest.PowerName(),22,Ally);
		const bool Ready=M.CanHire(Id,Candidate);
		const FString Cost=Num(FRealm::HireGold)+TEXT(" G");
		RealmButton(695,537,485,68,Ready ? TEXT("영웅 모집    ·    ")+Cost : Cost+TEXT(" 필요"),
			RA::Hire,Candidate,Id,0,Ready,true);
		return;
	}
	if (Page==RP::Status)
	{
		CastleView(Id,397,388,270,184);
		const TCHAR* const Names[]={TEXT("인구"),TEXT("골드 생산량"),TEXT("인구 증가량")};
		const FString Values[]={Num(W.Residents)+TEXT("명"),FString::Printf(TEXT("+%.1f G / 턴"),W.Residents*.1),Num(W.Rate())+TEXT("명 / 턴")};
		for (int J=0;J<3;++J)
		{
			Label(748,397+84*J,Names[J],20,Muted);
			Label(1079,397+84*J,Values[J],23,Paper,1);
		}
		return;
	}
	if (V<0 || M.Visitor(Id,V)!=V) { RealmUI.Page=RP::City; return; }
	const auto& H=M.Leaders[V];
	Portrait(V,428,399,40,Ally);
	Label(494,399,H.Name,23,Paper);
	const int Picked=RealmUI.Spell;
	for (int J=0;J<2;++J)
	{
		const int Spell=(Id+J)%M.Cities.Num();
		const bool Known=H.Spells & (1<<Spell);
		const auto Caption=FRealm::SpellName(Spell)+(Known ? TEXT("   ·   습득") : J && C.Population<4 ? TEXT("   ·   4단계") : TEXT(""));
		RealmButton(390,468+J*70,314,56,Caption,RA::Spell,Spell,0,0,true,Picked==Spell);
	}
	Rect(750,359,1,248,Rule);
	Icon(4+Picked,836,407,67);
	Label(900,407,FRealm::SpellName(Picked),25,Paper);
	Label(979,482,FRealm::SpellEffect(Picked),18,Muted,1);
	const bool Known=H.Spells & (1<<Picked);
	const bool Allowed=M.CanStudy(Id,V,Picked);
	RealmButton(801,533,362,56,Known ? TEXT("습득함") : Allowed ? TEXT("배우기     30 G") : TEXT("도시 4단계 필요"),RA::Learn,0,0,0,Allowed && M.Wealth>=30,true);
}
