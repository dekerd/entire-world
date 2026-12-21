#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"
#include "Engine/Texture2D.h"
#include "UnrealClient.h"

using namespace EW::Frontier;
using RA=EW::Frontier::HUD::ERealmAction;
using RP=EW::Frontier::HUD::ERealmPage;

void AEWFrontierHUD::RealmInput(FKey Key,TOptional<FVector2D> Pointer)
{
	if (!Board.IsValid() || !Board->Realm) return;
	auto& M=Board->Realm.GetValue();
	using namespace EW::Frontier::HUD;
	const bool Field=M.Phase==ERoundStage::Manage && RealmUI.Page==RP::Map;
	if (Key==EKeys::Escape || (Key==EKeys::RightMouseButton && !Field))
	{
		RealmUI.Page=RP::Map;
		RealmUI.Targets.Reset();
		return;
	}
	if (Key!=EKeys::LeftMouseButton && Key!=EKeys::RightMouseButton) return;
	float X,Y;
	if (Pointer) Mouse=*Pointer;
	else if (PlayerOwner->GetMousePosition(X,Y)) Mouse={(X-Left)/Scale,(Y-Top)/Scale};
	else return;
	if (Field && MiniBounds.IsInside(Mouse))
	{
		NavigateMinimap(Mouse,M.Cities[0].At.X);
		bMiniDrag=Key==EKeys::LeftMouseButton;
		return;
	}
	const auto Index=RealmUI.Targets.FindLastByPredicate([this](const auto& Target){return Target.Bounds.IsInside(Mouse);});
	if (Key==EKeys::RightMouseButton)
	{
		if (Mouse.X<0 || Mouse.X>1600 || Mouse.Y<78 || Mouse.Y>=692) return;
		const int Id=RealmUI.ActiveHero;
		if (Index>=0)
		{
			const auto Hit=RealmUI.Targets[Index];
			if (Hit.Action==RA::Site || Hit.Action==RA::Inspect)
			{
				const int Site=Hit.Action==RA::Site ? Hit.B : Hit.A;
				if (M.Explore(Id,Site))
				{
					M.Started=true;
					RealmUI.Hero=Id;
					RealmUI.Site=-1;
					return;
				}
			}
			else if (Hit.Action!=RA::SelectCity) return;
		}
		FVector Origin,Ray;
		if (!PlayerOwner->DeprojectScreenPositionToWorld(Left+Scale*Mouse.X,Top+Scale*Mouse.Y,Origin,Ray) || Ray.Z>=0) return;
		const FVector Point=Origin-Ray*(Origin.Z/Ray.Z);
		const auto Target=Index>=0 && RealmUI.Targets[Index].Action==RA::SelectCity ?
			M.Gate(RealmUI.Targets[Index].A) : FVector2D(Point.Y,-Point.X);
		if (M.Travel(Id,Target)) { RealmUI.Hero=Id; RealmUI.Site=-1; }
		return;
	}
	if (Index<0) return;
	const auto Hit=RealmUI.Targets[Index];
	RealmUI.Targets.Reset();
	const int A=Hit.A,B=Hit.B;
	if (Hit.Action==RA::Restart) { Board->StartRealm(); FogRevision=0; RealmUI={}; return; }
	M.Started=true;
	if (M.Phase==ERoundStage::Fight)
	{
		if (Hit.Action==RA::Focus) RealmUI.Focus=A;
		if (Hit.Action==RA::Cast) M.Cast(A);
		return;
	}
	if (M.Phase!=ERoundStage::Manage) return;
	switch (Hit.Action)
	{
	case RA::Map: RealmUI.Page=RP::Map; break;
	case RA::SelectCity:
		if (RealmUI.City==A && RealmUI.Hero<0 && RealmUI.Site<0) RealmUI.Page=M.Cities[A].Friendly ? RP::City : RP::Siege;
		RealmUI.City=A;
		RealmUI.Hero=RealmUI.Site=-1;
		break;
	case RA::OpenCity: RealmUI.Page=RP::City; break;
	case RA::Hero:
		RealmUI.ActiveHero=RealmUI.Hero=A;
		RealmUI.Site=-1;
		if (auto* PC=Cast<AEWFrontierController>(PlayerOwner)) PC->LookAtMap(M.Leaders[A].At);
		break;
	case RA::Inspect: RealmUI.Site=A; RealmUI.Hero=-1; break;
	case RA::Site:
		if (M.Explore(A,B)) { RealmUI.ActiveHero=RealmUI.Hero=A; RealmUI.Site=-1; }
		else M.Notify(TEXT("다른 탐험이 진행 중입니다"));
		break;
	case RA::Plan: RealmUI.Page=RP::Plan; break;
	case RA::Offer: RealmUI.Page=RP::Offer; break;
	case RA::Siege: RealmUI.Page=RP::Siege; break;
	case RA::Stock: RealmUI.Page=RP::Stock; break;
	case RA::Invest: M.Invest(A,B); break;
	case RA::Levy: M.Allocate(A,B,M.Lines[B].Battle.Levy[A]+Hit.C); break;
	case RA::Assign:
		if (!M.Assign(A,B)) M.Notify(TEXT("기존 지휘관을 먼저 해제하세요"));
		break;
	case RA::Deliver:
		if (M.Offer(A)) RealmUI.Page=RP::Map;
		break;
	case RA::Count: RealmUI.Troops+=A; break;
	case RA::Attack:
		if (M.Attack(RealmUI.Troops)) RealmUI.Page=RP::Map;
		break;
	case RA::Fight: M.StartBattle(); break;
	default: break;
	}
}

