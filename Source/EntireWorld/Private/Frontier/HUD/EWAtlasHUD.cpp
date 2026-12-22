#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EW/Frontier/EWRealmStories.h"
#include "EWLineageArt.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"

using namespace EW::Frontier;
using ATAction=EW::Frontier::HUD::ERealmAction;

namespace
{
constexpr const TCHAR* Maps[]={
	TEXT("BeastsA.png"),
	TEXT("BeastsB.png"),
	TEXT("BeastsC.png"),
	TEXT("BeastsD.png"),
	TEXT("BeastsE.png"),
	TEXT("BeastsF.png"),
	TEXT("Citadels.png"),
	TEXT("Relics.png"),
	TEXT("Journeys.png"),
	TEXT("HavensA.png"),
	TEXT("HavensB.png"),
	TEXT("HavensC.png"),
	TEXT("HavensD.png"),
	TEXT("Grove.png")
};
// Pixel coordinates on the original sheets. The monsters have unequal silhouettes.
// Keep the actual spacing between wings, claws and neighbouring sprites.
constexpr HUD::FBodyTile BoundsById[]={
	// BeastsA
	{18,108,305,376},{326,58,688,387},{696,45,1041,412},{1053,72,1396,385},
	{1425,8,1767,417},{10,578,280,807},{294,559,608,841},{612,535,954,825},
	{964,505,1329,848},{1329,446,1767,870},
	// BeastsB
	{62,162,293,427},{368,84,662,439},{709,2,1014,442},{1044,0,1406,440},
	{1406,0,1768,440},{14,595,299,831},{344,551,645,837},{672,522,1001,849},
	{1018,483,1384,856},{1384,448,1773,864},
	// BeastsC
	{28,166,249,347},{303,146,574,348},{614,112,925,360},{973,111,1315,363},
	{1373,53,1751,375},{49,584,275,759},{312,550,606,754},{656,509,958,797},
	{1033,503,1336,796},{1387,455,1738,821},
	// BeastsD
	{54,251,246,364},{340,177,566,378},{636,175,904,381},{988,115,1295,380},
	{1388,81,1737,380},{54,587,261,771},{341,558,565,776},{645,521,893,779},
	{974,503,1293,776},{1389,457,1737,780},
	// BeastsE
	{47,235,249,368},{322,148,566,376},{620,118,925,378},{976,102,1307,377},
	{1361,63,1730,393},{57,641,240,767},{290,583,551,766},{602,571,884,768},
	{957,523,1280,774},{1367,500,1717,777},
	// BeastsF
	{5,214,284,364},{302,168,635,370},{655,121,977,370},{992,77,1363,377},
	{1368,7,1767,386},{28,632,267,780},{326,581,588,821},{646,523,934,827},
	{962,480,1332,848},{1344,452,1765,866},
	// Citadels
	{16,43,356,354},{379,14,712,356},{742,16,1065,355},{1090,17,1434,355},
	{8,370,367,712},{377,366,716,700},{726,371,1076,706},{1088,379,1445,701},
	{8,736,353,1071},{364,738,718,1072},{733,738,1072,1071},{1087,727,1446,1072},
	// Relics
	{19,10,266,305},{341,11,590,301},{651,18,907,289},{955,11,1238,301},
	{12,338,302,607},{339,314,588,614},{635,321,928,615},{960,324,1229,605},
	{36,635,265,923},{320,656,614,912},{687,621,887,929},{971,627,1231,928},
	{19,939,291,1239},{301,961,632,1241},{651,937,876,1242},{954,953,1240,1237},
	// Journeys
	{9,26,310,300},{326,15,612,312},{635,25,937,299},{959,6,1245,307},
	{2,313,309,617},{310,333,623,613},{623,319,946,617},{946,317,1253,619},
	{13,627,304,929},{330,645,597,902},{630,646,932,903},{974,628,1244,939},
	{0,939,317,1233},{355,940,609,1239},{632,952,927,1233},{962,939,1232,1240},
};
constexpr int KeepCells=HUD::AtlasOriginal;
constexpr int SpeciesCells=KeepCells*FCity::Tiers;
constexpr int RelicCells=HUD::GroveStart-3;
constexpr int ForestPage=13,BranchPage=UE_ARRAY_COUNT(Maps);
static_assert(HUD::GroveStart+int(UE_ARRAY_COUNT(HUD::GroveTiles))/4==Atlas::End);
static_assert(Atlas::RelicBase+Atlas::End-3<=FRealm::JourneyBase);
static_assert(UE_ARRAY_COUNT(BoundsById)==SpeciesCells+KeepCells+RelicCells+2*FRealm::JourneyCount);
constexpr int KeepPage=6,RelicPage=7,VisitPage=8,FirstView=9;
int SheetOf(int Family) { return FirstView+(Family-Atlas::First)/4; }

struct FChronicle { const TCHAR* Upper; const TCHAR* Lower; const TCHAR* Counter; };
constexpr FChronicle Chronicle[]={
	{TEXT("산길의 끝을 접으면 어제 떠난 적군이"),TEXT("오늘 아침 성문 앞으로 쏟아진다."),TEXT("앞뒤 부대를 대각선으로 벌린다.")},
	{TEXT("여기서 가장 비싼 이야기는 결말이 두 개다."),TEXT("하나를 끊으면 다른 하나가 피를 흘린다."),TEXT("미끼와 본대를 멀리 떼어 놓는다.")},
	{TEXT("아침에 집을 나선 주인이 길을 잃으면"),TEXT("해 질 무렵 집이 직접 찾아온다."),TEXT("교대할 집을 먼저 쓰러뜨린다.")},
	{TEXT("물에 빠진 손을 보고 밧줄을 던지지 마라."),TEXT("그 손의 주인은 강바닥에 발을 딛고 있다."),TEXT("가장 큰 부대를 맨 뒤에 놓는다.")},
	{TEXT("두 번째 배가 들어오면 항구가 문을 닫는다."),TEXT("부둣가의 말뚝은 전부 한 짐승의 이빨이다."),TEXT("속도가 다른 부대를 엇갈려 보낸다.")},
	{TEXT("섬 아래로 떨어진 닻이 하늘에서 내려왔다."),TEXT("어부들은 그날부터 별에 그물을 친다."),TEXT("전장 위아래 끝을 함께 지킨다.")},
	{TEXT("처음에는 밥풀 한 톨과 바늘 한 개였다."),TEXT("성문이 사라지자 왕은 나무 빗장을 걸었다."),TEXT("근접 연타를 피하고 멀리서 쏜다.")},
	{TEXT("해마다 왕관에서 떨어진 가시를 세어"),TEXT("어느 방향에서 군대가 올지 점친다."),TEXT("방패 뒤의 사수를 옆으로 옮긴다.")},
	{TEXT("언젠가 용의 목을 전부 베어 버린 날,"),TEXT("이 골짜기에 처음으로 산맥이 생겼다."),TEXT("여러 부대를 한꺼번에 붙이지 않는다.")},
	{TEXT("가장 무서운 악몽일수록 비싸게 팔린다."),TEXT("잠에서 깬 맥의 입가에 별가루가 묻었다."),TEXT("약한 선제타로 꿈을 소진시킨다.")},
	{TEXT("해가 질 때마다 저울 한쪽에 심장이 뜬다."),TEXT("추가 기울면 강에서 발소리가 들린다."),TEXT("부상자 곁에 치유와 호위를 붙인다.")},
	{TEXT("나무 구멍 속 불빛이 한꺼번에 눈을 감았다."),TEXT("길 하나가 조용히 사라졌다."),TEXT("첫 불길을 피해 다른 길로 진입한다.")},
	{TEXT("발자국을 따라 숲으로 들어갔다가"),TEXT("십 년 전 제 집 현관으로 나왔다."),TEXT("먼 거리에서 쏘거나 먼저 끌어당긴다.")},
	{TEXT("새가 자리를 뜨자 둥지가 꽃을 피웠다."),TEXT("어제 그곳에 쓰러진 이가 일어났다."),TEXT("씨앗이 떨어진 곳에서 벗어나 싸운다.")},
	{TEXT("한 입은 이름, 한 입은 열쇠를 삼켰다."),TEXT("세 번째 입은 문 자체를 물고 있었다."),TEXT("작은 세 부대로 입을 먼저 소진시킨다.")}
};
static_assert(UE_ARRAY_COUNT(Chronicle)==Atlas::Count);

FString FeatureName(int Family)
{
	FCity C;
	C.Family=Family;
	FString First,Rest;
	const FString Feature=C.RealmProfile(1).Specialty();
	return Feature.Split(TEXT("  ·  "),&First,&Rest) ? First : Feature;
}
}

