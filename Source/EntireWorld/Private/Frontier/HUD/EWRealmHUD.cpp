#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWRealmLayout.h"
#include "EW/Frontier/EWRealmStories.h"
#include "EWHUDViews.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"

using namespace EW::Frontier;
using RA=EW::Frontier::HUD::ERealmAction;
using RP=EW::Frontier::HUD::ERealmPage;

namespace
{
constexpr auto& Funds=FRealmFunds::Names;
FString SecondsLeft(float T) { return HUD::Num(FMath::CeilToInt(T))+TEXT("초"); }
const TCHAR* GroundName(ERealmGround Ground)
{
	switch (Ground)
	{
	case ERealmGround::Forest: return TEXT("풀숲");
	case ERealmGround::Ridge: return TEXT("바위 능선");
	case ERealmGround::River: return TEXT("여울");
	case ERealmGround::Snow: return TEXT("눈밭");
	case ERealmGround::Sand: return TEXT("모래밭");
	case ERealmGround::Marsh: return TEXT("늪지");
	case ERealmGround::Ash: return TEXT("화산재");
	case ERealmGround::DeepWater: return TEXT("깊은 물");
	case ERealmGround::Cliff: return TEXT("절벽");
	case ERealmGround::Lava: return TEXT("용암");
	case ERealmGround::Thorns: return TEXT("가시덤불");
	case ERealmGround::Road: return TEXT("도로");
	case ERealmGround::Bridge: return TEXT("다리");
	default: return TEXT("평지");
	}
}
FString Soldiers(int N) { return HUD::Num(N)+TEXT("명"); }
}

void AEWFrontierHUD::RealmArt(UTexture2D* Art,float X,float Y,float W,float H)
{
	if (Art) DrawTexture(Art,Left+X*Scale,Top+Y*Scale,W*Scale,H*Scale,0,0,1,1);
}

void AEWFrontierHUD::RealmTile(UTexture2D* Atlas,int Tile,float X,float Y,float Size,int Columns,int Rows)
{
	if (!Atlas || Tile<0 || Tile>=Columns*Rows) return;
	DrawTexture(Atlas,Left+(X-Size*.5f)*Scale,Top+(Y-Size*.5f)*Scale,Size*Scale,Size*Scale,
		float(Tile%Columns)/Columns,float(Tile/Columns)/Rows,1.f/Columns,1.f/Rows);
}

void AEWFrontierHUD::PlaceArt(int Tile,float X,float Y,float Size)
{
	if (!PlacesArt || Tile<0 || Tile>=12) return;
	constexpr float U0[]={0,368,725,1087}, U1[]={363,720,1080,1448};
	constexpr float V0[]={0,349,692}, V1[]={348,689,1054};
	const int Col=Tile%4, Row=Tile/4;
	DrawTexture(PlacesArt,Left+(X-Size*.5f)*Scale,Top+(Y-Size*.5f)*Scale,Size*Scale,Size*Scale,
		U0[Col]/1448,V0[Row]/1086,(U1[Col]-U0[Col])/1448,(V1[Row]-V0[Row])/1086);
}

void AEWFrontierHUD::RealmButton(float X,float Y,float W,float H,FString Text,RA Action,int A,int B,int C,bool Active,bool Primary)
{
	using namespace EW::Frontier::HUD;
	const FBox2D Bounds({X,Y},{X+W,Y+H});
	if (Active) RealmUI.Targets.Add({Bounds,Action,A,B,C});
	if (Text.IsEmpty()) return;
	const bool Over=Active && Bounds.IsInsideOrOn(Mouse);
	const auto Fill=!Active ? Well : Primary ? (Over ? Paper : Gold) : Over ? Teal : Ink(0x1b3041);
	Plate(X,Y,W,H,Fill,Over ? Paper : Active ? Border : Rule,4);
	const float Size=H>=44 ? 20 : 18;
	RealmCopy(X+W/2,Y+H/2,W-10,Text,Size,!Active ? Muted : Primary ? Dark : Paper,1);
}

void AEWFrontierHUD::RealmObjectHit(float X,float Y,float W,float H,FRealmObject Object,int Id)
{
	// The map can extend behind both bars. Only the visible part accepts clicks.
	const float TopY=FMath::Max(77.f,Y), BottomY=FMath::Min(691.99f,Y+H);
	if (TopY<BottomY && X+W>0 && X<1600)
		RealmUI.Targets.Add({FBox2D({X,TopY},{X+W,BottomY}),RA::Object,Id,0,0,Object});
}

void AEWFrontierHUD::RealmHeader()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const auto Page=RealmUI.Page;
	const bool InTown=RealmUI.InCity();
	const bool Stock=Page==RP::Map || Page==RP::City;
	Rect(0,0,1600,77,Ink(0x0c1c27,.99f));
	Rect(0,75,1600,2,Border);
	if (Stock) RealmButton(12,6,556,64,{},RA::Stock);
	Icon(8,43,37,41);
	Label(72,37,Num(M.Wealth),28,Gold);
	Label(226,37,TEXT("+")+Num(M.Income()),20,Ally,2);
	RealmTooltip(12,6,222,64,TEXT("골드"),TEXT("매 턴 ")+GoldAmount(M.Income())+TEXT(" 수입"),Stock ? TEXT("클릭  자원 내역") : TEXT(""));
	Rect(242,18,1,39,Rule);
	for (int I=0;I<4;++I)
	{
		const float X=RealmTokenX(I);
		Icon(4+I,X,37,34);
		Label(X+21,37,Num(M.Tokens[I]),21,Paper);
		if (Mouse.Y<71 && Mouse.X>=X-22 && Mouse.X<X+58)
			RealmTooltip(X-22,6,80,64,Funds[I],FMatch::SchoolName(I)+TEXT(" 학파 건설에 사용"),Stock ? TEXT("클릭  자원 내역") : TEXT(""));
	}
	if (Page==RP::Map)
	{
		const bool Tonight=M.WaveTonight(), CanEnd=M.CanEndTurn();
		const FString Source=M.RaidCount() ? M.Cities[M.RaidCity].Name+(M.Column.Count ? TEXT(" 출병") : TEXT(" 집결")) :
			M.Owned()==M.Cities.Num() ? TEXT("최후의 공세") : TEXT("출병 차단");
		Rect(574,18,1,39,Rule);
		Label(654,37,Num(M.Round)+TEXT("일차"),23,Gold,1);
		const bool Hover=FBox2D({737,11},{1200,64}).IsInsideOrOn(Mouse);
		Plate(737,11,463,53,Hover ? Teal : Well,Tonight ? Enemy : Border,6);
		Icon(5,767,37,33);
		Label(796,37,Tonight ? TEXT("오늘 밤 웨이브") : TEXT("웨이브까지 ")+Num(M.TurnsToWave())+TEXT("턴"),20,Tonight ? Enemy : Paper);
		Rect(980,22,1,30,Rule);
		Label(1087,37,Source+TEXT("  ›"),19,Gold,1);
		RealmButton(737,11,463,53,{},RA::Forecast);
		RealmTooltip(737,11,463,53,TEXT("웨이브 예보"),TEXT("적의 출발지와 방어할 도시를 확인합니다."),TEXT("클릭  방어 계획"));
		RealmButton(1217,11,195,53,!CanEnd ? TEXT("이동 중") : Tonight ? TEXT("방어 준비") : TEXT("턴 종료"),
			Tonight ? RA::Plan : RA::EndDay,0,0,0,CanEnd,true);
		if (!CanEnd) RealmTooltip(1217,11,195,53,TEXT("턴 종료 대기"),M.Expedition ? TEXT("지원군이 도착한 뒤 턴을 마칠 수 있습니다.") : TEXT("영웅의 이동이 끝나면 턴을 마칠 수 있습니다."));
		else if (Tonight) RealmTooltip(1217,11,195,53,TEXT("오늘 밤 방어전"),RealmUI.Hero>=0 ?
			M.Leaders[RealmUI.Hero].Name+TEXT("을 방어 지휘관으로 선택하고 준비 화면을 엽니다.") : TEXT("방어 지휘관과 참전할 병력을 확인합니다."));
		else RealmTooltip(1217,11,195,53,TEXT("다음 날로"),TEXT("골드를 받고 영웅의 이동력을 회복합니다."));
	}
	else if (InTown)
	{
		const auto& City=M.Cities[RealmUI.City];
		Label(800,37,City.Name,29,Paper,1);
		Label(930,38,Num(City.Population)+TEXT("단계"),19,Gold,1);
	}
	// The corner always names the destination. A smaller close button inside a panel only goes up one level.
	const bool Destination=Page!=RP::Map && Page!=RP::Encounter && Page!=RP::Plan;
	RealmButton(Destination ? 1270 : 1424,14,138,47,TEXT("메뉴"),RA::Settings);
	if (Destination)
	{
		const bool Visiting=Page==RP::Exchange && !InTown;
		RealmButton(1420,14,146,47,Visiting ? TEXT("도시 열기") : TEXT("세계 지도   ×"),Visiting ? RA::OpenCity : RA::Map);
	}
}

void AEWFrontierHUD::DrawRealm()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	if (!FieldArt)
	{
		const auto Path=FPaths::ProjectDir()/TEXT("Resources/Realm");
		FieldArt=FImageUtils::ImportFileAsTexture2D(Path/TEXT("field.png"));
		BelfryArt=FImageUtils::ImportFileAsTexture2D(Path/TEXT("Belfry.png"));
		TerrainArt=FImageUtils::ImportFileAsTexture2D(Path/TEXT("Passages.png"));
		CragArt=FImageUtils::ImportFileAsTexture2D(Path/TEXT("Crags.png"));
		BrushArt=FImageUtils::ImportFileAsTexture2D(Path/TEXT("Groundcover.png"));
		WonderArt=FImageUtils::ImportFileAsTexture2D(Path/TEXT("Wonders.png"));
		LanternArt=FImageUtils::ImportFileAsTexture2D(Path/TEXT("Lanterns.png"));
		BellChamberArt=FImageUtils::ImportFileAsTexture2D(Path/TEXT("BellChamber.png"));
		NestArt=FImageUtils::ImportFileAsTexture2D(Path/TEXT("BlackEgg.png"));
		LandmarksArt=FImageUtils::ImportFileAsTexture2D(Path/TEXT("Landmarks.png"));
		GreenwayArt=FImageUtils::ImportFileAsTexture2D(Path/TEXT("Greenway.png"));
		MooncourtArt=FImageUtils::ImportFileAsTexture2D(Path/TEXT("Mooncourt.png"));
		StonehallArt=FImageUtils::ImportFileAsTexture2D(Path/TEXT("Stonehall.png"));
		FellowshipArt=FImageUtils::ImportFileAsTexture2D(Path/TEXT("Fellowship.png"));
		SchoolsArt=FImageUtils::ImportFileAsTexture2D(Path/TEXT("Schools.png"));
		WildsArt=FImageUtils::ImportFileAsTexture2D(Path/TEXT("Wilds.png"));
		SanctuariesArt=FImageUtils::ImportFileAsTexture2D(Path/TEXT("Sanctuaries.png"));
		CompaniesArt=FImageUtils::ImportFileAsTexture2D(Path/TEXT("Companies.png"));
		PlacesArt=FImageUtils::ImportFileAsTexture2D(Path/TEXT("Places.png"));
		TreasuresArt=FImageUtils::ImportFileAsTexture2D(Path/TEXT("Treasures.png"));
		EstatesArt=FImageUtils::ImportFileAsTexture2D(Path/TEXT("Estates.png"));
		HeroFaces=FImageUtils::ImportFileAsTexture2D(Path/TEXT("Heroes/Champions.png"));
		ArmoryArt=FImageUtils::ImportFileAsTexture2D(Path/TEXT("Heroes/Armory.png"));
		HeadwearArt=FImageUtils::ImportFileAsTexture2D(Path/TEXT("Heroes/Headwear.png"));
		TalentsArt=FImageUtils::ImportFileAsTexture2D(Path/TEXT("Heroes/Talents.png"));
	}
