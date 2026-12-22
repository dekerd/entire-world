#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EW/Frontier/EWRealmStories.h"
#include "EW/Frontier/EWRealmLineage.h"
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
	auto* Picture=TownPicture(C);
	const auto View=RealmUI.Page;
	if (View==RP::Skyline)
	{
		if (M.Provinces.RegionOf(Id)!=EProvince::None) AtlasTown(Id,0,77,649);
		else RealmArt(Picture,0,77,1600,649);
		Rect(0,726,1600,174,Base);
		const auto Tale=Stories::Skyline(C.Family,M.Works[Id].Built,M.Works[Id].Offered);
		Label(83,762,C.Name+TEXT("   ·   ")+Tale.Title,25,Gold);
		Label(83,809,Tale.Trace,19,Paper);
		Label(83,850,Tale.Reply,19,M.Works[Id].Offered ? Ally : Paper);
		RealmButton(1267,776,265,58,TEXT("도시 전경으로"),RA::Back);
		return;
	}
	if (View!=RP::City)
	{
		if (C.Friendly)
		{
			Rect(0,77,1600,823,Base);
			RealmCityscape();
		}
		else if (Atlas::HasArt(C.Family)) AtlasView(C.Family,0,0,1600,900);
		else RealmArt(Picture);
		Rect(0,77,1600,823,Ink(0x060f19,.58f));
		if (View==RP::Ledger) AtlasLedger();
		else if (View==RP::InspectUnit) RealmUnitInfo();
		else if (View==RP::Exchange) RealmExchange();
		else if (View==RP::Offer || View==RP::Stock) RealmDialog();
		else if (View==RP::Recruit) RealmRecruit();
		else if (View==RP::Tech) RealmTech();
		else if (View==RP::Guilds) RealmGuilds();
		else if (View==RP::Estates) RealmEstates();
		else if (View==RP::FieldOffice) RealmFieldOffice();
		else if (View==RP::Districts) RealmDistricts();
		else RealmTownPage();
		return;
	}
	// Cover the space between the navigation rail and the garrison without
	// stretching the panorama or hiding buildings behind the command buttons.
	const float Rail=C.Friendly ? 120.f : 0.f;
	constexpr float Header=77, Dock=726;
	const float W=1600-Rail,H=Dock-Header;
	if (C.Friendly) RealmCityscape();
	else if (M.Provinces.RegionOf(Id)!=EProvince::None) AtlasTown(Id,Rail,Header,H);
	else if (Picture)
	{
		const float Ratio=float(Picture->GetSizeX())/Picture->GetSizeY();
		const float U=FMath::Min(1.f,W/(H*Ratio)),V=FMath::Min(1.f,H*Ratio/W);
		DrawTexture(Picture,Left+Rail*Scale,Top+Header*Scale,W*Scale,H*Scale,(1-U)*.5f,(1-V)*.5f,U,V);
	}
	if (C.Friendly) RealmMenu();
	else RealmSpoils();

	const auto Accent=C.Friendly ? Gold : Enemy;
	Rect(0,Dock,1600,900-Dock,Base);
	Rect(0,Dock,1600,2,Border);
	Rect(211,Dock+18,1,138,Rule);
	Label(106,Dock+(C.Friendly ? 36 : 59),C.Friendly ? TEXT("성 병력") : TEXT("적 수비대"),19,Accent,1);
	Label(106,Dock+(C.Friendly ? 78 : 106),Num(M.Guard(Id)),31,Paper,1);
	if (C.Friendly) RealmButton(26,Dock+111,160,40,TEXT("영지   ")+Num(M.Yield(Id).Total),RA::Estates);
	RealmRoster(FRealmObject::Town(Id),226,Dock+15,1360,144,C.Friendly,!C.Friendly);
}