UTexture2D* AEWFrontierHUD::AtlasPage(int Id)
{
	if (AtlasPages.IsEmpty()) AtlasPages.SetNum(BranchPage+UE_ARRAY_COUNT(HUD::BranchSheets));
	if (!ensure(AtlasPages.IsValidIndex(Id))) return nullptr;
	if (!AtlasPages[Id])
		AtlasPages[Id]=FImageUtils::ImportFileAsTexture2D(FPaths::ProjectDir()/TEXT("Resources/Realm/Atlas")/(Id<BranchPage ? Maps[Id] : HUD::BranchSheets[Id-BranchPage].File));
	return AtlasPages[Id].Get();
}

void AEWFrontierHUD::AtlasSprite(int Id,float X,float Y,float W,float H,bool Flip,float Flash,bool Grounded)
{
	using namespace EW::Frontier::HUD;
	int Page=INDEX_NONE,Index=INDEX_NONE;
	const FBodyTile* Tile=nullptr;
	if (Id>=BranchArtStart && LegendaryArt(Id))
	{
		const int Family=(Id-BranchArtStart)/BranchSize;
		const int Cell=(Id-BranchArtStart)%BranchSize;
		const int SheetId=SheetIndex(Family);
		if (SheetId<0)
		{
			const int BaseId=UnitArt(Family,Lineage::FirstTier+Cell/Lineage::Schools);
			if (!ensure(BaseId<BranchArtStart)) return;
			if (Grounded) DrawSoldier(BaseId,X,Y,H,Flip,Flash);
			else DrawSoldier(BaseId,X,Y+H*.46f,FMath::Min(H*.92f,W*.86f),Flip,Flash);
			return;
		}
		Page=BranchPage+SheetId;
		Tile=&BranchSheets[SheetId].Cells[Cell];
	}
	else if (Id>=GroveNatives && LegendaryArt(Id))
	{
		Page=ForestPage;
		const int Cell=Id-GroveNatives;
		Tile=&GroveTiles[(Cell/2)*4+Cell%2];
	}
	else if (Id>=AtlasCastles+KeepCells && Id<AtlasCastles+Atlas::Count)
	{
		Page=ForestPage;
		Tile=&GroveTiles[(Id-AtlasCastles-KeepCells)*4+2];
	}
	else if (Id>=Atlas::RelicBase+RelicCells && Id<Atlas::RelicBase+Atlas::End-3)
	{
		Page=ForestPage;
		Tile=&GroveTiles[(Id-Atlas::RelicBase-RelicCells)*4+3];
	}
	else if (LegendaryArt(Id)) { Index=Id-AtlasUnits; Page=Index/(2*FCity::Tiers); }
	else if (Id>=AtlasCastles && Id<AtlasCastles+KeepCells) { Index=SpeciesCells+Id-AtlasCastles; Page=KeepPage; }
	else if (Id>=Atlas::RelicBase && Id<Atlas::RelicBase+RelicCells)
	{
		Index=SpeciesCells+KeepCells+Id-Atlas::RelicBase;
		Page=RelicPage;
	}
	else if (Id>=FRealm::JourneyBase && Id<FRealm::JourneyBase+2*FRealm::JourneyCount)
	{
		Index=SpeciesCells+KeepCells+RelicCells+Id-FRealm::JourneyBase;
		Page=VisitPage;
	}
	if (!Tile && !ensure(Index>=0 && Index<int(UE_ARRAY_COUNT(BoundsById)))) return;
	auto* Texture=AtlasPage(Page);
	if (!ensure(Texture)) return;
	const auto& B=Tile ? *Tile : BoundsById[Index];
	const float BW=B.Right-B.Left,BH=B.Bottom-B.Top;
	const float Fit=FMath::Min(W/BW,H/BH);
	const float Wide=BW*Fit,Tall=BH*Fit;
	const float L=Left+(X-Wide*.5f)*Scale,T=Top+(Y-Tall*(Grounded ? 1.f : .5f))*Scale;
	const float U=float(Flip ? B.Right : B.Left)/Texture->GetSizeX(),V=float(B.Top)/Texture->GetSizeY();
	const float DU=(Flip ? -BW : BW)/Texture->GetSizeX(),DV=BH/Texture->GetSizeY();
	DrawTexture(Texture,L,T,Wide*Scale,Tall*Scale,U,V,DU,DV);
	if (Flash>0) DrawTexture(Texture,L,T,Wide*Scale,Tall*Scale,U,V,DU,DV,FLinearColor(1,.55f,.2f,Flash*4.f),BLEND_Additive);
}

