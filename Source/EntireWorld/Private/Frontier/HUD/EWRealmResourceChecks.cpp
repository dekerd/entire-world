#include "EW/Frontier/EWFrontierBoard.h"
#if !UE_BUILD_SHIPPING
#include "UnrealClient.h"

using namespace EW::Frontier;

void AEWFrontierHUD::RealmResourceChecks()
{
	using namespace EW::Frontier::HUD;
	using Button=ERealmAction;
	using Page=ERealmPage;
	using Target=FRealmObject;
	using Action=ERealmIntent;
	static int Step=0;
	static int Field=INDEX_NONE;
	auto& M=Board->Realm.GetValue();
	const auto Capture=[](const TCHAR* File)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/File,false,false);
	};
	const auto Click=[&](Button What,int A=INDEX_NONE,int B=INDEX_NONE)
	{
		for (const auto& T:RealmUI.Targets)
		{
			if (T.Action!=What || (A!=INDEX_NONE && A!=T.A) || (B!=INDEX_NONE && B!=T.B)) continue;
			const auto Center=T.Bounds.GetCenter();
			RealmInput(EKeys::LeftMouseButton,Center);
			return;
		}
		ensureAlwaysMsgf(false,TEXT("Missing treasury button %d at %d"),int(What),Step);
	};
	switch (++Step)
	{
	case 4:
	{
		const auto& Map=Board->Session.View();
		M=FRealm(Map.Towns(),Map.Camps(),ERealmStart::NewGame,310);
		RealmUI={};
		FogRevision=0;
		Field=M.Sites.IndexOfByPredicate([&](const FRealmSite& S)
		{
			return S.Kind==EEstate::Wheat && M.Territory.Known(S.At) && M.EstateRegion(S.At)==0;
		});
		if (!ensure(Field>=0)) { FPlatformMisc::RequestExit(false); return; }
		CastChecked<AEWFrontierController>(PlayerOwner)->LookAtMap(M.Sites[Field].At);
		break;
	}
	case 8: Click(Button::Stock); break;
	case 11:
		ensure(RealmUI.Page==Page::Stock);
		Capture(TEXT("ResourceStart.png"));
		Click(Button::Back);
		RealmUI.Site=Field;
		break;
	case 15:
		Capture(TEXT("ResourceField.png"));
		M.Visit(0,0); M.Tick(4);
		ensure(M.Interact({Target::Town(0),Target::Actor(0)},Action::MoveStack,18,0,0)==ERealmEffect::Done);
		ensure(M.Interact({Target::Actor(0),Target::Site(Field)},Action::Command)==ERealmEffect::Moving);
		M.Tick(4);
		break;
	case 18: Capture(TEXT("ResourcePreview.png")); Click(Button::Engage); M.Tick(3); break;
	case 21:
		ensure(M.ConfirmDeployment());
		M.Tick(2.55f); M.Cast(0); M.Tick(60); M.Tick(1);
		break;
	case 24:
		ensure(M.Phase==ERoundStage::Report && M.Engagement().Won && M.Wealth==168);
		Capture(TEXT("ResourceReport.png"));
		Click(Button::Next); M.Tick(3);
		ensure(RealmUI.Page==Page::Map && RealmUI.Site==Field && RealmUI.ActiveHero==0);
		M.RewardTime=M.NoticeTime=0;
		break;
	case 28: Capture(TEXT("ResourcePost.png")); break;
	case 30:
		RealmInput(EKeys::LeftMouseButton,FVector2D(813,745));
		ensure(RealmUI.Page==Page::Stock);
		break;
	case 33: Capture(TEXT("ResourceMarch.png")); Click(Button::BuyMarch); break;
	case 35:
		ensure(RealmUI.Page==Page::Map && M.Leaders[0].SuppliedDay==1);
		for (const auto& T:RealmUI.Targets)
			if (T.Action==Button::Object && T.Object==Target::Site(Field))
			{
				const auto Point=T.Bounds.GetCenter();
				RealmInput(EKeys::LeftMouseButton,Point);
				break;
			}
		ensure(RealmUI.Site==Field);
		break;
	case 36:
		Click(Button::Settle);
		ensure(M.Sites[Field].City==0 && M.Works[0].Residents==115 && M.Income()==11 && !M.FieldOrder(0,EFieldService::March).Ready());
		break;
	case 37:
		for (int Node=1;Node<=4;++Node) ensure(M.Construct(0,Node,3));
		M.EndDay(); M.Tick(2);
		break;
	case 39: Click(Button::Stock); break;
	case 41:
		ensure(RealmUI.Treasury.Muster.Amount==2);
		Capture(TEXT("ResourceMuster.png"));
		Click(Button::SupplyAmount,1);
		break;
	case 44:
		ensure(RealmUI.Treasury.Muster.Amount==1);
		Capture(TEXT("ResourceOne.png"));
		Click(Button::BuyMuster);
		break;
	case 47:
		ensure(RealmUI.Page==Page::Map && M.Leaders[0].SuppliedDay==2 && M.Tokens[3]==1);
		Capture(TEXT("ResourceReceipt.png"));
		M.Liberate(1); M.Liberate(2);
		M.Sites[0].Taken=M.Sites[1].Taken=true;
		M.Wealth=12345;
		for (const auto& S:M.Sites) M.Territory.Reveal(S.At,690);
		RealmUI.City=0; RealmUI.Page=Page::City;
		break;
	case 50: Click(Button::Stock); break;
	case 53:
		ensure(RealmUI.InCity() && RealmUI.Page==Page::Stock);
		Capture(TEXT("ResourceLater.png"));
		Click(Button::SupplyCity);
		break;
	case 55:
		ensure(RealmUI.Treasury.City>0);
		Click(Button::SupplyHero,1);
		break;
	case 56:
		ensure(RealmUI.Treasury.Hero==1);
		Click(Button::Back); ensure(RealmUI.Page==Page::City);
		break;
	case 59: Click(Button::Stock); break;
	case 62:
	{
		const int Id=M.ResourceSite(0,0);
		Click(Button::FindSource,0);
		ensure(Id>=0 && RealmUI.Site==Id && RealmUI.Page==Page::Map);
		break;
	}
	case 67: Capture(TEXT("ResourceSource.png")); break;
	case 73:
		UE_LOG(LogTemp,Display,TEXT("RESOURCE-CHECK complete"));
		FPlatformMisc::RequestExit(false);
		break;
	}
}
#endif