#if !UE_BUILD_SHIPPING
	const bool CheckInterface=FParse::Param(FCommandLine::Get(),TEXT("EWInterfaceChecks"));
	static FVector2D CheckPointer(-1,-1);
	if (CheckInterface) Mouse=CheckPointer;
#endif
	if (bPanning || bMiniDrag) RealmUI.Hover={};
	else RealmUI.Hover.Move(Mouse,RealmUI.Page==RP::Map ? FVector2D(Board->Meridian,Board->CenterY) :
		FVector2D::ZeroVector,FPlatformTime::Seconds());
	RealmLayer();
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
		if (RealmUI.MeetHero>=0)
		{
			const int I=RealmUI.VisitHero,J=RealmUI.MeetHero;
			if (RealmUI.Page!=RP::Map || RealmUI.Hero!=I || !M.MeetingPlanned(I,J))
				RealmUI.VisitHero=RealmUI.MeetHero=INDEX_NONE;
			else if (M.Together(I,J))
			{
				RealmUI.VisitHero=RealmUI.MeetHero=INDEX_NONE;
				RealmUI.Split={};
				RealmUI.Visitor=J;
				RealmUI.Page=RP::Meeting;
			}
		}
		if (RealmUI.VisitCity>=0)
		{
			const int I=RealmUI.VisitHero,J=RealmUI.VisitCity;
			if (!Managing || RealmUI.Page!=RP::Map || RealmUI.Hero!=I || !M.Cities[J].Friendly || !M.AtCity(J,M.Leaders[I].Goal()))
				RealmUI.VisitCity=RealmUI.VisitHero=-1;
			else if (M.Visitor(J,I)==I) RealmUI.OpenExchange(I,J);
		}
		if (!Managing || !RealmUI.EditingArmy()) RealmUI.Split={};
		const bool InTown=Managing && RealmUI.InCity();
		const int Family=InTown ? M.Cities[RealmUI.City].Family : INDEX_NONE;
		// Repeat the existing six town tracks by city archetype on the new continents.
		SetTownMusic(Atlas::HasArt(Family) ? 1+(Family-Atlas::First)%(FCity::Families-1) : Family);
		if (!Managing) RealmBattle();
		else
		{
			if (RealmUI.Page==RP::Map)
			{
				RealmMap();
				RealmOutskirtsAlert();
			}
			else if (InTown) RealmCity();
			else
			{
				DrawFog(M.Territory);
				Rect(0,0,1600,900,Ink(0x050e18,.78f));
				if (RealmUI.Page==RP::Ledger) AtlasLedger();
				else if (RealmUI.Page==RP::HeroList) RealmHeroList();
				else if (RealmUI.Page==RP::Plan) RealmPlan();
				else if (RealmUI.Page==RP::Assault) RealmAssault();
				else if (RealmUI.Page==RP::Character) RealmCharacter();
				else if (RealmUI.Page==RP::Journal) RealmJournal();
				else if (RealmUI.Page==RP::Armory) RealmArmory();
				else if (RealmUI.Page==RP::GearIndex) RealmGearIndex();
				else if (RealmUI.Page==RP::HeroBook) RealmHeroBook();
				else if (RealmUI.Page==RP::HeroGifts) RealmGiftCards();
				else if (RealmUI.Page==RP::Encounter) RealmEncounter();
				else if (RealmUI.Page==RP::InspectUnit) RealmUnitInfo();
				else if (RealmUI.Page==RP::Exchange || RealmUI.Page==RP::Meeting) RealmExchange();
				else RealmDialog();
			}
			RealmHeader();
			if (RealmUI.Page==RP::Map)
			{
				if (M.RewardTime>0) RealmLoot();
				const int Claimant=M.NextClaimant(RealmUI.ActiveHero);
				if (Claimant!=INDEX_NONE)
				{
					const auto& H=M.Leaders[Claimant];
					const auto& Gifts=H.Growth.Pending;
					const FString PrizeName=Gifts[0].Cause==EHeroSource::Level ? TEXT("레벨업") : TEXT("전리품");
					RealmButton(27,622,367,53,H.Name+TEXT("   ·   ")+PrizeName+TEXT(" 보상 선택    ")+Num(Gifts.Num()),RA::HeroGifts,Claimant,0,0,true,true);
				}
			}
		}
		if (RealmUI.Split.Amount>0) RealmSplitDialog();
		else if (RealmUI.Split.Dragging())
		{
			const auto& Stack=RealmUI.Split.Source;
			UnitCard(UnitArt(M.Cities[Stack.City].Family,Stack.Tier,Stack.Company,Stack.School),Mouse.X+12,Mouse.Y-28,83,Gold);
		}
		if (M.NoticeTime>0 && !RealmUI.Split.Amount && RealmUI.Page!=RP::Stock)
		{
			const bool HeroPage=RealmUI.Page==RP::Armory || RealmUI.Page==RP::HeroBook || RealmUI.Page==RP::GearIndex ||
				RealmUI.Page==RP::HeroGifts || RealmUI.Page==RP::Character;
			if (Managing && HeroPage)
			{
				Plate(522,841,556,45,Base,Border,8);
				RealmCopy(800,863,520,M.Notice,18,Gold,1);
			}
			else if (Managing && RealmUI.Page==RP::Plan)
			{
				Plate(522,80,556,45,Base,Border,8);
				RealmCopy(800,102,520,M.Notice,18,Gold,1);
			}
			else if (Managing && RealmUI.InCity())
				RealmCopy(1118,38,274,M.Notice,18,Gold,1);
			else if ((Managing && RealmUI.Page==RP::Map) || M.Phase==ERoundStage::Fight)
			{
				const float Width=FMath::Clamp(LabelWidth(M.Notice,19)+54,256.f,680.f);
				const float Height=20+25*RealmLines(M.Notice,19,Width-36).Num();
				float X=800-Width*.5f;
				// Reserve a clear part of the top row. The pointer never positions a message.
				if (Managing)
				{
					for (const float Candidate : {X,26.f,1574.f-Width})
					{
						const FBox2D Area({Candidate-5,98},{Candidate+Width+5,108+Height});
						if (!RealmUI.Targets.ContainsByPredicate([&](const FRealmHit& Hit){ return Area.Intersect(Hit.Bounds); }))
						{
							X=Candidate;
							break;
						}
					}
				}
				Plate(X,103,Width,Height,Base,Border,8);
				RealmCopy(X+Width*.5f,103+Height/2,Width-36,M.Notice,19,Gold,1);
			}
		}
		if (bRealmSettings || RealmConfirm!=RA::Cancel) RealmSystem();
	}
	if (M.Transition.Active())
	{
		RealmLayer();
		CancelMapPress();
		bMiniDrag=false;
		DrawRealmTransition();
	}
	else RealmCueStage=0;
	const bool Dragging=RealmUI.DeploySlot>=0 || RealmUI.Split.Dragging() || bPanning || bMiniDrag;
	if (RealmUI.Hover.Ready && !Dragging && !M.Transition.Active() && !RealmUI.Sliding && !RealmUI.Split.Adjusting)
		RealmDrawTooltip();
	const auto Pointer=[&]()
	{
		if (bPanning || bMiniDrag || RealmUI.DeploySlot>=0) return EPointer::Pan;
		const int Index=RealmUI.HitIndex(Mouse);
		if (Index<0)
		{
			if (RealmUI.Split.Dragging()) return EPointer::Pan;
			if (Managing && !M.Title && !bRealmFinish && !bRealmSettings && RealmConfirm==RA::Cancel &&
				RealmUI.Page==RP::Map && MiniBounds.IsInsideOrOn(Mouse)) return EPointer::Move;
			return EPointer::Default;
		}
		const auto& Hit=RealmUI.Targets[Index];
		if (Hit.Action==RA::Object)
		{
			if (Hit.Object==FRealmObject::Actor(Hit.A))
				return M.HasHero(RealmUI.Hero) && Hit.A!=RealmUI.Hero && !M.CanMeet(RealmUI.Hero,Hit.A) ? EPointer::Blocked : EPointer::Hero;
			if (Hit.Object==FRealmObject::Town(Hit.A))
				return !M.Cities[Hit.A].Friendly && RealmUI.Hero>=0 ? EPointer::Attack : EPointer::City;
			const auto& Site=M.Sites[Hit.A];
			return Site.Guards && RealmUI.Hero>=0 && M.Available(Hit.A) ? EPointer::Attack : EPointer::Explore;
		}
		if (Hit.VisitorCard() && RealmUI.Split.Active())
			return RealmUI.Split.VisitorSlot(M,Hit.Object)>=0 ? EPointer::Drop : EPointer::Blocked;
		if (Hit.Action==RA::ArmySlot || Hit.Action==RA::GarrisonCard)
		{
			const auto& D=RealmUI.Split;
			if (D.Active() && D.Pair.From==Hit.Object && D.From==Hit.A) return D.Picked ? EPointer::Button : EPointer::Pan;
			if (D.Active()) return M.PreviewMove({D.Pair.From,Hit.Object},D.From,Hit.A).Limit ? EPointer::Drop : EPointer::Blocked;
			if ((*M.Roster(Hit.Object))[Hit.A].Count) return EPointer::Grab;
			return RealmUI.Page==RP::City && M.RecruitSlot(RealmUI.City,Hit.A)>=0 ? EPointer::Button : EPointer::Default;
		}
		if (Hit.Action==RA::FirstTarget) return RealmUI.OpeningSlot>=0 ? EPointer::Attack : EPointer::Default;
		if (Hit.Action==RA::Position || Hit.Action==RA::Slider || Hit.Action==RA::SplitBar) return EPointer::Grab;
		return EPointer::Button;
	};
	DrawPointer(Pointer());
#if !UE_BUILD_SHIPPING
	if (CheckInterface)
	{
		RealmInterfaceChecks();
		CheckPointer=Mouse;
	}
	else if (FParse::Param(FCommandLine::Get(),TEXT("EWLineageChecks"))) LineageChecks();
	else if (FParse::Param(FCommandLine::Get(),TEXT("EWGrowthChecks"))) RealmGrowthChecks();
	else if (FParse::Param(FCommandLine::Get(),TEXT("EWHeroChecks"))) RealmHeroChecks();
	else if (FParse::Param(FCommandLine::Get(),TEXT("EWWonderChecks"))) WonderChecks();
	else if (FParse::Param(FCommandLine::Get(),TEXT("EWResourceChecks"))) RealmResourceChecks();
	else if (FParse::Param(FCommandLine::Get(),TEXT("EWAtlasChecks"))) AtlasChecks();
	else if (FParse::Param(FCommandLine::Get(),TEXT("EWRealmChecks"))) RealmChecks();
