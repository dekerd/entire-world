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
	auto& Split=RealmUI.Split;
	if (Split.Tier && (Key==EKeys::Escape || Key==EKeys::RightMouseButton))
	{
		Split={};
		RealmUI.Targets.Reset();
		return;
	}
	if (Key==EKeys::Escape)
	{
		RealmUI.Page=RealmUI.ParentPage();
		RealmUI.Targets.Reset();
		return;
	}
	if (Key==EKeys::MouseScrollUp || Key==EKeys::MouseScrollDown)
	{
		if (Split.Amount) Split.Amount=FMath::Max(1,Split.Amount+(Key==EKeys::MouseScrollUp ? 1 : -1));
		else if (RealmUI.Page==RP::Recruit) RealmUI.Quantity+=Key==EKeys::MouseScrollUp ? 1 : -1;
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
	using Obj=FRealmObject;
	using Intent=ERealmIntent;
	using Effect=ERealmEffect;
	auto Interact=[&](Obj Target,int Id,Intent Gesture)
	{
		const auto Result=M.Interact({RealmUI.Selected(),Target},Gesture);
		switch (Result)
		{
		case Effect::Focus:
			RealmUI.ActiveHero=RealmUI.Hero=Id;
			RealmUI.Site=-1;
			if (Field) if (auto* PC=Cast<AEWFrontierController>(PlayerOwner)) PC->LookAtMap(M.Leaders[Id].At);
			break;
		case Effect::Inspect: RealmUI.Site=Id; RealmUI.Hero=-1; break;
		case Effect::SelectTown:
		case Effect::Enter:
		RealmUI.City=Id;
			RealmUI.Site=RealmUI.Hero=-1;
			if (Result==Effect::Enter) RealmUI.Page=RP::City;
			break;
		case Effect::Scout:
			RealmUI.ExpeditionTarget=Id;
			RealmUI.Page=RP::Siege;
			break;
		case Effect::Preview: RealmUI.OpenExchange(RealmUI.Hero,Id); break;
		case Effect::AssaultPreview:
			RealmUI.City=Id;
			RealmUI.Page=RP::Assault;
			break;
		case Effect::Visiting:
			RealmUI.VisitCity=Id;
			RealmUI.VisitHero=RealmUI.Hero;
			break;
		case Effect::Moving: RealmUI.VisitHero=RealmUI.VisitCity=-1; break;
		default: return;
		}
		M.Started=true;
	};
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
		if (Index>=0)
		{
			const auto Hit=RealmUI.Targets[Index];
			if (Hit.Action==RA::Object) Interact(Hit.Object,Hit.A,Intent::Command);
			return;
		}
		FVector Origin,Ray;
		if (!PlayerOwner->DeprojectScreenPositionToWorld(Left+Scale*Mouse.X,Top+Scale*Mouse.Y,Origin,Ray) || Ray.Z>=0) return;
		const FVector Point=Origin-Ray*(Origin.Z/Ray.Z);
		Interact(Obj::Field({Point.Y,-Point.X}),-1,Intent::Command);
		return;
	}
	if (Index<0) return;
	const auto Hit=RealmUI.Targets[Index];
	if (Hit.Action!=RA::GarrisonCard && Hit.Action!=RA::ArmySlot) RealmUI.Targets.Reset();
	const int A=Hit.A;
	if (Hit.Action==RA::Restart) { Board->StartRealm(); FogRevision=0; RealmUI={}; return; }
	M.Started=true;
	if (M.Phase==ERoundStage::Fight)
	{

		if (Hit.Action==RA::Cast) M.Interact({Obj::Actor(M.Engagement().Leader),Obj::Front()},Intent::Invoke);
		return;
	}
	if (M.Phase==ERoundStage::Report && Hit.Action==RA::Next)
	{
		if (M.Siege)
		{
			RealmUI={};
			RealmUI.City=M.Siege->Gate;
			RealmUI.Hero=RealmUI.ActiveHero=M.Siege->Leader;
			M.ResumeSiege();
			if (auto* PC=Cast<AEWFrontierController>(PlayerOwner)) PC->LookAtMap(M.Leaders[RealmUI.Hero].At);
			return;
		}
		M.NextWave();
		RealmUI={};
		RealmUI.City=M.Defense.Gate;
		return;
	}
	if (M.Phase!=ERoundStage::Manage) return;
	switch (Hit.Action)
	{
	case RA::Map: RealmUI.Page=RP::Map; break;
	case RA::Object: Interact(Hit.Object,A,Intent::Select); break;
	case RA::OpenCity: RealmUI.Hero=-1; RealmUI.Site=-1; RealmUI.Page=RP::City; break;
	case RA::Plan: RealmUI.Page=RP::Plan; break;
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
		if (M.Construct(RealmUI.City,A,Hit.B)) RealmUI.Page=RP::City;
		break;
	case RA::Unit: RealmUI.Page=RP::Unit; break;
	case RA::Status: RealmUI.Page=RP::Status; break;
	case RA::Offer:
	case RA::Magic:
	case RA::Exchange:
	{
		const int Guest=M.Visitor(RealmUI.City,RealmUI.ActiveHero);
		if (M.Interact({Obj::Actor(Guest),Obj::Town(RealmUI.City)},Intent::Exchange)!=Effect::Preview) break;
		RealmUI.OpenExchange(Guest,RealmUI.City);
		if (Hit.Action==RA::Magic) RealmUI.Page=RP::Magic;
		if (Hit.Action==RA::Offer) RealmUI.Page=RP::Offer;
		break;
	}
	case RA::GarrisonCard: Split={A}; break;
	case RA::ArmySlot:
	{
		const auto& Stack=M.Leaders[RealmUI.Visitor].Army[A];
		if (Stack.City==RealmUI.City && Stack.Count) Split={Stack.Tier,A,0,true};
		break;
	}
	case RA::SplitBar: Split.Adjusting=true; RealmSplitAmount(Mouse.X); break;
	case RA::SplitAdjust: Split.Amount=FMath::Max(1,Split.Amount+A); break;
	case RA::SplitCancel: Split={}; break;
	case RA::Transfer:
		if (Split.Amount>0 && M.Interact(RealmUI.VisitPair(),Intent::MoveStack,
			Split.Returning ? -Split.Amount : Split.Amount,Split.Tier,Split.Slot)==Effect::Done) Split={};
		break;
	case RA::Learn: M.Interact(RealmUI.VisitPair(),Intent::Learn); break;
	case RA::Levy: M.Interact({Obj::Town(A),Obj::Front()},Intent::Reinforce,Hit.C); break;
	case RA::Assign: M.Interact({RealmUI.Selected(),Obj::Front()},Intent::Appoint); break;
	case RA::Deliver:
		if (M.Interact(RealmUI.VisitPair(),Intent::Offer)==Effect::Done) RealmUI.Page=RealmUI.ReturnTo;
		break;
	case RA::Count: RealmUI.Troops+=A; break;
	case RA::Assault:
		if (M.Interact({RealmUI.Selected(),Obj::Town(RealmUI.City)},Intent::Siege)==Effect::Moving)
			RealmUI.Page=RP::Map;
		break;
	case RA::Attack:
		if (M.Interact({RealmUI.Selected(),Obj::Town(RealmUI.ExpeditionTarget)},Intent::Siege,RealmUI.Troops)==Effect::Done) RealmUI.Page=RP::Map;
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
	auto Object=[&](FRealmObject Ref,FKey Key=EKeys::LeftMouseButton)
	{
		for (const auto& T:RealmUI.Targets) if (T.Action==RA::Object && T.Object==Ref)
		{
			RealmInput(Key,T.Bounds.GetCenter());
			return;
		}
		ensureAlwaysMsgf(false,TEXT("Object missing at %d"),Frame);
	};
	auto Release=[&](double X,double Y){ RealmRelease(FVector2D(Left,Top)+FVector2D(X,Y)*Scale); };
	using Ref=FRealmObject;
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
	case 39: Object(Ref::Actor(0)); break;
	case 40: Capture(TEXT("RealmPlan.png")); Hit(RA::Assign,0); break;
	case 42: M.Tick(7); Hit(RA::Fight); break;
	case 44: ensure(M.Phase==ERoundStage::Fight && M.Defense.Leader==0); Hit(RA::Cast); break;
	case 46: ensure(M.Defense.SpellUsed && !M.Cast(0)); M.Tick(3.1f); break;
	case 48: Capture(TEXT("RealmFight.png")); break;
	case 50: M.Tick(65); break;
	case 53: ensure(M.Phase==ERoundStage::Report && M.Defense.Sent()==M.Defense.Survivors(true)+M.Defense.Battle.AlliedLosses);
		Capture(TEXT("RealmReport.png")); Hit(RA::Next); break;
	case 55: ensure(M.Round==5); Hit(RA::Restart); break;
	case 57: ensure(!M.Started && M.Remaining==60 && M.Wealth==162); Object(Ref::Actor(0)); break;
	case 59: ensure(RealmUI.Hero==0); Capture(TEXT("RealmHero.png")); M.Explore(0,2); M.Tick(18); break;
	case 60: ensure(M.Offer(0)); break;
	case 61: ensure(M.Leaders[0].Delivering); M.Tick(20); RealmUI.Hero=-1; RealmUI.Page=RP::City; break;
	case 62: ensure(M.CanOffer(0)); Hit(RA::Offer); break;
	case 63: ensure(RealmUI.Page==RP::Offer && M.Leaders[0].Chalice); Capture(TEXT("RealmOffer.png")); Hit(RA::Deliver); break;
	case 65: ensure(M.Works[0].Offered && !M.Leaders[0].Chalice); break;
	case 67: ensure(RealmUI.Page==RP::City); break;
	case 69: Capture(TEXT("RealmVisit.png")); Hit(RA::Exchange); break;
	case 71: Hit(RA::GarrisonCard); Release(315,650); break;
	case 72: Hit(RA::Transfer); break;
	case 73: ensure(M.Leaders[0].Total()>0); Hit(RA::Back); break;
	case 75: Hit(RA::Magic); break;
	case 77: Hit(RA::Learn); break;
	case 79: ensure(M.Leaders[0].Spells==1); Hit(RA::Restart); break;
	case 81:
		M.Territory.Reveal(M.Cities[1].At,1300);
		Object(Ref::Town(0));
		CastChecked<AEWFrontierController>(PlayerOwner)->LookAtMap(M.Cities[1].At);
		break;
	case 83: Object(Ref::Town(1),EKeys::RightMouseButton); break;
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
	case 108: Object(Ref::Actor(0)); break;
	case 111: Object(Ref::Town(0)); break;
	case 112:
		ensure(RealmUI.Page==RP::Map && RealmUI.Hero<0 && RealmUI.City==0 && !M.Leaders[0].Remaining);
		Object(Ref::Actor(0));
		break;
	case 114:
		ensure(M.MaxPickup(0,0)==27);
		Object(Ref::Town(0),EKeys::RightMouseButton);
		break;
	case 115: ensure(M.Leaders[0].Remaining>0 && !M.Leaders[0].Total()); M.Tick(10); break;
	case 118: Capture(TEXT("RealmPickupReady.png")); Hit(RA::GarrisonCard); Release(595,651); break;
	case 119: Hit(RA::Transfer); break;
	case 121:
		ensure(M.Leaders[0].Total()==27 && M.Cities[0].Guard==19 && !M.MaxPickup(0,0));
		Capture(TEXT("RealmPickupDone.png"));
		Hit(RA::ArmySlot,2); Release(492,355);
		break;
	case 122: Hit(RA::Transfer); break;
	case 123: ensure(!M.Leaders[0].Total() && M.Cities[0].Guard==46); RealmInput(EKeys::Escape); break;
	case 125: ensure(RealmUI.Page==RP::Map && RealmUI.Hero==0); Object(Ref::Town(0)); break;
	case 127: Hit(RA::OpenCity); break;
	case 129: ensure(RealmUI.Page==RP::City && RealmUI.Hero<0); Hit(RA::Restart); break;
	case 131: Object(Ref::Actor(0)); break;
	case 134: Object(Ref::Town(0),EKeys::RightMouseButton); ensure(RealmUI.Page==RP::Map && M.Leaders[0].Remaining>0); M.Tick(8); break;
	case 137: ensure(RealmUI.Page==RP::Exchange && RealmUI.Visitor==0); Hit(RA::GarrisonCard); break;
	case 139: Release(731,650); break;
	case 141: ensure(RealmUI.Split.Slot==3 && RealmUI.Split.Amount==27 && !M.Leaders[0].Total()); Click(769,445); Release(769,445); break;
	case 144: ensure(RealmUI.Split.Amount==12 && M.Cities[0].Guard==46); Capture(TEXT("RealmSplit.png")); Hit(RA::Transfer); break;
	case 147: ensure(M.Leaders[0].Army[3].Count==12 && M.Cities[0].Guard==34); Hit(RA::GarrisonCard); Release(312,666); break;
	case 149: Hit(RA::SplitCancel); break;
	case 151: ensure(!M.Leaders[0].Army[0].Count && M.Cities[0].Guard==34); Hit(RA::GarrisonCard); Release(312,666); break;
	case 153: Hit(RA::Transfer); break;
	case 155: ensure(M.Leaders[0].Army[0].Count==15 && M.Leaders[0].Army[3].Count==12); Capture(TEXT("RealmArmy.png")); Hit(RA::Back); break;
	case 157: ensure(RealmUI.Page==RP::Map && RealmUI.Hero==0); Capture(TEXT("RealmRoster.png")); break;
	case 159:
		M.Territory.Reveal(M.Sites[0].At,1100);
		M.Sites[0].Taken=true;
		RealmUI.Site=0; RealmUI.Hero=-1;
		break;
	case 161:
		Capture(TEXT("RealmSite.png"));
		ensure(!RealmUI.Targets.ContainsByPredicate([](const auto& T){return T.Bounds.Min.Y>=692 && T.Bounds.Min.X>=313;}));
		M.Territory.Reveal(M.Cities[1].At,1400);
		M.Leaders[0].At=FGlobe::Canonical(M.Cities[1].At+FVector2D(1700,0));
		break;
	case 163: Object(Ref::Actor(0)); break;
	case 167: Object(Ref::Town(1),EKeys::RightMouseButton); break;
	case 170:
		ensure(RealmUI.Page==RP::Assault && RealmUI.Hero==0 && RealmUI.City==1);
		Capture(TEXT("RealmAssault.png"));
		Hit(RA::Assault);
		break;
	case 172: ensure(M.Leaders[0].Assault==1); M.Tick(8); break;
	case 175: ensure(M.Siege && M.Phase==ERoundStage::Fight && M.AtCity(1,M.Leaders[0].At)); Hit(RA::Cast); M.Tick(2.5f); break;
	case 178: Capture(TEXT("RealmAssaultFight.png")); M.Tick(65); break;
	case 181:
		ensure(M.Siege && M.Phase==ERoundStage::Report && M.Cities[1].Friendly);
		Capture(TEXT("RealmAssaultResult.png"));
		Hit(RA::Next);
		break;
	case 185:
		ensure(!M.Siege && M.Phase==ERoundStage::Manage && M.Round==4 && M.Visitor(1,0)==0 && RealmUI.Hero==0);
		Capture(TEXT("RealmConquest.png"));
		UE_LOG(LogTemp,Display,TEXT("Realm hero siege, combat, capture and same wave resume verified"));
		UE_LOG(LogTemp,Display,TEXT("Realm selected pair, right click arrival, roster split, cancellation and site isolation verified"));
		UE_LOG(LogTemp,Display,TEXT("Realm live field, drag, hero travel and focus, exploration, siege, production, construction, single defense, report and restart verified"));
		UE_LOG(LogTemp,Display,TEXT("Realm pickup preview, travel, transfer, return and city access verified"));
		break;
	}
}
#endif
