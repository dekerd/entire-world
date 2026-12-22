#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWRealmCityLore.h"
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
	constexpr float X=60, Pitch=94, GuestSpace=76;
	const float Start=401-(N-1)*Pitch*.5f-(Guest>=0 ? GuestSpace*.5f : 0);
	Rect(0,77,120,649,Base);
	Rect(118,77,2,649,Border);
	const RA Actions[]={RA::Tech,RA::Recruit,RA::Tavern,RA::Exchange,RA::Magic,RA::Offer};
	const TCHAR* const Titles[]={TEXT("도시 발전"),TEXT("병력 모집"),TEXT("영웅 모집"),TEXT("병력 교환"),TEXT("마법 학습"),TEXT("성물 봉헌")};
	if (Guest>=0)
	{
		const float GuestY=Start+(CityActions-.5f)*Pitch+GuestSpace*.5f;
		Portrait(Guest,X,GuestY,31,Ally);
		for (int D:{-1,1}) Line(X+D*36,GuestY,X+D*51,GuestY,Ally,1);
		const int Other=1-Guest;
		if (M.HasHero(Other) && M.Visitor(RealmUI.City,Other)==Other)
		{
			Portrait(Other,X+23,GuestY+19,16,Border);
			RealmButton(X-42,GuestY-37,84,74,{},RA::PickVisitor,Other);
		}
	}
	for (int I=0;I<N;++I)
	{
		const float Y=Start+Pitch*I+(I>=CityActions ? GuestSpace : 0);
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
			UnitCard(UnitArt(M.Cities[Id].Family,M.Cities[Id].Population),X-4,Y,56,Border);
			Disc(X+20,Y+16,15,Dark);
			Disc(X+20,Y+16,12,Ally);
			Rect(X+13,Y+14,14,4,Dark);
			Rect(X+18,Y+9,4,14,Dark);
		}
		else Icon(Actions[I]==RA::Magic ? 4 : 0,X,Y,53);
		if (Hover)
		{
			Plate(129,Y-19,136,38,Base,Edge,6);
			Label(197,Y,Titles[I],17,Paper,1);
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
	Sheet(256,189,1088,TwoRows ? 672 : Offers.Num()>1 ? 615 : 522,Gold);
	if (Offers.Num()>1)
	{
		Rect(308,686,984,1,Rule);
		for (int I=0;I<Offers.Num();++I)
		{
			const int Columns=TwoRows ? (Offers.Num()+1)/2 : Offers.Num();
			const float Pitch=Columns>5 ? 168.f : 195.f;
			const float X=800+Pitch*((I%Columns)-(Columns-1)*.5f), LeftX=X-Pitch*.5f+4;
			const float TopY=TwoRows ? 698.f+(I/Columns)*77.f : 703.f;
			const float Height=TwoRows ? 68 : 80;
			const float MidY=TopY+Height*.5f;
			const auto U=Offers[I];
			const bool Chosen=U==Kind;
			const auto Tint=Chosen ? Ally : Border;
			Plate(LeftX,TopY,Pitch-8,Height,Chosen ? Teal : Well,Tint,5);
			UnitCard(UnitArt(C.Family,C.Population,U),LeftX+33,MidY,Height-10,Tint);
			Label(X+28,MidY-12,M.UnitName(Id,C.Population,U),15,Paper,1);
			const bool Empty=M.WeeklyStock(Id,U)==0;
			Label(X+28,MidY+13,Empty ? FString(TEXT("다음 주")) : GoldAmount(M.UnitCost(U)),15,Empty ? Muted : Gold,1);
			RealmButton(LeftX,TopY,Pitch-8,Height,{},RA::RecruitUnit,int(U));
		}
	}
	Label(314,243,TEXT("병력 모집"),28,Gold);
	RealmButton(1246,219,54,47,TEXT("×"),RA::Back);
	Icon(10,792,243,31);
	Label(819,243,TEXT("현재 인구 ")+Num(W.Residents)+TEXT("명"),20,Paper);
	if (Slot>=0) Label(1176,243,Num(Slot+1)+TEXT("번 칸"),19,Ally,2);
	Rect(308,294,984,1,Rule);
	Rect(651,325,1,339,Rule);
	UnitCard(UnitArt(C.Family,C.Population,Kind),476,428,195,Gold);
	Label(476,562,M.UnitName(Id,C.Population,Kind),28,Paper,1);
	Label(476,601,Num(C.Population)+TEXT("단계"),18,Gold,1);
	const auto Stats=M.UnitStats(Id,C.Population,C.Friendly,Kind);
	Label(990,318,Kind==ECompany::Regular ? Stats.Specialty() : M.CompanyInfo(Kind).Skill,17,Ally,1);
	if (FRealm::IsAcademy(Kind))
	{
		Icon(4+C.School,858,370,29);
		Label(883,370,M.CompanyInfo(Kind).Camp,17,Gold);
	}
	if (Stock>=0)
	{
		Label(902,370,(M.IsBeast(Kind) ? TEXT("영지 잔여 ") : TEXT("주간 잔여 "))+Num(Stock)+Counter,16,Muted,1);
	}
	Label(476,643,FString::Printf(TEXT("공격 %d     체력 %d     사거리 %d"),Stats.Attack,Stats.Health,Stats.Range),18,Paper,1);

	Label(710,369,M.IsBeast(Kind) ? TEXT("모집 수량") : TEXT("모집 인원"),24,Paper);
	Label(1150,367,Num(Q)+TEXT(" / ")+Num(Limit)+Counter,Limit<1000 ? 36 : 32,Limit ? Ally : Muted,1);
	if (Limit>1)
	{
		constexpr int BarY=FRealmPanel::RecruitBarY;
		const float Ratio=float(Q-1)/(Limit-1);
		Meter(BarX,BarY-4,BarWidth,8,Ratio,Ally);
		Disc(BarX+BarWidth*Ratio,BarY,13,Gold);
		RealmButton(BarX-16,BarY-26,BarWidth+32,52,{},RA::Slider);
	}
	if (Limit)
	{
		const int Y=Limit>1 ? 519 : 482;
		Label(710,Y,TEXT("모집 비용"),21,Muted);
		Icon(10,880,Y,34);
		Label(907,Y,TEXT("인구 ")+Num(Q)+TEXT("명"),21,Paper);
		Icon(8,1110,Y,34);
		Label(1137,Y,GoldAmount(Cost),21,Gold);
	}
	else
	{
		const FString Why=Slot<0 ? TEXT("빈칸 없음") : W.Building>=0 ? TEXT("건설 중  ")+Num(W.BuildLeft)+TEXT("턴") :
			Stock==0 ? TEXT("다음 주에 모집 가능") :
			W.Residents<=FCityWorks::CivilianFloor ? TEXT("주민 ")+Num(FCityWorks::CivilianFloor)+TEXT("명 유지") : TEXT("골드 부족");
		Label(990,482,Why,21,Enemy,1);
	}
	RealmButton(705,587,567,73,Q ? Num(Q)+Counter+TEXT(" 모집") : TEXT("모집 불가"),RA::Order,0,0,0,Q>0,true);
}

