#include "EW/Frontier/EWFrontierBoard.h"
#include "Engine/Texture2D.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
void AEWFrontierHUD::WonderChecks()
{
	using namespace EW::Frontier;
	using A=HUD::ERealmAction;
	using P=HUD::ERealmPage;
	using O=FRealmObject;
	using K=EWonder;
	auto& M=Board->Realm.GetValue();
	static int Step=0;
	if (M.Transition.Active()) { M.Tick(3); return; }
	auto Capture=[](const TCHAR* Name){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name,false,false); };
	auto Hit=[&](A Action,int Id=INDEX_NONE)
	{
		for (const auto& T:RealmUI.Targets)
			if (T.Action==Action && (Id==INDEX_NONE || T.A==Id))
			{
				RealmInput(EKeys::LeftMouseButton,T.Bounds.GetCenter());
				return;
			}
		ensureAlwaysMsgf(false,TEXT("Missing wonder action %d/%d at %d"),int(Action),Id,Step);
		FPlatformMisc::RequestExit(false);
	};
	auto Focus=[&](K Kind)
	{
		const int Id=M.ProvinceWonder(M.WonderInfo(Kind).Province);
		if (!ensure(M.Sites.IsValidIndex(Id))) { FPlatformMisc::RequestExit(false); return; }
		const auto At=M.Sites[Id].At;
		M.Territory.Reveal(At,4100);
		M.NoticeTime=M.RewardTime=0;
		RealmUI={};
		RealmUI.Site=Id;
		CastChecked<AEWFrontierController>(PlayerOwner)->LookAtMap(At);
	};
	auto Visit=[&]()
	{
		const int Site=RealmUI.Site;
		if (!ensure(M.Sites.IsValidIndex(Site))) { FPlatformMisc::RequestExit(false); return; }
		auto& H=M.Leaders[0];
		H.At=M.Sites[Site].At;
		H.Level=8;
		H.Army={};
		for (int I=0;I<3;++I) H.Army.Put(I,M.NativeStack(I,5,10));
		H.RefreshMovement();
		ensure(M.Interact({O::Actor(0),O::Site(Site)},ERealmIntent::Command)==ERealmEffect::Moving);
		M.Tick(1);
	};
	auto Fight=[&]()
	{
		if (!ensure(M.Phase==ERoundStage::Draft)) { FPlatformMisc::RequestExit(false); return; }
		Hit(A::BeginFight);
		M.Tick(2.55f);
		M.Interact({O::Actor(0),O::Front()},ERealmIntent::Invoke);
	};
	switch (++Step)
	{
	case 2:
		ensure(M.Title && WonderArt && TerrainArt && NestArt && LanternArt && CragArt && BrushArt);
		Capture(TEXT("WonderTitle.png")); Hit(A::NewRun); break;
	case 5: Capture(TEXT("WonderStart.png")); Hit(A::Ledger); break;
	case 7:
		ensure(RealmUI.Page==P::Ledger);
		Capture(TEXT("WonderLedger.png")); Hit(A::LocateWonder); break;
	case 9:
		if (!ensure(RealmUI.Page==P::Map && M.Sites.IsValidIndex(RealmUI.Site) &&
			M.Sites[RealmUI.Site].Wonder==K::Hart)) { FPlatformMisc::RequestExit(false); return; }
		Capture(TEXT("WonderHart.png")); Visit(); break;
	case 11: Capture(TEXT("WonderSpring.png")); Hit(A::Withdraw); break;
	case 12: Focus(K::Gate); break;
	case 14: Capture(TEXT("WonderBefore.png")); Visit(); break;
	case 16: Capture(TEXT("WonderGate.png")); Hit(A::Engage); break;
	case 17: Fight(); break;
	case 18: M.Tick(61); M.Tick(1); break;
	case 20:
		ensure(M.Phase==ERoundStage::Report && M.Engagement().Won);
		Capture(TEXT("WonderRoad.png")); Hit(A::Next); break;
	case 22: Focus(K::Gate); break;
	case 24: Capture(TEXT("WonderAfter.png")); break;
	case 25: Focus(K::Ark); break;
	case 27: Capture(TEXT("WonderPort.png")); Visit(); break;
	case 29: Capture(TEXT("WonderSail.png")); Hit(A::Choose,1); break;
	case 31:
		ensure(M.EncounterHero<0 && RealmUI.Page==P::Map);
		Capture(TEXT("WonderLanding.png")); Focus(K::Observatory); break;
	case 33: Capture(TEXT("WonderObservatory.png")); Visit(); break;
	case 35: Capture(TEXT("WonderStars.png")); Hit(A::Choose,0); break;
	case 37:
		ensure(M.LitStars()==1);
		Focus(K::Crown); break;
	case 39: Capture(TEXT("WonderCrown.png")); Visit(); break;
	case 41: Capture(TEXT("WonderVault.png")); Hit(A::Withdraw); break;
	case 42: Focus(K::Nest); break;
	case 44: Capture(TEXT("WonderCaldera.png")); Visit(); break;
	case 46: Capture(TEXT("WonderNest.png")); Hit(A::Engage); break;
	case 48: Fight(); break;
	case 50: M.Tick(61); M.Tick(1); break;
	case 52:
		if (!ensure(M.Phase==ERoundStage::Report && M.Engagement().Won)) { FPlatformMisc::RequestExit(false); return; }
		Capture(TEXT("WonderRisk.png")); Hit(A::Ascend); break;
	case 54: Capture(TEXT("WonderDraft.png")); Fight(); break;
	case 56: M.Tick(2.5f); break;
	case 57: Capture(TEXT("WonderClash.png")); M.Tick(61); M.Tick(1); break;
	case 59:
		ensure(M.Phase==ERoundStage::Report && M.Engagement().Won && M.Leaders[0].Gift(K::Nest));
		Capture(TEXT("WonderHeart.png")); Hit(A::Next); break;
	case 62:
		ensure(M.Phase==ERoundStage::Manage && !M.DayBattle);
		RealmUI.Hero=0;
		RealmUI.Page=P::Character;
		break;
	case 64: Hit(A::Item,HUD::FRealmPanel::WonderId(K::Nest)); break;
	case 66:
		ensure(RealmUI.Item==HUD::FRealmPanel::WonderId(K::Nest));
		Capture(TEXT("WonderGift.png")); break;
	case 68: Focus(K::Lantern); break;
	case 70: Capture(TEXT("WonderLanternMap.png")); Visit(); break;
	case 72:
		Capture(TEXT("WonderLanternStart.png"));
		Hit(A::Choose,0); break;
	case 74:
		if (!ensure(M.LanternGoal>=0 && M.LanternHero==0 && RealmUI.Hero==0)) { FPlatformMisc::RequestExit(false); return; }
		Capture(TEXT("WonderLanternGoal.png"));
		RealmUI.Site=M.LanternGoal;
		RealmUI.Hero=INDEX_NONE;
		break;
	case 76:
		Capture(TEXT("WonderLanternOrder.png")); Hit(A::MarchToSite,M.LanternGoal);
		M.Tick(4); break;
	case 79:
		if (!ensure(M.EncounterSite==M.LanternGoal && RealmUI.Page==P::Encounter)) { FPlatformMisc::RequestExit(false); return; }
		Capture(TEXT("WonderLanternFinish.png"));
		Hit(A::Choose,0); break;
	case 81:
		ensure(M.LanternGoal<0 && M.Leaders[0].Gift(K::Lantern));
		Capture(TEXT("WonderLanternGift.png")); break;
	case 83:
		UE_LOG(LogTemp,Display,TEXT("EWWonderChecks completed. Ledger, terrain, seven wonders, port, stars, road, nest, leaf run and gifts."));
		FPlatformMisc::RequestExit(false); break;
	}
}
#endif