void AEWFrontierHUD::RealmMenu()
{
	using namespace EW::Frontier::HUD;
	auto& M=Board->Realm.GetValue();
	const int Guest=M.Visitor(RealmUI.City,RealmUI.ActiveHero);
	const bool Offering=Guest>=0 && M.CanOffer(Guest,RealmUI.City);
	constexpr int CityActions=3;
	const int N=CityActions+(Guest<0 ? 0 : Offering ? 3 : 2);
	constexpr float X=60, Pitch=93, GuestSpace=82, Start=115;
	Rect(0,77,120,649,Base);
	Rect(118,77,2,649,Border);
	const RA Actions[]={RA::Tech,RA::Recruit,RA::Tavern,RA::Exchange,RA::Magic,RA::Offer};
	const TCHAR* const Titles[]={TEXT("도시 발전"),TEXT("병력 모집"),TEXT("영웅 모집"),TEXT("병력 교환"),TEXT("마법 학습"),TEXT("성물 봉헌")};
	const TCHAR* const Tips[]={
		TEXT("병력 단계와 도시 특화 건물을 확인합니다."),TEXT("주민과 골드로 주둔군을 늘립니다."),
		TEXT("주점에서 새 영웅을 고용합니다."),TEXT("주둔군과 방문 영웅 사이에 부대를 옮깁니다."),
		TEXT("방문 영웅에게 이 도시의 마법을 가르칩니다."),TEXT("영웅이 가져온 성물을 이 도시에 봉헌합니다.")};
	if (Guest>=0)
	{
		const float GuestY=Start+CityActions*Pitch+7;
		Rect(10,GuestY-36,99,1,Rule);
		const int Other=M.NextVisitor(RealmUI.City,Guest);
		const bool Both=M.HasHero(Other);
		for (int Column=0;Column<(Both ? 2 : 1);++Column)
		{
			const int Id=Column ? Other : Guest;
			const bool Chosen=Id==Guest;
			const float CX=Both ? 32+Column*54 : X;
			CommanderPortrait(Id,CX,GuestY-8,Chosen ? 24 : 21,Chosen ? Ally : Border);
			const auto& Name=M.Leaders[Id].Name;
			Label(CX,GuestY+28,Name,18,Chosen ? Ally : Muted,1);
			if (!Chosen) RealmButton(CX-26,GuestY-33,52,74,{},RA::PickVisitor,Id);
			RealmTooltip(CX-26,GuestY-33,52,74,Name,Chosen ? TEXT("현재 방문 영웅") : TEXT("클릭하면 이 영웅을 선택합니다."));
		}
		Rect(10,GuestY+43,99,1,Rule);
	}
	for (int I=0;I<N;++I)
	{
		const float Y=Start+Pitch*I+(I>=CityActions ? GuestSpace : 0);
		const bool Hover=FBox2D({4,Y-35},{115,Y+55}).IsInsideOrOn(Mouse);
		const auto Edge=Hover ? Paper : I>=CityActions ? Ally : Gold;
		if (Hover) Plate(4,Y-35,111,90,Teal,Edge,6);
		Disc(X,Y,31,Dark);
		Disc(X,Y,30,Edge);
		Disc(X,Y,28,Hover ? Teal : Well);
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
			UnitCard(UnitArt(M.Cities[Id].Family,M.Cities[Id].Population,ECompany::Regular,M.Cities[Id].School),X-4,Y,56,Border);
			Disc(X+20,Y+16,15,Dark);
			Disc(X+20,Y+16,12,Ally);
			Rect(X+13,Y+14,14,4,Dark);
			Rect(X+18,Y+9,4,14,Dark);
		}
		else Icon(Actions[I]==RA::Magic ? 4 : 0,X,Y,45);
		Label(X,Y+43,Titles[I],18,Hover ? Paper : Edge,1);
		RealmButton(4,Y-35,111,90,{},Actions[I]);
		if (Hover) RealmTooltip(4,Y-35,111,90,Titles[I],Tips[I]);
	}
}