void AEWFrontierHUD::AtlasDiscovery(EDiscovery Kind,float X,float Y,float Size)
{
	if (Kind<EDiscovery::Ferry) PlaceArt(4+int(Kind),X,Y,Size);
	else AtlasSprite(FRealm::GiftIcon(Kind,false),X,Y,Size,Size);
}

UTexture2D* AEWFrontierHUD::TownPicture(const FCity& City)
{
	if (Atlas::HasArt(City.Family)) return AtlasPage(SheetOf(City.Family));
	if (!City.Family) return BranfordArt[City.Population-1].Get();
	return TownViews.IsValidIndex(City.Family-1) ? TownViews[City.Family-1].Get() : nullptr;
}

void AEWFrontierHUD::AtlasView(int Family,float X,float Y,float W,float H)
{
	using namespace EW::Frontier::HUD;
	if (!Atlas::HasArt(Family)) { CastleView(Family,X,Y,W,H); return; }
	auto* Painting=AtlasPage(SheetOf(Family));
	if (!Painting) return;
	const float Ratio=float(Painting->GetSizeX())/Painting->GetSizeY();
	const float U=FMath::Min(1.f,W/(H*Ratio)),V=FMath::Min(1.f,H*Ratio/W);
	const auto Start=HavenUV(Family,{.5-.5*U,.5-.5*V});
	DrawTexture(Painting,Left+X*Scale,Top+Y*Scale,W*Scale,H*Scale,Start.X,Start.Y,U*.496f,V*.496f);
}