#endif
}

void AEWFrontierHUD::RealmRouteGuide()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const auto& H=M.Leaders[RealmUI.Hero];
	if (!RealmUI.Hover.Ready || PressPixel || H.Remaining || M.Transition.Active() || bRealmSettings || RealmConfirm!=RA::Cancel ||
		!FRealmPanel::OnMap(Mouse)) return;
	FVector Origin,Ray;
	if (!PlayerOwner->DeprojectScreenPositionToWorld(Left+Scale*Mouse.X,Top+Scale*Mouse.Y,Origin,Ray) || Ray.Z>=0) return;
	const auto Point=Origin-Ray*(Origin.Z/Ray.Z);
	if (!GuideMouse.Equals(Mouse,1.))
	{
		GuideMouse=Mouse;
		GuideChanged=FPlatformTime::Seconds();
		return;
	}
	if (FPlatformTime::Seconds()-GuideChanged<.14) return;
	int City=INDEX_NONE;
	auto Goal=FRealmGlobe::Canonical({Point.Y,-Point.X});
	bool Meeting=false;
	const int HitIndex=RealmUI.HitIndex(Mouse,true);
	if (HitIndex>=0)
	{
		const auto& Hit=RealmUI.Targets[HitIndex];
		if (Hit.Action!=RA::Object) return;
		if (Hit.Object==FRealmObject::Town(Hit.A)) { City=Hit.A; Goal=M.Approach(City,H.At); }
		else if (Hit.Object==FRealmObject::Site(Hit.A)) Goal=M.VisitPoint(RealmUI.Hero,Hit.A);
		else if (Hit.Object==FRealmObject::Actor(Hit.A) && M.HasHero(Hit.A))
		{
			if (!M.CanMeet(RealmUI.Hero,Hit.A))
			{
				Label(1112,730,M.Leaders[Hit.A].Name+TEXT("  ·  합류 대기"),18,Muted,1);
				return;
			}
			Goal=M.Leaders[Hit.A].At;
			Meeting=true;
		}
		else return;
	}
	if (!Meeting && H.At.Equals(Goal,.0001)) return;
	if (!M.Territory.Known(Goal))
	{
		Label(1112,730,TEXT("안개 속  ·  지형 미확인"),18,Muted,1);
		return;
	}
	const auto Ground=M.Terrain.Ground(Goal);
	const auto Path=M.RouteTo(RealmUI.Hero,Goal,City);
	if (!Path.Reachable)
	{
		Label(1112,730,FString(GroundName(Ground))+TEXT("   ·   통행 불가"),16,Enemy,1);
		return;
	}
	const double Effort=Path.Cost();
	const bool Today=Effort<=H.Reach()+.0001;
	// Keep pointer previews inside the fixed information strip. Only an issued order gets a map marker.
	FString Arrival=Today ? (Meeting ? TEXT("합류 가능") : TEXT("오늘 도착")) : H.Movement ? TEXT("일부 이동") : TEXT("이동력 소진");
	if (!Today)
	{
		const int Need=FMath::CeilToInt((Effort-H.Reach()-.0001)/FCommander::StepDistance);
		const auto Extra=M.FieldOrder(RealmUI.Hero,EFieldService::March,INDEX_NONE,Need);
		if (Extra.Ready()) Arrival=FString::Printf(TEXT("보급 +%d로 도착 (%d골드)"),Need,Extra.Gold);
	}
	Label(1112,730,FString(GroundName(Ground))+TEXT("  ×")+Tenths(FRealmTerrain::Resistance(Ground,H.Gift(EWonder::Lantern)))+
		(Path.Detour ? TEXT("   우회 이동력 ") : TEXT("     이동력 "))+Tenths(Effort/FCommander::StepDistance)+TEXT("     ")+Arrival,16,Today ? Ally : Gold,1);
}

