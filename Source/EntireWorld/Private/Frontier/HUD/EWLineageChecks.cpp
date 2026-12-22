#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
void AEWFrontierHUD::LineageChecks()
{
	using namespace EW::Frontier;
	using A=HUD::ERealmAction;
	using P=HUD::ERealmPage;
	auto& M=Board->Realm.GetValue();
	if (M.Transition.Active()) { M.Tick(3); return; }
	static int Step=599;
	const auto Capture=[](const TCHAR* Name){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name,false,false); };
	auto Find=[&](A Command,int X=-2,int Y=-2)
	{
		return RealmUI.Targets.FindByPredicate([&](const HUD::FRealmHit& Hit)
		{ return Hit.Action==Command && (X==-2 || Hit.A==X) && (Y==-2 || Hit.B==Y); });
	};
	auto Click=[&](A Command,int X=-2,int Y=-2,FKey Key=EKeys::LeftMouseButton)
	{
		const auto* T=Find(Command,X,Y);
		if (ensureAlwaysMsgf(T,TEXT("Lineage UI missing action %d/%d/%d at step %d"),int(Command),X,Y,Step))
			RealmInput(Key,T->Bounds.GetCenter());
	};
	auto CityByFamily=[&](int Family){ return M.Cities.IndexOfByPredicate([Family](const FCity& C){ return C.Family==Family; }); };
	const int Whale=CityByFamily(11),Grove=CityByFamily(20);
	auto Open=[&](int Id)
	{
		RealmUI={};
		RealmUI.Page=P::City;
		RealmUI.FocusTown=true;
		RealmUI.City=Id;
		M.RewardTime=M.NoticeTime=0;
	};
	switch (++Step)
	{
	case 601: Click(A::NewRun); break;
	case 603:
		if (!ensureAlways(M.Cities.IsValidIndex(Whale) && M.Cities.IsValidIndex(Grove))) { FPlatformMisc::RequestExit(false); return; }
		M.Liberate(Whale);
		M.Wealth=500;
		Open(Whale);
		break;
	case 605: Click(A::GarrisonCard,0,-2,EKeys::RightMouseButton); break;
	case 607:
		ensureAlways(RealmUI.Page==P::InspectUnit && RealmUI.UnitSlot==0 && RealmUI.FormSchool==1);
		for (int Rank=1;Rank<=5;++Rank)
			if (Rank<3) { ensureAlways(Find(A::ShowForm,Rank,INDEX_NONE)); }
			else for (int Path=0;Path<4;++Path) ensureAlways(Find(A::ShowForm,Rank,Path));
		Click(A::ShowForm,5,2);
		break;
	case 609:
		ensureAlways(RealmUI.FormSchool==2 && RealmUI.Inspected.School==1 && RealmUI.UnitTier==3);
		Click(A::SelectAcademy,2); break;
	case 611:
		ensureAlways(M.Cities[Whale].School==1 && RealmUI.ConfirmSchool);
		Capture(TEXT("LineageChange.png")); Click(A::SelectAcademy,INDEX_NONE); break;
	case 613:
		ensureAlways(M.Cities[Whale].School==1 && !RealmUI.ConfirmSchool);
		Click(A::SelectAcademy,2); break;
	case 615: Click(A::ConfirmAcademy,Whale,2); break;
	case 617:
		ensureAlways(M.Cities[Whale].School==2 && !M.Works[Whale].InheritedSchool && M.Works[Whale].Garrison[0].School==1);
		ensureAlways(M.Recruit(Whale,3,3));
		Click(A::ShowForm,3,1); break;
	case 619:
		ensureAlways(!Find(A::PromoteStack) && !Find(A::SelectAcademy));
		Capture(TEXT("LineageVeteran.png")); Click(A::Back); break;
	case 621:
		ensureAlways(RealmUI.Page==P::City && M.Works[Whale].Garrison[3].School==2);
		Capture(TEXT("LineageMixed.png")); Click(A::GarrisonCard,3,-2,EKeys::RightMouseButton); break;
	case 623:
		ensureAlways(RealmUI.FormSchool==2 && RealmUI.UnitSlot==3);
		M.Liberate(Grove);
		Open(Grove);
		M.Works[Grove].Garrison={};
		M.Works[Grove].Garrison.Put(0,M.NativeStack(Grove,2,4));
		M.Wealth=100;
		break;
	case 625: Click(A::GarrisonCard,0,-2,EKeys::RightMouseButton); break;
	case 627:
		ensureAlways(RealmUI.FormTier==2 && RealmUI.FormSchool<0 && M.Cities[Grove].School==1);
		Capture(TEXT("LineageNative.png")); Click(A::PromoteStack,Grove,0); break;
	case 629:
		ensureAlways(RealmUI.FormTier==3 && RealmUI.FormSchool==1 && M.Wealth==88 && !Find(A::PromoteStack));
		M.Cities[Grove].Population=4; M.Works[Grove].Built=127;
		break;
	case 631: Click(A::PromoteStack,Grove,0); break;
	case 633:
		ensureAlways(RealmUI.FormTier==4 && M.Wealth==72 && !Find(A::PromoteStack));
		Click(A::ShowForm,5,1); break;
	case 635:
		ensureAlways(!Find(A::PromoteStack));
		M.Works[Grove].Built|=1<<8;
		M.Works[Grove].Offered=true;
		break;
	case 637:
		ensureAlways(!Find(A::PromoteStack) && !M.CanAdopt(Grove,2));
		M.Cities[Grove].Population=5; M.Works[Grove].Built|=1<<7;
		break;
	case 639:
		ensureAlways(Find(A::PromoteStack));
		Capture(TEXT("LineagePromote.png")); Click(A::PromoteStack,Grove,0); break;
	case 641:
		ensureAlways(RealmUI.FormTier==5 && RealmUI.FormSchool==1 && M.Wealth==52 && !Find(A::PromoteStack) &&
			M.Works[Grove].Garrison[0]==M.NativeStack(Grove,5,4));
		Capture(TEXT("LineageLegend.png")); break;
	case 643:
		UE_LOG(LogTemp,Display,TEXT("EWLineageChecks completed. Fourteen cards, binding, confirmation, mixed garrison and legendary upgrade verified."));
		FPlatformMisc::RequestExit(false); break;
	}
}
#endif