void AEWFrontierHUD::RealmRecruit()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const int Id=RealmUI.City;
	const auto& C=M.Cities[Id];
	const auto& W=M.Works[Id];
	const auto Kind=RealmUI.Recruiting;
	const int Stock=M.WeeklyStock(Id,Kind);
	const auto* Counter=M.IsBeast(Kind) ? TEXT("마리") : TEXT("명");
	const int Slot=M.RecruitSlot(Id,RealmUI.RecruitAt,Kind);
	const int Limit=M.MaxOrder(Id,RealmUI.RecruitAt,Kind);
	if (!PlayerOwner->IsInputKeyDown(EKeys::LeftMouseButton)) RealmUI.Sliding=false;
	constexpr int BarX=FRealmPanel::RecruitBarLeft, BarWidth=FRealmPanel::RecruitBarWidth;
	if (RealmUI.Sliding) RealmUI.Quantity=FRealmPanel::SliderCount(Mouse.X,Limit);
	RealmUI.Quantity=Limit ? FMath::Clamp(RealmUI.Quantity,1,Limit) : 0;
	const int Q=RealmUI.Quantity, Cost=Q*M.UnitCost(Kind);
	TArray<ECompany,TInlineAllocator<10>> Offers={ECompany::Regular};
	if (const auto Local=M.Graduate(Id); Local!=ECompany::Regular) Offers.Add(Local);
	for (auto Option:FRealm::Companies)
		if (M.OffersUnit(Id,Option)) Offers.Add(Option);
	for (auto Option:FRealm::Beasts)
		if (M.OffersUnit(Id,Option)) Offers.Add(Option);
	const bool TwoRows=Offers.Num()>6;
	const float Bottom=TwoRows ? 868 : Offers.Num()>1 ? 790 : 692;
	Sheet(205,154,1190,Bottom-154,Gold);
	Label(259,211,TEXT("병력 모집"),29,Gold);
	Icon(10,806,211,33);
	Label(835,211,TEXT("주민  ")+Num(W.Residents)+TEXT("명"),21,Paper);
	if (W.Crew.Active()) RealmTooltip(785,182,222,60,TEXT("모집 가능한 주민  ")+Num(W.Available())+TEXT("명"),
		TEXT("남겨 둘 주민 ")+Num(FCityWorks::CivilianFloor)+TEXT("명, 외곽 작업 중인 일꾼 ")+Num(W.Crew.People)+TEXT("명을 제외합니다."));
	if (Slot>=0) Label(1226,211,TEXT("주둔군  ")+Num(Slot+1)+TEXT("번 칸"),20,Ally,2);
	RealmButton(1292,187,54,47,TEXT("×"),RA::Back);
	Rect(254,263,1092,1,Rule);
	Rect(607,292,1,351,Rule);

	const auto Stats=M.UnitStats(Id,C.Population,C.Friendly,Kind);
	const FString Name=M.UnitName(Id,C.Population,Kind);
	const FString Skill=Kind==ECompany::Regular ? Stats.Specialty() : M.CompanyInfo(Kind).Skill;
	UnitCard(UnitArt(C.Family,C.Population,Kind,C.School),428,385,186,Gold);
	Label(428,508,Name,27,Paper,1);
	Label(428,548,FString::Printf(TEXT("공격 %d    체력 %d    사거리 %d"),Stats.Attack,Stats.Health,Stats.Range),18,Paper,1);
	RealmButton(306,588,244,49,TEXT("유닛 상세"),RA::InspectUnit,Id,C.Population,int(Kind));
	RealmTooltip(251,285,342,281,Name+TEXT("   ·   ")+Num(C.Population)+TEXT("단계"),Skill,TEXT("클릭  유닛 상세"));
	RealmButton(251,285,342,281,{},RA::InspectUnit,Id,C.Population,int(Kind));

	RealmCopy(990,310,673,Skill,20,Ally,1);
	const FString Supply=Stock>=0 ? (M.IsBeast(Kind) ? TEXT("영지 잔여  ") : TEXT("주간 잔여  "))+Num(Stock)+Counter :
		FRealm::IsAcademy(Kind) ? M.CompanyInfo(Kind).Camp : Num(C.Population)+TEXT("단계 정규군");
	Label(664,376,Supply,19,Muted);
	Label(1318,376,Num(Q)+TEXT(" / ")+Num(Limit)+Counter,29,Limit ? Paper : Muted,2);
	if (Limit)
	{
		RealmQuantityButtons(BarX,FRealmPanel::RecruitBarY,BarWidth,Q,Limit);
		Icon(10,682,520,34);
		Label(710,520,Num(W.Residents)+TEXT(" → ")+Num(W.Residents-Q)+TEXT("명"),21,Paper);
		Icon(8,915,520,34);
		Label(944,520,Num(M.Wealth)+TEXT(" → ")+Num(M.Wealth-Cost),21,Gold);
		if (Limit>1) RealmQuantityPresets(1135,498,Q,Limit);
		RealmTooltip(652,490,226,59,TEXT("모집 후 주민 수"),TEXT("주민 ")+Num(Q)+TEXT("명이 주둔군에 합류합니다."));
		RealmTooltip(891,490,228,59,TEXT("모집 후 남는 골드"),GoldAmount(M.UnitCost(Kind))+TEXT(" × ")+Num(Q)+TEXT(" = ")+GoldAmount(Cost));
	}
	else
	{
		const FString Why=M.Expedition && M.Destination==Id ? TEXT("지원군이 도착하면 모집할 수 있습니다") :
			Slot<0 ? TEXT("주둔군에 빈칸이 없습니다") : W.Building>=0 ? TEXT("건설 완료까지  ")+Num(W.BuildLeft)+TEXT("턴") :
			Stock==0 ? TEXT("다음 주에 다시 모집할 수 있습니다") :
			!W.Available() && W.Crew.Active() ? TEXT("일꾼 ")+Num(W.Crew.People)+TEXT("명 작업 중   ·   ")+Num(W.Crew.Days)+TEXT("일 후 복귀") :
			!W.Available() ? TEXT("주민 ")+Num(FCityWorks::CivilianFloor)+TEXT("명을 남겨야 합니다") :
			M.Wealth<M.UnitCost(Kind) ? GoldAmount(M.UnitCost(Kind)-M.Wealth)+TEXT(" 부족") : TEXT("모집 조건 미충족");
		RealmCopy(990,475,650,Why,23,Enemy,1);
	}
	RealmButton(660,579,663,65,Q ? Num(Q)+Counter+TEXT(" 모집     ·     ")+GoldAmount(Cost) : TEXT("모집 불가"),RA::Order,0,0,0,Q>0,true);
	if (Offers.Num()<=1) return;
	Rect(254,676,1092,1,Rule);
	const int Columns=TwoRows ? (Offers.Num()+1)/2 : Offers.Num();
	const float Pitch=FMath::Min(231.f,1110.f/Columns);
	for (int I=0;I<Offers.Num();++I)
	{
		const float X=800+Pitch*((I%Columns)-(Columns-1)*.5f), L=X-Pitch*.5f+4;
		const float Y=690+(I/Columns)*81, WCard=Pitch-8;
		const auto U=Offers[I];
		const bool Chosen=U==Kind,Hover=FBox2D({L,Y},{L+WCard,Y+74}).IsInsideOrOn(Mouse);
		const auto Tint=Hover ? Paper : Chosen ? Ally : Border;
		Plate(L,Y,WCard,74,Chosen ? Teal : Well,Tint,5);
		UnitCard(UnitArt(C.Family,C.Population,U,C.School),L+34,Y+37,53,Tint);
		const bool Empty=M.WeeklyStock(Id,U)==0;
		const auto UnitName=M.UnitName(Id,C.Population,U);
		const float CX=L+WCard*.5f+30;
		if (LabelWidth(UnitName,18)>WCard-67) RealmCopy(CX,Y+37,WCard-64,UnitName,18,Paper,1);
		else
		{
			Label(CX,Y+24,UnitName,18,Paper,1);
			Label(CX,Y+51,Empty ? FString(TEXT("다음 주")) : GoldAmount(M.UnitCost(U)),18,Empty ? Muted : Gold,1);
		}
		RealmButton(L,Y,WCard,74,{},RA::RecruitUnit,int(U));
		if (Hover) RealmTooltip(L,Y,WCard,74,UnitName+TEXT("   ·   ")+GoldAmount(M.UnitCost(U)),U==ECompany::Regular ?
			M.UnitStats(Id,C.Population,C.Friendly,U).Specialty() : M.CompanyInfo(U).Skill,TEXT("클릭  선택     우클릭  유닛 상세"));
	}
}