void AEWFrontierHUD::AtlasTown(int City,float Rail,float Header,float Height)
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const auto& C=M.Cities[City];
	const auto Province=M.Provinces.RegionOf(City);
	const auto& Domain=Atlas::Domain(Province);
	const int Count=M.Held(Province);
	const auto& Type=Atlas::Origin(C.Family);
	const float Width=Height*1.5f;
	if (Atlas::HasArt(C.Family)) AtlasView(C.Family,Rail,Header,Width,Height);
	else RealmArt(TownPicture(C),Rail,Header,Width,Height);
	const float X=Rail+Width,Mid=(X+1600)*.5f,L=X+30;
	Rect(X,Header,1600-X,Height,Ink(0x0b1825));
	Rect(X,Header,2,Height,Border);
	Label(L,120,Domain.Name,27,Gold);
	Label(1564,120,Num(Count)+TEXT(" / 3  점령"),18,Count==3 ? Ally : Paper,2);
	Rect(L,151,1570-L,1,Rule);
	if (Atlas::HasArt(C.Family))
	{
		const auto& Tale=Chronicle[C.Family-Atlas::First];
		Label(L,184,Tale.Upper,18,Paper);
		Label(L,215,Tale.Lower,18,Paper);
	}
	else
	{
		Label(L,184,Type.Role,20,Paper);
		Label(L,215,FString(Type.Relic)+TEXT(" 봉헌 시 전설 유닛 해금"),18,Muted);
	}
	const int Branch=Lineage::Valid(C.School) ? C.School : Lineage::GuardianSchool(C.Family);
	const float Pitch=(1576-L)/FCity::Tiers;
	for (int I=0;I<FCity::Tiers;++I)
	{
		const float U=L+(I+.5f)*Pitch;
		const bool Current=C.Population==I+1;
		UnitCard(UnitArt(C.Family,I+1,ECompany::Regular,Branch),U,302,103,Current ? Gold : Rule);
		Label(U,375,Num(I+1)+TEXT("단계"),18,Current ? Gold : Muted,1);
		RealmButton(U-Pitch*.5f+3,247,Pitch-6,143,{},ATAction::InspectUnit,City,I+1);
		if (FBox2D({U-Pitch*.5f+3,247},{U+Pitch*.5f-3,390}).IsInsideOrOn(Mouse))
			RealmTooltip(U-Pitch*.5f+3,247,Pitch-6,143,Lineage::Name(C.Family,I+1,Branch),
				I<2 ? FString(C.RealmProfile(I+1).Specialty()) : FMatch::SchoolName(Branch)+TEXT("  ·  ")+Lineage::Skill(C.Family,I+1,Branch)+TEXT("\n")+Lineage::Step(C.Family,I+1,Branch),TEXT("클릭  네 학파와 승급 살펴보기"));
	}
	const FString Ability=C.RealmProfile(C.Population).Specialty();
	FString Name,What;
	Ability.Split(TEXT("  ·  "),&Name,&What);
	Label(L,418,Lineage::Name(C.Family,C.Population,C.School)+TEXT("   ·   ")+Name,21,Ally);
	RealmCopy(L,468,1566-L,What,19,Paper);
	if (Atlas::HasArt(C.Family))
		RealmTooltip(L,398,1568-L,115,TEXT("대응 방법"),Chronicle[C.Family-Atlas::First].Counter);
	Rect(L,523,1570-L,1,Rule);
	RealmBadge(M.RelicIcon(City),L+36,579,65);
	Label(L+87,563,Type.Relic,20,Gold);
	Label(L+87,596,M.Works[City].Offered ? TEXT("봉헌 완료") : FString(Type.Sanctuary)+TEXT("에서 발견"),18,Paper);
	RealmTooltip(L,635,1568-L,55,Domain.Gift,Domain.Benefit,TEXT("클릭  지역과 통일"));
	RealmButton(L,635,1568-L,55,FString(Domain.Gift)+(Count==3 ? TEXT("  ·  발동 중") : TEXT("  ·  지역 보기")),ATAction::Ledger);
}