#if !UE_BUILD_SHIPPING
void AEWFrontierHUD::RealmChecks()
{
	static int Frame=0;
	static double BeforeDrag=0;
	auto& M=Board->Realm.GetValue();
	auto Click=[&](float X,float Y)
	{
		Mouse={X,Y};
		RealmInput(EKeys::LeftMouseButton,Mouse);
	};
	auto Capture=[](const TCHAR* Name)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name,false,false);
	};
	switch (++Frame)
	{
	case 6:
	{
		ensure(!M.Started && M.Remaining==60 && Board->TerrainAtlas() && FieldArt);
		Capture(TEXT("RealmMap.png"));
		break;
	}
	case 8: Click(1470,759); break;
	case 11:
		ensure(RealmUI.Page==RP::City && M.Started);
		Capture(TEXT("RealmCity.png"));
		Click(750,829);
		break;
	case 15:
		ensure(RealmUI.Page==RP::Plan);
		Capture(TEXT("RealmPlan.png"));
		Click(513,646);
		break;
	case 17:
		ensure(M.Leaders[0].Front==0 && !M.Assign(1,0));
		Click(1040,646);
		break;
	case 19:
		M.Tick(25);
		Click(1270,792);
		break;
	case 22:
		ensure(M.Phase==ERoundStage::Fight && M.Lines[0].Leader==0 && M.Lines[1].Leader==1);
		Click(1410,823);
		break;
	case 24:
		ensure(M.Lines[1].Battle.Units.ContainsByPredicate([](const FFrontUnit& U){return U.EnemyFamily==1;}));
		ensure(M.Lines[0].SpellUsed && !M.Cast(0));
		Click(1290,52);
		M.Tick(3.1f);
		break;
	case 26:
		ensure(RealmUI.Focus==1);
		Capture(TEXT("RealmFight.png"));
		break;
	case 30: M.Tick(65); break;
	case 33:
		ensure(M.Phase==ERoundStage::Report);
		for (const auto& L : M.Lines)
		{
			ensure(L.Sent()==L.Survivors(true)+L.Battle.AlliedLosses);
			UE_LOG(LogTemp,Display,TEXT("Realm front: %d vs %d, survivors %d vs %d, duration %.1fs"),L.Sent(),L.Threat,L.Survivors(true),L.Survivors(false),L.Battle.FightSeconds);
		}
		Capture(TEXT("RealmReport.png"));
		Click(750,718);
		break;
	case 36:
		ensure(!M.Started && M.Remaining==60 && M.Wealth==162);
		Click(70,143);
		break;
	case 38:
		ensure(RealmUI.Hero==0);
		Capture(TEXT("RealmHero.png"));
		Click(750,814);
		break;
	case 40:
		ensure(M.Leaders[0].Site==2);
		M.Tick(18);
		break;
	case 41: Click(522,831); break;
	case 42:
		ensure(RealmUI.Page==RP::Offer && M.Leaders[0].Chalice);
		Capture(TEXT("RealmOffer.png"));
		Click(798,641);
		break;
	case 43:
		ensure(M.Leaders[0].Delivering);
		Click(1341,35);
		break;
	case 44:
		Click(1304,532);
		break;
	case 46:
		ensure(RealmUI.Page==RP::Siege);
		Capture(TEXT("RealmSiege.png"));
		Click(600,637);
		break;
	case 48: Click(839,452); break;
	case 50: Click(1298,543); break;
	case 52: Click(778,480); break;
	case 54: Click(963,636); break;
	case 56:
		ensure(M.Expedition>=19);
		M.Tick(12);
		ensure(M.Cities[1].Friendly);
		Click(1497,39);
		break;
	case 60:
	{
		const auto P=Screen(M.Leaders[0].At)-FVector2D(0,22);
		const auto Pixel=P*Scale+FVector2D(Left,Top);
		ensure(BeginMapPress(Pixel));
		TrackMapPress(Pixel,true);
		ensure(RealmUI.Hero==0);
		RealmInput(EKeys::RightMouseButton,FVector2D(1180,580));
		ensure(M.Leaders[0].Remaining>0);
		M.Tick(2);
		break;
	}
	case 64:
	{
		const auto& H=M.Leaders[0];
		ensure(FGlobe::Distance(H.From,H.At)>700 && !H.At.Equals(H.To,1.) && M.Territory.Known(H.At));
		Capture(TEXT("RealmMoving.png"));
		BeforeDrag=Board->Meridian;
		const auto Press=FVector2D(Left,Top)+FVector2D(500,560)*Scale;
		ensure(BeginMapPress(Press));
		TrackMapPress(Press+FVector2D(230,0)*Scale,true);
		break;
	}
	case 68:
		ensure(FMath::IsNearlyEqual(FGlobe::Longitude(Board->Meridian-BeforeDrag),-230.*10600./1600.,1.));
		Click(70,258);
		break;
	case 73:
		ensure(RealmUI.ActiveHero==1 && FGlobe::Distance({Board->Meridian,Board->CenterY},M.Leaders[1].At)<50);
		Capture(TEXT("RealmDeputy.png"));
		UE_LOG(LogTemp,Display,TEXT("Realm live field, drag, hero travel and focus, exploration, siege, simultaneous defense, report and restart verified"));
		break;
	}
}
#endif
