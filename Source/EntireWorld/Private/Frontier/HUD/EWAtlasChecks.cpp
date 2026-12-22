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
	using Panel=HUD::FRealmPanel;
	const int Target=M.Provinces.Slot(EProvince::Night,2);
	const int Town=M.Provinces.Slot(EProvince::Ocean,2);
	switch (++Step)
	{
	case 500: ensure(M.Title && RealmUI.Targets.Num()==3); break;
	case 502: ensure(M.Title); Capture(TEXT("AtlasTitle.png")); break;
	case 503: Hit(RA::NewRun); break;
	case 505:
		if (!ensure(!M.Title && M.Cities.Num()==WorldCityCount && M.Owned()==1))
		{
			FPlatformMisc::RequestExit(false);
			return;
		}
		for (int I=1;I<M.Cities.Num();++I) ensure(Atlas::HasArt(M.Cities[I].Family)==(I>=Atlas::First));
		Hit(RA::Ledger);
		break;
	case 506: Hit(RA::Province,int(EProvince::Night)); break;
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
		Look(M.Cities[Town].At);
		break;
	case 512:
	case 513:
	{
		const auto P=Screen(M.Cities[Town].At);
		RealmInput(EKeys::LeftMouseButton,FVector2D(P.X,P.Y-116));
		break;
	}
	case 515:
		ensure(RealmUI.Page==RP::City && RealmUI.City==Town);
		Capture(TEXT("AtlasEnemy.png"));
		Hit(RA::Map);
		for (int K=0;K<KeepsPerProvince;++K) M.Liberate(M.Provinces.Slot(EProvince::Ocean,K));
		ensure(M.Held(EProvince::Ocean)==3 && M.Held(EProvince::Night)==0);
		M.RewardTime=0;
		M.Leaders[0].At=M.Approach(Town,M.Leaders[0].At);
		RealmUI={};
		RealmUI.FocusTown=true;
		RealmUI.City=Town;
		break;
	case 517:
		Capture(TEXT("AtlasMap.png")); Hit(RA::OpenCity);
		break;
	case 519:
		ensure(RealmUI.Page==RP::City && RealmUI.City==Town);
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
		H.At=FRealmGlobe::Canonical(M.Sites[Id].At+FVector2D(800,0));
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
		for (auto Kind:{EWonder::Hart,EWonder::Crown,EWonder::Nest,EWonder::Observatory,EWonder::Lantern}) H.Gifts|=1u<<int(Kind);
		H.Army.Put(0,{1,4,6}); H.Army.Put(1,{3,5,6}); H.Army.Put(2,{4,5,6});
		H.Army.Put(3,{1,3,5});
		break;
	}
	case 532:
	{
		TSet<int> Ids;
		for (const auto& T:RealmUI.Targets) if (T.Action==RA::Item) Ids.Add(T.A);
		ensure(Ids.Num()==3+int(EDiscovery::None)+2*WorldCityCount+FMath::CountBits(M.Leaders[0].Gifts));
		Hit(RA::Item,Panel::RelicId(WorldCityCount-1));
		break;
	}
	case 533: ensure(RealmUI.Item==Panel::RelicId(WorldCityCount-1)); Hit(RA::Item,Panel::SpellId(WorldCityCount-1)); break;
	case 534: ensure(RealmUI.Item==Panel::SpellId(WorldCityCount-1)); Hit(RA::Item,Panel::GearId(EDiscovery::Orchard)); break;
	case 536:
		ensure(RealmUI.Page==RP::Character && RealmUI.Item==Panel::GearId(EDiscovery::Orchard));
		Capture(TEXT("AtlasInventory.png")); Hit(RA::Back);
		break;
	case 537:
	{
		auto& H=M.Leaders[0];
		H.At=FRealmGlobe::Canonical(M.Cities[Target].At+FVector2D(1050,0));
		H.RefreshMovement();
		H.Equipment=H.Spells=0; H.Relics=H.Gifts=0; H.Fang=H.EchoBell=false;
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
	case 552: ensure(M.Title && RealmUI.Targets.Num()==3); break;
	case 553: Hit(RA::NewRun); break;
	case 554:
		ensure(M.Cities.Num()==WorldCityCount && M.Owned()==1 && !M.UnionMask() && M.Round==1);
		Hit(RA::Ledger); break;
	case 555: Hit(RA::Province,int(EProvince::Crown)); break;
	case 556: Capture(TEXT("AtlasCrown.png")); Hit(RA::Province,int(EProvince::March)); break;
	case 557:
		M.Territory.Reveal(M.Cities[2].At,1200);
		break;
	case 558: Hit(RA::Locate,2); break;
	case 559:
		ensure(RealmUI.Page==RP::Map && RealmUI.FocusTown && RealmUI.City==2);
		ensure(FRealmGlobe::Distance({Board->Meridian,Board->CenterY},M.Cities[2].At)<1.);
		Capture(TEXT("AtlasWorld.png")); break;
	case 560:
		UE_LOG(LogTemp,Display,TEXT("EWAtlasChecks completed. Single world, regions, siege, discovery, inventory and restart verified."));
		FPlatformMisc::RequestExit(false); break;
	}
}
#endif