void AEWFrontierHUD::AtlasLedger()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const auto Area=RealmUI.LedgerArea;
	const auto& Region=Atlas::Domain(Area);
	const int Held=M.Held(Area);
	Sheet(90,85,1420,770,Gold);
	Label(145,143,TEXT("지역과 통일"),33,Gold);
	Label(448,145,Num(M.Owned())+TEXT(" / ")+Num(M.Cities.Num())+TEXT("성 점령    ·    지역의 세 성을 모두 지키면 전투 혜택을 받습니다"),18,Paper);
	RealmButton(1404,117,59,46,TEXT("×"),ATAction::Back);
	Rect(139,184,1322,1,Rule);
	Rect(614,211,1,541,Rule);
	const float Pitch=536.f/ProvinceCount;
	for (int I=1;I<=ProvinceCount;++I)
	{
		const auto Id=EProvince(I);
		const auto& Zone=Atlas::Domain(Id);
		const int Owned=M.Held(Id);
		const bool Selected=Area==Id;
		const float Y=211+(I-1)*Pitch;
		const auto Edge=Selected ? Gold : Owned==KeepsPerProvince ? Ally : Rule;
		Plate(140,Y,445,Pitch-8,Selected ? Ink(0x223544) : Well,Edge,6);
		Label(166,Y+Pitch*.31f,Zone.Name,22,Selected ? Gold : Paper);
		Label(166,Y+Pitch*.67f,Zone.Gift,16,Owned==KeepsPerProvince ? Ally : Muted);
		for (int K=0;K<KeepsPerProvince;++K)
		{
			const int City=M.Provinces.Slot(Id,K);
			const auto& C=M.Cities[City];
			Gem(459+K*36,Y+Pitch*.45f,9,C.Friendly ? Ally : M.Territory.Known(C.At) ? Enemy : Rule);
		}
		RealmButton(140,Y,445,Pitch-8,{},ATAction::Province,I);
	}
	Label(652,238,Region.Name,30,Paper);
	Label(1440,238,Num(Held)+TEXT(" / 3   ")+(Held==3 ? TEXT("통일") : TEXT("점령")),20,Held==3 ? Ally : Gold,2);
	for (int I=0;I<KeepsPerProvince;++I)
	{
		const int Slot=M.Provinces.Slot(Area,I);
		const auto& C=M.Cities[Slot];
		const bool Known=C.Friendly || M.Territory.Known(C.At);
		const auto Tint=C.Friendly ? Ally : Known ? Enemy : Muted;
		const float Y=334+I*121;
		const bool Hover=FBox2D({650,Y-53},{1282,Y+53}).IsInside(Mouse);
		Plate(650,Y-53,800,106,Hover ? Ink(0x1a3445) : Well,Hover ? Gold : Rule,6);
		if (Atlas::HasArt(C.Family)) AtlasSprite(AtlasCastles+C.Family-Atlas::First,711,Y,102,100);
		else CastleView(C.Family,660,Y-40,105,80);
		Label(782,Y-18,C.Name,22,Paper);
		Label(782,Y+20,FeatureName(C.Family),17,Gold);
		const int Branch=Lineage::Valid(C.School) ? C.School : Lineage::GuardianSchool(C.Family);
		UnitCard(UnitArt(C.Family,5,ECompany::Regular,Branch),1008,Y,86,Tint);
		RealmCopy(1065,Y-17,208,Lineage::Name(C.Family,5,Branch),17,Paper);
		Label(1065,Y+20,FMatch::SchoolName(Branch)+TEXT("  ·  ")+(C.School<0 ? TEXT("전설 예시") : TEXT("전설")),16,Tint);
		RealmButton(650,Y-53,622,106,{},ATAction::InspectUnit,Slot,5);
		if (Known) RealmButton(1285,Y-22,142,44,TEXT("위치 보기"),ATAction::Locate,Slot);
		else Label(1356,Y,TEXT("탐색 필요"),16,Muted,1);
	}
	Label(658,677,Region.Gift,23,Held==3 ? Ally : Gold);
	Label(658,707,Region.Benefit,18,Paper);
	Label(658,738,Stories::Region(Area,Held),18,Gold);
	Rect(139,761,1322,1,Rule);
	const int Site=M.ProvinceWonder(Area);
	if (Site!=INDEX_NONE)
	{
		const auto& S=M.Sites[Site];
		const bool Known=M.Territory.Known(S.At);
		WonderPortrait(S.Wonder,S.Stone,187,805,76);
		Label(247,804,S.Name,21,S.Taken ? Ally : Gold);
		Label(503,804,Known ? M.WonderGoal(S) : FString(TEXT("이 지역에서 성 한 곳을 점령하면 위치가 드러납니다")),17,Known ? Paper : Muted);
		if (Known) RealmButton(1243,781,206,46,TEXT("원정지 보기"),ATAction::LocateWonder,Site);
	}
	else Label(800,801,TEXT("성 이름을 누르면 네 학파와 14종의 계보를 볼 수 있습니다    ·    모든 성을 점령한 뒤 최후의 공세를 막으세요"),17,Muted,1);
}

