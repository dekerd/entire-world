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

namespace
{
FString CityWorkTime(int Turns)
{
	using namespace EW::Frontier::HUD;
	return Turns==1 ? FString(TEXT("즉시")) : Turns==2 ? FString(TEXT("다음 날")) : Num(Turns-1)+TEXT("일 뒤");
}
}

void AEWFrontierHUD::RealmTech()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const int Id=RealmUI.City;
	const auto& C=M.Cities[Id];
	const auto& W=M.Works[Id];
	const auto Economy=M.Yield(Id);
	const int Guild=W.GuildNode(), District=W.District();
	Sheet(36,94,1528,780,Gold);
	Label(70,136,TEXT("도시 발전"),26,Gold);
	Rect(208,118,1,36,Rule);
	Icon(10,246,136,32);
	Label(274,136,Num(W.Residents)+TEXT("명"),20,Paper);
	Label(363,136,TEXT("+")+Num(Economy.Growth)+TEXT("명 / 턴"),17,Ally);
	Label(500,136,TEXT("가용 주민  ")+Num(W.Available())+TEXT("명"),18,Muted);
	Icon(8,720,136,32);
	Label(748,136,TEXT("+")+GoldAmount(Economy.Gold)+TEXT(" / 턴"),19,Gold);
	RealmButton(978,113,224,46,Guild>=0 ? M.Project(Id,Guild,0).Name : TEXT("고유 길드"),RA::Guilds,0,0,0,true,Guild<0 && C.Population>=2);
	RealmButton(1216,113,220,46,District>=0 ? M.DistrictInfo(District).Name : TEXT("특화 건물"),RA::Districts,0,0,0,true,District<0 && C.Population>=2);
	RealmButton(1476,113,52,46,TEXT("×"),RA::Back);
	Rect(68,174,1464,1,Rule);

	constexpr float Center[]={155,382,784,1086,1388};
	static_assert(UE_ARRAY_COUNT(Center)==FCity::Tiers && Lineage::FirstTier==3 && Lineage::Schools==4);
	for (int I=0;I<FCity::Tiers;++I)
	{
		const bool Current=C.Population==I+1;
		Label(Center[I],201,Num(I+1)+TEXT("단계"),18,Current ? Ally : Muted,1);
		if (Current) { Gem(Center[I]-47,201,4,Ally); Gem(Center[I]+47,201,4,Ally); }
	}
	// A single fork joins the two foundation buildings to one common lane and four schools.
	constexpr float Fork=500, HeaderY=260, FirstY=348, Pitch=90;
	const auto Stem=C.Population>=2 ? Gold : Border;
	const auto Root=W.Has(0) ? Gold : Border;
	Line(240,365,262,365,Root,2);
	Line(262,287,262,443,Root,2);
	for (float Y:{287.f,443.f})
	{
		Line(262,Y,288,Y,Root,2);
		Gem(281,Y,4,Root);
		Line(475,Y,Fork,Y,Stem,2);
	}
	Line(Fork,HeaderY,Fork,FirstY+Pitch*(Lineage::Schools-1),Stem,2);
	Gem(262,365,4,Root);

	auto Site=[&](int Node,int Branch,float X,float Y,float Width,float Height)
	{
		const bool Special=Lineage::Valid(Branch);
		const int Path=Special ? Branch : FMath::Max(0,C.School);
		const auto P=M.Project(Id,Node,Path);
		const bool Other=Special && C.School>=0 && C.School!=Branch;
		const bool Built=W.Has(Node) && !Other;
		const bool Building=Node==W.Building && !Other;
		const bool Selected=Node==RealmUI.Node && (!Special || Branch==RealmUI.School);
		const float TopY=Y-Height*.5f;
		const bool Over=FBox2D({X,TopY},{X+Width,Y+Height*.5f}).IsInsideOrOn(Mouse);
		const auto Tint=Special ? Schools[Branch] : Gold;
		const auto Edge=Selected ? Gold : Over ? Paper : Built ? Ally : Building ? Gold : Other ? Rule :
			Special ? FMath::Lerp(Well,Tint,.52f) : Border;
		const auto Fill=Selected ? Ink(0x493722) : Over ? Ink(0x213647) : Built ? Ink(0x103b3e) :
			Other ? Well : Special ? FMath::Lerp(Well,Tint,.054f) : Ink(0x101b29);
		Plate(X,TopY,Width,Height,Fill,Edge,8);
		if (Selected) Rect(X+1,TopY+10,4,Height-20,Gold);
		const FString State=Built ? W.Original(Node) ? (Id ? TEXT("점령 전 건물") : TEXT("기존 건물")) : TEXT("완공") :
			Building ? TEXT("완공까지 ")+Num(W.BuildLeft)+TEXT("일") : Other ? TEXT("다른 학파") :
			CityWorkTime(P.Turns)+TEXT("  ·  ")+GoldAmount(P.Gold);
		const auto StatusColor=Built ? Ally : Building ? Gold : Other ? Muted : Gold;
		if (Node<=2)
		{
			const float CX=X+Width*.5f;
			BlueprintIcon(C.Family,Node,Path,CX,Y+(Node ? -3 : 27),Node ? 66 : 145);
			Label(CX,Y+(Node ? 15 : 53),P.Name,20,Paper,1);
			Label(CX,Y+(Node ? 45 : 86),State,16,StatusColor,1);
		}
		else
		{
			BlueprintIcon(C.Family,Node,Path,X+36,Y+29,60);
			const float Baseline=Y-(Special ? 15 : 0);
			const float End=X+Width-13;
			const bool Price=!Built && !Building && !Other;
			const FString Tag=Price ? Num(P.Gold) : Built ? (W.Original(Node) ? TEXT("기존") : TEXT("완공")) :
				Building ? Num(W.BuildLeft)+TEXT("일 남음") : TEXT("잠김");
			const float RightEdge=End-LabelWidth(Tag,17);
			const float NameWidth=RightEdge-(X+72)-(Price ? 33 : 10);
			const float Font=FMath::Min(19.f,19.f*NameWidth/FMath::Max(1.f,LabelWidth(P.Name,19)));
			Label(X+72,Baseline,P.Name,Font,Other ? Muted : Paper);
			if (Price) Icon(8,RightEdge-15,Baseline,20);
			Label(End,Baseline,Tag,17,StatusColor,2);
			if (Special)
			{
				const FString Unit=Lineage::Name(C.Family,Node/2+1,Branch);
				Label(X+72,Y+16,Unit,17,Other ? Muted : Tint);
			}
		}
		FString Body=State;
		if (Special)
		{
			const int Tier=Node/2+1;
			Body+=TEXT("\n")+Lineage::Skill(C.Family,Tier,Branch)+TEXT("   ·   ")+Lineage::Step(C.Family,Tier,Branch);
		}
		else Body+=TEXT("\n")+M.BuildingBenefit(Id,Node);
		RealmTooltip(X,TopY,Width,Height,(Special ? FMatch::SchoolName(Branch)+TEXT("   ·   ") : FString())+P.Name,Body,
			Selected ? TEXT("아래에서 상세 확인") : TEXT("클릭  건설 조건과 효과 확인"));
		RealmButton(X,TopY,Width,Height,{},RA::Node,Node,Branch);
	};
	Site(0,INDEX_NONE,67,365,176,218);
	Site(1,INDEX_NONE,286,287,192,128);
	Site(2,INDEX_NONE,286,443,192,128);
	for (int Tier=1;Tier<Lineage::FirstTier;++Tier)
	{
		const float X=Center[Tier-1];
		UnitCard(UnitArt(C.Family,Tier,ECompany::Regular),X-57,540,48,Rule);
		RealmCopy(X+21,540,128,Lineage::Name(C.Family,Tier,INDEX_NONE),17,Tier==C.Population ? Ally : Muted,1);
	}
	Rect(68,578,410,1,Rule);
	const bool Chosen=Lineage::Valid(C.School);
	if (W.Building>=0)
		Label(69,606,M.Project(Id,W.Building,FMath::Max(0,C.School)).Name+TEXT(" 건설 중   ·   ")+Num(W.BuildLeft)+TEXT("일 남음"),18,Gold);
	else Label(69,606,Chosen ? FMatch::SchoolName(C.School)+TEXT(" 학파 선택됨") : TEXT("3단계에서 학파 하나를 선택합니다"),18,Chosen ? Schools[C.School] : Gold);
	Label(69,640,TEXT("같은 단계의 공통 건물과 학파 건물을 모두 지으세요"),16,Muted);
	for (int Row=0;Row<=Lineage::Schools;++Row)
	{
		const int S=Row-1;
		const float Y=Row ? FirstY+Pitch*S : HeaderY;
		const bool Committed=Row && S==C.School;
		const bool Other=Row && Chosen && !Committed;
		const auto Tint=Row ? Schools[S] : Gold;
		const auto Wire=Other ? Rule : Committed ? Tint : Row ? FMath::Lerp(Well,Tint,.48f) : Stem;
		Line(Fork,Y,522,Y,Wire,2);
		Gem(Fork,Y,4,Wire);
		if (!Row)
		{
			Label(574,Y,TEXT("공통"),20,Gold,1);
		}
		else
		{
			if (Committed) Plate(515,Y-36,115,72,FMath::Lerp(Well,Tint,.1f),Tint,6);
			Icon(4+S,544,Y-13,29);
			Label(588,Y-13,FMatch::SchoolName(S),20,Other ? Muted : Tint,1);
			Label(574,Y+17,FString(FRealmFunds::Names[S])+TEXT("  ")+Num(M.Tokens[S]),16,!Other && !M.Tokens[S] ? Enemy : Muted,1);
			RealmTooltip(515,Y-37,115,74,FMatch::SchoolName(S)+TEXT(" 학파"),
				FString(FRealmFunds::Names[S])+TEXT(" 1개를 건물마다 사용합니다"),FString(FRealmFunds::Places[S])+TEXT("에서 생산"));
		}
		for (int T=Lineage::FirstTier;T<=Lineage::LastTier;++T)
		{
			const float X=Center[T-1]-139;
			Line(T==Lineage::FirstTier ? 630 : Center[T-2]+139,Y,X,Y,Wire,2);
			Gem(X-7,Y,4,Wire);
			Site((T-1)*2-(Row ? 0 : 1),S,X,Y,278,Row ? 80 : 66);
		}
	}
	Rect(68,675,1464,1,Border);
	RealmTechDetail();
}