void AEWFrontierHUD::RealmMap()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	// Ground cover stays below objectives and cannot intercept a click.
	auto Detail=[&](FVector2D At,bool Solid)
	{
		if (FMath::Abs(FRealmGlobe::Longitude(At.X-Board->Meridian))>7500. || !M.Territory.Known(At)) return;
		const auto P=Screen(At);
		if (P.X<-85 || P.X>1685 || P.Y<25 || P.Y>770) return;
		const auto Kind=M.Terrain.Ground(At);
		const uint32 Hash=HashCombineFast(GetTypeHash(int32(At.X)),GetTypeHash(int32(At.Y)));
		const float Variation=(Hash%21)*.01f;
		if (Solid)
		{
			if (FRealmTerrain::Passable(Kind)) return;
			const int Cell=Kind==ERealmGround::Cliff ? 0 : Kind==ERealmGround::Lava ? 1 : Kind==ERealmGround::Thorns ? 2 : 3;
			const bool Low=(Hash&0x100u)!=0;
			const float Side=(Cell==3 ? 70.f : Low ? 90.f : 103.f)*(.88f+Variation);
			RealmTile(Low ? CragArt.Get() : TerrainArt.Get(),Cell,P.X,P.Y-(Cell==3 ? 0 : Low ? 4 : 11),Side,2,2);
			return;
		}
		using G=ERealmGround;
		const int Cell=Kind==G::Forest ? 0 : Kind==G::Snow ? 1 : Kind==G::Marsh ? 2 :
			Kind==G::Sand ? 3 : Kind==G::Ash ? 4 : Kind==G::Ridge ? 5 : INDEX_NONE;
		if (Cell<0) return; // a new road may have opened here
		const float Side=(Cell==0 ? 65.f : Cell==1 ? 56.f : 47.f)*(.79f+Variation*1.8f);
		RealmTile(BrushArt,Cell,P.X,P.Y-6,Side,3,2);
	};
	for (auto At:M.Terrain.Undergrowth()) Detail(At,false);
	for (auto At:M.Terrain.Relief()) Detail(At,true);
	DrawFog(M.Territory);
	Fade(0,648,1600,252,Mist,Dark);
	if (M.HasHero(RealmUI.Hero))
	{
		const auto& H=M.Leaders[RealmUI.Hero];
		if (H.Remaining>0 && H.Site<0 && H.Assault<0 && H.Visiting<0)
		{
			const auto P=Screen(H.Goal());
			if (P.X>=14 && P.X<1586 && P.Y>=94 && P.Y<676)
			{
				Disc(P.X,P.Y,12,Dark);
				Gem(P.X,P.Y,8,Gold);
			}
		}
	}
	const FRealmVisitors Visitors(M);
	TArray<FBox2D,TInlineAllocator<24>> MapLabels;
	for (int I=0;I<M.Cities.Num();++I)
	{
		const auto& C=M.Cities[I];
		if (!C.Friendly && !M.Territory.Known(C.At)) continue;
		const auto P=Screen(C.At);
		if (P.X<-90 || P.X>1690 || P.Y<19 || P.Y>828) continue;
		const bool Chosen=RealmUI.FocusTown && RealmUI.City==I && RealmUI.Hero<0 && RealmUI.Site<0;
		const FBox2D Bounds({P.X-78,P.Y-136},{P.X+78,P.Y+58});
		RealmObjectHit(Bounds.Min.X,Bounds.Min.Y,156,194,FRealmObject::Town(I),I);
		const bool Hover=FRealmPanel::OnMap(Mouse) && Bounds.IsInsideOrOn(Mouse);
		if (Atlas::HasArt(C.Family))
			AtlasSprite(AtlasCastles+C.Family-Atlas::First,P.X,P.Y-25,Hover ? 163 : 150,Hover ? 150 : 135);
		if (Chosen || Hover) SelectionFrame(P+FVector2D(0,15),76,43,Hover);
		const auto Edge=Chosen || Hover ? Gold : C.Friendly ? Ally : Enemy;
		const float Y=P.Y-116;
		if (Y<95 || Y>674 || P.X<0 || P.X>1600) continue;
		const float LabelX=FMath::Clamp(float(P.X),75.f,1525.f);
		MapLabels.Emplace(FVector2D(LabelX-72,Y-19),FVector2D(LabelX+72,Y+19));
		Plate(LabelX-71,Y-18,142,36,C.Friendly ? Teal : Red,Edge,13);
		Gem(LabelX-57,Y,4,Edge);
		Gem(LabelX+57,Y,4,Edge);
		Label(LabelX,Y,C.Name,19,Paper,1);
		if (P.X<75 || P.X>1525) RealmObjectHit(LabelX-71,Y-18,142,36,FRealmObject::Town(I),I);
		if (C.Friendly && M.Works[I].Unseen)
		{
			const float BadgeX=LabelX>1465 ? LabelX-104 : LabelX+104;
			Plate(BadgeX-30,Y-18,60,36,Base,Gold,7);
			Label(BadgeX,Y,TEXT("완공"),18,Gold,1);
			RealmObjectHit(BadgeX-30,Y-18,60,36,FRealmObject::Town(I),I);
		}
	}
	auto SiteMark=[&](FVector2D Point,int Guards,FLinearColor Tint)
	{
		// Keep the badge inside the site's hit area. On very dense views the
		// selected site panel still shows the count if every corner is taken.
		for (const FVector2D Offset : {FVector2D(30,7),FVector2D(-30,7),FVector2D(30,-31),FVector2D(-30,-31)})
		{
			const FVector2D At=Point+Offset;
			if (At.X<18 || At.X>1582 || At.Y<95 || At.Y>674) continue;
			const FBox2D Area(At-FVector2D(17,17),At+FVector2D(17,17));
			if (MapLabels.ContainsByPredicate([&](const FBox2D& Other){ return Area.Intersect(Other); })) continue;
			MapLabels.Add(Area);
			Disc(At.X,At.Y,17,Dark);
			if (Guards) Label(At.X,At.Y,Num(Guards),18,Enemy,1);
			else Gem(At.X,At.Y,9,Tint);
			return;
		}
	};
	for (int I=0;I<M.Sites.Num();++I)
	{
		const auto& S=M.Sites[I];
		if (!M.Territory.Known(S.At)) continue;
		const auto P=Screen(S.At);
		if (P.X<0 || P.X>1600 || P.Y<103 || P.Y>665) continue;
		if (S.Estate()) { RealmEstateMarker(I,P); continue; }
		if (S.ExpeditionSite())
		{
			const bool Hovered=FVector2D::Distance(Mouse,P)<65 || RealmUI.Site==I;
			const auto Edge=S.Taken ? Ally : S.Reopens>M.Round ? Muted : Gold;
			const float Side=S.Wonder==EWonder::Observatory && S.Stone ? 93.f : Hovered ? 148.f : 135.f;
			WonderPortrait(S.Wonder,S.Stone,P.X,P.Y-21,Side);
			const FString State=S.Taken ? TEXT("완료") : S.Reopens>M.Round ? TEXT("봉쇄") :
				I==M.LanternGoal ? TEXT("목적지") : S.Guards ? Num(S.Guards)+TEXT("명") : S.Wonder==EWonder::Observatory && S.Stone ? TEXT("별빛") : TEXT("탐험");
			Plate(P.X-30,P.Y+24,60,25,Base,Edge,6);
			Label(P.X,P.Y+36,State,14,Edge,1);
			if (Hovered)
			{
				Plate(P.X-83,P.Y-116,166,31,Base,Gold,6);
				Label(P.X,P.Y-101,S.Name,17,Paper,1);
			}
			RealmObjectHit(P.X-60,P.Y-81,120,130,FRealmObject::Site(I),I);
			continue;
		}
		if (S.Camp() || S.OffersChoice() || S.Belfry())
		{
			const bool Hovered=FVector2D::Distance(Mouse,P)<58 || RealmUI.Site==I;
			const auto Edge=S.Taken ? Ally : S.OffersChoice() ? Gold : Enemy;
			if (S.Belfry()) RealmTile(BelfryArt,S.Taken ? 1 : 0,P.X,P.Y-29,Hovered ? 122 : 112,2,2);
			else if (S.Camp() && S.Company>=ECompany::Priest)
			{
				const int Cell=int(S.Company)-int(ECompany::Priest);
				const float Size=Hovered ? 90 : 81;
				if (SanctuariesArt) DrawTexture(SanctuariesArt,Left+(P.X-Size*.5f)*Scale,Top+(P.Y-16-Size*.5f)*Scale,
					Size*Scale,Size*Scale,(Cell%2)*.5f,Cell<2 ? 0.f : 600.f/1254,.5f,(Cell<2 ? 600.f : 654.f)/1254);
			}
			else if (S.Camp()) PlaceArt(int(S.Company)-1,P.X,P.Y-16,Hovered ? 99 : 91);
			else AtlasDiscovery(S.Discovery,P.X,P.Y-16,Hovered ? 99 : 91);
			SiteMark(P,S.Taken ? 0 : S.Guards,Edge);
			RealmObjectHit(P.X-56,P.Y-56,112,98,FRealmObject::Site(I),I);
			continue;
		}
		const int Family=S.Shrine() ? M.Cities[S.RelicCity].Family : INDEX_NONE;
		const int Tile=S.Shrine() ? 3+Family : I==FRealm::Den ? 2 : I;
		const bool Hovered=FVector2D::Distance(Mouse,P)<58 || RealmUI.Site==I;
		const auto Edge=S.Taken ? Ally : S.Guards || I==FRealm::Den ? Enemy : Gold;
		if (Family>=3) RealmBadge(M.RelicIcon(S.RelicCity),P.X,P.Y-15,Hovered ? 95 : 83);
		else RealmTile(LandmarksArt,Tile,P.X,P.Y-15,Hovered ? 102 : 94,3,2);
		SiteMark(P,S.Taken ? 0 : S.Guards,Edge);
		RealmObjectHit(P.X-58,P.Y-56,116,99,FRealmObject::Site(I),I);
	}
	Sheet(310,702,174,183,Rule);
	const int FirstHero=M.HasHero(RealmUI.ActiveHero) ? RealmHeroFirst(RealmUI.ActiveHero) : 0;
	if (M.HeroCount>2) RealmButton(314,705,166,37,TEXT("영웅 명단   ")+Num(M.HeroCount),RA::HeroList);
	else Label(397,723,TEXT("영웅"),19,Paper,1);
	RealmTooltip(314,705,166,37,TEXT("영웅 선택"),TEXT("Tab  다음 영웅     F  현재 영웅 찾기"),M.HeroCount>2 ? TEXT("클릭  전체 영웅 명단") : TEXT(""));
	for (int I=0;I<M.HeroCount;++I)
	{
		const auto& H=M.Leaders[I];
		const auto P=Screen(H.At);
		const auto Edge=RealmUI.Hero==I ? Ally : Gold;
		if (I>=FirstHero && I<FirstHero+2)
		{
			const auto Place=RealmHeroPortrait(I,M.HeroCount,FirstHero);
			const bool Active=RealmUI.Hero==I;
			if (Active) Disc(Place.X,Place.Y,36,Ally);
			CommanderPortrait(I,Place.X,Place.Y,Active ? 33 : 30,Edge);
			Meter(Place.X-32,817,64,4,H.Reach()/(H.MaxMovement()*FCommander::StepDistance),H.Movement ? Ally : Enemy);
			Label(Place.X,835,H.Name,18,Active ? Ally : Paper,1);
			RealmUI.Targets.Add({FBox2D({Place.X-40,743},{Place.X+40,846}),RA::Object,I,0,0,FRealmObject::Actor(I)});
		}
		if (Visitors.InGroup(I)) continue;
		if (P.Y>97 && P.Y<688 && P.X>=0 && P.X<1600)
		{
			int Group=0,Position=0;
			for (int J=0;J<M.HeroCount;++J)
				if (M.Leaders[J].At.Equals(H.At,.01)) { ++Group; Position+=int(J<I); }
			const int Columns=FMath::Min(4,Group-4*(Position/4));
			const float Half=24.f*Columns;
			const float X=FMath::Clamp(float(P.X),Half,1600.f-Half)+48*(Position%4-(Columns-1)*.5f);
			const bool Below=Group>1 && P.Y-62-46*((Group-1)/4)<102;
			const float Y=Below ? P.Y+38+46*(Position/4) : P.Y-62-46*(Position/4);
			if (RealmUI.Hero==I) SelectionFrame(P,29,15,false);
			CommanderPortrait(I,X,Y,20,Edge);
			if (Group>1) RealmObjectHit(X-23,Y-22,46,44,FRealmObject::Actor(I),I);
			else RealmObjectHit(P.X-33,P.Y-85,66,99,FRealmObject::Actor(I),I);
		}
	}
	for (int City=0;City<M.Cities.Num();++City)
	{
		if (!Visitors.Grouped(City)) continue;
		const auto P=Screen(M.Cities[City].At);
		if (P.X<0 || P.X>1600 || P.Y<84 || P.Y>676) continue;
		const float X=FMath::Clamp(float(P.X),81.f,1519.f), Y=P.Y>593 ? P.Y-168 : P.Y+73;
		const bool Picked=M.IsVisitor(City,RealmUI.Hero);
		RealmButton(X-77,Y-20,154,40,TEXT("방문 영웅   ")+Num(Visitors.AtTown(City))+TEXT("명"),RA::CityHeroes,City,0,0,true,Picked);
		if (Picked)
		{
			const float Face=X+(X>1460 ? -103 : 103);
			CommanderPortrait(RealmUI.Hero,Face,Y,20,Ally);
			RealmObjectHit(Face-22,Y-22,44,44,FRealmObject::Actor(RealmUI.Hero),RealmUI.Hero);
		}
	}
	if (M.Provinces.Size()>3)
	{
		const int Unified=FMath::CountBits64(uint64(M.UnionMask()));
		RealmButton(314,848,166,36,TEXT("지역 통일   ")+Num(Unified)+TEXT(" / ")+Num(ProvinceCount),RA::Ledger);
	}
	FHero First{},Second{};
	First.At=M.Leaders[0].At;
	Second.At=M.Leaders[1].At;
	FWorldMap Markers(M.Territory,First,Second);
	if (M.HeroCount<2) Markers.Deputy=nullptr;
	for (int I=0;I<M.Cities.Num();++I)
	{
		const auto& C=M.Cities[I];
		if (C.Friendly || M.Territory.Known(C.At))
			Markers.Towns.Add({I,C.At,C.Friendly,false,C.Health,C.MaxHealth(),{}});
	}
	const double Home=M.Cities[0].At.X;
	Minimap({Markers,FWaveForecast{},Home,EPhase::Playing});
	for (int I=2;I<M.HeroCount;++I)
	{
		if (Visitors.InGroup(I) && I!=RealmUI.ActiveHero) continue;
		const auto At=M.Leaders[I].At;
		const auto P=MiniCenter+FVector2D(FRealmGlobe::Longitude(At.X-Home),At.Y)*(MiniWidth/FRealmGlobe::Circumference);
		Disc(P.X,P.Y,5,Dark);
		Disc(P.X,P.Y,3.5f,I==RealmUI.ActiveHero ? Gold : Ally);
	}
	for (const auto& S : M.Sites)
	{
		if (!M.Territory.Known(S.At)) continue;
		const auto P=MiniCenter+FVector2D(FRealmGlobe::Longitude(S.At.X-Home),S.At.Y)*(MiniWidth/FRealmGlobe::Circumference);
		if (S.ExpeditionSite())
		{
			Gem(P.X,P.Y,7,Dark);
			Gem(P.X,P.Y,5,S.Taken ? Ally : Gold);
			continue;
		}
		const auto Tint=S.City>=0 ? (M.Cities[S.City].Friendly ? Ally : Enemy) : S.Guards ? Enemy : Gold;
		Disc(P.X,P.Y,3,S.Taken ? Ally : Tint);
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
		const FString Task=H.Site>=0 ? M.Sites[H.Site].Name : H.Delivering ? TEXT("성물 운반") :
			RealmUI.VisitHero==Id && M.HasHero(RealmUI.MeetHero) ? M.Leaders[RealmUI.MeetHero].Name+TEXT(" 합류") :
			H.Assault>=0 ? M.Cities[H.Assault].Name+TEXT(" 공성") : H.Remaining>0 ? TEXT("이동 중") : TEXT("대기 중");
		const int Post=M.SupplySite(Id);
		if (Post<0) Label(535,777,Task+(H.Remaining>0 ? TEXT("  ")+SecondsLeft(H.Remaining) : TEXT("")),17,Ally);
		else if (H.SuppliedDay==M.Round || M.Sites[Post].SuppliedDay==M.Round)
			Label(535,777,TEXT("오늘 보급 완료"),17,Muted);
		else RealmButton(530,757,176,38,TEXT("원정 보급   ›"),RA::Stock);
		Label(535,818,TEXT("이동력   ")+Tenths(H.Reach()/FCommander::StepDistance)+TEXT(" / ")+Num(H.MaxMovement()),17,H.Movement>0 ? Gold : Enemy);
		Meter(535,842,167,6,H.Reach()/(H.MaxMovement()*FCommander::StepDistance),Gold);
		Rect(729,719,1,150,Rule);
		if (!H.Remaining && M.Available(H.OnwardSite) && M.Territory.Known(M.Sites[H.OnwardSite].At))
		{
			const bool Ready=H.Movement>0 && M.Phase==ERoundStage::Manage && !M.Transition.Active();
			RealmButton(744,708,164,40,Ready ? TEXT("계속 이동") : TEXT("내일 계속"),RA::MarchToSite,H.OnwardSite,Id,0,Ready,Ready);
		}
		else Label(755,730,TEXT("직속 부대"),18,Paper);
		RealmRouteGuide();
		Label(1551,730,TEXT("지도력   ")+Num(H.Total())+TEXT(" / ")+Num(H.Capacity()),18,Ally,2);
		if (H.Total()) RealmRoster(FRealmObject::Actor(Id),745,751,807,112,false);
		else
		{
			int Town=INDEX_NONE;
			double Distance=TNumericLimits<double>::Max();
			for (int I=0;I<M.Cities.Num();++I)
			{
				if (!M.Cities[I].Friendly || !M.Guard(I)) continue;
				const auto D=FRealmGlobe::Distance(H.At,M.Cities[I].At);
				if (D<Distance) { Town=I; Distance=D; }
			}
			Rect(753,754,794,1,Rule);
			if (Town>=0 && !H.Remaining)
			{
				const auto& C=M.Cities[Town];
				const double Cost=M.TravelCost(H.At,M.Approach(Town,H.At));
				const bool Reachable=Cost<=H.Reach()+.0001;
				CastleView(C.Family,762,770,106,76);
				Label(885,792,C.Name+TEXT("   ·   주둔 ")+Soldiers(M.Guard(Town)),22,Paper);
				Label(885,828,Cost<.0001 ? TEXT("방문 중") : TEXT("방문에 필요한 이동력  ")+Tenths(Cost/FCommander::StepDistance),18,Reachable ? Ally : Gold);
				if (Reachable)
				{
					RealmButton(1242,778,290,61,Cost<.0001 ? TEXT("병력 교환") : TEXT("방문해서 병력 받기"),RA::VisitTown,Town,0,0,true,true);
					RealmTooltip(1242,778,290,61,C.Name+TEXT(" 방문"),TEXT("도착하면 주둔 부대를 영웅 쪽으로 끌어 옮길 수 있습니다."),TEXT("지도에서 아군 도시 우클릭"));
				}
				else Label(1516,809,TEXT("오늘은 도착 불가"),19,Gold,2);
			}
			else Label(1150,806,H.Remaining ? TEXT("이동 중") : TEXT("도시에서 부대를 모집하세요"),21,Muted,1);
		}
		return;
	}
	if (RealmUI.Site>=0)
	{
		const auto& S=M.Sites[RealmUI.Site];
		if (S.Estate()) { RealmSettlement(RealmUI.Site); return; }
		if (S.OffersChoice())
		{
			const auto& Info=M.DiscoveryInfo(S.Discovery);
			AtlasDiscovery(S.Discovery,597,787,136);
			Label(690,763,S.Name,26,Gold);
			if (S.Taken)
			{
				Label(690,812,S.Benefit,20,Ally);
				for (int Reader=0;Reader<M.HeroCount;++Reader)
				{
					const auto& Notes=M.Leaders[Reader].Journal;
					const int N=Notes.IndexOfByPredicate([this](const auto& Entry){ return Entry.Site==RealmUI.Site; });
					if (N>=0) RealmButton(1240,758,272,56,M.Leaders[Reader].Name+TEXT("의 여행 수첩"),RA::ReadNote,N,Reader);
				}
			}
			else
			{
				Label(690,812,Info.Immediate,19,Paper);
				RealmBadge(FRealm::GiftIcon(S.Discovery,true),1140,787,78);
				Label(1209,787,Info.Item,22,Paper);
			}
			return;
		}
		if (S.ExpeditionSite())
		{
			const auto& Info=M.WonderInfo(S.Wonder);
			WonderPortrait(S.Wonder,S.Stone,586,787,140);
			Label(682,747,S.Name,24,Gold);
			Label(682,790,M.WonderGoal(S),18,S.Taken ? Ally : Paper);
			if (!S.Taken && S.Wonder!=EWonder::Observatory)
				Label(682,831,Info.Prize,18,Gold);
			const int Hero=M.HasHero(RealmUI.ActiveHero) ? RealmUI.ActiveHero : 0;
			const int Day=M.VisitDay(Hero,RealmUI.Site);
			if (Day>=0)
			{
				const auto& Leader=M.Leaders[Hero];
				const bool Ready=Leader.Movement>0 || M.VisitPoint(Hero,RealmUI.Site).Equals(Leader.At,.001);
				Label(1410,743,Leader.Name+TEXT("  ·  ")+Num(Day)+TEXT("일차 도착"),16,Paper,1);
				RealmButton(1294,770,232,58,Ready ? TEXT("원정지로 이동") : TEXT("이동력 소진"),RA::MarchToSite,RealmUI.Site,Hero,0,Ready,Ready);
				return;
			}
			const auto Status=S.Taken ? FString(TEXT("탐험 완료")) : S.Reopens>M.Round ? FString(TEXT("봉쇄")) :
				S.Guards ? TEXT("수호대 ")+Soldiers(S.Guards) : FString(TEXT("탐험 가능"));
			Label(1410,786,Status,20,S.Taken ? Ally : S.Guards ? Enemy : Gold,1);
			return;
		}
		if (S.Belfry())
		{
			RealmTile(BelfryArt,S.Taken ? 1 : 0,586,787,134,2,2);
			Label(678,760,S.Name,26,Gold);
			const bool Closed=S.Reopens>M.Round;
			Label(678,814,S.Taken ? S.Benefit : Closed ? Num(S.Reopens-M.Round)+TEXT("턴 후 개방") :
				TEXT("1층 수비대  ")+Soldiers(S.Guards),21,S.Taken ? Ally : Closed ? Muted : Enemy);
			if (!S.Taken)
			{
				RealmTile(BelfryArt,2,1089,787,96,2,2);
				Label(1167,761,TEXT("3층   메아리 종"),22,Gold);
				Label(1167,811,TEXT("지휘 기술 추가 시전"),19,Paper);
			}
			return;
		}
		if (S.Shrine())
		{
			const auto& Town=M.Cities[S.RelicCity];
			RealmBadge(M.RelicIcon(S.RelicCity),583,789,104);
			Label(663,761,S.Name,24,Gold);
			Label(663,811,M.RelicName(S.RelicCity),20,Paper);
			if (Town.Friendly || M.Territory.Known(Town.At))
			{
				Label(1055,765,TEXT("봉헌 도시"),18,Muted,1);
				Label(1055,811,Town.Name,22,Paper,1);
			}
			Label(1364,789,S.Taken ? TEXT("획득 완료") : S.Guards ? TEXT("수호대   ")+Soldiers(S.Guards) : TEXT("탐험 가능"),
				23,S.Taken ? Ally : S.Guards ? Enemy : Gold,1);
			return;
		}
		if (S.Camp())
		{
			const auto& Info=M.CompanyInfo(S.Company);
			UnitCard(CompanyArt(S.Company),578,789,121,S.Taken ? Ally : Enemy);
			Label(657,749,S.Name,24,Gold);
			Label(657,791,Info.Name,22,Paper);
			Label(657,831,Info.Skill,18,Muted);
			Label(1360,767,S.Taken ? TEXT("이번 주 모집 가능") : TEXT("수비대"),18,Muted,1);
			Label(1360,812,Soldiers(S.Taken ? S.Recruits : S.Guards),29,S.Taken ? Ally : Enemy,1);
			return;
		}
		Label(548,748,S.Name,28,Gold);
		Label(548,805,RealmUI.Site==FRealm::Den ? TEXT("잿빛 늑대    ")+Num(M.Wolves)+TEXT("마리") : S.Benefit,20,Paper);
		Label(1170,782,S.Taken ? (RealmUI.Site==FRealm::Den ? TEXT("토벌 완료") : TEXT("확보 완료")) : TEXT("탐험 가능"),22,Ally);
		return;
	}
	const int Id=RealmUI.City;
	const auto& C=M.Cities[Id];
	CastleView(M.Cities[Id].Family,520,739,140,101);
	Label(676,749,(C.Friendly ? TEXT("아군 도시   ") : TEXT("적 도시   "))+Num(C.Population)+TEXT("단계"),18,C.Friendly ? Ally : Enemy);
	Label(676,787,C.Name,26,Paper);
	const auto& Tale=Stories::City(C.Family);
	Label(1189,859,M.Works[Id].Offered ? Tale.Offering : C.Friendly ? Tale.Ally : Tale.Warning,18,Gold,1);

	Label(676,831,(C.Friendly ? TEXT("성 병력   ") : TEXT("수비대   "))+Num(M.Guard(Id)),18,C.Friendly ? Gold : Enemy);
	RealmRoster(FRealmObject::Town(Id),836,729,C.Friendly ? 574 : 713,118,false,!C.Friendly);
	if (C.Friendly) RealmButton(1427,757,129,54,TEXT("도시 열기"),RA::OpenCity,0,0,0,true,true);
}