void AEWFrontierHUD::RealmTech()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const int Id=RealmUI.City, Selected=RealmUI.Node, Path=RealmUI.School;
	const auto& C=M.Cities[Id];
	const auto& W=M.Works[Id];
	Sheet(68,101,1464,720,Gold);
	Label(116,144,TEXT("도시 발전"),27,Gold);
	const int Guild=W.GuildNode();
	const auto& Plan=M.Blueprint(Id);
	const auto When=[](int Turns)
	{
		return Turns==1 ? FString(TEXT("즉시")) : Turns==2 ? FString(TEXT("다음 날")) : Num(Turns-1)+TEXT("일 뒤");
	};
	const FString HomeState=C.School>=0 && C.School!=Path ? TEXT("다른 학파 미리보기") :
		W.Building>=0 ? M.Project(Id,W.Building,FMath::Max(0,C.School)).Name+TEXT(" 건설 중") :
		W.Available()>0 ? TEXT("가용 주민 ")+Num(W.Available())+TEXT("명") : TEXT("가용 주민 없음");
	RealmCopy(340,144,512,HomeState,18,C.School>=0 && C.School!=Path ? Gold : Muted);
	const FString Trade=Guild>=0 ? M.Project(Id,Guild,0).Name : TEXT("고유 길드");
	RealmButton(872,119,246,48,Trade,RA::Guilds,0,0,0,true,Guild<0 && C.Population>=2);
	const int BuiltDistrict=W.District();
	const FString Feature=BuiltDistrict>=0 ? M.DistrictInfo(BuiltDistrict).Name : TEXT("특화 건물");
	RealmButton(1139,119,240,48,Feature,RA::Districts,0,0,0,true,BuiltDistrict<0 && C.Population>=2);
	if (BuiltDistrict>=0) PlaceArt(8+BuiltDistrict-int(EDistrict::Granary),1180,143,47);
	Icon(10,134,205,33);
	Label(163,205,TEXT("인구"),18,Muted);
	Label(216,205,Num(W.Residents)+TEXT("명"),21,Paper);
	Label(313,205,TEXT("+")+Num(M.Yield(Id).Growth)+TEXT("명 / 턴"),18,Ally);
	Rect(466,188,1,34,Rule);
	Icon(8,511,205,33);
	Label(542,205,TEXT("+")+GoldAmount(M.Yield(Id).Gold)+TEXT(" / 턴"),20,Gold);
	Rect(105,239,1390,1,Rule);
	const TCHAR* const Paths[]={TEXT("마법"),TEXT("신앙"),TEXT("주술"),TEXT("고대")};
	for (int S=0;S<4;++S) RealmButton(759+161*S,180,145,50,Paths[S],RA::School,S,0,0,true,S==Path);
	RealmButton(1420,121,54,47,TEXT("×"),RA::Back);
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
			const auto P=M.Project(Id,Node,Path);
			const bool Built=W.Has(Node) && P.Matches(C.School);
			const bool Building=Node==W.Building && P.Matches(C.School);
			const bool Highlight=Node==Selected;
			Plate(X-104,Y-42,208,84,Highlight ? Ink(0x533c26) : Built ? Teal : Well,Highlight ? Gold : Built ? Ally : Border,9);
			BlueprintIcon(C.Family,Node,Path,X-76,Y+28,51);
			const FString State=Built ? (W.Original(Node) ? (Id ? TEXT("점령 전 건물") : TEXT("기존 건물")) : FCityWorks::BuiltText) :
				Building ? TEXT("완공까지 ")+Num(W.BuildLeft)+TEXT("일") : When(P.Turns)+TEXT("  ")+GoldCost(P.Gold);
			const bool LongName=LabelWidth(P.Name,18)>143;
			RealmCopy(X+27,Y-(LongName ? 13 : 11),143,P.Name,18,Paper,1);
			const FString Brief=LabelWidth(State,18)<=144 ? State : GoldAmount(P.Gold);
			Label(X+27,Y+(LongName ? 23 : 17),Brief,18,Built ? Ally : Gold,1);
			RealmTooltip(X-104,Y-40,208,80,P.Name,State,Highlight ? TEXT("아래에서 상세 확인") : TEXT("클릭  효과와 건설 조건 확인"));
			RealmButton(X-104,Y-42,208,84,{},RA::Node,Node);
		}
		const auto Unit=Lineage::Name(C.Family,T+1,Path);
		RealmCopy(X,569,252,Unit,19,C.Population==T+1 ? Ally : Muted,1);
		if (T>=2)
		{
			const FString Skill=Lineage::Skill(C.Family,T+1,Path);
			RealmTooltip(X-124,539,248,63,Unit+TEXT("  ·  ")+Skill,Lineage::Step(C.Family,T+1,Path));
		}
	}
	const auto P=M.Project(Id,Selected,Path);
	const FString Block=M.BuildBlock(Id,Selected,Path);
	Rect(105,618,1390,1,Border);
	Label(133,669,P.Name,P.Name.Len()>9 ? 21 : 25,Paper);
	const bool Built=W.Has(Selected) && P.Matches(C.School);
	const bool Building=Selected==W.Building && P.Matches(C.School);
	if (!Built && !Building)
	{
		Label(396,670,When(P.Turns),18,Muted);
		if (!Block.IsEmpty()) Label(481,670,GoldCost(P.Gold),20,Gold);
		if (P.School>=0) { Icon(4+Path,658,670,36); Label(684,670,TEXT("1"),19,Paper); }
	}
	if (P.School>=0)
	{
		const auto Graduate=FRealm::Academies[Path];
		const auto& Info=FRealm::CompanyInfo(Graduate);
		const auto Tier=Selected/2+1;
		const TCHAR* const Bonuses[]={TEXT("공격 +2"),TEXT("체력 +8"),TEXT("공격 간격 25% 감소"),TEXT("사거리 +40")};
		const auto Attack=Lineage::Skill(C.Family,Tier,Path);
		const auto Step=Lineage::Step(C.Family,Tier,Path);
		Label(133,726,Lineage::Name(C.Family,Tier,Path),20,Paper);
		Label(133,766,Bonuses[Path],18,Ally);
		Rect(374,706,1,84,Rule);
		const auto* Branch=Lineage::Path(C.Family,Path);
		const FString How=Branch ? Attack+TEXT("   ·   ")+Lineage::Condition(Branch->When) : Attack;
		Label(400,717,Attack,19,Gold);
		RealmTooltip(393,699,493,103,How,Step);
		RealmCopy(400,765,494,Step,18,Paper);
		UnitCard(CompanyArt(Graduate),937,760,65,Gold);
		RealmCopy(982,738,115,Info.Name,18,Gold);
		Label(982,777,TEXT("학파 병종"),18,Muted);
		RealmTooltip(904,708,194,94,Info.Name,Info.Skill);
	}
	else
	{
		Label(133,725,M.BuildingBenefit(Id,Selected),18,Ally);
		FString Opens;
		for (const auto& Choice:Plan.Choices)
		{
			if (Choice.Prerequisite!=Selected) continue;
			if (!Opens.IsEmpty()) Opens+=TEXT("  /  ");
			Opens+=Choice.Name;
		}
		if (!Opens.IsEmpty())
			RealmCopy(133,771,933,TEXT("고유 길드    ")+Opens,18,Gold);
		else if (Built) RealmCopy(133,771,933,Stories::BuildingMemory(C.Family,Selected),18,Muted);
		else if (Selected>0 && Selected+1<FCityBlueprint::Core)
			Label(133,771,Num(Selected/2+2)+TEXT("단계 준비   ·   ")+Plan.Buildings[Selected+1]+TEXT(" 함께 완공"),18,Muted);
	}
	if (!Built && W.Building>=0) Label(1130,778,TEXT("완공까지   ")+Num(W.BuildLeft)+TEXT("턴"),18,Gold);
	else if (Block.IsEmpty()) Label(1130,778,P.Turns==1 ? TEXT("즉시 완공") : TEXT("건설 중 모집 불가"),18,Muted);
	const int Guest=M.Visitor(Id,RealmUI.ActiveHero);
	if (!Built && Selected==8 && Guest>=0 && M.CanOffer(Guest,Id))
		RealmButton(1107,667,339,72,TEXT("성물 봉헌"),RA::Offer,0,0,0,true,true);
	else RealmButton(1107,667,339,72,Block.IsEmpty() ? TEXT("건설 시작 ")+GoldCost(P.Gold) : Block,RA::Build,Selected,Path,0,Block.IsEmpty(),true);
}