void AEWFrontierHUD::RealmTechDetail()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const int Id=RealmUI.City, Selected=RealmUI.Node;
	const auto& C=M.Cities[Id];
	const auto& W=M.Works[Id];
	const bool Branch=FCityBlueprint::SchoolBuilding(Selected);
	const int Tier=(Selected+1)/2+1;
	// Opening an empty school site cannot implicitly commit a town to the first school.
	if (Branch && !Lineage::Valid(RealmUI.School))
	{
		Label(71,718,TEXT("학파 건물 선택"),24,Gold);
		Label(71,763,TEXT("위에서 건물을 선택하면 병종과 기술을 살펴볼 수 있습니다."),19,Paper);
		Label(71,815,TEXT("3단계 학파 건물을 착공하면 이 도시의 4·5단계도 같은 학파를 따릅니다."),17,Muted);
		for (int S=0;S<Lineage::Schools;++S)
		{
			const float X=903+S*174;
			UnitCard(UnitArt(C.Family,Tier,ECompany::Regular,S),X,739,85,Schools[S]);
			Label(X,806,FMatch::SchoolName(S),18,Schools[S],1);
			RealmCopy(X,836,167,Lineage::Skill(C.Family,Tier,S),17,Paper,1);
			RealmTooltip(X-80,691,160,162,Lineage::Name(C.Family,Tier,S),Lineage::Step(C.Family,Tier,S));
		}
		return;
	}
	const int Path=Branch ? RealmUI.School : FMath::Max(0,C.School);
	const auto P=M.Project(Id,Selected,Path);
	const FString Block=M.BuildBlock(Id,Selected,Path);
	const bool Built=W.Has(Selected) && P.Matches(C.School);
	const bool Building=Selected==W.Building && P.Matches(C.School);
	const bool Other=Branch && C.School>=0 && Path!=C.School;
	const auto Accent=Branch ? Schools[Path] : Gold;

	BlueprintIcon(C.Family,Selected,Path,126,814,117);
	RealmCopy(205,722,363,P.Name,24,Paper);
	Label(205,769,Num(Tier)+TEXT("단계   ·   ")+(Branch ? FMatch::SchoolName(Path) : FString(TEXT("공통 건물"))),18,Accent);
	if (Built) Label(205,816,W.Original(Selected) ? (Id ? TEXT("점령 전부터 있던 건물") : TEXT("도시의 기존 건물")) : TEXT("건설 완료"),18,Ally);
	else if (Building) Label(205,816,TEXT("완공까지 ")+Num(W.BuildLeft)+TEXT("일"),18,Gold);
	else
	{
		FString Cost=CityWorkTime(P.Turns)+TEXT("  ·  ")+GoldAmount(P.Gold);
		if (Branch) Cost+=TEXT("  ·  ")+FString(FRealmFunds::Names[Path])+TEXT(" 1개");
		Label(205,816,Cost,18,Gold);
	}
	Rect(529,701,1,139,Rule);
	if (Branch)
	{
		const auto Graduate=FRealm::Academies[Path];
		const auto& Info=FRealm::CompanyInfo(Graduate);
		const TCHAR* const Bonuses[]={TEXT("공격 +2"),TEXT("체력 +8"),TEXT("공격 간격 25% 감소"),TEXT("사거리 +40")};
		const auto Attack=Lineage::Skill(C.Family,Tier,Path);
		const auto Step=Lineage::Step(C.Family,Tier,Path);
		const auto* PathData=Lineage::Path(C.Family,Path);
		UnitCard(UnitArt(C.Family,Tier,ECompany::Regular,Path),589,765,104,Accent);
		RealmCopy(652,719,411,Lineage::Name(C.Family,Tier,Path)+TEXT("   ·   ")+Bonuses[Path],19,Paper);
		Label(652,761,Attack,18,Accent);
		RealmCopy(652,808,412,Step,17,Muted);
		RealmTooltip(543,698,521,150,Attack,PathData ? Lineage::Condition(PathData->When) : TEXT(""),Lineage::Effect(C.Family,Tier,Path));
		UnitCard(CompanyArt(Graduate),1116,751,73,Gold);
		Label(1116,817,Info.Name,16,Gold,1);
		RealmTooltip(1067,698,104,150,Info.Name,Info.Skill,TEXT("3단계 학파 건물에서 모집"));
	}
	else
	{
		const auto& Plan=M.Blueprint(Id);
		RealmCopy(562,728,578,M.BuildingBenefit(Id,Selected),20,Ally);
		FString Opens;
		for (const auto& Choice:Plan.Choices)
		{
			if (Choice.Prerequisite!=Selected) continue;
			if (!Opens.IsEmpty()) Opens+=TEXT("  /  ");
			Opens+=Choice.Name;
		}
		if (!Opens.IsEmpty()) RealmCopy(562,795,591,TEXT("고유 길드    ")+Opens,18,Gold);
		else if (Built) RealmCopy(562,795,591,Stories::BuildingMemory(C.Family,Selected),18,Muted);
		else if (Selected>0)
		{
			const int Pair=Selected%2 ? Selected+1 : Selected-1;
			const FString Partner=FCityBlueprint::SchoolBuilding(Pair) && C.School<0 ? FString(TEXT("네 학파 중 한 건물")) : M.Project(Id,Pair,Path).Name;
			RealmCopy(562,795,590,Num(Tier)+TEXT("단계 조건    ·    ")+Partner+TEXT(" 함께 완공"),18,Muted);
		}
	}

	const int Guest=M.Visitor(Id,RealmUI.ActiveHero);
	const bool Offer=Selected==8 && !Built && !Other && Guest>=0 && M.CanOffer(Guest,Id);
	const FString Caption=Other ? FMatch::SchoolName(C.School)+TEXT(" 학파 선택됨") :
		Building ? FString(TEXT("건설 중")) : Built ? FString(TEXT("건설 완료")) :
		!Block.IsEmpty() ? Block : Branch && C.School<0 ? FMatch::SchoolName(Path)+TEXT(" 학파로 건설") : TEXT("건설 시작 ")+GoldCost(P.Gold);
	if (Offer) RealmButton(1193,714,336,69,TEXT("성물 봉헌"),RA::Offer,0,0,0,true,true);
	else RealmButton(1193,714,336,69,Caption,RA::Build,Selected,Path,0,Block.IsEmpty(),true);
	FString Note;
	if (Other)
		Note=M.CanAdopt(Id,Path) ? TEXT("병종 계보에서 학파 전환 가능 · 1회") : TEXT("다른 학파의 건물은 살펴볼 수 있습니다");
	else if (Offer) Note=M.RelicName(Id);
	else if (!Built && W.Building>=0) Note=TEXT("완공까지 ")+Num(W.BuildLeft)+TEXT("일");
	else if (!Built && Block.IsEmpty())
		Note=Branch && C.School<0 ? TEXT("착공 시 이 도시의 학파가 정해집니다") :
			P.Turns==1 ? TEXT("즉시 완공") : TEXT("건설 중 모집 불가");
	else if (!Built && Branch && !M.Tokens[Path] && Tier<=C.Population+1)
		Note=FString(FRealmFunds::Places[Path])+TEXT("에서 ")+FRealmFunds::Names[Path]+TEXT(" 생산");
	if (!Note.IsEmpty()) RealmCopy(1361,817,341,Note,16,Muted,1);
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