void AEWFrontierHUD::RealmPlan()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const auto& L=M.Defense;
	const auto& Hero=M.Leaders[M.Defender];
	const auto Invasion=M.PreviewInvasion();
	const auto& Enemies=Invasion.Units;
	Sheet(211,108,1178,738,Gold);
	Disc(277,163,19,Gold);
	Disc(285,156,17,Base);
	const bool Tonight=M.WaveTonight();
	const bool Early=!M.TargetKnown();
	const int Night=M.Week()*FRealm::DaysPerWeek;
	int OriginSlots[FRealmArmy::Size]{};
	const int Total=M.NightFormation(M.Defender,OriginSlots).Total();
	bool Resident=false;
	for (int Source:OriginSlots) if (Source==FDefense::ResidentRank) Resident=true;
	const int Reinforcements=Total-Hero.Total();
	Label(313,163,Num(Night)+TEXT("일차 밤"),20,Gold);
	Label(800,163,Tonight ? TEXT("적 군단의 공세가 시작되었습니다") : TEXT("이번 주 침공 예고"),30,Paper,1);
	Label(1233,149,TEXT("방어 목표"),18,Muted,1);
	Label(1233,178,Early ? Num(Night-3)+TEXT("일차 공개") : M.Cities[L.Gate].Name,22,Gold,1);
	Rect(258,207,1084,1,Rule);
	FString Forecast=M.Owned()==M.Cities.Num() ? TEXT("외부신 군단   ·   최후의 공세") : TEXT("출병 차단   ·   외부신 병사로 대체");
	if (M.RaidCount())
	{
		const auto& Origin=M.Cities[M.RaidCity];
		const FString Detail=Origin.Name+TEXT("의 ")+M.UnitName(M.RaidCity,Enemies.Last().Tier,ECompany::Regular,Enemies.Last().Stats.School);
		Forecast=M.Column.Count ? (Origin.Friendly ? Origin.Name+TEXT(" 점령 전에 떠난 ")+M.UnitName(M.Column.City,M.Column.Tier,M.Column.Company,M.Column.School)+TEXT(" 부대가 적으로 참전") :
			Detail+TEXT(" 출병 완료   ·   지금 점령해도 이번 침공에 참전")) :
			Detail+TEXT(" 집결   ·   ")+Num(Night-3)+TEXT("일차까지 점령하면 출병 차단");
	}
	RealmCopy(258,238,929,Forecast,20,Enemy);
	Label(1285,239,Early ? TEXT("정찰 중") : Soldiers(Invasion.EnemyTotal),22,Enemy,1);
	const float Pitch=1094.f/FRealmArmy::Size;
	for (int I=0;I<Enemies.Num();++I)
	{
		const auto& U=Enemies[I];
		const float X=800+(I-(Enemies.Num()-1)*.5f)*Pitch;
		const float CardX=X-Pitch*.5f+4;
		const bool Hover=FBox2D({CardX,267},{CardX+Pitch-8,413}).IsInsideOrOn(Mouse);
		Plate(CardX,267,Pitch-8,146,Ink(0x21151e),Hover ? Paper : Ink(0x89433b),5);
		const bool Native=U.EnemyFamily>=0;
		const bool Boss=U.Company==ECompany::Warlord;
		const bool Normal=U.Company==ECompany::Regular;
		const FString Name=Native ? M.UnitName(U.EnemyFamily,U.Tier,U.Company,U.Stats.School) :
			Boss ? TEXT("잿빛 군주") : Normal ? FMatch::UnitName(U.Kind) : FString(M.CompanyInfo(U.Company).Name);
		UnitCard(Native ? UnitArt(M.Cities[U.EnemyFamily].Family,U.Tier,U.Company,U.Stats.School) : Normal ? RaidArt(U.Kind) : CompanyArt(U.Company),X,Native ? 326 : 319,Native ? 66 : 84,Enemy);
		Label(X,370,Name,18,Boss ? Gold : Paper,1);
		Label(X,396,Early ? TEXT("?") : Soldiers(U.Initial),20,Enemy,1);
		if (Native)
		{
			RealmButton(X-Pitch*.5f+4,267,Pitch-8,146,{},RA::InspectColumn,U.EnemyFamily,U.Tier);
			RealmUI.Targets.Last().School=U.Stats.School;
			Label(X,282,M.Cities[U.EnemyFamily].Name,18,Gold,1);
		}
		if (Hover)
		{
			const FString Skill=Boss ? FString::Printf(TEXT("내려찍기  ·  범위 안의 각 부대에 %d 피해\n중갑  ·  분쇄에 %d명으로 계산"),
				U.Stats.Attack,2*FUnitProfile::FrontRank) : !Normal ? FString(M.CompanyInfo(U.Company).Skill) : U.Stats.Specialty();
			RealmTooltip(CardX,267,Pitch-8,146,Name,Skill,Native ? TEXT("클릭  유닛과 모집 조건") : TEXT(""));
		}
	}
	Rect(258,436,1084,1,Rule);
	if (M.HeroCount>2) RealmButton(465,467,189,59,TEXT("지휘관 변경"),RA::HeroList);
	for (int I=0;I<M.HeroCount;++I)
	{
		if (M.HeroCount>2 && I!=M.Defender) continue;
		const float X=M.HeroCount>2 ? 300.f : 300+I*199;
		const bool Picked=I==M.Defender;
		CommanderPortrait(I,X,497,Picked ? 41 : 34,Picked ? Ally : Border);
		Label(X+59,497,M.Leaders[I].Name,22,Picked ? Ally : Muted);
		if (M.HeroCount<=2) RealmButton(X-44,450,187,94,{},RA::Assign,I);
		RealmTooltip(X-44,450,187,94,M.Leaders[I].Name,Picked ? TEXT("현재 방어 지휘관") : TEXT("방어 지휘관으로 선택합니다."));
	}
	const FString Support=Early ? TEXT("목표 공개 후 주둔군 확인 가능") :
		Hero.Remaining || !M.AtCity(L.Gate,Hero.At) ? TEXT("원정 중   ·   직속 부대만 참전") :
		TEXT("직속 ")+Num(Hero.Total())+TEXT("   +   주둔 ")+Num(Reinforcements-int(Resident))+
		(Resident ? TEXT("   +   주민 1") : TEXT(""));
	Label(875,497,Support,18,Reinforcements ? Ally : Muted,1);
	Label(1140,497,Early ? TEXT("직속 부대") : TEXT("출전 병력"),18,Muted);
	Label(1285,497,Num(Total),26,Total ? Ally : Enemy,1);
	RealmRoster(FRealmObject::Actor(M.Defender),253,555,1094,146,false);
	Rect(258,725,1084,1,Rule);
	RealmButton(257,753,216,60,TEXT("돌아가기"),RA::Map);
	if (!Tonight)
	{
		const FString Tip=Early ? Num(Night-3)+TEXT("일차에 목표와 병력 공개   ·   ")+Num(Night-2)+TEXT("일차 아침에 출병") :
			TEXT("영웅이 목표 성에 있으면 높은 단계의 주둔군부터 빈칸에 합류합니다");
		const int Arrival=M.ArrivalDay(M.Defender,M.RaidCity);
		if (Arrival!=INDEX_NONE && !M.Cities[M.RaidCity].Friendly)
		{
			const auto& Town=M.Cities[M.RaidCity];
			const auto D=FRealmGlobe::Heading(Hero.At,Town.At);
			static const TCHAR* const Directions[]={TEXT("동쪽"),TEXT("남동쪽"),TEXT("남쪽"),TEXT("남서쪽"),TEXT("서쪽"),TEXT("북서쪽"),TEXT("북쪽"),TEXT("북동쪽")};
			const int Dir=(FMath::RoundToInt(FMath::Atan2(D.Y,D.X)*4./UE_DOUBLE_PI)+8)%8;
			const FString Route=M.AtCity(M.RaidCity,Hero.At) ? Hero.Name+TEXT("   ·   ")+Town.Name+TEXT(" 성문 도착") :
				Hero.Name+TEXT(" 기준   ·   ")+Directions[Dir]+TEXT("   ·   직행 시 ")+Num(Arrival)+TEXT("일차 도착");
			Label(797,782,Route,20,Gold,1);
			RealmTooltip(496,745,599,73,TEXT("출병과 방어"),Tip);
			if (M.Territory.Known(Town.At)) RealmButton(1119,753,222,60,TEXT("공성 준비"),RA::RaidGoal,M.RaidCity);
			else Label(1224,782,TEXT("도시 미발견"),19,Muted,1);
		}
		else RealmCopy(925,781,780,Tip,19,Muted,1);
		return;
	}
	const FString Caption=!M.CanEndTurn() ? TEXT("이동 중") : Total ?
		TEXT("영웅 ")+Hero.Name+TEXT("을 출전시켜 방어하기") : TEXT("병력 없이 턴 종료");
	RealmButton(830,753,512,60,Caption,RA::Fight,0,0,0,M.CanEndTurn(),Total>0);
	if (!Total) Label(650,783,M.Cities[L.Gate].Name+TEXT(" 함락 확정"),20,Enemy,1);
}

