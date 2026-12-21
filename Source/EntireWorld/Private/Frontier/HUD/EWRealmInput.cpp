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
	if (Key==EKeys::Escape)
	{
		RealmUI.Page=RealmUI.ParentPage();
		RealmUI.Targets.Reset();
		return;
	}
	if (Key==EKeys::MouseScrollUp || Key==EKeys::MouseScrollDown)
	{
		if (RealmUI.Page==RP::Recruit) RealmUI.Quantity+=Key==EKeys::MouseScrollUp ? 1 : -1;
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
		if (!Field)
		{
			if (RealmUI.Page==RP::City && Index>=0 && RealmUI.Targets[Index].Action==RA::Unit) RealmUI.Page=RP::Unit;
			else RealmUI.Page=RealmUI.ParentPage();
			RealmUI.Targets.Reset();
			return;
		}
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

		if (Hit.Action==RA::Cast) M.Cast(A);
		return;
	}
	if (M.Phase==ERoundStage::Report && Hit.Action==RA::Next)
	{
		M.NextWave();
		RealmUI={};
		RealmUI.City=M.Defense.Gate;
		return;
	}
	if (M.Phase!=ERoundStage::Manage) return;
	switch (Hit.Action)
	{
	case RA::Map: RealmUI.Page=RP::Map; break;
	case RA::SelectCity:
		if (RealmUI.Hero>=0 && M.Cities[A].Friendly)
		{
			RealmUI.OpenExchange(RealmUI.Hero,A);
			break;
		}
		if (RealmUI.City==A && RealmUI.Hero<0 && RealmUI.Site<0) RealmUI.Page=M.Cities[A].Friendly ? RP::City : RP::Siege;
		RealmUI.City=A;
		RealmUI.Hero=RealmUI.Site=-1;
		break;
	case RA::OpenCity: RealmUI.Hero=-1; RealmUI.Page=RP::City; break;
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
	case RA::Offer:
		RealmUI.ReturnTo=RealmUI.Page;
		RealmUI.Visitor=A;
		RealmUI.Page=RP::Offer;
		break;
	case RA::Siege: RealmUI.Page=RP::Siege; break;
	case RA::Stock: RealmUI.ReturnTo=RealmUI.Page; RealmUI.Page=RP::Stock; break;
	case RA::Back: RealmUI.Page=RealmUI.ParentPage(); break;
	case RA::Recruit: RealmUI.Sliding=false; RealmUI.Page=RP::Recruit; RealmUI.Quantity=1; break;
	case RA::Quantity: RealmUI.Quantity+=A; break;
	case RA::Slider: RealmUI.Sliding=true; RealmUI.Quantity=FMath::RoundToInt((Mouse.X-335)/930*M.MaxOrder(RealmUI.City)); break;
	case RA::Order:
		if (M.Recruit(RealmUI.City,A)) RealmUI.Page=RP::City;
		break;
	case RA::Tech:
	{
		const int City=RealmUI.City;
		RealmUI.School=FMath::Max(0,M.Cities[City].School);
		RealmUI.Node=M.Works[City].Building>=0 ? M.Works[City].Building : FMath::Min(8,M.Cities[City].Population*2-1);
		if (M.Works[City].Has(RealmUI.Node)) RealmUI.Node=FMath::Min(8,RealmUI.Node+1);
		RealmUI.Page=RP::Tech;
		break;
	}
	case RA::Node: RealmUI.Node=A; break;
	case RA::School: RealmUI.School=A; break;
	case RA::Build:
		if (M.Construct(RealmUI.City,A,B)) RealmUI.Page=RP::City;
		break;
	case RA::Unit: RealmUI.Page=RP::Unit; break;
	case RA::Status: RealmUI.Page=RP::Status; break;
	case RA::Magic:
	case RA::Exchange:
		if (A>=0 && M.Visitor(RealmUI.City,A)==A)
		{
			if (Hit.Action==RA::Exchange) RealmUI.OpenExchange(A,RealmUI.City);
			else { RealmUI.Visitor=A; RealmUI.Page=RP::Magic; }
		}
		break;
	case RA::Visit:
		if (M.Cities[RealmUI.City].Friendly) M.Travel(RealmUI.Visitor,M.Gate(RealmUI.City));
		break;
	case RA::Transfer: M.Transfer(RealmUI.City,RealmUI.Visitor,A); break;
	case RA::Learn: M.Learn(RealmUI.City,RealmUI.Visitor); break;
	case RA::Levy: M.Allocate(A,B,M.Defense.Battle.Levy[A]+Hit.C); break;
	case RA::Assign:
		if (M.Leaders[1-A].Front==B) M.Assign(1-A,B);
		M.Assign(A,B);
		break;
	case RA::Deliver:
		if (M.Offer(A)) RealmUI.Page=RealmUI.ReturnTo;
		break;
	case RA::Count: RealmUI.Troops+=A; break;
	case RA::Attack:
		if (M.Attack(RealmUI.Troops,RealmUI.City)) RealmUI.Page=RP::Map;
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
	auto Hit=[&](RA Action,int Value=INDEX_NONE)
	{
		for (const auto& T:RealmUI.Targets)
			if (T.Action==Action && (Value==INDEX_NONE || T.A==Value))
			{
				const auto P=T.Bounds.GetCenter();
				Click(P.X,P.Y);
				return;
			}
		ensureAlwaysMsgf(false,TEXT("Realm action %d missing at frame %d"),int(Action),Frame);
	};
	switch (++Frame)
	{
	case 6: ensure(!M.Started && M.Remaining==60 && Board->TerrainAtlas() && FieldArt); Capture(TEXT("RealmMap.png")); break;
	case 8: Hit(RA::OpenCity); break;
	case 11: ensure(RealmUI.Page==RP::City && M.Started); Capture(TEXT("RealmCity.png")); Hit(RA::Recruit); break;
	case 13: Click(614,495); break;
	case 15: ensure(RealmUI.Quantity==6); Capture(TEXT("RealmRecruit.png")); Hit(RA::Order); break;
	case 17: ensure(M.Works[0].Pending()==6); M.Tick(12); break;
	case 20: ensure(M.Cities[0].Guard==48); Capture(TEXT("RealmQueue.png")); Hit(RA::Recruit); break;
	case 23: Capture(TEXT("RealmExtra.png")); Hit(RA::Back); break;
	case 25: Hit(RA::Tech); break;
	case 28: Capture(TEXT("RealmTech.png")); Hit(RA::Build); break;
	case 30: M.Tick(12); break;
	case 32: ensure(M.Works[0].Building==7 && M.Cities[0].Guard==48); Capture(TEXT("RealmBuilding.png")); Hit(RA::Status); break;
	case 34: Capture(TEXT("RealmStatus.png")); Hit(RA::Back); break;
	case 36: Hit(RA::Map); break;
	case 38: Hit(RA::Plan); break;
	case 40: Capture(TEXT("RealmPlan.png")); Hit(RA::Assign,0); break;
	case 42: M.Tick(7); Hit(RA::Fight); break;
	case 44: ensure(M.Phase==ERoundStage::Fight && M.Defense.Leader==0); Hit(RA::Cast); break;
	case 46: ensure(M.Defense.SpellUsed && !M.Cast(0)); M.Tick(3.1f); break;
	case 48: Capture(TEXT("RealmFight.png")); break;
	case 50: M.Tick(65); break;
	case 53: ensure(M.Phase==ERoundStage::Report && M.Defense.Sent()==M.Defense.Survivors(true)+M.Defense.Battle.AlliedLosses);
		Capture(TEXT("RealmReport.png")); Hit(RA::Next); break;
	case 55: ensure(M.Round==5); Hit(RA::Restart); break;
	case 57: ensure(!M.Started && M.Remaining==60 && M.Wealth==162); Hit(RA::Hero,0); break;
	case 59: ensure(RealmUI.Hero==0); Capture(TEXT("RealmHero.png")); M.Explore(0,2); M.Tick(18); break;
	case 61: Hit(RA::Offer); break;
	case 63: ensure(RealmUI.Page==RP::Offer && M.Leaders[0].Chalice); Capture(TEXT("RealmOffer.png")); Hit(RA::Deliver); break;
	case 65: ensure(M.Leaders[0].Delivering); M.Tick(20); break;
	case 67: ensure(M.CanOffer(0)); RealmUI.Hero=-1; RealmUI.Page=RP::City; break;
	case 69: Capture(TEXT("RealmVisit.png")); Hit(RA::Exchange); break;
	case 71: Hit(RA::Transfer); break;
	case 73: ensure(M.Leaders[0].Total()>0); Hit(RA::Back); break;
	case 75: Hit(RA::Magic); break;
	case 77: Hit(RA::Learn); break;
	case 79: ensure(M.Leaders[0].Spells==1); Hit(RA::Restart); break;
	case 81: M.Territory.Reveal(M.Cities[1].At,1300); RealmUI.City=1; break;
	case 83: Hit(RA::Siege); break;
	case 85: Capture(TEXT("RealmSiege.png")); Click(778,480); break;
	case 87: Hit(RA::Attack); break;
	case 89: ensure(M.Expedition>=19); M.Tick(12); ensure(M.Cities[1].Friendly); Hit(RA::Restart); break;
	case 91:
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
	case 95:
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
	case 99:
		ensure(FMath::IsNearlyEqual(FGlobe::Longitude(Board->Meridian-BeforeDrag),-230.*10600./1600.,1.));
		Click(70,258);
		break;
	case 104:
		ensure(RealmUI.ActiveHero==1 && FGlobe::Distance({Board->Meridian,Board->CenterY},M.Leaders[1].At)<50);
		Capture(TEXT("RealmDeputy.png"));
		Hit(RA::Restart);
		break;
	case 108: Hit(RA::Hero,0); break;
	case 111: Hit(RA::SelectCity,0); break;
	case 114:
		ensure(RealmUI.Page==RP::Exchange && RealmUI.Visitor==0 && RealmUI.City==0 && M.MaxPickup(0,0)==27);
		Capture(TEXT("RealmPickup.png"));
		Hit(RA::Visit);
		break;
	case 115: ensure(M.Leaders[0].Remaining>0 && !M.Leaders[0].Total()); M.Tick(10); break;
	case 118: Capture(TEXT("RealmPickupReady.png")); Hit(RA::Transfer,27); break;
	case 121:
		ensure(M.Leaders[0].Total()==27 && M.Cities[0].Guard==19 && !M.MaxPickup(0,0));
		Capture(TEXT("RealmPickupDone.png"));
		Hit(RA::Transfer,-27);
		break;
	case 123: ensure(!M.Leaders[0].Total() && M.Cities[0].Guard==46); RealmInput(EKeys::Escape); break;
	case 125: ensure(RealmUI.Page==RP::Map && RealmUI.Hero==0); Hit(RA::SelectCity,0); break;
	case 127: Hit(RA::OpenCity); break;
	case 129:
		ensure(RealmUI.Page==RP::City && RealmUI.Hero<0);
		UE_LOG(LogTemp,Display,TEXT("Realm live field, drag, hero travel and focus, exploration, siege, production, construction, single defense, report and restart verified"));
		UE_LOG(LogTemp,Display,TEXT("Realm pickup preview, travel, transfer, return and city access verified"));
		break;
	}
}
#endif
