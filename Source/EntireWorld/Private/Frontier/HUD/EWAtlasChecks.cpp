#include "EW/Frontier/EWFrontierBoard.h"
#include "Engine/Texture2D.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
void AEWFrontierHUD::AtlasChecks()
{
	using namespace EW::Frontier;
	using RA=HUD::ERealmAction;
	using RP=HUD::ERealmPage;
	auto& M=Board->Realm.GetValue();
	static int Step=499;
	if (M.Transition.Active()) { M.Tick(3); return; }
	auto Capture=[](const TCHAR* Name){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name,false,false); };
	auto Hit=[&](RA Action,int Id=INDEX_NONE)
	{
		for (const auto& T:RealmUI.Targets)
			if (T.Action==Action && (Id==INDEX_NONE || T.A==Id))
			{
				RealmInput(EKeys::LeftMouseButton,T.Bounds.GetCenter());
				return;
			}
		ensureAlwaysMsgf(false,TEXT("Atlas HUD missing action %d/%d at %d"),int(Action),Id,Step);
	};
	auto Look=[&](FVector2D At){ CastChecked<AEWFrontierController>(PlayerOwner)->LookAtMap(At); };
	constexpr int Target=6;
	switch (++Step)
	{
	case 500: ensure(M.Title); Hit(RA::Region,int(ERealmRegion::Atlas)); break;
	case 502: ensure(Board->RegionChoice==ERealmRegion::Atlas); Capture(TEXT("AtlasTitle.png")); break;
	case 503: Hit(RA::NewRun); break;
	case 505:
		if (!ensure(!M.Title && M.Cities.Num()==7 && M.Provinces.Left!=M.Provinces.Right))
		{
			FPlatformMisc::RequestExit(false);
			return;
		}
		for (int I=1;I<M.Cities.Num();++I) ensure(Atlas::HasArt(M.Cities[I].Family));
		Hit(RA::Ledger);
		break;
	case 507:
		ensure(RealmUI.Page==RP::Ledger);
		Capture(TEXT("AtlasFronts.png"));
		Hit(RA::InspectUnit,Target);
		break;
	case 509:
		ensure(RealmUI.Page==RP::InspectUnit && RealmUI.UnitCity==Target && RealmUI.UnitTier==5);
		Capture(TEXT("AtlasInspect.png")); Hit(RA::Back);
		break;
	case 510:
		ensure(RealmUI.Page==RP::Ledger); Hit(RA::Back);
		for (const auto& City:M.Cities) M.Territory.Reveal(City.At,4300);
		Look(M.Cities[4].At);
		break;
	case 512:
	case 513:
	{
		const auto P=Screen(M.Cities[4].At);
		RealmInput(EKeys::LeftMouseButton,FVector2D(P.X,P.Y-116));
		break;
	}
	case 515:
		ensure(RealmUI.Page==RP::City && RealmUI.City==4);
		Capture(TEXT("AtlasEnemy.png"));
		Hit(RA::Map);
		for (int City:{1,3,4}) M.Liberate(City);
		ensure(M.Held(M.Provinces.Left)==3 && M.Held(M.Provinces.Right)==0);
		M.RewardTime=0;
		M.Leaders[0].At=M.Approach(4,M.Leaders[0].At);
		RealmUI={};
		RealmUI.FocusTown=true;
		RealmUI.City=4;
		break;
	case 517:
		Capture(TEXT("AtlasMap.png")); Hit(RA::OpenCity);
		break;
	case 519:
		ensure(RealmUI.Page==RP::City && RealmUI.City==4);
		Capture(TEXT("AtlasTown.png")); Hit(RA::Ledger);
		break;
	case 521:
		ensure(RealmUI.Page==RP::Ledger);
		Capture(TEXT("AtlasLedger.png")); Hit(RA::Back);
		break;
	case 522: ensure(RealmUI.Page==RP::City); Hit(RA::Magic); break;
	case 524:
		ensure(RealmUI.Page==RP::Magic); Capture(TEXT("AtlasSpell.png")); Hit(RA::Map);
		break;
	case 525:
	{
		const int Id=M.Sites.IndexOfByPredicate([](const auto& S){return S.Discovery==EDiscovery::Hunt;});
		if (!ensure(M.Sites.IsValidIndex(Id))) { FPlatformMisc::RequestExit(false); break; }
		RealmUI={};
		RealmUI.Hero=RealmUI.ActiveHero=0;
		auto& H=M.Leaders[0];
		H.At=FGlobe::Canonical(M.Sites[Id].At+FVector2D(800,0));
		M.RevealField(); Look(M.Sites[Id].At);
		ensure(M.Explore(0,Id));
		M.Tick(4);
		break;
	}
	case 527:
		ensure(M.EncounterHero==0 && RealmUI.Page==RP::Encounter);
		Capture(TEXT("AtlasJourney.png")); Hit(RA::Choose,1);
		break;
	case 529:
		ensure(M.Leaders[0].Equipped(EDiscovery::Hunt));
		Capture(TEXT("AtlasReward.png")); Hit(RA::Reward);
		break;
	case 530:
	{
		auto& H=M.Leaders[0];
		H.Equipment=(1<<int(EDiscovery::None))-1;
		H.Relics=H.Spells=(1<<M.Cities.Num())-1;
		H.EchoBell=H.Fang=true;
		H.Army.Put(0,{1,4,6}); H.Army.Put(1,{3,5,6}); H.Army.Put(2,{4,5,6});
		H.Army.Put(3,{1,3,5});
		break;
	}
	case 532:
	{
		TSet<int> Ids;
		for (const auto& T:RealmUI.Targets) if (T.Action==RA::Item) Ids.Add(T.A);
		ensure(Ids.Num()==29);
		Hit(RA::Item,16);
		break;
	}
	case 533: ensure(RealmUI.Item==16); Hit(RA::Item,26); break;
	case 534: ensure(RealmUI.Item==26); Hit(RA::Item,30+int(EDiscovery::Orchard)); break;
	case 536:
		ensure(RealmUI.Page==RP::Character && RealmUI.Item==30+int(EDiscovery::Orchard));
		Capture(TEXT("AtlasInventory.png")); Hit(RA::Back);
		break;
	case 537:
	{
		auto& H=M.Leaders[0];
		H.At=FGlobe::Canonical(M.Cities[Target].At+FVector2D(1050,0));
		H.RefreshMovement();
		H.Equipment=H.Spells=0; H.Relics=0; H.Fang=H.EchoBell=false;
		M.RewardTime=0;
		Look(M.Cities[Target].At);
		RealmUI={}; RealmUI.Hero=RealmUI.ActiveHero=0;
		break;
	}
	case 539:
	{
		const auto P=Screen(M.Cities[Target].At);
		RealmInput(EKeys::RightMouseButton,FVector2D(P.X,P.Y-116));
		break;
	}
	case 541:
		ensure(RealmUI.Page==RP::Assault && RealmUI.City==Target);
		Capture(TEXT("AtlasSiege.png")); Hit(RA::Assault); M.Tick(4);
		break;
	case 543:
		if (!ensure(M.Phase==ERoundStage::Draft && M.DayBattle && M.DayBattle->Gate==Target))
		{
			FPlatformMisc::RequestExit(false);
			return;
		}
		Capture(TEXT("AtlasDraft.png")); Hit(RA::BeginFight); M.Tick(4.6f);
		break;
	case 545:
		ensure(M.Phase==ERoundStage::Fight);
		Capture(TEXT("AtlasBattle.png")); M.Tick(1.8f);
		break;
	case 547:
		Capture(TEXT("AtlasClash.png")); M.Tick(75);
		break;
	case 549:
		ensure(M.Phase==ERoundStage::Report);
		Capture(TEXT("AtlasResult.png"));
		break;
	case 551:
		RealmNewGame(true); break;
	case 552: Hit(RA::Region,int(ERealmRegion::Crown)); break;
	case 553: Hit(RA::NewRun); break;
	case 554:
		ensure(M.Cities.Num()==7 && M.Provinces.Right==EProvince::Crown);
		Hit(RA::Ledger); break;
	case 555:
		Capture(TEXT("AtlasCrown.png")); RealmNewGame(true); break;
	case 556: Hit(RA::Region,int(ERealmRegion::World)); break;
	case 557: Hit(RA::NewRun); break;
	case 558:
		ensure(M.Cities.Num()==7 && Atlas::HasArt(M.Cities[1].Family)!=Atlas::HasArt(M.Cities[2].Family));
		Hit(RA::Ledger); break;
	case 559: Capture(TEXT("AtlasWorld.png")); break;
	case 560:
		UE_LOG(LogTemp,Display,TEXT("EWAtlasChecks completed. Map, regions, siege, discovery, inventory and three seven-city modes verified."));
		FPlatformMisc::RequestExit(false); break;
	}
}
#endif