void AEWFrontierHUD::RealmDialog()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	if (RealmUI.Page==RP::Stock) { RealmTreasury(); return; }
	Sheet(290,218,1020,497,Gold);
	RealmButton(1237,239,48,42,TEXT("×"),RA::Back);
	Rect(333,318,934,1,Rule);
	if (RealmUI.Page==RP::Offer)
	{
		const int Id=RealmUI.Visitor;
		const auto& H=M.Leaders[Id];
		Label(345,272,TEXT("전설 성물 봉헌"),29,Gold);
		Label(800,590,Stories::City(M.Cities[RealmUI.City].Family).Finding,18,Paper,1);
		CommanderPortrait(Id,503,433,76,Ally);
		Label(503,558,H.Name,24,Ally,1);
		RealmBadge(M.RelicIcon(RealmUI.City),800,415,112);
		Label(800,511,M.RelicName(RealmUI.City),23,Gold,1);
		CastleView(M.Cities[RealmUI.City].Family,980,359,222,149);
		Label(1091,558,M.Cities[RealmUI.City].Name,20,Paper,1);
		RealmButton(568,614,464,60,M.CanOffer(Id,RealmUI.City) ? TEXT("성물 봉헌") : H.Delivering ? TEXT("운반 중   ")+SecondsLeft(H.Remaining) : TEXT("도시로 운반"),RA::Deliver,0,0,0,!H.Delivering && H.Site<0,true);
		return;
	}
	const int Target=RealmUI.ExpeditionTarget;
	const int From=RealmUI.City;
	if (!M.Cities.IsValidIndex(Target) || !M.Cities.IsValidIndex(From) || !M.Cities[From].Friendly || !M.Cities[Target].Friendly || From==Target) { RealmUI.Page=RP::Map; return; }
	const int Max=M.Guard(From);
	RealmUI.Troops=FMath::Clamp(RealmUI.Troops,0,Max);
	const int Count=RealmUI.Troops;
	Label(345,272,M.Cities[Target].Name+TEXT(" 증원"),29,Gold);
	TArray<int,TInlineAllocator<WorldCityCount>> Sources;
	for (int I=0;I<M.Cities.Num();++I)
		if (I!=Target && M.Cities[I].Friendly && M.Guard(I)>0) Sources.Add(I);
	const int PageSize=FRealmPanel::SupplyPageSize;
	const int Pages=FMath::DivideAndRoundUp(Sources.Num(),PageSize);
	RealmUI.SourcePage=FMath::Clamp(RealmUI.SourcePage,0,FMath::Max(0,Pages-1));
	const int Page=RealmUI.SourcePage;
	if (Pages>1)
	{
		RealmButton(370,304,49,35,TEXT("◀"),RA::OriginPage,Page-1,0,0,Page>0);
		Label(482,321,Num(Page+1)+TEXT(" / ")+Num(Pages),16,Paper,1);
		RealmButton(547,304,49,35,TEXT("▶"),RA::OriginPage,Page+1,0,0,Page+1<Pages);
	}
	for (int Slot=0;Slot<PageSize && Sources.IsValidIndex(Page*PageSize+Slot);++Slot)
	{
		const int I=Sources[Page*PageSize+Slot];
		RealmButton(654+Slot%3*189,231+Slot/3*41,181,37,M.Cities[I].Name+TEXT("   ")+Num(M.Guard(I)),RA::Origin,I,0,0,true,I==From);
	}
	CastleView(M.Cities[From].Family,374,354,215,138);
	CastleView(M.Cities[Target].Family,1011,354,215,138);
	Label(481,530,M.Cities[From].Name+TEXT("   ·   잔류 ")+Num(Max-Count),20,Ally,1);
	Label(1118,530,M.Cities[Target].Name+TEXT("   ·   수비 ")+Num(M.Guard(Target)),20,Ally,1);
	Label(800,360,TEXT("증원군   ·   12초"),19,Gold,1);
	RealmButton(669,398,49,52,TEXT("−"),RA::Count,-1,0,0,Count>0);
	Label(800,424,Num(Count),26,Paper,1);
	RealmButton(882,398,49,52,TEXT("+"),RA::Count,1,0,0,Count<Max);
	RealmButton(691,467,102,43,TEXT("절반"),RA::Count,(Max+1)/2-Count,0,0,Max>1 && Count!=(Max+1)/2);
	RealmButton(804,467,102,43,TEXT("최대"),RA::Count,Max-Count,0,0,Count<Max);
	RealmTooltip(730,398,140,52,TEXT("증원 수량"),TEXT("휠로 한 명씩 조절합니다. 높은 단계부터 출발합니다."));
	const bool Ready=M.CanReinforce(From,Target,Count);
	Label(800,573,Ready ? TEXT("도착 후 주둔군  ")+Num(M.Guard(Target)+Count)+TEXT("    ·    높은 단계부터 출발") :
		M.Expedition ? TEXT("증원군 이동 중") : Count ? TEXT("도착할 성에 빈칸이 부족합니다") : TEXT("보낼 병력을 정하세요"),18,Ready ? Ally : Gold,1);
	RealmButton(394,612,390,59,TEXT("돌아가기"),RA::Map);
	RealmButton(810,612,390,59,M.Expedition ? TEXT("이동 중   ")+SecondsLeft(M.March) : TEXT("증원 출발"),RA::Reinforce,0,0,0,Ready,true);
}

