#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#include "EWFrontier.hpp"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Sound/SoundWave.h"
#include "Components/AudioComponent.h"
#include "EW/Run/EWRunStateSubsystem.h"

using namespace EW::Frontier;

#if !UE_BUILD_SHIPPING
void AEWFrontierHUD::RunInputChecks()
{
	using namespace EW::Frontier::HUD;
	if (FParse::Param(FCommandLine::Get(),TEXT("EWFrontOrders")))
	{
		const auto& M=Board->Session.View();
		static int Stage=0;
		if (Stage==0 && GetWorld()->GetTimeSeconds()>1)
		{
			ensure(M.FrontEnabled() && !FrontOpen() && M.Front().Position==50);
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("FrontExplore.png"),false,false);
			++Stage;
		}
		else if (Stage==1)
		{
			Command(EKeys::LeftMouseButton,FVector2D(770,31));
			ensure(FrontOpen() && M.Phase()==EPhase::Ready);
			Command(EKeys::V);
			ensure(!FrontOpen());
			Command(EKeys::SpaceBar);
			Board->Session.Advance(M.UntilWave()+.2f);
			++Stage;
		}
		else if (Stage==2)
		{
			ensure(FrontOpen() && M.Front().Stage==ERoundStage::Draft);
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("RoundDraft.png"),false,false);
			Command(EKeys::LeftMouseButton,FVector2D(874,450));
			ensure(M.Front().Levy[0]==M.Towns()[0].Guard-1);
			for (int I=0;I<4;++I) Command(EKeys::LeftMouseButton,FVector2D(1210,450));
			ensure(M.Front().Used()==5);
			++Stage;
		}
		else if (Stage==3)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("FieldDraft.png"),false,false);
			Command(EKeys::LeftMouseButton,FVector2D(1150,555));
			ensure(M.Front().Stage==ERoundStage::Fight && M.Towns()[0].Guard==1);
			const auto Goal=M.Leader().Goal;
			Command(EKeys::RightMouseButton,FVector2D(800,500));
			Command(EKeys::V);
			ensure(FrontOpen() && M.Leader().Goal==Goal);
			Board->Session.Advance(4.45f);
			++Stage;
		}
		else if (Stage==4)
		{
			ensure(M.Front().Used()==5 && M.Front().Units.Num()<=16);
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("RoundFight.png"),false,false);
			Board->Session.Advance(90);
			ensure(M.Front().Stage==ERoundStage::Report);
			++Stage;
		}
		else if (Stage==5)
		{
			ensure(M.Front().Stage==ERoundStage::Report && M.Front().AlliedLosses>0 && M.Front().EnemyLosses>0);
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("RoundReport.png"),false,false);
			Command(EKeys::LeftMouseButton,FVector2D(1150,555));
			ensure(!FrontOpen() && M.Managing() && M.Wave()==2);
			Command(EKeys::H);
			ExecuteOrder(EOrder::Restart,-1,{});
			ensure(!FrontOpen() && M.Front().Position==50 && M.Time()==0);
			UE_LOG(LogTemp,Display,TEXT("Management, draft, combat, survivor report, next round and restart verified"));
			++Stage;
		}
		return;
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("EWLevelOrders")))
	{
		const auto& M=Board->Session.View();
		static int Step=0;
		static int32 FirstSeed=0;
		static FVector2D First;
		if (Step==0 && GetWorld()->GetTimeSeconds()>1.f)
		{
			ensure(M.Generated() && Board->TerrainAtlas() && M.Owned()==1);
			FirstSeed=M.SeedValue();
			First=M.Towns()[1].At;
			ExecuteOrder(EOrder::Travel,-1,First);
			++Step;
		}
		else if (Step==1 && M.Map().Known(First))
		{
			ensure(M.Adjacent(0,1) && M.Map().Known(M.Camps()[0].At));
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("SeededRoad.png"),false,false);
			++Step;
		}
		else if (Step==2)
		{
			Command(EKeys::H);
			ExecuteOrder(EOrder::Restart,-1,{});
			++Step;
		}
		else if (Step==3 && Board->Generation>0)
		{
			int32 Requested=0;
			const bool Pinned=FParse::Value(FCommandLine::Get(),TEXT("EWSeed="),Requested);
			ensure(!Pinned || Requested==FirstSeed);
			ensure((FirstSeed==M.SeedValue())==Pinned && (First==M.Towns()[1].At)==Pinned);
			ensure(M.Links().IsEmpty() && !M.Map().Known(M.Towns()[1].At) && M.Time()==0 && Board->TerrainAtlas());
			ensure(Screen(M.Towns()[0].At).Equals(FVector2D(800,450),2.));
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("SeededHome.png"),false,false);
			UE_LOG(LogTemp,Display,TEXT("Seeded scouting, campaign restart and capital centering verified"));
			++Step;
		}
		return;
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("EWUnitOrders")))
	{
		const auto& M=Board->Session.View();
		static int Step=0;
		if (GetWorld()->GetTimeSeconds()<1.f || Step>=18) return;
		auto LeftClick=[&](double X,double Y){ Command(EKeys::LeftMouseButton,FVector2D(X,Y)); };
		auto RightClick=[&](double X,double Y){ Command(EKeys::RightMouseButton,FVector2D(X,Y)); };
		auto Shot=[&](const TCHAR* Name){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name,false,false); };
		auto Upgrade=[&]{return Hits.ContainsByPredicate([](const FHit& H){return H.Action==EOrder::UpgradeUnit;});};
		switch (Step++)
		{
		case 0: LeftClick(60,139); break;
		case 1:
			ensure(SelectionOpen() && Subject==ESubject::Hero && CityTop==DockTop);
			Shot(TEXT("UnitHero.png"));
			RightClick(730,777);
			ensure(UnitOpen());
			break;
		case 2:
			Shot(TEXT("UnitDetails.png"));
			ensure(Upgrade() && !SelectionOpen() && M.Leader().Retinue==4);
			LeftClick(965,610);
			ensure(M.Stock()==90 && M.Towns()[0].UnitRank==2);
			break;
		case 3:
			Shot(TEXT("UnitUpgraded.png"));
			ensure(!Upgrade() && M.Towns()[0].Recruits().Attack==5);
			LeftClick(965,610);
			ensure(M.Stock()==90 && UnitOpen());
			Command(EKeys::Escape);
			break;
		case 4:
			ensure(SelectionOpen() && Subject==ESubject::Hero);
			LeftClick(730,777);
			ensure(M.Leader().Formation.Groups[1].Count==2);
			break;
		case 5:
			Shot(TEXT("UnitSplit.png"));
			LeftClick(954,777);
			ensure(M.Leader().Formation.Groups[0].Count==4);
			ExecuteOrder(EOrder::Pick,0,{});
			break;
		case 6:
			ensure(CityTop==DockTop);
			RightClick(1055,780);
			ensure(UnitOpen());
			break;
		case 7:
			ensure(!Upgrade() && Inspecting && Inspecting->Source==EUnitSource::Garrison);
			RightClick(500,348);
			ensure(!UnitOpen() && CityOpen());
			break;
		case 8: Command(EKeys::G); break;
		case 9: RightClick(957,780); ensure(UnitOpen() && InDialog()); break;
		case 10: Command(EKeys::Escape); ensure(!UnitOpen() && InDialog()); break;
		case 11: Command(EKeys::Escape); ensure(!InTown() && !CityOpen()); break;
		case 12: Command(EKeys::RightMouseButton,Screen(M.Towns()[0].At)); ensure(InTown()); break;
		case 13:
			ensure(InTown() && M.Leader().Retinue==4 && M.Towns()[0].Guard==15);
			Shot(TEXT("UnitCity.png"));
			LeftClick(164,714);
			ensure(M.Towns()[0].Population==2 && Board->Session.Exchange({0,0,true},2));
			break;
		case 14:
			Command(EKeys::Escape);
			Command(EKeys::One);
			break;
		case 15:
			ensure(CitiesAtlas && CitiesAtlas->GetResource() && CitiesAtlas->GetSizeX()==1086 && CitiesAtlas->GetSizeY()==1448);
			ensure(BodySheets.Num()==UE_ARRAY_COUNT(BodySheetSizes));
			for (int Art=UnitArtStart; Art<CastleArtStart; ++Art)
			{
				const int Page=BodySheet(Art);
				const auto& Tile=BodyTiles[Art-UnitArtStart];
				const auto Size=BodySheetSizes[Page];
				ensure(BodySheets.IsValidIndex(Page) && BodySheets[Page] && BodySheets[Page]->GetResource() &&
					BodySheets[Page]->GetSizeX()==Size.X && BodySheets[Page]->GetSizeY()==Size.Y);
				ensure(Tile.Left>=0 && Tile.Top>=0 && Tile.Right<=Size.X && Tile.Bottom<=Size.Y &&
					Tile.Right>Tile.Left && Tile.Bottom>Tile.Top);
			}
			Shot(TEXT("UnitMixed.png"));
			RightClick(950,777);
			break;
		case 16:
		{
			ensure(UnitOpen());
			if (!Inspecting) return;
			const auto Unit=ReadUnit(Board->Session,*Inspecting);
			ensure(Unit && Unit->Tier==2 && Unit->Grades.Num()==5 && Unit->Portrait==UnitArt(0,2) &&
				Unit->Name==TEXT("경비병") && Unit->Stats.Attack==7 && Unit->Stats.Health==46);
			Shot(TEXT("UnitGrades.png"));
			Command(EKeys::Escape);
			break;
		}
		case 17:
			ensure(SelectionOpen() && Subject==ESubject::Hero);
			UE_LOG(LogTemp,Display,TEXT("Unit inspection, upgrade, split, interaction return and mixed tier portraits verified"));
			break;
		}
		return;
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("EWAlertOrders")))
	{
		const auto& M=Board->Session.View();
		static int Stage=0;
		if (!Stage && GetWorld()->GetTimeSeconds()>1)
		{
			ensure(!LastWave && ReadForecast(Board->Session).Active.IsEmpty());
			Board->Session.Submit(EOrder::Pace,1);
			Board->Session.Advance(M.UntilWave()-.25f);
			++Stage;
		}
		else if (Stage==1 && M.Wave()==1)
		{
			ensure(!LastWave && !AlertUntil && ReadForecast(Board->Session).Active.IsEmpty());
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("BeforeInvasion.png"),false,false);
			++Stage;
		}
		else if (Stage==2 && M.Wave()==2)
		{
			const auto Wave=ReadForecast(Board->Session);
			ensure(!Wave.Active.IsEmpty() && LastWave==M.Wave() && AlertUntil>GetWorld()->GetTimeSeconds());
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Invasion.png"),false,false);
			Board->Session.Submit(EOrder::Watch);
			++Stage;
		}
		else if (Stage==3 && GetWorld()->GetTimeSeconds()>AlertUntil)
		{
			ensure(LastWave==M.Wave() && M.HasWatch() && !ReadForecast(Board->Session).Active.IsEmpty());
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("InvasionWatch.png"),false,false);
			Board->Restart();
			++Stage;
		}
		else if (Stage==4)
		{
			ensure(!LastWave && !AlertUntil);
			UE_LOG(LogTemp,Display,TEXT("Active wave only, timed alert, minimap tracking and restart verified"));
			++Stage;
		}
		return;
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("EWCapitalOrders")))
	{
		if (GetWorld()->GetTimeSeconds()<5.f) return;
		static int Step=0;
		if (Step>6) return;
		if (!Step)
		{
			GetGameInstance()->GetSubsystem<UEWRunStateSubsystem>()->AddResource(EEWResourceType::Gold,500);
			ExecuteOrder(EOrder::Pick,0,{});
			if (bPanorama) ExecuteOrder(EOrder::Panorama,0,{});
		}
		else
		{
			const int Stage=Step==6 ? 1 : Step;
			ensure(Board->Session.View().Towns()[0].Population==Stage);
			Board->CheckCapitalStage(Stage);
			if (Step==5)
			{
				Deselect();
				Command(EKeys::LeftMouseButton,Screen(Board->Places[0])-FVector2D(0,106));
				ensure(CityOpen());
			}
			if (Step<=5)
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/(TEXT("Capital")+Num(Stage)+TEXT(".png")),false,false);
			if (Step<5) Command(EKeys::Q);
			else if (Step==5) { Board->Restart(); Deselect(); }
			else UE_LOG(LogTemp,Display,TEXT("Kingdom population stages, wrapped tiles and restart verified"));
		}
		++Step;
		return;
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("EWBranfordOrders")))
	{
		const auto& M=Board->Session.View();
		static int Step=0;
		static double StartX=0;
		auto Click=[&](float X,float Y){ Command(EKeys::LeftMouseButton,FVector2D(X,Y)); };
		auto Shot=[&](FString Name){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/(TEXT("Branford")+Name+TEXT(".png")),false,false); };
		const auto Center=FVector2D(Left,Top)+Screen(M.Towns()[0].At)*Scale;
		const auto Guard=FVector2D(Left,Top)+FVector2D(957,780)*Scale;
		const auto Captain=FVector2D(Left,Top)+FVector2D(416,780)*Scale;
		if (GetWorld()->GetTimeSeconds()<1.f || Step>=20) return;
		switch (Step)
		{
		case 0:
			Shot(TEXT("World"));
			ensure(ArtAtlas && ArtAtlas->GetResource() && CitiesAtlas && CitiesAtlas->GetResource() && BodySheets.Num()==3);
			ensure(PointerAt(Screen(M.Towns()[0].At),M)==EPointer::City);
			ensure(PointerAt({60,139},M)==EPointer::Hero && PlayerOwner->CurrentMouseCursor==EMouseCursor::Custom);
			StartX=Board->Meridian;
			ensure(!BeginMapPress(FVector2D(Left,Top)+MiniCenter*Scale));
			ensure(BeginMapPress(Center));
			TrackMapPress(Center+FVector2D(104,20)*Scale,true);
			ensure(!bPanel);
			break;
		case 1:
			ensure(Board->Meridian<StartX-200 && !bPanel);
			ensure(BeginMapPress(Center));
			TrackMapPress(Center+FVector2D(1,1),true);
			ensure(CityOpen());
			break;
		case 2:
		{
			auto Has=[&](EOrder Action){return Hits.ContainsByPredicate([Action](const FHit& H){return H.Action==Action;});};
			ensure(InTown() && !M.Deputy() && M.Leader().Id==0 && MapHitCount==0);
			ensure(TownViews.Num()==FCity::Families-1 && TownTracks.Num()==FCity::Families);
			for (auto& Pic:TownViews) ensure(Pic && Pic->GetResource());
			for (auto& Track:TownTracks) ensure(Track && Track->bLooping && Track->Duration>20.f);
			ensure(PlayingTown==0);
			if (GetWorld()->AllowAudioPlayback() && !FParse::Param(FCommandLine::Get(),TEXT("NoSound")))
				ensure(TownPlayer && TownPlayer->IsPlaying());
			ensure(!Has(EOrder::Manage) && Has(EOrder::Grow) && Has(EOrder::Wall) && Has(EOrder::Watch) &&
				Has(EOrder::School) && Has(EOrder::CityStack) && Has(EOrder::HeroStack) && Has(EOrder::Assign) && !Has(EOrder::Interact));
			Shot(TEXT("City"));
			Click(1500,112);
			ensure(bTownMuted && PlayingTown==INDEX_NONE && !TownPlayer);
			Click(1500,112);
			ensure(InTown() && PlayingTown==0 && !bTownMuted);
			break;
		}
		case 3:
		{
			ensure(PointerAt({957,780},M)==EPointer::Grab);
			ensure(TroopSlot({920,346})==-2 && TroopSlot({437,346})==-2);
			ensure(UnitHits.Num()==1 && !UnitHits[0].Bounds.IsInsideOrOn({920,346}) && UnitHits[0].Bounds.IsInsideOrOn({957,780}));
			ensure(!Hits.ContainsByPredicate([](const FHit& H){return H.Action==EOrder::Lead || H.Action==EOrder::Pick;}));
			Shot(TEXT("Exchange"));
			ensure(BeginMapPress(Guard));
			Command(EKeys::Q);
			ensure(M.Towns()[0].Population==1);
			TrackMapPress(FVector2D(Left,Top)+FVector2D(760,462)*Scale,true);
			ensure(!Troops && M.Towns()[0].Guard==15 && M.Leader().Retinue==4 && InTown());
			break;
		}
		case 4:
			ensure(BeginMapPress(Guard));
			for (int I=0; I<8; ++I) Command(EKeys::MouseScrollDown);
			TrackMapPress(Captain,false);
			ensure(Troops && Troops->Count==7 && M.Towns()[0].Guard==15);
			ensure(PointerAt({416,780},M)==EPointer::Drop && PointerAt({100,100},M)==EPointer::Blocked);
			break;
		case 5:
			Shot(TEXT("Assign"));
			TrackMapPress(Captain,true);
			ensure(M.Leader().Retinue==11 && M.Towns()[0].Guard==8 && InTown());
			break;
		case 6:
			ensure(BeginMapPress(Captain));
			for (int I=0; I<10; ++I) Command(EKeys::MouseScrollDown);
			TrackMapPress(Guard,true);
			ensure(M.Leader().Retinue==10 && M.Towns()[0].Guard==9);
			break;
		case 7:
			ensure(BeginMapPress(Guard));
			Command(EKeys::RightMouseButton);
			TrackMapPress(Captain,true);
			ensure(M.Towns()[0].Guard==9 && !Troops);
			Command(EKeys::Escape);
			ensure(!InDialog() && !CityOpen() && PlayingTown==INDEX_NONE && !TownPlayer);
			break;
		case 8:
			Click(60,139);
			ensure(SelectionOpen() && Subject==ESubject::Hero && M.Leader().Id==0);
			break;
		case 9:
			ensure(Subject==ESubject::Hero && PointerAt(Screen(M.Towns()[0].At),M)==EPointer::City);
			for (int I=MapHitCount; I<Hits.Num(); ++I)
			{
				const auto Action=Hits[I].Action;
				ensure(Action!=EOrder::Pick && Action!=EOrder::Interact && Action!=EOrder::Visit &&
					Action!=EOrder::CityStack && Action!=EOrder::HeroStack);
			}
			Shot(TEXT("Hero"));
			ExecuteOrder(EOrder::Pick,0,{});
			break;
		case 10:
			ensure(InTown());
			GetGameInstance()->GetSubsystem<UEWRunStateSubsystem>()->AddResource(EEWResourceType::Gold,500);
			break;
		case 11: case 12: case 13: case 14: case 15:
		{
			const int Stage=Step-10;
			ensure(!bRoadManagement && InTown() && M.Towns()[0].Population==Stage && M.Towns()[0].Name==TEXT("브랜포드"));
			ensure(BranfordArt.Num()==5 && BranfordArt[Stage-1] && BranfordArt[Stage-1]->GetName()==TEXT("T_Branford_0")+Num(Stage));
			Shot(Num(Stage));
			if (Stage<5) Click(164,714);
			break;
		}
		case 16:
			Click(107,112);
			ensure(!InTown() && !CityOpen() && PlayingTown==INDEX_NONE);
			Board->Restart();
			Deselect();
			break;
		case 17:
			Click(1564,34);
			ensure(bHelp);
			break;
		case 18:
			Shot(TEXT("Help"));
			Click(975,654);
			ensure(!bHelp);
			ExecuteOrder(EOrder::Pick,0,{});
			break;
		case 19:
			ensure(InTown() && M.Towns()[0].Guard==15);
			Click(800,770);
			ensure(M.Towns()[0].Guard==0 && M.Leader().Retinue==19);
			Command(EKeys::Escape);
			ensure(M.Towns()[0].Population==1 && !bPanel);
			UE_LOG(LogTemp,Display,TEXT("Branford town scene, music, 5 stages, pan, selection, direct assignment, transfer and return verified"));
			break;
		}
		++Step;
		return;
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("EWLegionOrders")))
	{
		const auto& M=Board->Session.View();
		const auto& A=M.Encounter();
		static int Step=0;
		static float Now=0;
		auto Click=[&](float X,float Y){ Command(EKeys::LeftMouseButton,FVector2D(X,Y)); };
		if (!Step && GetWorld()->GetTimeSeconds()>1.f)
		{
			Command(EKeys::Two);
			ensure(!M.Deputy() && M.Leader().Id==0);
			Command(EKeys::One);
			ExecuteOrder(EOrder::Pick,0,FVector2D::ZeroVector);
			++Step;
		}
		else if (Step==1)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("LegionCity.png"),false,false);
			Command(EKeys::G);
			ensure(InDialog());
			Step=12;
		}
		else if (Step==12)
		{
			ensure(BeginMapPress(FVector2D(Left,Top)+FVector2D(957,780)*Scale));
			ensure(Troops && Troops->Count==15 && M.Towns()[0].Guard==15);
			Step=11;
		}
		else if (Step==11)
		{
			TrackMapPress(FVector2D(Left,Top)+FVector2D(416,780)*Scale,true);
			Step=1;
			Command(EKeys::Escape);
			ensure(M.Leader().Retinue>=19);
			ExecuteOrder(EOrder::Regroup,0,{});
			ExecuteOrder(EOrder::Regroup,0,{});
			ensure(M.Leader().Formation.Groups[2].Count>0);
			ExecuteOrder(EOrder::Travel,-1,M.Towns()[1].At);
			++Step;
		}
		else if (Step==2 && A.Stage==EStage::World && M.Map().Known(M.Towns()[1].At))
		{
			if (Subject!=ESubject::EnemyCity)
				ExecuteOrder(EOrder::InspectEnemy,1,{});
			else
			{
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("LegionEnemy.png"),false,false);
				ensure(!Hits.ContainsByPredicate([](const FHit& H){return H.Action==EOrder::Visit || H.Action==EOrder::HeroStack;}));
				Command(EKeys::RightMouseButton,FVector2D(677,785));
				ensure(UnitOpen() && Inspecting->Source==EUnitSource::Garrison);
				Step=14;
			}
		}
		else if (Step==14 && !A.Active())
		{
			ensure(UnitOpen() && !Hits.ContainsByPredicate([](const FHit& H){return H.Action==EOrder::UpgradeUnit;}));
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("LegionEnemyUnit.png"),false,false);
			Command(EKeys::Escape);
			Step=15;
		}
		else if (Step==15 && !A.Active())
		{
			Command(EKeys::RightMouseButton,Screen(M.Towns()[1].At));
			ensure(InDialog() && Interaction->City==1 && Interaction->Hero==M.Leader().Id);
			Step=13;
		}
		else if (Step==13 && !A.Active())
		{
			ensure(PointerAt({1155,683},M)==EPointer::Attack);
			const auto V=ReadSiege(M,*Interaction);
			ensure(V.Attackers.Num()==3 && V.Defenders.Num()==1 && V.Defenders[0].Count==M.Towns()[1].Guard);
			ensure(UnitHits.Num()==4 && UnitHits[0].Bounds.Max.X<800 && UnitHits.Last().Bounds.Min.X>800);
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("LegionSiege.png"),false,false);
			Command(EKeys::RightMouseButton,FVector2D(967,440));
			ensure(UnitOpen() && Inspecting->Source==EUnitSource::Garrison && Inspecting->Index==1 && Inspecting->Stack==0);
			Step=19;
		}
		else if (Step==19)
		{
			ensure(InDialog() && UnitOpen() && Interaction->Hero==0 && Interaction->City==1);
			Command(EKeys::Escape);
			Step=20;
		}
		else if (Step==20)
		{
			ensure(InDialog() && !UnitOpen());
			Click(1155,683);
			ensure(!InDialog() && M.Leader().Goal.Equals(M.Towns()[1].At,1));
			Step=10;
		}
		else if ((Step==2 || Step==10 || Step==14 || Step==15) && A.Stage==EStage::Formation)
		{
			Command(EKeys::RightMouseButton,FVector2D(800,302));
			ensure(UnitOpen() && Inspecting->Source==EUnitSource::Battle);
			Step=16;
		}
		else if (Step==16)
		{
			ensure(UnitOpen() && !Hits.ContainsByPredicate([](const FHit& H){return H.Action==EOrder::UpgradeUnit;}));
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("LegionBattleUnit.png"),false,false);
			Command(EKeys::Escape);
			Step=17;
		}
		else if (Step==17 && A.Stage==EStage::Formation)
		{
			Step=2;
			Now=M.Time();
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("LegionFormation.png"),false,false);
			ensure(PointerAt({800,610},M)==EPointer::Grab);
			Click(800,610);
			ensure(PointerAt({800,180},M)==EPointer::Blocked && PointerAt({488,489},M)==EPointer::Move);
			Click(488,489);
			Click(800,834);
			ensure(M.Leader().Formation.Commander.Equals({148,389},.001) && A.Stage==EStage::Live);
			++Step;
		}
		else if (Step==3 && A.Stage==EStage::Live)
		{
			ensure(PointerAt({800,302},M)==EPointer::Attack);
			Click(370,820);
			ensure(PointerAt({800,302},M)==EPointer::AimSpell);
			ensure(Aim==0);
			++Step;
		}
		else if (Step==4 && A.Elapsed>.8f)
		{
			ensure(Aim==0 && M.Time()==Now);
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("LegionMagic.png"),false,false);
			const int Mana=A.Mana;
			Click(800,302);
			ensure(A.Mana==Mana-15);
			Command(EKeys::W);
			ensure(Aim==1);
			Command(EKeys::RightMouseButton);
			Click(1500,810);
			ensure(A.Speed==4);
			++Step;
		}
		else if (Step==5 && A.Stage==EStage::Live)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("LegionCast.png"),false,false);
			++Step;
		}
		else if (Step==6 && A.Stage==EStage::Result)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("LegionResult.png"),false,false);
			Click(1310,826);
			ensure(M.Time()==Now && !A.Active() && M.Towns()[1].Friendly);
			ensure(M.Deputy() && M.Deputy()->Id==1 && M.Deputy()->Retinue==0);
			ExecuteOrder(EOrder::Pick,1,{});
			Step=21;
		}
		else if (Step==21)
		{
			ensure(InTown() && Interaction->City==1 && M.Chosen()==1 && PlayingTown==1);
			if (M.FrontEnabled())
			{
				ensure(ReadFront(M).Sources.Num()==2 && M.Owned()==2);
				UE_LOG(LogTemp,Display,TEXT("Captured city joins the front verified"));
			}
			ensure(UnitHits.Num()==1 && UnitHits[0].Target.Index==1);
			ensure(Hits.ContainsByPredicate([](const FHit& Hit){return Hit.Action==EOrder::HeroStack && Hit.Index==0;}));
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("LegionMoonwell.png"),false,false);
			Command(EKeys::Escape);
			ensure(!InTown() && PlayingTown==INDEX_NONE);
			ExecuteOrder(EOrder::Pick,0,{});
			Step=22;
		}
		else if (Step==22)
		{
			ensure(InTown() && !Interaction && PlayingTown==0 && M.Chosen()==0 && M.Leader().Id==0);
			ensure(UnitHits.Num()==1 && UnitHits[0].Target.Index==0);
			ensure(!Hits.ContainsByPredicate([](const FHit& H){return H.Action==EOrder::Visit || H.Action==EOrder::HeroStack ||
				H.Action==EOrder::CityStack || H.Action==EOrder::Assign;}));
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("RemoteTown.png"),false,false);
			const int Wall=M.Towns()[0].Fort;
			const auto Goal=M.Leader().Goal;
			Command(EKeys::B);
			ensure(M.Towns()[0].Fort==Wall+1 && M.Leader().Goal==Goal);
			Command(EKeys::Escape);
			OpenInteraction(0);
			Step=7;
		}
		else if (Step==7)
		{
			ensure(Interaction && Interaction->Hero==0 && Interaction->City==0);
			ensure(!Hits.ContainsByPredicate([](const FHit& Hit){return Hit.Action==EOrder::Lead ||
				(Hit.Action==EOrder::Visit && Hit.Index!=0) || Hit.Action==EOrder::HeroStack;}));
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("LegionLeonOnly.png"),false,false);
			Command(EKeys::Two);
			ensure(M.Leader().Id==0 && InDialog());
			const auto Home=FVector2D(Left,Top)+FVector2D(957,780)*Scale;
			ensure(!BeginMapPress(Home) && !Troops);
			Command(EKeys::Escape);
			++Step;
		}
		else if (Step==8)
		{
			Click(60,236);
			ensure(M.Leader().Id==1);
			OpenInteraction(0);
			++Step;
		}
		else if (Step==9)
		{
			const auto Origin=FVector2D(Left,Top);
			const auto Garrison=Origin+FVector2D(957,780)*Scale;
			const auto Serin=Origin+FVector2D(416,780)*Scale;
			ensure(Interaction && Interaction->Hero==1 && Interaction->City==0);
			ensure(!Hits.ContainsByPredicate([](const FHit& Hit){return Hit.Action==EOrder::Lead ||
				(Hit.Action==EOrder::HeroStack && Hit.Index!=1) || Hit.Action==EOrder::Visit;}));
			if (!M.Towns()[0].Guard)
			{
				ensure(BeginMapPress(Garrison));
				ensure(!Troops);
				return;
			}
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("LegionSerinOnly.png"),false,false);
			const int Before=M.Towns()[0].Guard;
			const int LeonCount=M.Deputy()->Retinue;
			ensure(BeginMapPress(Garrison));
			TrackMapPress(Serin,true);
			ensure(M.Leader().Id==1 && M.Leader().Retinue==FMath::Min(Before,M.Leader().Capacity()));
			ensure(BeginMapPress(Serin));
			TrackMapPress(Garrison,true);
			ensure(M.Towns()[0].Guard==Before && M.Leader().Retinue==0 && M.Deputy()->Retinue==LeonCount);
			ensure(Board->Session.Submit(EOrder::Lead,0));
			Step=18;
		}
		else if (Step==18)
		{
			ensure(!InDialog() && !Troops && M.Leader().Id==0);
			UE_LOG(LogTemp,Display,TEXT("Siege roster, live battle, independent hero-city pairs and stale order cancellation verified"));
			Step=-1;
			if (M.FrontEnabled())
			{
				Command(EKeys::V);
				Board->Session.Advance(M.UntilWave()+1);
				ensure(FrontOpen() && M.Front().Stage==ERoundStage::Draft && M.Front().Levy[1]>0);
				Step=23;
			}
		}
		else if (Step==23)
		{
			ensure(FrontOpen() && ReadFront(M).Sources.Num()==2);
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("FrontAfterSiege.png"),false,false);
			ExecuteOrder(EOrder::RoundNext,-1,{});
			ensure(M.Front().Units.ContainsByPredicate([](const auto& U){return U.Origin==1;}));
			UE_LOG(LogTemp,Display,TEXT("Two-city levy after siege verified"));
			Step=-1;
		}
		return;
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("EWFogOrders")))
	{
		const auto& M = Board->Session.View();
		static int Step = 0;
		if (Step==0 && GetWorld()->GetTimeSeconds()>1.f)
		{
			Command(EKeys::LeftMouseButton,Screen(M.Towns()[0].At));
			++Step;
		}
		else if (Step==1)
		{
			ensure(M.Links().IsEmpty() && M.Marches().IsEmpty() && RouteLabel(M,0,6)==TEXT("서쪽"));
			Command(EKeys::LeftMouseButton,FVector2D(720,810));
			ensure(Draft.Destination==2 && RouteLabel(M,0,2)==TEXT("남동쪽"));
			++Step;
		}
		else if (Step==2)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("FogOrders.png"),false,false);
			Command(EKeys::LeftMouseButton,FVector2D(1414,743));
			ensure(M.Marches().Num()==1 && M.Marches()[0].To==2 && !M.Map().Known(M.Towns()[2].At));
			Board->Session.Submit(EOrder::Pace,2);
			++Step;
		}
		else if (Step==3 && M.Time()>2.f && !M.Marches().IsEmpty())
		{
			Command(EKeys::LeftMouseButton,Screen(M.Location(M.Marches()[0])));
			ensure(SelectedColumn() && !M.Map().Known(M.Towns()[2].At));
			++Step;
		}
		else if (Step==4)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("FogColumn.png"),false,false);
			Command(EKeys::E);
			ensure(SelectedColumn() && SelectedColumn()->Halted);
			Command(EKeys::LeftMouseButton,FVector2D(1550,DockTop+25));
			++Step;
		}
		else if (Step==5 && M.UntilWave()<=9.f)
		{
			ensure(M.MainReport().IsSet() && M.MainReport()->From==INDEX_NONE && M.MainReport()->Troops==12);
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("InvasionNotice.png"),false,false);
			Command(EKeys::LeftMouseButton,Screen(M.Location(M.Marches()[0])));
			Command(EKeys::E);
			++Step;
		}
		else if (Step==6 && M.Adjacent(0,2))
		{
			ensure(M.BuiltRoads().IsEmpty() && RouteLabel(M,0,2)==M.Towns()[2].Name);
			UE_LOG(LogTemp,Display,TEXT("Fog dispatch, interception warning and discovery verified"));
			++Step;
		}
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("EWMapOrders")))
	{
		const auto& M = Board->Session.View();
		const float T = GetWorld()->GetTimeSeconds();
		static int Step = 0;
		static FVector2D Before;
		const FVector2D Center(Board->Meridian,Board->CenterY);
		auto Key = [&](FKey K,EInputEvent Event)
		{
			PlayerOwner->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,Event,Event==IE_Pressed ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
		};
		if (T>.8f && Step==0)
		{
			ensure(!bPanel && Center.Equals(M.Towns()[0].At,1.));
			Command(EKeys::LeftMouseButton,Screen(M.Towns()[0].At));
			ensure(bPanel);
			Key(EKeys::W,IE_Pressed);
			Key(EKeys::A,IE_Pressed);
			Before=Center;
			++Step;
		}
		else if (T>1.25f && Step==1)
		{
			ensure(Center.X<Before.X && Center.Y<Before.Y && M.Towns()[0].Fort==0 && M.Stock()==150);
			Key(EKeys::W,IE_Released);
			Key(EKeys::A,IE_Released);
			Key(EKeys::S,IE_Pressed);
			Key(EKeys::D,IE_Pressed);
			Before=Center;
			++Step;
		}
		else if (T>1.8f && Step==2)
		{
			ensure(Center.X>Before.X && Center.Y>Before.Y);
			Key(EKeys::S,IE_Released);
			Key(EKeys::D,IE_Released);
			Command(EKeys::LeftMouseButton,FVector2D(320,425));
			ensure(!bPanel);
			Command(EKeys::RightMouseButton,MiniCenter);
			Command(EKeys::LeftMouseButton,MiniCenter+FVector2D(60,-30));
			++Step;
		}
		else if (T>2.25f && Step==3)
		{
			ensure(Center.Equals(FVector2D(M.Towns()[0].At.X,0)+FVector2D(60,-30)*(FGlobe::Circumference/MiniWidth),1.) && M.Phase()==EPhase::Ready && !bPanel);
			Key(EKeys::Home,IE_Pressed);
			++Step;
		}
		else if (T>2.7f && Step==4)
		{
			Key(EKeys::Home,IE_Released);
			ensure(Screen(M.Towns()[0].At).Equals(FVector2D(800,450),1) && !bPanel);
			UE_LOG(LogTemp,Display,TEXT("Frontier camera, minimap and city dismissal verified"));
			++Step;
		}
	}
	// Distant destinations are now outside the starting viewport. Move the
	// camera before exercising the same screen-space hit regions as a player.
	auto Frame = [&](FVector2D Target) {
		if (Screen(Target).Equals(FVector2D(800,450),2.)) return true;
		CastChecked<AEWFrontierController>(PlayerOwner)->LookAtMap(Target);
		return false;
	};
	if (FParse::Param(FCommandLine::Get(),TEXT("EWLineOrders")))
	{
		const auto& M = Board->Session.View();
		if (M.Phase()==EPhase::Ready && GetWorld()->GetTimeSeconds()>1 && Frame(M.Towns()[1].At))
			Command(EKeys::RightMouseButton,Screen(M.Towns()[1].At));
		if (M.Time()>5 && M.Time()<6.1f && !M.Towns()[0].Repeat.IsSet())
		{
			if (!Frame(M.Towns()[0].At)) return;
			if (!bPanel) Command(EKeys::LeftMouseButton,Screen(M.Towns()[0].At));
			else
			{
				ensure(Draft.Source==0 && Draft.Destination==1 && Draft.Count==10);
				Command(EKeys::LeftMouseButton,FVector2D(958,782));
				Command(EKeys::LeftMouseButton,FVector2D(1010,782));
				Command(EKeys::LeftMouseButton,FVector2D(1010,782));
				ensure(Draft.Count==3);
				Command(EKeys::LeftMouseButton,FVector2D(1414,800));
				ensure(M.Towns()[0].Repeat.IsSet() && M.Marches().Num()==1 && M.Marches()[0].Troops==3);
			}
		}
		if (M.Time()>6.1f && bPanel && M.Towns()[0].Repeat.IsSet())
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("AutoMuster.png"),false,false);
			const int Sent = M.Marches().Num();
			Command(EKeys::LeftMouseButton,FVector2D(1514,798));
			ensure(!M.Towns()[0].Repeat.IsSet() && Sent==M.Marches().Num());
			Command(EKeys::LeftMouseButton,FVector2D(1550,CityTop+25));
		}
		static bool bField = false;
		if (!bField && M.Marches().ContainsByPredicate([](const FColumn& G){
			return G.Friendly && G.Combat==FColumn::ECombat::Field && G.Health()<G.MaxHealth();
		}))
		{
			bField = true;
			ensure(!M.Towns()[0].Besieged && !M.Towns()[1].Besieged);
			UE_LOG(LogTemp,Display,TEXT("Recruits trading blows on road at %.1fs"),M.Time());
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Frontline.png"),false,false);
		}
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("EWGlobeOrders")))
	{
		const auto& M = Board->Session.View();
		const auto& West = M.Towns().Last();
		TArray<const FColumn*> Allies;
		for (const auto& G : M.Marches()) if (G.Friendly) Allies.Add(&G);
		if (M.Phase()==EPhase::Ready && GetWorld()->GetTimeSeconds()>1)
		{
			if (!Frame(FGlobe::Canonical(West.At+FVector2D(2200,0)))) return;
			const auto Target = Screen(West.At);
			ensure(Target.X>0 && Target.X<Screen(M.Towns()[0].At).X);
			// Deprojection truncates pixel coordinates. Use the closest physical pixel.
			Command(EKeys::RightMouseButton,FVector2D(FMath::RoundToDouble(Left+Target.X*Scale)-Left,
				FMath::RoundToDouble(Top+Target.Y*Scale)-Top)/Scale);
		}
		if (M.Time()>7 && M.Time()<10 && Allies.IsEmpty() && M.Leader().At.Equals(M.Leader().Goal,1.))
		{
			ensureMsgf(M.Adjacent(0,6) && FGlobe::Distance(M.Leader().At,West.At)<10.,TEXT("Scouting at %s expected %s"),*M.Leader().At.ToString(),*West.At.ToString());
			if (Subject==ESubject::EnemyCity) Command(EKeys::LeftMouseButton,FVector2D(1378,733));
			else if (Draft.Source<0) Command(EKeys::LeftMouseButton,Screen(West.At)+FVector2D(46,-10));
			else
			{
				Command(EKeys::LeftMouseButton,FVector2D(1414,743));
				ensure(Board->Session.Dispatch(6,2));
			}
		}
		if (Allies.Num()==2 && !Allies[0]->Halted && Allies[0]->Progress>.6)
		{
			const auto& G = *Allies[0];
			if (!Frame(FGlobe::Along(M.Towns()[0].At,West.At,.6))) return;
			ensure(G.To==6 && M.Location(G).X>8000 && Screen(M.Location(G)).X<Screen(M.Towns()[0].At).X);
			const auto P = Screen(M.Location(G));
			Command(EKeys::LeftMouseButton,P);
			ensure(SelectedColumn()==Allies[1]);
			Command(EKeys::LeftMouseButton,P);
			ensure(SelectedColumn()==&G);
			Command(EKeys::E);
			ensure(G.Halted && !Allies[1]->Halted);
			UE_LOG(LogTemp,Display,TEXT("Globe crossing verified at %.1f"),M.Location(G).X);
		}
	}
	// Optional development smoke run through the same hit regions as player input.
	if (FParse::Param(FCommandLine::Get(),TEXT("EWFrontierOrders")))
	{
		auto& M = Board->Session.View();
		static bool bScouting = false;
		if (bScouting)
		{
			if (!Frame(M.Towns()[1].At)) return;
			Command(EKeys::RightMouseButton,Screen(M.Towns()[1].At)-FVector2D(155,0));
			bScouting = false;
			return;
		}
		if (M.Phase()==EPhase::Ready && GetWorld()->GetTimeSeconds()>1)
		{
			if (Subject!=ESubject::Hero && !bPanel && GetWorld()->GetTimeSeconds()<1.25f)
			{
				Command(EKeys::LeftMouseButton,Screen(M.Leader().At));
				ensure(Subject==ESubject::Hero && M.Phase()==EPhase::Ready);
				return;
			}
			if (Subject==ESubject::Hero && bPanel)
			{
				if (GetWorld()->GetTimeSeconds()<1.25f) return;
				if (FParse::Param(FCommandLine::Get(),TEXT("EWFrontierPreview")))
					FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("HeroPanel.png"),false,false);
				Command(EKeys::LeftMouseButton,FVector2D(60,139));
				ensure(Subject==ESubject::Hero);
				Command(EKeys::LeftMouseButton,FVector2D(1550,DockTop+25));
				ensure(!bPanel);
				return;
			}
			if (!bPanel)
			{
				if (GetWorld()->GetTimeSeconds()<1.6f) return;
				ensure(Screen(M.Towns()[0].At).Equals(FVector2D(800,450),1));
				Command(EKeys::LeftMouseButton,Screen(M.Towns()[0].At));
				ensure(bPanel);
				return;
			}
			ensure(Screen(M.Towns()[0].At).Equals(FVector2D(800,450),1));
			Command(EKeys::RightMouseButton,FVector2D(450,754));
			ensure(M.Phase()==EPhase::Ready);
			if (!bRoadManagement)
			{
				Command(EKeys::LeftMouseButton,FVector2D(816,673));
				ensure(bRoadManagement);
				return;
			}
			Command(EKeys::LeftMouseButton,FVector2D(1046,737));
			Command(EKeys::LeftMouseButton,FVector2D(450,754));
			ensure(CityOpen() && bRoadManagement && Draft.Source==0 && Draft.Destination==1 && M.Marches().IsEmpty());
			bScouting = true;
		}
		if (M.Time()>4.f && M.Time()<5.2f && M.Map().Known(M.Towns()[1].At) && (!bPanel || bRoadManagement))
		{
			if (!Frame(M.Towns()[0].At)) return;
			if (!bPanel) Command(EKeys::LeftMouseButton,Screen(M.Towns()[0].At));
			else
			{
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("MusterManage.png"),false,false);
				Command(EKeys::LeftMouseButton,FVector2D(666,673));
			}
			ensure(!bRoadManagement && Subject==ESubject::City);
			return;
		}
		static bool bStaged = false;
		if (M.Time()>5.2f && M.Marches().IsEmpty() && !M.Towns()[1].Friendly)
		{
			ensure(M.Map().Known(M.Towns()[1].At));
			if (Subject==ESubject::EnemyCity)
			{
				if (FParse::Param(FCommandLine::Get(),TEXT("EWFrontierPreview")))
					FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("EnemyCity.png"),false,false);
				Command(EKeys::LeftMouseButton,FVector2D(1378,733));
				ensure(Draft.Source==0 && Draft.Destination==1 && M.Marches().IsEmpty());
				bStaged = true;
				UE_LOG(LogTemp,Display,TEXT("Enemy inspection and explicit staging verified"));
			}
			else if (!bStaged)
			{
				if (!Frame(FGlobe::Along(M.Towns()[1].At,M.Camps()[0].At,.5))) return;
				if (FParse::Param(FCommandLine::Get(),TEXT("EWFrontierPreview")))
					FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("WaveOrders.png"),false,false);
				ensure(Draft.Source==0 && !M.Towns()[0].Repeat.IsSet());
				const int GoldBefore = M.Stock();
				Command(EKeys::LeftMouseButton,Screen(M.Towns()[1].At));
				ensure(Subject==ESubject::EnemyCity && SubjectId==1 && Draft.Source<0 && M.Chosen()==0);
				Command(EKeys::Q);
				Command(EKeys::B);
				ensure(M.Stock()==GoldBefore && M.Marches().IsEmpty());
			}
			else
			{
				if (FParse::Param(FCommandLine::Get(),TEXT("EWFrontierPreview")))
					FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("ScoutDraft.png"),false,false);
				const int Count = 8;
				const int Available = M.Towns()[0].Guard;
				const int Adjustments = Draft.Count-Count;
				for (int I=0; I<Adjustments; ++I) Command(EKeys::LeftMouseButton,FVector2D(1010,782));
				ensure(Draft.Count==Count && Available>Count);
				Command(EKeys::LeftMouseButton,FVector2D(1414,743));
				ensure(M.Towns()[0].Guard==Available-Count && !M.Towns()[0].Repeat.IsSet());
				ensure(M.Marches().Num()==1 && M.Marches()[0].Troops==Count);
				Command(EKeys::RightMouseButton,Screen(M.Camps()[0].At));
			}
		}
		const auto* March = M.Marches().FindByPredicate([](const FColumn& G){return G.Friendly;});
		if (March && M.Time()>7.4f && M.Time()<8.9f && !March->Halted)
		{
			if (Subject!=ESubject::Column)
			{
				if (!Frame(FGlobe::Along(M.Towns()[0].At,M.Towns()[1].At,.45))) return;
				Command(EKeys::LeftMouseButton,Screen(M.Location(*March)));
				ensure(SelectedColumn()==March && !March->Halted);
				return;
			}
			const auto* Stop=Hits.FindByPredicate([&](const FHit& H){
				return H.Action==EOrder::Hold && H.Index==March->Id && H.Box.GetCenter().Y>=DockTop;
			});
			if (!ensure(Stop)) return;
			Command(EKeys::LeftMouseButton,Stop->Box.GetCenter());
			ensure(March->Halted);
		}
		if (March && M.Time()>=8.9f && March->Halted)
		{
			if (FParse::Param(FCommandLine::Get(),TEXT("EWFrontierPreview")))
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("ScoutHalted.png"),false,false);
			Command(EKeys::E);
			ensure(!March->Halted);
		}
		if (M.Towns()[1].Besieged && M.Towns()[1].Health<M.Towns()[1].MaxHealth() && FParse::Param(FCommandLine::Get(),TEXT("EWFrontierPreview")))
		{
			static bool bSiege = false;
			if (!bSiege)
			{
				bSiege = true;
				ensure(SelectedColumn() && SelectedColumn()->Attacking());
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("SiegePanel.png"),false,false);
			}
		}
		if (M.Time()>10 && M.Chosen()==0 && M.Towns()[1].Friendly)
		{
			if (!Frame(M.Towns()[1].At)) return;
			Command(EKeys::LeftMouseButton,Screen(M.Towns()[1].At)+FVector2D(0,38));
			ensure(bPanel && Subject==ESubject::City && M.Chosen()==1);
			ensure(M.Towns()[0].Population==2 && M.BuiltRoads().Num()==1);
			ensure(M.Marches().IsEmpty());
			ensure(M.Leader().Gear==1 && !M.Map().Known(M.Towns()[3].At));
			UE_LOG(LogTemp,Display,TEXT("Frontier HUD scouting and manual dispatch verified"));
		}
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("EWFrontierPreview")) && GetWorld()->GetTimeSeconds()>13.f)
	{
		static bool bRequested = false;
		if (!bRequested)
		{
			bRequested = true;
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Frontier.png"),false,false);
		}
	}
}
#endif
