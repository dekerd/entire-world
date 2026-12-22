#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "UnrealClient.h"

using namespace EW::Frontier;
using RA=EW::Frontier::HUD::ERealmAction;
using RP=EW::Frontier::HUD::ERealmPage;

#if !UE_BUILD_SHIPPING
void AEWFrontierHUD::RealmInterfaceChecks()
{
	using namespace EW::Frontier::HUD;
	static int Frame=0, OpeningGuard=0;
	auto& M=Board->Realm.GetValue();
	auto Capture=[](const TCHAR* Name)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name,false,false);
	};
	auto Center=[this](RA Action,int Id=INDEX_NONE)
	{
		for (const auto& Hit:RealmUI.Targets)
			if (Hit.Action==Action && (Id<0 || Hit.A==Id)) return Hit.Bounds.GetCenter();
		ensureAlwaysMsgf(false,TEXT("Interface action %d unavailable on frame %d"),int(Action),Frame);
		return FVector2D(-1,-1);
	};
	auto Click=[&](RA Action,int Id=INDEX_NONE)
	{
		RealmInput(EKeys::LeftMouseButton,Center(Action,Id));
		Mouse={-1,-1};
	};
	auto Pixel=[&](FVector2D At) { return FVector2D(Left,Top)+At*Scale; };
	if (M.Transition.Active()) return;
	// Use the actual hover timer even when running with an offscreen viewport.
	if ((Frame==9 || Frame==11 || Frame==12 || Frame==13 || Frame==15 || Frame==16 || Frame==22 || Frame==42 || Frame==44) &&
		!RealmUI.Hover.Ready) return;
	switch (++Frame)
	{
	case 5:
		ensureAlways(M.Title);
		Click(RA::NewRun);
		break;
	case 9:
	{
		OpeningGuard=M.Guard(0);
		ensureAlways(!M.Title && RealmUI.Hero==0 && RealmUI.Page==RP::Map && M.Round==1);
		ensureAlways(!BeginMapPress(Pixel({1300,38})) && !BeginMapPress(Pixel({800,785})));
		ensureAlways(BeginMapPress(Pixel({810,410})));
		CancelMapPress();
		for (const auto& LineText:RealmLines(TEXT("브랜포드 왕립 연합군    전투 마법과 장비\n아주긴빈칸없는유닛명도보입니다"),19,137))
			ensureAlways(LabelWidth(LineText,19)<=137);
		for (int Limit:{1,2,20,23,30})
			for (int Count=1;Count<=Limit;++Count)
			{
				const double Fraction=Limit==1 ? 1. : double(Count-1)/(Limit-1);
				ensureAlways(FRealmPanel::SliderCount(728+524*Fraction,Limit)==Count);
				ensureAlways(FRealmPanel::SliderCount(560+480*Fraction,Limit,560,480)==Count);
			}
		Capture(TEXT("InterfaceStart.png"));
		Mouse={270,37};
		break;
	}
	case 10:
		ensureAlways(RealmTip.Title==TEXT("연구"));
		Capture(TEXT("InterfaceResources.png"));
		RealmInput(EKeys::Escape);
		break;
	case 11:
		ensureAlways(bRealmSettings && RealmTip.Title.IsEmpty() && RealmUI.HitIndex(Mouse)<0);
		RealmInput(EKeys::RightMouseButton,Mouse);
		break;
	case 12:
		ensureAlways(!bRealmSettings && RealmTip.Title==TEXT("연구"));
		Mouse=Screen(M.Cities[0].At);
		break;
	case 13:
		ensureAlways(RealmTip.Title.Contains(M.Cities[0].Name));
		Capture(TEXT("InterfaceTownHint.png"));
		Mouse=Center(RA::VisitTown);
		break;
	case 14:
		Capture(TEXT("InterfaceVisit.png"));
		Click(RA::VisitTown);
		M.Tick(3);
		break;
	case 15:
		ensureAlways(RealmUI.Page==RP::Exchange && M.Visitor(0,0)==0);
		Capture(TEXT("InterfaceExchange.png"));
		Mouse=Center(RA::GarrisonCard,0);
		break;
	case 16:
		Capture(TEXT("InterfaceTroops.png"));
		RealmInput(EKeys::LeftMouseButton,Mouse);
		RealmRelease(Pixel(Mouse));
		ensureAlways(RealmUI.Split.Picked);
		Mouse=Center(RA::ArmySlot,0);
		break;
	case 17:
		Capture(TEXT("InterfacePick.png"));
		RealmInput(EKeys::RightMouseButton,Mouse);
		ensureAlways(RealmUI.Split.Amount>0);
		Mouse={-1,-1};
		break;
	case 18:
		Capture(TEXT("InterfaceSplit.png"));
		{
			const int Limit=RealmUI.Split.Preview(M).Limit;
			Click(RA::SplitAdjust,(Limit+1)/2);
			ensureAlways(RealmUI.Split.Amount==(Limit+1)/2);
			RealmInput(EKeys::MouseScrollDown);
			ensureAlways(RealmUI.Split.Amount==(Limit+1)/2-1);
		}
		RealmInput(EKeys::Escape);
		ensureAlways(!RealmUI.Split.Active() && !M.Leaders[0].Total());
		break;
	case 19:
		RealmInput(EKeys::LeftMouseButton,Center(RA::GarrisonCard,0));
		RealmRelease(Pixel(Center(RA::ArmySlot,0)));
		ensureAlways(RealmUI.Split.Amount>0);
		break;
	case 20: RealmInput(EKeys::MouseScrollDown); Click(RA::Transfer); break;
	case 21:
		ensureAlways(M.Leaders[0].Total()>0);
		Capture(TEXT("InterfaceTransferred.png"));
		Click(RA::Back); break;
	case 22:
		ensureAlways(RealmUI.Hero==0 && RealmUI.Page==RP::Map);
		Mouse={1188,492};
		break;
	case 23:
		Capture(TEXT("InterfaceHero.png"));
		RealmInput(EKeys::Tab);
		ensureAlways(RealmUI.Hero==0 && RealmUI.Site<0 && !RealmUI.FocusTown);
		Mouse={-1,-1};
		break;
	case 24: Click(RA::Character); break;
	case 25: Capture(TEXT("InterfaceCharacter.png")); Click(RA::Back); break;
	case 26: Click(RA::Forecast); break;
	case 27: Capture(TEXT("InterfaceForecast.png")); RealmInput(EKeys::Escape); break;
	case 28:
		ensureAlways(RealmUI.Page==RP::Map);
		RealmInput(EKeys::LeftMouseButton,Screen(M.Cities[0].At));
		Mouse={-1,-1};
		break;
	case 29: Capture(TEXT("InterfaceSelectTown.png")); Click(RA::OpenCity); break;
	case 30:
		Capture(TEXT("InterfaceCity.png"));
		RealmInput(EKeys::LeftMouseButton,Center(RA::GarrisonCard,0));
		for (const auto& Hit:RealmUI.Targets)
		{
			if (!Hit.VisitorCard()) continue;
			RealmRelease(Pixel(Hit.Bounds.GetCenter()));
			break;
		}
		ensureAlways(RealmUI.Split.Amount==1 && RealmUI.Split.To==0);
		break;
	case 31:
		ensureAlways(RealmUI.Page==RP::City && RealmUI.Split.Amount==1);
		ensureAlways(!RealmUI.Targets.ContainsByPredicate([](const auto& Hit)
		{
			return Hit.Action==RA::SplitBar || Hit.Action==RA::SplitAdjust || Hit.Action==RA::GarrisonCard;
		}));
		Capture(TEXT("InterfaceDirect.png")); Click(RA::Transfer); break;
	case 32:
		ensureAlways(!M.Guard(0) && M.Leaders[0].Total()==OpeningGuard && RealmUI.Page==RP::City);
		Click(RA::Recruit); break;
	case 33:
		ensureAlways(RealmUI.Page==RP::Recruit);
		Capture(TEXT("InterfaceRecruit.png")); Click(RA::SplitAdjust,M.MaxOrder(0)); break;
	case 34:
		ensureAlways(RealmUI.Quantity==M.MaxOrder(0));
		Click(RA::SplitAdjust,(M.MaxOrder(0)+1)/2); break;
	case 35:
		ensureAlways(RealmUI.Quantity==(M.MaxOrder(0)+1)/2);
		{
			const int Before=RealmUI.Quantity;
			const auto Add=Center(RA::SplitAdjust,1);
			RealmInput(EKeys::LeftMouseButton,Add);
			RealmInput(EKeys::LeftMouseButton,Add);
			ensureAlways(RealmUI.Quantity==Before+2);
			RealmInput(EKeys::MouseScrollDown);
			RealmInput(EKeys::MouseScrollDown);
		}
		Click(RA::InspectUnit); break;
	case 36:
		ensureAlways(RealmUI.Page==RP::InspectUnit && RealmUI.InCity());
		Capture(TEXT("InterfaceUnit.png")); Click(RA::Back); break;
	case 37:
		ensureAlways(RealmUI.Page==RP::Recruit && RealmUI.Quantity==(M.MaxOrder(0)+1)/2);
		M.Wealth=0;
		break;
	case 38:
		ensureAlways(!RealmUI.Quantity && !RealmUI.Targets.ContainsByPredicate([](const auto& Hit){return Hit.Action==RA::Order;}));
		Capture(TEXT("InterfaceBlocked.png")); RealmInput(EKeys::Escape); break;
	case 39: ensureAlways(RealmUI.Page==RP::City); RealmInput(EKeys::Escape); break;
	case 40:
		ensureAlways(RealmUI.Page==RP::Map && RealmUI.FocusTown);
		RealmInput(EKeys::Tab);
		break;
	case 41:
		ensureAlways(RealmUI.Hero==0 && !M.Leaders[0].Remaining);
		Mouse={650,295};
		break;
	case 42:
		ensureAlways(!RealmUI.Hover.Ready);
		Mouse={999,323};
		break;
	case 43:
		Capture(TEXT("InterfaceMapRest.png"));
		Mouse={1206,526};
		break;
	case 44:
		ensureAlways(!RealmUI.Hover.Ready);
		Capture(TEXT("InterfaceMapMotion.png"));
		break;
	case 45:
		ensureAlways(!M.Leaders[0].Remaining && M.Round==1);
		Capture(TEXT("InterfaceMapTarget.png"));
		RealmInput(EKeys::RightMouseButton,Mouse);
		ensureAlways(M.Leaders[0].Remaining>0);
		Mouse={532,374};
		break;
	case 46:
		Capture(TEXT("InterfaceMapTravel.png"));
		M.Tick(8);
		break;
	case 47:
		ensureAlways(M.CanEndTurn());
		Click(RA::EndDay);
		break;
	case 48:
		ensureAlways(M.Round==2);
		RealmInput(EKeys::Escape);
		break;
	case 49:
		ensureAlways(bRealmSettings);
		Click(RA::Controls);
		break;
	case 50:
		ensureAlways(bRealmSettings && bRealmKeys);
		Capture(TEXT("InterfaceControls.png"));
		RealmInput(EKeys::Escape);
		break;
	case 51:
	{
		ensureAlways(RealmUI.Page==RP::Map && !bRealmSettings);
		const auto PortraitHit=RealmUI.Targets.FindByPredicate([](const auto& Hit)
		{
			return Hit.Action==RA::Object && Hit.Bounds.Min.Y>=692 && Hit.Object==FRealmObject::Actor(0);
		});
		if (!ensureAlways(PortraitHit)) break;
		const auto At=PortraitHit->Bounds.GetCenter();
		RealmInput(EKeys::LeftMouseButton,At);
		ensureAlways(RealmUI.Hero==0 && RealmUI.Page==RP::Map);
		RealmInput(EKeys::LeftMouseButton,At);
		ensureAlways(RealmUI.Page==RP::Character && !RealmUI.Hover.Ready && RealmUI.Targets.IsEmpty());
		break;
	}
	case 52:
		ensureAlways(RealmUI.Page==RP::Character);
		RealmInput(EKeys::LeftMouseButton,Center(RA::ArmySlot,0));
		RealmRelease(Pixel(Center(RA::ArmySlot,0)));
		ensureAlways(RealmUI.Split.Picked);
		break;
	case 53:
		Click(RA::ArmySlot,0);
		ensureAlways(!RealmUI.Split.Active() && RealmUI.Page==RP::Character);
		RealmInput(EKeys::RightMouseButton,Center(RA::ArmySlot,0));
		ensureAlways(RealmUI.Page==RP::InspectUnit);
		break;
	case 54: Click(RA::Map); break;
	case 55:
		ensureAlways(RealmUI.Page==RP::Map && RealmUI.Hero==0 && !RealmUI.Split.Active());
		UE_LOG(LogTemp,Display,TEXT("INTERFACE-CHECKS map, modal, first visit, selection, drag, cancellation, transfer, turn, controls and return verified"));
		break;
	case 56: FPlatformMisc::RequestExit(false); break;
	}
}
#endif