void AEWFrontierHUD::RealmAssault()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const int I=RealmUI.Hero,J=RealmUI.City;
	const auto& C=M.Cities[J];
	if (C.Friendly || I<0 || !M.Territory.Known(C.At)) { RealmUI.Page=RP::Map; return; }
	const auto& H=M.Leaders[I];
	Sheet(122,130,1356,616,Gold);
	Label(800,161,Stories::City(C.Family).Warning,20,Paper,1);
	const auto Plan=M.SiegePlan(I,J);
	const int Saved=Plan.StoodDown.Total();
	if (Saved<Plan.CanSave)
	{
		int Partner=INDEX_NONE, Count=0;
		for (int K=0;K<M.HeroCount;++K)
		{
			if (K==I || !M.CanMeet(I,K)) continue;
			const int Local=M.Leaders[K].Army.RegularsFrom(J);
			if (Local>Count) { Partner=K; Count=Local; }
		}
		if (Partner!=INDEX_NONE)
			Label(800,297,M.Leaders[Partner].Name+TEXT(" 부대에 ")+C.Name+TEXT(" 출신 정규병 ")+Soldiers(Count)+
				TEXT("   ·   지도에서 영웅 초상화를 우클릭해 만나면 병력을 받을 수 있습니다."),17,Ally,1);
	}
	Label(179,226,M.Works[J].EverHeld ? TEXT("탈환 준비") : TEXT("공성 준비"),28,Gold);
	const auto* Prize=M.ProvincePrize(J);
	Label(827,Prize ? 204 : 226,M.SiegeSpecialty(J,I),21,Gold,1);
	if (Prize)
	{
		Label(827,248,FString(Prize->Name)+TEXT(" 통일 시  ")+Prize->Gift,19,Ally,1);
		RealmTooltip(379,230,896,38,Prize->Gift,Prize->Benefit);
	}
	RealmButton(1381,201,50,46,TEXT("×"),RA::Back);
	Rect(172,277,1256,1,Rule);
	CommanderPortrait(I,255,382,64,Ally);
	Label(354,359,H.Name,30,Paper);
	Label(354,409,TEXT("직속 부대    ")+Num(H.Total()),21,Ally);
	CastleView(M.Cities[J].Family,907,316,210,132);
	Label(1153,359,C.Name,30,Paper);
	Label(1153,409,Saved ? TEXT("교전  ")+Soldiers(Plan.Defenders.Total())+TEXT("   ·   대기  ")+Soldiers(Saved) :
		TEXT("수비대    ")+Num(M.Guard(J)),21,Enemy);
	Label(354,445,TEXT("동시 공격  ")+Num(H.Army.Fighters()),19,Muted);
	RealmTooltip(348,425,345,42,TEXT("동시 공격"),TEXT("한 부대에서 최대 ")+Num(FUnitProfile::FrontRank)+TEXT("명까지 한 번에 공격합니다."),TEXT("빈칸에 끌어 부대 나누기"));
	Label(1153,445,TEXT("동시 공격  ")+Num(Plan.Defenders.Fighters()),19,Muted);
	RealmRoster(FRealmObject::Actor(I),171,476,559,112,true);
	Label(800,445,TEXT("VS"),31,Gold,1);
	Rect(799,307,1,97,Rule);
	Rect(799,486,1,102,Rule);
	RealmRoster(FRealmObject::Town(J),870,476,559,112,false,true);
	if (!M.Works[J].EverHeld)
		Label(800,605,TEXT("첫 점령 시  ")+Lineage::Name(C.Family,C.Population,C.School)+TEXT(" ")+Soldiers(FRealm::Volunteers)+TEXT(" 귀순   ·   직속 부대 우선 합류"),18,Gold,1);
	else
	{
		FString Detail=Saved ? C.Name+TEXT(" 출신을 알아본 수비병 ")+Soldiers(Saved)+TEXT("이 무기를 내립니다. 탈환하면 성에 남습니다.") :
			Plan.CanSave ? C.Name+TEXT(" 정규병 한 명당 수비병 한 명이 무기를 내립니다. 최대 ")+Soldiers(Plan.CanSave) :
			TEXT("탈환하면 이 도시의 건물과 영지를 다시 쓸 수 있습니다.");
		if (M.RaidCity==J && M.RaidCount() && !M.Column.Count)
		{
			const auto Later=M.SiegePlan(I,J,true);
			Detail+=FString::Printf(TEXT("   ·   %d일 차 출병 후 교전 %d명 / 구출 %d명"),M.Round+M.TurnsToWave()-3,
				Later.Defenders.Total(),Later.StoodDown.Total());
		}
		Label(800,605,Detail,18,Saved ? Ally : Gold,1);
	}
	Rect(172,622,1256,1,Rule);
	const double Distance=M.RouteTo(I,M.Approach(J,H.At),J).Cost();
	const FString Cost=Tenths(Distance/FCommander::StepDistance);
	const bool Exhausted=Distance>.0001 && !H.Movement;
	const FString Action=M.Works[J].EverHeld ? TEXT("탈환") : TEXT("공성");
	const FString Caption=!H.Total() ? TEXT("병력 없음") : M.Contested(J) ? TEXT("공격 진행 중") :
		Exhausted ? TEXT("이동력 소진") : Distance>H.Reach()+.0001 ? TEXT("오늘 갈 수 있는 곳까지 이동") :
		Distance<=.0001 ? Action+TEXT(" 시작") : Action+TEXT(" 출발   ·   이동력 ")+Cost;
	if (const auto Via=M.EarlierCrossing(I,J))
	{
		RealmButton(174,649,358,63,TEXT("직행   ·   성 도착 ")+Num(M.ArrivalDay(I,J))+TEXT("일차"),RA::Assault,0,0,0,true,true);
		Label(800,665,TEXT("다리를 거치면 ")+Num(M.ArrivalDay(I,J)-Via->Day)+TEXT("일 단축"),20,Gold,1);
		Label(800,697,TEXT("도착 후 성을 다시 우클릭"),18,Muted,1);
		RealmButton(1068,649,358,63,TEXT("다리 경유   ·   성 도착 ")+Num(Via->Day)+TEXT("일차"),RA::ViaBridge);
	}
	else RealmButton(600,650,400,64,Caption,RA::Assault,0,0,0,!Exhausted && M.CanAssault(I,J),true);
}

UTexture2D* AEWFrontierHUD::RealmFieldArt(int Site) const
{
	const auto& M=Board->Realm.GetValue();
	if (!M.Sites.IsValidIndex(Site)) return FieldArt.Get();
	if (M.Sites[Site].Belfry() && BellChamberArt) return BellChamberArt.Get();
	const auto Wonder=M.Sites[Site].Wonder;
	if (Wonder==EWonder::Nest && NestArt) return NestArt.Get();
	if (Wonder==EWonder::Gate && StonehallArt) return StonehallArt.Get();
	if (Wonder==EWonder::Crown && MooncourtArt) return MooncourtArt.Get();
	const int City=M.Sites[Site].RelicCity;
	const int Family=M.Cities.IsValidIndex(City) ? M.Cities[City].Family : INDEX_NONE;
	if (Family==1 && MooncourtArt) return MooncourtArt.Get();
	if (Family==2 && StonehallArt) return StonehallArt.Get();
	return GreenwayArt ? GreenwayArt.Get() : FieldArt.Get();
}