void AEWFrontierHUD::RealmDistricts()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const int Id=RealmUI.City;
	const auto& W=M.Works[Id];
	const int Selected=RealmUI.District;
	const int Actual=W.District();
	const auto Active=M.Project(Id,Selected,0);
	const auto Block=M.BuildBlock(Id,Selected,0);
	Sheet(103,147,1394,631,Gold);
	Label(150,209,TEXT("특화 건물"),30,Gold);
	Label(393,210,TEXT("도시당 한 곳"),19,Muted);
	RealmButton(1396,182,52,46,TEXT("×"),RA::Back);
	for (int Node=int(EDistrict::Granary);Node<int(EDistrict::End);++Node)
	{
		const int I=Node-int(EDistrict::Granary);
		const float X=305+I*330;
		const bool Highlight=Selected==Node;
		const bool Chosen=Actual==Node;
		const bool Other=Actual>=0 && !Chosen;
		const auto& Info=M.DistrictInfo(Node);
		const auto P=M.Project(Id,Node,0);
		Plate(X-154,268,308,347,Chosen ? Teal : Highlight ? Ink(0x293d52) : Well,Highlight ? Gold : Chosen ? Ally : Rule,9);
		PlaceArt(8+I,X,356,148);
		Label(X,457,P.Name,24,Other ? Muted : Paper,1);
		Label(X,502,Info.Benefit,18,Other ? Muted : Ally,1);
		RealmCopy(X,540,294,Info.Condition,18,Other ? Muted : Paper,1);
		const FString State=Chosen ? W.Has(Node) ? FString(FCityWorks::BuiltText) :
			TEXT("건설 중  ")+Num(W.BuildLeft)+TEXT("턴") : Num(P.Turns)+TEXT("턴 ")+GoldCost(P.Gold);
		Label(X,584,State,18,Other ? Muted : Gold,1);
		if (!Other) RealmButton(X-154,268,308,347,{},RA::District,Node);
	}
	Rect(151,646,1297,1,Rule);
	Label(164,706,Active.Name,24,Paper);
	if (Selected==W.Building) Label(410,706,Num(W.BuildLeft)+TEXT("턴 후 완공"),19,Ally);
	else if (Block.IsEmpty()) Label(410,706,Active.Turns==1 ? TEXT("즉시 완공") : TEXT("건설 중 모집 불가"),19,Muted);
	RealmButton(1048,673,394,66,Block.IsEmpty() ? TEXT("건설 시작 ")+GoldCost(Active.Gold) : Block,
		RA::Build,Selected,0,0,Block.IsEmpty(),true);
}