void AEWFrontierHUD::AtlasEffects(const FBattlefront& Battle)
{
	using namespace EW::Frontier::HUD;
	const auto& Fx=Battle.Monsters;
	auto ScreenAt=[](FVector2D Point){return FRealmField::Project(Point);};
	auto Circle=[&](FVector2D Center,float Radius,FLinearColor Tint)
	{
		auto Previous=ScreenAt(Center+FVector2D(Radius,0));
		for (int J=1;J<=36;++J)
		{
			const double A=UE_DOUBLE_PI*J/18;
			const auto P=ScreenAt(Center+FVector2D(FMath::Cos(A),FMath::Sin(A))*Radius);
			if (FMath::Abs(Center.Y+FMath::Sin(A)*Radius)<FBattlefront::HalfDepth)
				Line(Previous.X,Previous.Y,P.X,P.Y,Tint,2);
			Previous=P;
		}
	};
	for (const auto& Ring:Fx.Flames)
	{
		Circle(Ring.Center,Ring.Radius,Ring.Allied ? Gold : Enemy);
		for (int J=0;J<20;++J)
		{
			const double A=J*3.8832;
			const double R=Ring.Radius*.9*FMath::Sqrt((J+1.)/20.);
			const auto Center=Ring.Center+FVector2D(FMath::Cos(A)*R,FMath::Sin(A)*R);
			if (FMath::Abs(Center.Y)>FBattlefront::HalfDepth) continue;
			const auto P=ScreenAt(Center);
			const float T=FMath::Fmod(Battle.FightSeconds*1.7f+J*.61f,1.f);
			Disc(P.X,P.Y,14,Ink(0xff5819,.22f));
			Gem(P.X,P.Y-28*T,9-6*T,Ink(0xffb533,1-T));
		}
	}
	for (const auto& Thread:Fx.Threads)
	{
		const int A=Battle.UnitAtSlot(Thread.Allied,Thread.A),B=Battle.UnitAtSlot(Thread.Allied,Thread.B);
		if (A<0 || B<0) continue;
		const auto Start=ScreenAt(Battle.Units[A].At())-FVector2D(0,55);
		const auto End=ScreenAt(Battle.Units[B].At())-FVector2D(0,55);
		Line(Start.X,Start.Y,End.X,End.Y,Ink(0x3e1429),5);
		Line(Start.X,Start.Y,End.X,End.Y,Gold,2);
		const auto P=Start+(End-Start)*FMath::Fmod(double(Battle.FightSeconds)*1.4,1.);
		Gem(P.X,P.Y,6,Paper);
	}
	const bool Placing=Battle.Stage==ERoundStage::Draft;
	for (const auto& U:Battle.Units)
	{
		const auto P=ScreenAt(U.At());
		if (U.PaperGuard) Circle(U.At(),53,Paper);
		if (U.Stats.Skill==ECitySkill::Maw && !U.UsedTrait)
			Circle(U.At(),U.Stats.Empowered ? 235 : 185,Ink(U.Friendly() ? 0x60ecd0 : 0xff9062,Placing ? .65f : .3f));
		if (U.Stats.Skill==ECitySkill::Hook && (Placing || Battle.FightSeconds<FBattlefront::HookTime))
		{
			const int Opponent=Battle.HookTarget(U);
			if (Opponent<0) continue;
			const auto& Other=Battle.Units[Opponent];
			const auto Q=ScreenAt(Other.At());
			const int Direction=FBattlefront::HookDirection(U,Other);
			const bool Win=Direction>0;
			const auto To=Win ? P : Q;
			const auto From=Win ? Q : P;
			const bool Stays=Direction==0;
			const auto Color=Stays ? Gold : Win==U.Friendly() ? Ally : Enemy;
			for (int J=1;J<=13;++J)
			{
				const double T=Stays ? J/14. : FMath::Fmod(J/13.+Battle.FightSeconds*.43,1.);
				const auto Marker=From+(To-From)*T;
				Gem(Marker.X,Marker.Y-18,Stays ? (J==7 ? 7 : 2.5f) : 4,Color);
			}
			if (Placing && !Stays)
			{
				const auto Axis=(To-From).GetSafeNormal();
				const auto Tip=(From+To)*.5+Axis*8-FVector2D(0,18);
				for (int Sign:{-1,1})
				{
					const auto Tail=Tip-Axis*15+FVector2D(-Axis.Y,Axis.X)*(7*Sign);
					Line(Tail.X,Tail.Y,Tip.X,Tip.Y,Color,3);
				}
			}
		}
	}
	int N=0;
	for (int I=Fx.Signals.Num()-1;I>=0 && N<3;--I)
	{
		const auto& S=Fx.Signals[I];
		const auto A=ScreenAt(S.From),B=ScreenAt(S.To);
		const auto Tint=S.Allied ? Ally : Enemy;
		if ((A-B).SizeSquared()>1 && S.Time>.54f) Line(A.X,A.Y-33,B.X,B.Y-33,Tint,3);
		const float X=FMath::Clamp(float(B.X),150.f,1450.f),Y=FMath::Clamp(float(B.Y)-135.f-N*30,138.f,653.f);
		const float Width=FMath::Max(166.f,LabelWidth(S.Text,18)+24);
		const float SignalX=FMath::Clamp(X,Width/2+8,1592-Width/2);
		Plate(SignalX-Width/2,Y-14,Width,28,Base,Tint,4);
		Label(SignalX,Y,S.Text,18,Tint,1);
		++N;
	}
}