void AEWFrontierHUD::RealmTech()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const int Id=RealmUI.City, Selected=RealmUI.Node, Path=RealmUI.School;
	const auto& C=M.Cities[Id];
	const auto& W=M.Works[Id];
	Sheet(68,101,1464,720,Gold);
	Label(116,144,C.Name+TEXT("   ·   도시 발전"),27,Gold);
	const int Guild=W.GuildNode();
	const auto& Plan=M.Blueprint(Id);
	const auto When=[](int Turns)
	{
		return Turns==1 ? FString(TEXT("즉시")) : Turns==2 ? FString(TEXT("다음 날")) : Num(Turns-1)+TEXT("일 뒤");
	};
	const FString HomeState=C.School>=0 && C.School!=Path ? TEXT("다른 학파 미리보기") :
		W.Building>=0 ? M.Project(Id,W.Building,FMath::Max(0,C.School)).Name+TEXT(" 건설 중") :
		W.Available()>0 ? TEXT("가용 주민 ")+Num(W.Available())+TEXT("명") : TEXT("가용 주민 없음");
	Label(556,144,HomeState,18,C.School>=0 && C.School!=Path ? Gold : Muted);
	const FString Trade=Guild>=0 ? M.Project(Id,Guild,0).Name : TEXT("고유 길드");
	RealmButton(872,119,246,48,Trade,RA::Guilds,0,0,0,true,Guild<0 && C.Population>=2);
	const int BuiltDistrict=W.District();
	const FString Feature=BuiltDistrict>=0 ? M.DistrictInfo(BuiltDistrict).Name : TEXT("특화 건물");
	RealmButton(1139,119,240,48,Feature,RA::Districts,0,0,0,true,BuiltDistrict<0 && C.Population>=2);
	if (BuiltDistrict>=0) PlaceArt(8+BuiltDistrict-int(EDistrict::Granary),1180,143,47);
	Icon(10,134,205,33);
	Label(163,205,TEXT("인구"),17,Muted);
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
			Plate(X-104,Y-38,208,76,Highlight ? Ink(0x533c26) : Built ? Teal : Well,Highlight ? Gold : Built ? Ally : Border,9);
			BlueprintIcon(C.Family,Node,Path,X-70,Y+31,61);
			const float NameSize=P.Name.Len()>=10 ? 13.f : P.Name.Len()>=8 ? 15.f : 18.f;
			Label(X+29,Y-11,P.Name,NameSize,Paper,1);
			const FString State=Built ? (W.Original(Node) ? (Id ? TEXT("점령 전 건물") : TEXT("기존 건물")) : FCityWorks::BuiltText) :
				Building ? TEXT("완공까지 ")+Num(W.BuildLeft)+TEXT("일") : When(P.Turns)+TEXT("  ")+GoldCost(P.Gold);
			Label(X+29,Y+16,State,14,Built ? Ally : Gold,1);
			RealmButton(X-104,Y-38,208,76,{},RA::Node,Node);
		}
		const auto Unit=Lineage::Name(C.Family,T+1,Path);
		Label(X,572,Unit,Unit.Len()>11 ? 16 : 19,C.Population==T+1 ? Ally : Muted,1);
		if (T>=2)
		{
			const FString Skill=Lineage::Skill(C.Family,T+1,Path);
			Label(X,598,TEXT("◆  ")+Skill,15,Path==C.School ? Gold : Muted,1);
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
		Label(133,766,Bonuses[Path],17,Ally);
		Rect(374,706,1,84,Rule);
		const auto* Branch=Lineage::Path(C.Family,Path);
		const FString How=Branch ? Attack+TEXT("   ·   ")+Lineage::Condition(Branch->When) : Attack;
		Label(402,726,How,How.Len()>27 ? 15 : 18,Gold);
		Label(402,766,Step,Step.Len()>27 ? 14 : 16,Paper);
		UnitCard(CompanyArt(Graduate),937,760,65,Gold);
		Label(982,749,Info.Name,16,Gold);
		Label(982,777,TEXT("학파 병종"),15,Muted);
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
			Label(133,771,FString(TEXT("고유 길드    ")) + Opens,17,Gold);
		else if (Built) Label(133,771,Stories::BuildingMemory(C.Family,Selected),15,Muted);
		else if (Selected>0 && Selected+1<FCityBlueprint::Core)
			Label(133,771,Num(Selected/2+2)+TEXT("단계 준비   ·   ")+Plan.Buildings[Selected+1]+TEXT(" 함께 완공"),16,Muted);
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
		Label(X,537,Info.Condition,16,Other ? Muted : Paper,1);
		const FString State=Chosen ? W.Has(Node) ? FString(FCityWorks::BuiltText) :
			TEXT("건설 중  ")+Num(W.BuildLeft)+TEXT("턴") : Num(P.Turns)+TEXT("턴 ")+GoldCost(P.Gold);
		Label(X,584,State,17,Other ? Muted : Gold,1);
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
	Sheet(335,222,930,440,Gold);
	RealmButton(1171,246,54,47,TEXT("×"),RA::Back);
	const auto Page=RealmUI.Page;
	const auto Title=Page==RP::Tavern ? TEXT("주점") : TEXT("마법 학습");
	Label(385,275,Title,27,Gold);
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
		RealmButton(695,537,485,68,Ready ? TEXT("영웅 모집 ")+GoldCost(FRealm::HireGold) : GoldAmount(FRealm::HireGold)+TEXT(" 필요"),
			RA::Hire,Candidate,Id,0,Ready,true);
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
		const auto Caption=M.SpellName(Spell)+(Known ? TEXT("   ·   습득") : J && C.Population<4 ? TEXT("   ·   4단계") : TEXT(""));
		RealmButton(390,468+J*70,314,56,Caption,RA::Spell,Spell,0,0,true,Picked==Spell);
	}
	Rect(750,359,1,248,Rule);
	RealmBadge(M.SpellIcon(Picked),836,407,67);
	Label(900,407,M.SpellName(Picked),25,Paper);
	Label(979,482,M.SpellEffect(Picked),18,Muted,1);
	const bool Known=H.Spells & (1<<Picked);
	const bool Allowed=M.CanStudy(Id,V,Picked);
	RealmButton(801,533,362,56,Known ? TEXT("습득함") : Allowed ? TEXT("배우기 ")+GoldCost(FCityWorks::SpellGold) : TEXT("도시 4단계 필요"),RA::Learn,0,0,0,Allowed && M.Wealth>=FCityWorks::SpellGold,true);
}