void AEWFrontierHUD::RealmBattle()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	RealmArt(RealmFieldArt(M.Engagement().Site));
	if (!M.DayBattle)
	{
		Rect(0,0,1600,900,Ink(0x061443,.42f));
		Fade(0,0,1600,415,Ink(0x040a27,.64f),Mist);
	}
	const auto& L=M.Engagement();
	if (const auto* Trial=M.Review.Current()) { DrawBattleReview(*Trial); return; }
	if (M.Phase==ERoundStage::Report)
	{
		Rect(0,0,1600,900,Ink(0x06121c,.73f));
		if (M.CanReview()) RealmButton(645,817,310,54,TEXT("전투 복기   ·   첫 표적 바꾸기"),RA::ReviewBattle);
		if (L.Site>=0 && M.Sites[L.Site].ExpeditionSite()) { RealmWonderReport(); return; }
		if (L.Site>=0 && M.Sites[L.Site].Belfry()) { RealmBelfryReport(); return; }
		Sheet(385,166,830,600,Gold);
		if (L.Recovered)
		{
			PlaceArt(11,456,211,56);
			Label(494,212,TEXT("치료  ")+Num(L.Recovered),18,Ally);
		}
		if (L.Bounty)
		{
			RealmBadge(FRealm::TreasureIcon+int(EDiscovery::Caravan),1032,212,46);
			Label(1063,213,TEXT("+")+GoldAmount(L.Bounty),18,Gold);
		}
		if (L.Site>=0)
		{
			const bool Den=L.Site==FRealm::Den;
			const auto& Site=M.Sites[L.Site];
			const auto& H=M.Leaders[L.Leader];
			CommanderPortrait(L.Leader,800,291,72,L.Won ? Ally : Enemy);
			const auto Result=L.Retreated ? TEXT(" 퇴각") : !L.Won ? TEXT(" 패배") : Den ? TEXT(" 토벌") : Site.Camp() ? TEXT(" 합류") : TEXT(" 해방");
			Label(800,411,M.Sites[L.Site].Name+Result,34,L.Won ? Ally : Enemy,1);
			Label(800,477,H.Name+TEXT("    생존  ")+Num(H.Total())+TEXT("     전사  ")+Num(L.Battle.AlliedLosses-L.Recovered),21,Paper,1);
			const FString Spoils=Site.Shrine() ? M.RelicName(Site.RelicCity)+TEXT("     유물 +1     경험치 +3") : Site.Camp() ? Site.Benefit+TEXT(" 해금     경험치 +2") : Den ? TEXT("늑대 송곳니     부적 +1     경험치 +3") : Site.LiberationReward().RewardText()+TEXT("     경험치 +1");
			Label(800,539,L.Won ? FString(Spoils) : TEXT("남은 적  ")+Num(Den ? M.Wolves : Site.Guards)+(Den || M.IsBeast(Site.Habitat()) ? TEXT("마리") : TEXT("명")),20,Gold,1);
			if (L.Won && !Site.Estate())
				Label(800,601,Stories::Outcome(M,L.Site),19,Paper,1);
			RealmButton(598,649,404,60,L.Won && Site.Estate() ? TEXT("영지로 돌아가기") : TEXT("세계 지도로"),RA::Next,0,0,0,true,true);
			return;
		}
		const bool First=L.Joined+L.Stationed>0;
		const FString Highlight=L.Battle.BattleHighlight(First || !L.Won);
		const bool Notable=!Highlight.IsEmpty();
		if (!First) CastleView(M.Cities[L.Gate].Family,642,217,316,190);
		if (M.DayBattle)
		{
			const auto& Town=M.Cities[L.Gate];
			const auto& Hero=M.Leaders[L.Leader];
			const auto* Prize=L.Won ? M.ProvincePrize(L.Gate) : nullptr;
			const FString Conquest=Town.Name+(First ? TEXT(" 점령") : TEXT(" 탈환"))+(Prize ? FString(TEXT("   ·   "))+Prize->Name+TEXT(" 통일") : FString());
			if (First)
			{
				CastleView(M.Cities[L.Gate].Family,559,231,284,171);
				Gem(876,316,6,Gold);
				UnitCard(UnitArt(Town.Family,Town.Population,ECompany::Regular,Town.School),976,315,170,Ally);
				Label(800,Notable ? 427 : 444,Conquest,34,Ally,1);
				Label(800,Notable ? 468 : 492,Lineage::Name(Town.Family,Town.Population,Town.School)+TEXT(" ")+Soldiers(L.Joined+L.Stationed)+TEXT(" 귀순"),25,Gold,1);
				const auto Who=L.Joined ? Hero.Name+TEXT(" 합류 ")+Soldiers(L.Joined) : FString();
				const auto Where=L.Stationed ? Town.Name+TEXT(" 주둔 ")+Soldiers(L.Stationed) : FString();
				const FString Reward=Prize ? FString(TEXT("다음 전투부터 "))+Prize->Gift : Town.Name+TEXT("에서 추가 모집 가능");
				Label(800,Notable ? 503 : 529,Who+(L.Joined && L.Stationed ? TEXT("   ·   ") : TEXT(""))+Where+TEXT("   ·   ")+Reward,19,Paper,1);
				Label(800,615,Stories::City(Town.Family).Ally,20,Paper,1);
				RealmButton(482,653,270,61,TEXT("세계 지도로"),RA::Next);
				RealmButton(773,653,345,61,TEXT("귀순 병력 편성"),RA::Organize,0,0,0,true,true);
			}
			else
			{
				Label(800,460,L.Won ? Conquest : Town.Name+(L.Retreated ? TEXT(" 퇴각") : TEXT(" 공성 실패")),35,L.Won ? Ally : Enemy,1);
				Label(800,617,Stories::Siege(L),19,Paper,1);
				if (const int Saved=L.StoodDown.Total())
					Label(800,496,TEXT("무기를 내린 ")+Soldiers(Saved)+(L.Won ? TEXT("이 아군 주둔군으로 복귀") : TEXT("이 적 수비대로 복귀")),19,L.Won ? Ally : Gold,1);
				if (L.Won && L.StoodDown.Total())
				{
					RealmButton(482,658,270,61,TEXT("세계 지도로"),RA::Next);
					RealmButton(773,658,345,61,TEXT("구출 병력 편성"),RA::Organize,0,0,0,true,true);
				}
				else RealmButton(598,658,404,60,TEXT("세계 지도로"),RA::Next,0,0,0,true,true);
			}
			if (Notable) Label(800,First ? 538 : 576,Highlight,18,Gold,1);
			Label(800,First ? 571 : 531,Hero.Name+TEXT("   ·   생존 ")+Num(L.Survivors(true)+L.Recovered)+TEXT("    전사 ")+Num(L.Battle.AlliedLosses-L.Recovered)+TEXT("    적 처치 ")+Num(L.Battle.EnemyLosses),First ? 19 : 21,First ? Muted : Paper,1);
			return;
		}
		const auto& Target=M.Cities[L.Gate];
		const auto ResultColor=L.Won ? Ally : Enemy;
		RealmMark(800,211,20,false,ResultColor);
		Label(800,Notable ? 436 : 448,L.Won ? TEXT("방어전 승리") : TEXT("방어전 패배"),35,ResultColor,1);
		FString CityResult=L.CityLost ? Target.Name+TEXT(" 함락") :
			Target.Name+TEXT(" 방어 성공");
		if (L.CityLost && M.Ending==ERealmEnding::None)
		{
			if (L.Conscripted) CityResult+=TEXT("   ·   주민 ")+Soldiers(L.Conscripted)+TEXT(" 징집");
			if (M.SiegePlan(L.Leader,L.Gate).CanSave) CityResult+=TEXT("   ·   이곳 출신 정규병으로 동료 구출 가능");
		}
		Label(800,Notable ? 481 : 504,CityResult,23,L.CityLost ? Enemy : Paper,1);
		if (Notable) Label(800,524,Highlight,19,Gold,1);
		Label(800,Notable ? 565 : 557,M.Leaders[L.Leader].Name+TEXT("    참전  ")+Num(L.Sent())+TEXT("      전사  ")+Num(L.Battle.AlliedLosses-L.Recovered)+TEXT("      귀환  ")+Num(L.Survivors(true)+L.Recovered),20,Muted,1);
		const bool Over=M.Ending!=ERealmEnding::None;
		const auto* Line=Stories::Defense(L);
		Label(800,617,Line,19,Paper,1);
		RealmButton(598,658,404,60,Over ? TEXT("최종 결과") : TEXT("다음 날"),Over ? RA::Finish : RA::Next,0,0,0,true,true);
		return;
	}
	const bool Warning=M.Phase==ERoundStage::Fight && L.Battle.Units.ContainsByPredicate([](const auto& U)
	{
		return U.Stats.Skill==ECitySkill::Moonfall && U.Cooldown<=1.8f;
	});
	if (Warning && !MoonWarning) PlayMoonChime();
	MoonWarning=Warning;
	auto Field=ReadField(L.Battle,M.Cities);
	Field.DayBattle=M.DayBattle.IsSet();
	if (M.Sites.IsValidIndex(L.Site)) Field.Wildlife=L.Site==FRealm::Den ? ECompany::Wolf : M.Sites[L.Site].Habitat();
	const bool Placing=M.Phase==ERoundStage::Draft;
	if (Placing && Field.Allies)
	{
		const auto Area=M.DeploymentArea();
		const auto A=FRealmField::Project(Area.Min),Z=FRealmField::Project(Area.Max);
		Box(A.X,A.Y,Z.X-A.X,Z.Y-A.Y,Ink(0x087e83,.19f),Ally);
		if (RealmUI.MovingStack(Mouse)) for (int I=0;I<32;++I)
		{
			const auto Edge=[](int Step)
			{
				const double Angle=UE_TWO_PI*Step/32.;
				return FRealmField::Project(FBattlefront::Boulder(-1)+FVector2D(FMath::Cos(Angle),FMath::Sin(Angle))*FBattlefront::RockClearance);
			};
			const auto P=Edge(I),Q=Edge(I+1);
			Line(P.X,P.Y,Q.X,Q.Y,Enemy,1.5f);
		}
	}
	DrawField(Field);
	if (Placing && RealmUI.MovingStack(Mouse))
	{
		const auto P=Mouse+RealmUI.GrabOffset;
		const auto Valid=M.CanPlace(RealmUI.DeploySlot,FRealmField::Unproject(P));
		const auto Edge=Valid ? Ally : Enemy;
		const int Art=Field.Roster[RealmUI.DeploySlot].Art;
		Line(P.X-32,P.Y,P.X+32,P.Y,Edge,3);
		DrawSoldier(Art,P.X,P.Y-3,87,false,0);
		Gem(P.X,P.Y,7,Edge);
	}
	Plate(366,13,868,78,Base,Gold);
	RealmMark(397,49,9,true,M.DayBattle ? Enemy : Ally);
	RealmCopy(424,48,282,M.DayBattle ? L.Name : (M.FinalWave ? TEXT("최후 · ") : TEXT("밤 · "))+L.Name,22,Paper);
	Label(781,47,Num(L.Survivors(true)+L.Recovered),27,Ally,2);
	Label(827,48,TEXT("VS"),21,Paper,1);
	Label(871,47,Num(L.Survivors(false)),27,Enemy);
	Label(1109,47,Placing ? TEXT("부대 배치") : Clock(L.Battle.FightSeconds),22,Gold,1);
	if (!Placing) Meter(424,74,746,6,L.Battle.Position*.01,Ally);
	if (Placing)
	{
		RealmTooltip(366,13,868,78,TEXT("부대 배치"),
			TEXT("부대마다 최대 ")+Num(FUnitProfile::FrontRank)+TEXT("명이 동시에 공격합니다."),TEXT("부대를 청록색 영역으로 끌어서 배치"));
	}
	if (L.Leader>=0)
	{
		const auto& H=M.Leaders[L.Leader];
		CommanderPortrait(L.Leader,89,828,43,Ally);
		Label(153,821,H.Name,22,Paper);
		Label(153,850,H.PowerName(),18,Ally);
		if (!Placing && L.PowerFlash>0 && M.NoticeTime<=0)
		{
			Plate(556,103,488,43,Base,Gold,6);
			Label(800,124,H.Name+TEXT("    ·    ")+L.LastPower,20,Gold,1);
		}
		if (M.DayBattle && !Placing && !L.LastStrike)
		{
			RealmTooltip(38,34,205,54,TEXT("퇴각"),TEXT("철수하는 동안에도 적의 공격을 받습니다."));
			RealmButton(38,34,205,54,L.RetreatLeft>0 ? TEXT("퇴각 중  ")+SecondsLeft(L.RetreatLeft) : (H.RetreatSeconds()<=1.f ? TEXT("퇴각  ·  1초") : TEXT("퇴각  ·  3초")),RA::Retreat,0,0,0,L.RetreatLeft<=0);
		}
		if (Placing)
		{
			RealmButton(1333,800,239,64,TEXT("전투 시작"),RA::BeginFight,0,0,0,true,true);
			RealmTooltip(1333,800,239,64,TEXT("배치 확정"),TEXT("전투가 시작되면 부대 위치를 직접 옮길 수 없습니다."));
		}
		else if (!L.LastStrike)
		{
			const float Wait=L.EchoWait();
			const auto Text=L.Exhausted() ? FString(TEXT("시전 완료")) : Wait>0 ? TEXT("메아리  ")+SecondsLeft(Wait) : H.PowerName();
			const bool Ready=!L.Exhausted() && Wait<=0 && L.RetreatLeft<=0;
			const bool Two=H.HasSecondSpell() && !L.Exhausted();
			const FString CastHint=L.Exhausted() ? TEXT("이번 전투에서 사용 완료") : L.RetreatLeft>0 ? TEXT("퇴각 중에는 시전 불가") :
				Wait>0 ? TEXT("메아리 종 재사용 대기 중") : Two ? TEXT("두 주문 중 하나만 시전") : TEXT("클릭  지휘 기술 시전");
			RealmButton(1333,800,239,64,Text,RA::Cast,0,0,0,Ready,true);
			RealmTooltip(1333,800,239,64,H.PowerName(),H.Profile().Effect,CastHint);
			if (Two)
			{
				const auto& Spell=FHeroProfile::Get(H.Growth.Prepared);
				Label(1452,700,TEXT("두 주문 중 하나"),18,Muted,1);
				RealmButton(1333,724,239,61,Spell.Spell,RA::Cast,1,0,0,Ready);
				RealmTooltip(1333,724,239,61,Spell.Spell,Spell.Effect,CastHint);
			}
			if (L.EchoAt>0)
			{
				HeroCardArt(FHeroCard::Gear(H.Wears(EHeroGear::EchoBell) ? EHeroGear::EchoBell : EHeroGear::Watch),1358,831,35);
				Meter(1341,864,223,5,1-Wait/FMath::Max(1,H.EchoSeconds()),Ally);
			}
		}
	}
	else Label(138,831,TEXT("지휘관 없음"),19,Paper,1);
}