void AEWFrontierHUD::RealmTownPage()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const int Id=RealmUI.City;
	const auto& C=M.Cities[Id];
	const int V=RealmUI.Visitor;
	if (RealmUI.Page==RP::Tavern) { RealmTavern(); return; }
	Sheet(335,222,930,440,Gold);
	RealmButton(1171,246,54,47,TEXT("×"),RA::Back);
	Label(385,275,TEXT("마법 학습"),27,Gold);
	Rect(376,325,848,1,Rule);
	if (V<0 || M.Visitor(Id,V)!=V) { RealmUI.Page=RP::City; return; }
	const auto& H=M.Leaders[V];
	CommanderPortrait(V,428,399,40,Ally);
	Label(494,399,H.Name,23,Paper);
	const int Picked=RealmUI.Spell;
	for (int J=0;J<2;++J)
	{
		const int Spell=(Id+J)%M.Cities.Num();
		const bool Known=H.Spells & (1<<Spell);
		const auto Caption=M.SpellName(Spell)+(Known ? TEXT("   ·   습득") : J && C.Population<4 ? TEXT("   ·   4단계") : TEXT(""));
		RealmButton(390,468+J*70,314,56,Caption,RA::Spell,Spell,0,0,true,Picked==Spell);
	}
	Rect(750,359,1,248,Rule);
	RealmBadge(M.SpellIcon(Picked),836,407,67);
	Label(900,407,M.SpellName(Picked),25,Paper);
	RealmCopy(979,482,383,M.SpellEffect(Picked),18,Muted,1);
	const bool Known=H.Spells & (1<<Picked);
	const bool Allowed=M.CanStudy(Id,V,Picked);
	const bool Affordable=M.Wealth>=M.StudyCost(V);
	const FString Caption=Known ? TEXT("습득 완료") : !Allowed ? TEXT("도시 4단계 필요") : !Affordable ?
		GoldAmount(M.StudyCost(V)-M.Wealth)+TEXT(" 부족") : TEXT("배우기 ")+GoldCost(M.StudyCost(V));
	RealmButton(801,533,362,56,Caption,RA::Learn,0,0,0,Allowed && Affordable,true);
}
