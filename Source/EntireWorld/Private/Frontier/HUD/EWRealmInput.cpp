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
	// Newly exposed controls only show hints after the mouse rests on that control.
	if (Key==EKeys::LeftMouseButton || Key==EKeys::RightMouseButton || Key==EKeys::Escape || Key==EKeys::Tab)
		RealmUI.Hover={};
	const double PreviousPick=RealmUI.LastPickTime;
	RealmUI.LastPickTime=-1;
	if (M.Transition.Active() || RealmSystemInput(Key,Pointer)) return;
	if (M.Phase==ERoundStage::Draft || M.Review.Current())
	{
		DeploymentInput(Key,Pointer);
		return;
	}
	const bool Field=M.Phase==ERoundStage::Manage && RealmUI.Page==RP::Map;
	if (Field && Key==EKeys::Tab && M.HeroCount>0)
	{
		const int Next=(RealmUI.Hero+1)%M.HeroCount;
		RealmUI.FocusTown=RealmUI.MarchSelected=false;
		RealmUI.Hero=RealmUI.ActiveHero=Next;
		RealmUI.Site=INDEX_NONE;
		if (auto* PC=Cast<AEWFrontierController>(PlayerOwner)) PC->LookAtMap(M.Leaders[Next].At);
		return;
	}
	auto& Split=RealmUI.Split;
	if (Split.Active() && (Key==EKeys::Escape || (!Split.Picked && Key==EKeys::RightMouseButton)))
	{
		Split={};
		RealmUI.Targets.Reset();
		return;
	}
	if (RealmUI.Page==RP::Encounter && (Key==EKeys::Escape || Key==EKeys::RightMouseButton))
	{
		M.Interact({RealmUI.Selected(),FRealmObject::Site(M.EncounterSite)},ERealmIntent::Withdraw);
		RealmUI.Page=RP::Map;
		return;
	}
	if (Key==EKeys::Escape || (Key==EKeys::RightMouseButton && RealmUI.Page==RP::Journal))
	{
		RealmUI.CloseWindow();
		return;
	}
	if (Key==EKeys::MouseScrollUp || Key==EKeys::MouseScrollDown)
	{
		const int Step=Key==EKeys::MouseScrollUp ? 1 : -1;
		if (RealmUI.Page==RP::Reinforce) RealmUI.DispatchAmount(M,Step);
		else RealmAdjustQuantity(Step);
		return;
	}
	if (Key!=EKeys::LeftMouseButton && Key!=EKeys::RightMouseButton) return;
	float X,Y;
	if (Pointer) Mouse=*Pointer;
	else if (PlayerOwner->GetMousePosition(X,Y)) Mouse={(X-Left)/Scale,(Y-Top)/Scale};
	else return;
	if (Field && MiniBounds.IsInsideOrOn(Mouse))
	{
		NavigateMinimap(Mouse,M.Cities[0].At.X);
		bMiniDrag=Key==EKeys::LeftMouseButton;
		return;
	}
	using Obj=FRealmObject;
	using Intent=ERealmIntent;
	using Effect=ERealmEffect;
	auto Interact=[&](Obj Target,int Id,Intent Gesture,bool Open=false)
	{
		const auto Result=M.Interact({RealmUI.Selected(),Target},Gesture);
		switch (Result)
		{
		case Effect::Focus:
			RealmUI.FocusTown=RealmUI.MarchSelected=false;
			RealmUI.ActiveHero=RealmUI.Hero=Id;
			RealmUI.Site=-1;
			if (Open)
			{
				RealmUI.Page=RP::Character;
				RealmUI.Item=-1;
			}
			// Recenter from the roster only. A field pick must stay under the pointer.
			else if (Field && Mouse.Y>=692)
			{
				if (auto* PC=Cast<AEWFrontierController>(PlayerOwner)) PC->LookAtMap(M.Leaders[Id].At);
			}
			break;
		case Effect::Inspect: RealmUI.FocusTown=RealmUI.MarchSelected=false; RealmUI.Site=Id; RealmUI.Hero=-1; break;
		case Effect::SelectTown:
		case Effect::Enter:
			RealmUI.FocusTown=true;
			RealmUI.MarchSelected=false;
			RealmUI.City=Id;
			RealmUI.Site=RealmUI.Hero=-1;
			if (Open || Result==Effect::Enter) RealmUI.Page=RP::City;
			break;
		case Effect::Reinforce:
			RealmUI.ExpeditionTarget=Id;
			RealmUI.SendFrom=RealmUI.SendTo=INDEX_NONE;
			RealmUI.DispatchAmount(M,12,true);
			RealmUI.SourcePage=0;
			if (M.Guard(RealmUI.City))
			{
				int Before=0;
				for (int I=0;I<RealmUI.City;++I)
					if (I!=Id && M.Cities[I].Friendly && M.Guard(I)) ++Before;
				RealmUI.SourcePage=Before/FRealmPanel::SupplyPageSize;
			}
			RealmUI.Page=RP::Reinforce;
			break;
		case Effect::Preview: RealmUI.OpenExchange(RealmUI.Hero,Id); break;
		case Effect::AssaultPreview:
			RealmUI.ReturnTo=RP::Map;
			RealmUI.City=Id;
			RealmUI.Page=RP::Assault;
			break;
		case Effect::Visiting:
			RealmUI.MeetHero=INDEX_NONE;
			RealmUI.VisitCity=Id;
			RealmUI.VisitHero=RealmUI.Hero;
			break;
		case Effect::Meeting:
			M.NoticeTime=0;
			RealmUI.VisitCity=INDEX_NONE;
			RealmUI.MeetHero=Id;
			RealmUI.VisitHero=RealmUI.Hero;
			break;
		case Effect::Moving: RealmUI.VisitHero=RealmUI.VisitCity=RealmUI.MeetHero=INDEX_NONE; break;
		default: return;
		}
		M.Started=true;
	};
	const int Index=RealmUI.HitIndex(Mouse,Field && Key==EKeys::RightMouseButton);
	if (RealmUI.EditingArmy() && Split.Picked)
	{
		if (Index>=0 && (RealmUI.Targets[Index].Action==RA::ArmySlot || RealmUI.Targets[Index].Action==RA::GarrisonCard || RealmUI.Targets[Index].VisitorCard()))
		{
			const auto& Slot=RealmUI.Targets[Index];
			if (Slot.Object==Split.Pair.From && Slot.A==Split.From) { Split={}; return; }
			Split.Picked=false;
			RealmRelease(Mouse*Scale+FVector2D(Left,Top));
			return;
		}
		Split={};
		if (Key==EKeys::RightMouseButton) return;
	}
	// A city or its visitor is already the source in these panels. Both
	// gestures open the same preview. Spending still needs confirmation.
	const auto TargetAction=Index>=0 ? RealmUI.Targets[Index].Action : RA::Cancel;
	const bool PreviewTarget=(RealmUI.Page==RP::Tech && (TargetAction==RA::Node || TargetAction==RA::Offer)) ||
		(RealmUI.Page==RP::City && (TargetAction==RA::Magic || TargetAction==RA::Exchange || TargetAction==RA::Offer)) ||
		(RealmUI.Page==RP::Magic && TargetAction==RA::Spell);
	if (Key==EKeys::RightMouseButton && !PreviewTarget)
	{
		if (Index>=0)
		{
			const auto Hit=RealmUI.Targets[Index];
			if (Hit.Action==RA::FocusHero && RealmUI.Page==RP::HeroList && RealmUI.ReturnTo==RP::Map &&
				M.HasHero(RealmUI.Hero) && M.HasHero(Hit.A) && Hit.A!=RealmUI.Hero)
			{
				RealmUI.CloseWindow();
				Interact(Obj::Actor(Hit.A),Hit.A,Intent::Command);
				return;
			}
			if (M.WaveTonight() && (Hit.Action==RA::Front || (Field && Hit.Action==RA::Plan)))
			{
				if (RealmUI.Hero>=0) M.Interact({RealmUI.Selected(),Obj::Front()},Intent::Appoint);
				else if (!RealmUI.FocusTown || !M.Cities[RealmUI.City].Friendly) return;
				RealmUI.Page=RP::Plan;
				return;
			}
			if (Hit.Action==RA::RecruitUnit && (RealmUI.Page==RP::Recruit || RealmUI.Page==RP::Estates) &&
				M.OffersUnit(RealmUI.City,ECompany(Hit.A)))
			{
				RealmUI.Inspect(M.NativeStack(RealmUI.City,M.Cities[RealmUI.City].Population,1,ECompany(Hit.A)));
				return;
			}
			if (Hit.Action==RA::InspectUnit || Hit.Action==RA::InspectColumn)
			{
				RealmUI.Preview(M,Hit);
				return;
			}
			if (Hit.Action==RA::ArmySlot || Hit.Action==RA::GarrisonCard)
			{
				const auto* Roster=M.Roster(Hit.Object);
				if (!Roster || !FRealmArmy::Valid(Hit.A)) return;
				const auto& Stack=(*Roster)[Hit.A];
				if (!Stack.Count) return;
				const bool Home=Hit.Action==RA::GarrisonCard && Hit.Object.TownId()==Stack.City;
				RealmUI.Inspect(Stack,Home ? Hit.A : INDEX_NONE);
				return;
			}
		}
		if (!Field)
		{
			RealmUI.CloseWindow();
			return;
		}
		if (Index>=0 && RealmUI.Targets[Index].Action==RA::Object &&
			RealmUI.Targets[Index].Object==Obj::Actor(RealmUI.Targets[Index].A))
		{
			const auto Hit=RealmUI.Targets[Index];
			Interact(Hit.Object,Hit.A,Intent::Command);
			return;
		}
		if (!FRealmPanel::OnMap(Mouse)) return;
		if (Index>=0)
		{
			const auto Hit=RealmUI.Targets[Index];
			if (Hit.Action==RA::Object) Interact(Hit.Object,Hit.A,Intent::Command);
			else if (Hit.Action==RA::CityHeroes) Interact(Obj::Town(Hit.A),Hit.A,Intent::Command);
			return;
		}
		FVector Origin,Ray;
		if (!PlayerOwner->DeprojectScreenPositionToWorld(Left+Scale*Mouse.X,Top+Scale*Mouse.Y,Origin,Ray) || Ray.Z>=0) return;
		const FVector Point=Origin-Ray*(Origin.Z/Ray.Z);
		Interact(Obj::Field({Point.Y,-Point.X}),-1,Intent::Command);
		return;
	}
	if (Index<0)
	{
		if (Field && FRealmPanel::OnMap(Mouse))
		{
			RealmUI.Hero=RealmUI.Site=-1;
			RealmUI.FocusTown=RealmUI.MarchSelected=false;
		}
		return;
	}
	const auto Hit=RealmUI.Targets[Index];
	// A second click can arrive before the next draw. Preserve stable map objects,
	// but discard the old selection's actions and any control that commits an order.
	if (Field && Hit.Action==RA::Object)
		RealmUI.Targets.RemoveAll([](const FRealmHit& T){ return T.Action!=RA::Object; });
	else if (Hit.Action!=RA::GarrisonCard && Hit.Action!=RA::ArmySlot && Hit.Action!=RA::Slider &&
		Hit.Action!=RA::SplitAdjust && Hit.Action!=RA::SplitBar && Hit.Action!=RA::Count)
		RealmUI.Targets.Reset();
	const int A=Hit.A;
	M.Started=true;
	if (M.Phase==ERoundStage::Fight)
	{
		if (Hit.Action==RA::Retreat) M.Retreat();
		if (Hit.Action==RA::Cast && M.Interact({Obj::Actor(M.Engagement().Leader),Obj::Front()},Intent::Invoke,A)!=Effect::Done)
			M.Notify(TEXT("이 주문을 쓸 수 있는 대상이 없습니다"));
		return;
	}
	if (M.Phase==ERoundStage::Report && Hit.Action==RA::ReviewBattle)
	{
		if (M.OpenReview()) RealmUI.OpeningSlot=INDEX_NONE;
		return;
	}
	if (M.Phase==ERoundStage::Report && Hit.Action==RA::Ascend)
	{
		if (M.DayBattle && M.Interact({Obj::Actor(Hit.A),Obj::Site(Hit.B)},Intent::Ascend)==Effect::Done)
			RealmUI.DeploySlot=INDEX_NONE;
		return;
	}
	if (M.Phase==ERoundStage::Report && (Hit.Action==RA::Next || Hit.Action==RA::Organize))
	{
		if (M.DayBattle)
		{
			RealmUI={};
			const auto& Battle=M.DayBattle.GetValue();
			const bool Settle=Battle.Won && Battle.Site>=0 && M.Sites[Battle.Site].Estate();
			if (Battle.Gate>=0) RealmUI.City=Battle.Gate;
			RealmUI.ActiveHero=Battle.Leader;
			if (Settle) RealmUI.Site=Battle.Site;
			else RealmUI.Hero=Battle.Leader;
			if (Hit.Action==RA::Organize && Battle.Won && Battle.Joined+Battle.Stationed+Battle.StoodDown.Total()>0)
				RealmUI.OpenExchange(Battle.Leader,Battle.Gate);
			M.ResumeDayBattle();
			if (auto* PC=Cast<AEWFrontierController>(PlayerOwner))
				PC->LookAtMap(Settle ? M.Sites[Battle.Site].At : M.Leaders[Battle.Leader].At);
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
	case RA::VisitTown:
		if (Field && M.HasHero(RealmUI.Hero) && M.Cities.IsValidIndex(A) && M.Cities[A].Friendly)
			Interact(Obj::Town(A),A,Intent::Command);
		break;
	case RA::Ledger:
		if (RealmUI.Page==RP::City && M.Provinces.RegionOf(RealmUI.City)!=EProvince::None)
			RealmUI.LedgerArea=M.Provinces.RegionOf(RealmUI.City);
		RealmUI.ReturnTo=RealmUI.Page;
		RealmUI.Page=RP::Ledger;
		break;
	case RA::Province:
		if (RealmUI.Page==RP::Ledger && A>0 && A<=ProvinceCount) RealmUI.LedgerArea=EProvince(A);
		break;
	case RA::MarchToSite:
		if (Field && M.HasHero(Hit.B) && !M.Leaders[Hit.B].Remaining &&
			(RealmUI.Site==A || (RealmUI.Hero==Hit.B && M.Leaders[Hit.B].OnwardSite==A)) &&
			M.Interact({Obj::Actor(Hit.B),Obj::Site(A)},Intent::Command)==Effect::Moving)
		{
			RealmUI.ActiveHero=RealmUI.Hero=Hit.B;
			RealmUI.FocusTown=RealmUI.MarchSelected=false;
			RealmUI.Site=INDEX_NONE;
			if (auto* PC=Cast<AEWFrontierController>(PlayerOwner)) PC->LookAtMap(M.Leaders[Hit.B].At);
		}
		break;
	case RA::LocateWonder:
		if (RealmUI.Page==RP::Ledger && M.Sites.IsValidIndex(A) && M.Sites[A].ExpeditionSite() && M.Territory.Known(M.Sites[A].At))
		{
			RealmUI.CloseWindow(true);
			RealmUI.Site=A; RealmUI.Hero=INDEX_NONE;
			RealmUI.FocusTown=RealmUI.MarchSelected=false;
			if (auto* PC=Cast<AEWFrontierController>(PlayerOwner)) PC->LookAtMap(M.Sites[A].At);
		}
		break;
	case RA::Locate:
		if (RealmUI.Page==RP::Ledger && M.Cities.IsValidIndex(A) &&
			(M.Cities[A].Friendly || M.Territory.Known(M.Cities[A].At)))
		{
			RealmUI.CloseWindow(true);
			RealmUI.City=A; RealmUI.FocusTown=true;
			RealmUI.Site=RealmUI.Hero=INDEX_NONE; RealmUI.MarchSelected=false;
			if (auto* PC=Cast<AEWFrontierController>(PlayerOwner)) PC->LookAtMap(M.Cities[A].At);
		}
		break;
	case RA::OriginPage: RealmUI.SourcePage=A; break;
	case RA::Map: RealmUI.CloseWindow(true); break;
	case RA::Object:
	{
		const double Now=FPlatformTime::Seconds();
		const bool Open=Field && PreviousPick>=0 && Now-PreviousPick<=.45 &&
			Hit.Object==RealmUI.Selected() && FVector2D::DistSquared(Mouse,RealmUI.LastPickPoint)<=FMath::Square(12.);
		Interact(Hit.Object,A,Intent::Select,Open);
		if (RealmUI.Page!=RP::Map) RealmUI.Targets.Reset();
		if (Field && !Open && Hit.Object==RealmUI.Selected())
		{
			RealmUI.LastPickTime=Now;
			RealmUI.LastPickPoint=Mouse;
		}
		break;
	}
	case RA::March:
		RealmUI.MarchSelected=true;
		RealmUI.FocusTown=false;
		RealmUI.Site=RealmUI.Hero=-1;
		break;
	case RA::Reward:
		if (!M.HasHero(M.RewardHero)) break;
		RealmUI.Hero=RealmUI.ActiveHero=M.RewardHero;
		RealmUI.FocusTown=RealmUI.MarchSelected=false;
		RealmUI.Site=-1;
		[[fallthrough]];
	case RA::Character: RealmUI.Item=-1; RealmUI.Page=RP::Character; break;
	case RA::Item: RealmUI.Item=A; break;
	case RA::ReadNote:
		if (M.HasHero(Hit.B) && M.Leaders[Hit.B].Journal.IsValidIndex(A))
		{
			if (Field)
			{
				RealmUI.Hero=RealmUI.ActiveHero=Hit.B;
				RealmUI.Item=RealmUI.Site=INDEX_NONE;
				RealmUI.FocusTown=RealmUI.MarchSelected=false;
			}
			RealmUI.Note=A;
			RealmUI.Page=RP::Journal;
		}
		break;
	case RA::Armory:
		if (RealmUI.Page==RP::Character && M.HasHero(RealmUI.Hero))
		{
			RealmUI.GearPick=INDEX_NONE;
			RealmUI.Page=RP::Armory;
		}
		break;
	case RA::GearIndex:
		if ((RealmUI.Page==RP::Armory || RealmUI.Page==RP::GearIndex) && M.HasHero(RealmUI.Hero) && A>=0 && A<int(EKitSlot::Count))
		{
			RealmUI.PartPick=A;
			RealmUI.CatalogPick=INDEX_NONE;
			RealmUI.Page=RP::GearIndex;
		}
		break;
	case RA::BrowseGear:
		if (RealmUI.Page==RP::GearIndex && A>=0 && A<int(EHeroGear::Count) &&
			int(FHeroCard::Slot(EHeroGear(A)))==RealmUI.PartPick) RealmUI.CatalogPick=A;
		break;
	case RA::InspectOwned:
		if (RealmUI.Page==RP::GearIndex && Hit.B==RealmUI.Hero && A==RealmUI.CatalogPick &&
			M.HasHero(RealmUI.Hero) && A>=0 && A<int(EHeroGear::Count) &&
			M.Leaders[RealmUI.Hero].Owns(EHeroGear(A)))
		{
			RealmUI.CloseWindow();
			RealmUI.GearPick=A;
		}
		break;
	case RA::LocateGear:
		if (RealmUI.Page==RP::GearIndex && Hit.B==RealmUI.Hero && A==RealmUI.CatalogPick &&
			M.HasHero(RealmUI.Hero) && A>=0 && A<int(EHeroGear::Count) &&
			!M.Leaders[RealmUI.Hero].Owns(EHeroGear(A)) && M.CanLocateGear(EHeroGear(A)))
		{
			const int Target=M.GearSite(EHeroGear(A));
			RealmUI.CloseWindow(true);
			Interact(Obj::Site(Target),Target,Intent::Select);
			if (auto* PC=Cast<AEWFrontierController>(PlayerOwner)) PC->LookAtMap(M.Sites[Target].At);
		}
		break;
	case RA::PickGear:
		if (RealmUI.Page==RP::Armory && M.HasHero(RealmUI.Hero) && A>=0 && A<int(EHeroGear::Count) &&
			M.Leaders[RealmUI.Hero].Owns(EHeroGear(A))) RealmUI.GearPick=A;
		break;
	case RA::WearGear:
		if (RealmUI.Page==RP::Armory && Hit.B==RealmUI.Hero && A==RealmUI.GearPick && A>=0 && A<int(EHeroGear::Count))
			M.ToggleGear(Hit.B,EHeroGear(A));
		break;
	case RA::HeroBook:
		if (RealmUI.Page==RP::Character && M.HasHero(RealmUI.Hero))
		{
			const auto& H=M.Leaders[RealmUI.Hero];
			RealmUI.Lesson=int(H.HasSecondSpell() ? H.Growth.Prepared : H.Id);
			RealmUI.Page=RP::HeroBook;
		}
		break;
	case RA::PickLesson:
		if (RealmUI.Page==RP::HeroBook && A>=0 && A<FHeroProfile::Count+int(EHeroTalent::Count)) RealmUI.Lesson=A;
		break;
	case RA::PrepareSpell:
		if (RealmUI.Page==RP::HeroBook && Hit.B==RealmUI.Hero && A==RealmUI.Lesson && A>=0 && A<FHeroProfile::Count)
			M.PrepareSpell(Hit.B,EHeroId(A));
		break;
	case RA::HeroGifts:
		if (M.HasHero(A) && M.NextClaimant(A)==A && (RealmUI.Page==RP::Map || (RealmUI.Page==RP::Character && RealmUI.Hero==A)))
		{
			RealmUI.PrizeHero=A;
			RealmUI.GiftParent=RealmUI.Page;
			RealmUI.Page=RP::HeroGifts;
		}
		break;
	case RA::ChooseGift:
		if (RealmUI.Page==RP::HeroGifts && Hit.B==RealmUI.PrizeHero && M.ClaimGift(Hit.B,Hit.C,A) &&
			M.Leaders[Hit.B].Growth.Pending.IsEmpty()) RealmUI.CloseWindow();
		break;
	case RA::InspectColumn:
	case RA::InspectUnit:
		RealmUI.Preview(M,Hit);
		break;
	case RA::ShowForm:
		if (RealmUI.Page!=RP::InspectUnit || A<1 || A>Lineage::LastTier || (A>=Lineage::FirstTier && !Lineage::Valid(Hit.B))) break;
		RealmUI.FormTier=A;
		RealmUI.FormSchool=Lineage::Bound(A,Hit.B);
		RealmUI.ConfirmSchool=false;
		break;
	case RA::PromoteStack:
		if (RealmUI.Page==RP::InspectUnit && !RealmUI.ConfirmSchool && RealmUI.UnitCity==A && RealmUI.UnitSlot==Hit.B &&
			M.Promote(A,Hit.B,RealmUI.Inspected)) RealmUI.Inspect(M.Works[A].Garrison[Hit.B],Hit.B);
		break;
	case RA::SelectAcademy:
		RealmUI.ConfirmSchool=RealmUI.Page==RP::InspectUnit && A==RealmUI.FormSchool && M.CanAdopt(RealmUI.UnitCity,A);
		break;
	case RA::ConfirmAcademy:
		if (RealmUI.Page==RP::InspectUnit && RealmUI.ConfirmSchool && RealmUI.UnitCity==A &&
			Hit.B==RealmUI.FormSchool && M.CanAdopt(A,Hit.B)) M.Adopt(A,Hit.B);
		RealmUI.ConfirmSchool=false;
		break;
	case RA::Estates: RealmUI.Page=RP::Estates; break;
	case RA::FieldOffice:
	case RA::RaidWatch:
		if (M.Land(A,Hit.B) && M.Cities[A].Friendly)
		{
			RealmUI.City=A;
			RealmUI.FieldSite=Hit.B;
			RealmUI.FieldParent=RealmUI.Page==RP::Map ? RP::Map : RealmUI.Page==RP::Estates ? RP::Estates : RP::City;
			RealmUI.Page=RP::FieldOffice;
		}
		break;
	case RA::MusterWatch:
		if (RealmUI.Page==RP::FieldOffice && RealmUI.City==0) M.MusterWatch(A);
		break;
	case RA::FieldSite:
		if (RealmUI.Page==RP::FieldOffice && M.Land(RealmUI.City,A)) RealmUI.FieldSite=A;
		break;
	case RA::Develop:
		if (RealmUI.Page==RP::FieldOffice && Hit.B==RealmUI.FieldSite && Hit.C==RealmUI.City)
			M.Develop(RealmUI.City,Hit.B,EDevelopment(A));
		break;
	case RA::Settle:
		if (RealmUI.Site==Hit.B) M.Interact({RealmUI.Selected(),Obj::Town(A)},Intent::Settle);
		break;
	case RA::Choose:
		if (RealmUI.Page==RP::Encounter &&
			M.Interact({RealmUI.Selected(),Obj::Site(Hit.B)},Intent::Choose,A)==Effect::Done)
		{
			RealmUI.Page=RP::Map;
			if (M.Sites.IsValidIndex(Hit.B) && M.Sites[Hit.B].Wonder==EWonder::Lantern && M.LanternGoal!=INDEX_NONE)
			{
				RealmUI.Hero=M.LanternHero;
				if (auto* PC=Cast<AEWFrontierController>(PlayerOwner)) PC->LookAtMap(M.Sites[M.LanternGoal].At);
			}
			else if (M.HasHero(M.RewardHero))
				if (auto* PC=Cast<AEWFrontierController>(PlayerOwner)) PC->LookAtMap(M.Leaders[M.RewardHero].At);
		}
		break;
	case RA::Engage:
	case RA::Withdraw:
	{
		if (M.Interact({RealmUI.Selected(),Obj::Site(M.EncounterSite)},Hit.Action==RA::Engage ? Intent::Engage : Intent::Withdraw)==Effect::Done)
			RealmUI.Page=RP::Map;
		break;
	}
	case RA::Origin:
		if (RealmUI.Page==RP::Reinforce && M.Cities.IsValidIndex(A) && M.Cities[A].Friendly && A!=RealmUI.ExpeditionTarget)
		{
			RealmUI.City=A;
			RealmUI.SendFrom=RealmUI.SendTo=INDEX_NONE;
			RealmUI.DispatchAmount(M,12,true);
		}
		break;
	case RA::SendSlot:
		if (RealmUI.Page!=RP::Reinforce || (A!=INDEX_NONE && !FRealmArmy::Valid(A)) || M.Expedition) break;
		if (Hit.B)
		{
			if (RealmUI.SendFrom>=0) RealmUI.SendTo=A;
		}
		else
		{
			RealmUI.SendFrom=A;
			RealmUI.SendTo=INDEX_NONE;
			RealmUI.DispatchAmount(M,A==INDEX_NONE ? 12 : RealmUI.DispatchLimit(M),true);
		}
		break;
	case RA::Spell: RealmUI.Spell=A; break;
	case RA::PickVisitor: RealmUI.ActiveHero=A; break;
	case RA::OpenCity: RealmUI.Page=RP::City; break;
	case RA::EndDay:
		if (Field && !M.WaveTonight()) M.EndDay();
		break;
	case RA::Forecast: RealmUI.Page=RP::Plan; break;
	case RA::RaidGoal:
		if (RealmUI.Page==RP::Plan && A==M.RaidCity &&
			M.Interact({Obj::Actor(M.Defender),Obj::Town(A)},Intent::Command)==Effect::AssaultPreview)
		{
			RealmUI.Hero=RealmUI.ActiveHero=M.Defender;
			RealmUI.ReturnTo=RP::Plan;
			RealmUI.City=A;
			RealmUI.Site=-1;
			RealmUI.FocusTown=RealmUI.MarchSelected=false;
			RealmUI.Page=RP::Assault;
		}
		break;
	case RA::Plan:
		if (!M.WaveTonight()) break;
		if (M.HasHero(RealmUI.Hero)) M.Interact({RealmUI.Selected(),Obj::Front()},Intent::Appoint);
		RealmUI.Page=RP::Plan;
		break;
	case RA::Stock: case RA::FindSource: case RA::SupplyHero: case RA::SupplyCity:
	case RA::SupplyAmount: case RA::BuyMarch: case RA::BuyMuster:
		RealmTreasuryInput(Hit);
		break;
	case RA::Back: RealmUI.CloseWindow(); break;
	case RA::CityHeroes:
		if (!Field || !FRealmVisitors(M).Grouped(A)) break;
		[[fallthrough]];
	case RA::HeroList:
		if (RealmUI.Page==RP::Plan || RealmUI.Page==RP::Map)
		{
			RealmUI.ListTown=Hit.Action==RA::CityHeroes ? A : INDEX_NONE;
			RealmUI.ReturnTo=RealmUI.Page;
			RealmUI.Page=RP::HeroList;
		}
		break;
	case RA::FocusHero:
		if (RealmUI.Page!=RP::HeroList || !M.HasHero(A) ||
			(RealmUI.ListTown!=INDEX_NONE && !M.IsVisitor(RealmUI.ListTown,A))) break;
		RealmUI.CloseWindow();
		if (RealmUI.Page==RP::Plan) M.Interact({Obj::Actor(A),Obj::Front()},Intent::Appoint);
		else
		{
			Interact(Obj::Actor(A),A,Intent::Select);
			if (auto* PC=Cast<AEWFrontierController>(PlayerOwner)) PC->LookAtMap(M.Leaders[A].At);
		}
		break;
	case RA::Tavern: RealmUI.Page=RP::Tavern; break;
	case RA::Hire:
		if (RealmUI.Page==RP::Tavern && Hit.B==RealmUI.City &&
			M.Interact({Obj::Town(Hit.B),Obj::Actor(M.HeroCount)},Intent::Hire,Hit.C,A)==Effect::Done)
		{
			RealmUI.ActiveHero=M.HeroCount-1;
			RealmUI.Page=RP::City;
		}
		break;
	case RA::RecruitUnit:
	{
		const auto Kind=ECompany(A);
		if (RealmUI.Page==RP::Map)
		{
			// Revalidate the selected estate and its owning town before entering recruitment.
			if (RealmUI.Site!=Hit.C || !M.Sites.IsValidIndex(Hit.C) || !M.IsBeast(Kind) ||
				!M.Sites[Hit.C].Supplies(Hit.B,Kind) || !M.OffersUnit(Hit.B,Kind)) break;
			Interact(Obj::Town(Hit.B),Hit.B,Intent::Select,true);
			if (RealmUI.Page!=RP::City) break;
		}
		else if (RealmUI.Page!=RP::Recruit && RealmUI.Page!=RP::Estates) break;
		if (M.OffersUnit(RealmUI.City,Kind)) RealmUI.OpenRecruitment(Kind);
		break;
	}
	case RA::Recruit: RealmUI.OpenRecruitment(); break;
	case RA::Slider: RealmUI.Sliding=true; RealmUI.Quantity=FRealmPanel::SliderCount(Mouse.X,M.MaxOrder(RealmUI.City,RealmUI.RecruitAt,RealmUI.Recruiting)); break;
	case RA::Order:
		if (RealmUI.Page==RP::Recruit && M.Recruit(RealmUI.City,RealmUI.Quantity,RealmUI.RecruitAt,RealmUI.Recruiting))
		{
			RealmUI.Sliding=false;
			RealmUI.Page=RP::City;
		}
		break;
	case RA::Lots: RealmUI.ShowLots=!RealmUI.ShowLots; break;
	case RA::Skyline: RealmUI.Page=RP::Skyline; break;
	case RA::Guilds:
	case RA::Landmark:
	{
		const int City=RealmUI.City;
		if (!M.Cities.IsValidIndex(City) || !M.Cities[City].Friendly || A<0 || A>=FCityBlueprint::End) break;
		RealmUI.BranchParent=RealmUI.Page==RP::City ? RP::City : RP::Tech;
		if (Hit.Action==RA::Landmark && A<FCityBlueprint::Core) RealmUI.PreviewBuilding(A,M.Cities[City].School);
		if (Hit.Action==RA::Guilds || FCityBlueprint::IsGuild(A))
		{
			RealmUI.TradePage=0;
			RealmUI.Page=RP::Guilds;
		}
		else if (FCityBlueprint::IsDistrict(A))
		{
			const int Current=M.Works[City].District();
			RealmUI.District=Current>=0 ? Current : A;
			RealmUI.Page=RP::Districts;
		}
		else RealmUI.Page=RP::Tech;
		break;
	}
	case RA::TradePage: RealmUI.TradePage=A; break;
	case RA::Pact:
		if (RealmUI.Page==RP::Guilds && M.SignPact(RealmUI.City,A)) RealmUI.TradePage=0;
		break;
	case RA::Dissolve:
		if (RealmUI.Page==RP::Guilds) M.EndPact(RealmUI.City);
		break;
	case RA::Districts:
	{
		RealmUI.BranchParent=RealmUI.Page==RP::City ? RP::City : RP::Tech;
		const int Current=M.Works[RealmUI.City].District();
		RealmUI.District=Current>=0 ? Current : int(EDistrict::Granary);
		if (RealmUI.Page==RP::City) RealmUI.PreviewBuilding(0);
		RealmUI.Page=RP::Districts;
		break;
	}
	case RA::District: RealmUI.District=A; break;
	case RA::Tech:
	{
		const int City=RealmUI.City;
		const auto& Work=M.Works[City];
		const int Last=FCityBlueprint::Core-1;
		int Next=FMath::Min(Last,M.Cities[City].Population*2-1);
		if (Work.Building>=0 && Work.Building<=Last) Next=Work.Building;
		else if (Work.Has(Next)) Next=FMath::Min(Last,Next+1);
		RealmUI.PreviewBuilding(Next,M.Cities[City].School);
		RealmUI.Page=RP::Tech;
		break;
	}
	case RA::Node:
		if (RealmUI.Page==RP::Tech) RealmUI.PreviewBuilding(A,Hit.B);
		break;
	case RA::Build:
		if (M.Construct(RealmUI.City,A,Hit.B))
		{
			RealmUI.Page=RP::City;
			RealmUI.RevealCity=INDEX_NONE;
			RealmUI.ShowLots=false;
		}
		break;
	case RA::Offer:
	case RA::Magic:
	case RA::Exchange:
	{
		const int Guest=M.Visitor(RealmUI.City,RealmUI.ActiveHero);
		if (M.Interact({Obj::Actor(Guest),Obj::Town(RealmUI.City)},Intent::Exchange)!=Effect::Preview) break;
		RealmUI.OpenExchange(Guest,RealmUI.City);
		if (Hit.Action==RA::Magic)
		{
			RealmUI.Spell=RealmUI.City;
			const int Other=(RealmUI.City+1)%M.Cities.Num();
			if (!M.CanStudy(RealmUI.City,Guest,RealmUI.City) && M.CanStudy(RealmUI.City,Guest,Other)) RealmUI.Spell=Other;
			RealmUI.Page=RP::Magic;
		}
		if (Hit.Action==RA::Offer) RealmUI.Page=RP::Offer;
		break;
	}
	case RA::GarrisonCard:
	case RA::ArmySlot:
	{
		const auto& Stack=(*M.Roster(Hit.Object))[A];
		if (Stack.Count)
		{
			Split={};
			Split.Pair.From=Hit.Object;
			Split.From=A;
			Split.Source=Stack;
		}
		else if (RealmUI.Page==RP::City && M.RecruitSlot(RealmUI.City,A)>=0)
		{
			RealmUI.OpenRecruitment(ECompany::Regular,A);
		}
		break;
	}
	case RA::SplitBar: Split.Adjusting=true; RealmSplitAmount(Mouse.X); break;
	case RA::SplitAdjust: RealmAdjustQuantity(A,Hit.B!=0); break;
	case RA::SplitCancel: Split={}; break;
	case RA::Transfer:
		if (Split.Amount>0 && Split.Preview(M).Limit>=Split.Amount)
			M.Interact(Split.Pair,Intent::MoveStack,Split.Amount,Split.From,Split.To);
		Split={};
		break;
	case RA::Learn: M.Interact(RealmUI.VisitPair(),Intent::Learn,0,RealmUI.Spell+1); break;
	case RA::Assign: M.Interact({Obj::Actor(A),Obj::Front()},Intent::Appoint); break;
	case RA::Deliver:
		if (M.Interact(RealmUI.VisitPair(),Intent::Offer)==Effect::Done) RealmUI.Page=RealmUI.ReturnTo;
		break;
	case RA::Count:
		if (RealmUI.Page==RP::Reinforce) RealmUI.DispatchAmount(M,A,Hit.B!=0);
		break;
	case RA::ViaBridge:
		if (RealmUI.Page==RP::Assault)
			if (const auto Via=M.EarlierCrossing(RealmUI.Hero,RealmUI.City))
				if (M.Interact({RealmUI.Selected(),Obj::Field(Via->At)},Intent::Command)==Effect::Moving)
				{
					RealmUI.VisitHero=RealmUI.VisitCity=INDEX_NONE;
					RealmUI.Page=RP::Map;
					M.Notify(TEXT("다리 방향으로 이동   ·   도착 후 적 성을 다시 우클릭하세요"));
				}
		break;
	case RA::Assault:
		if (M.Interact({RealmUI.Selected(),Obj::Town(RealmUI.City)},Intent::Siege)==Effect::Moving)
			RealmUI.Page=RP::Map;
		break;
	case RA::Reinforce:
		if (RealmUI.Page==RP::Reinforce && M.Interact({Obj::Town(RealmUI.City),Obj::Town(RealmUI.ExpeditionTarget)},
			RealmUI.SendFrom==INDEX_NONE ? Intent::Reinforce : Intent::SendStack,
			RealmUI.Troops,RealmUI.SendFrom,RealmUI.SendTo)==Effect::Done)
		{
			RealmUI.SendFrom=RealmUI.SendTo=INDEX_NONE;
			RealmUI.Page=RP::Map;
			RealmUI.MarchSelected=true;
		}
		break;
	case RA::Fight: if (RealmUI.Page==RP::Plan && M.WaveTonight()) M.EndDay(); break;
	default: break;
	}
}

#if !UE_BUILD_SHIPPING
void AEWFrontierHUD::RealmChecks()
{
	if (FParse::Param(FCommandLine::Get(),TEXT("EWOpeningChecks"))) { OpeningChecks(); return; }
	static int Frame=0;
	static double BeforeDrag=0;
	static ECompany FirstCamp=ECompany::Regular;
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
	auto Hit=[&](RA Action,int Value=INDEX_NONE,FKey Key=EKeys::LeftMouseButton,int Branch=INDEX_NONE)
	{
		if (Action==RA::Restart) { Board->StartRealm(); RealmUI={}; FogRevision=0; return; }
		for (const auto& T:RealmUI.Targets)
			if (T.Action==Action && (Value==INDEX_NONE || T.A==Value) && (Branch==INDEX_NONE || T.B==Branch))
			{
				const auto P=T.Bounds.GetCenter();
				RealmInput(Key,P);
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
	if (FParse::Param(FCommandLine::Get(),TEXT("EWStoryChecks")))
	{
		auto Visit=[&](EDiscovery Kind,int Hero)
		{
			const int Index=M.Sites.IndexOfByPredicate([Kind](const auto& S){return S.Discovery==Kind;});
			if (!ensure(Index>=0)) return;
			const auto At=M.Sites[Index].At;
			RealmUI={};
			M.Leaders[Hero].At=At;
			M.Territory.Reveal(At,2200);
			CastChecked<AEWFrontierController>(PlayerOwner)->LookAtMap(At);
			ensure(M.Explore(Hero,Index));
			M.Tick(1);
		};
		const auto& Notes=M.Leaders[0].Journal;
		switch (++Frame)
		{
		case 3: Visit(EDiscovery::Beacon,0); break;
		case 6: Capture(TEXT("StoryVisit.png")); Hit(RA::Withdraw); break;
		case 8: ensure(Notes.IsEmpty() && M.EncounterHero<0); Visit(EDiscovery::Beacon,0); break;
		case 10: Hit(RA::Choose,1); break;
		case 12:
			ensure(Notes.Num()==1 && M.Leaders[0].Equipped(EDiscovery::Beacon));
			Capture(TEXT("StoryLoot.png")); Hit(RA::ReadNote); break;
		case 14:
			ensure(RealmUI.Page==RP::Journal && RealmUI.Note==0);
			Capture(TEXT("StoryJournal.png")); RealmInput(EKeys::Escape); break;
		case 16: ensure(RealmUI.Page==RP::Character); Hit(RA::Item,7); break;
		case 18: Capture(TEXT("StoryInventory.png")); Visit(EDiscovery::Spring,0); break;
		case 20: Hit(RA::Choose,0); break;
		case 22: ensure(Notes.Num()==2 && !M.Leaders[0].Equipped(EDiscovery::Spring)); Hit(RA::ReadNote); break;
		case 24: Capture(TEXT("StorySpring.png")); Hit(RA::ReadNote,0); break;
		case 26: ensure(RealmUI.Note==0); Hit(RA::ReadNote,1); break;
		case 28: ensure(RealmUI.Note==1); RealmInput(EKeys::RightMouseButton); break;
		case 29: ensure(RealmUI.Page==RP::Character); Hit(RA::ReadNote); break;
		case 30:
			ensure(RealmUI.Page==RP::Journal);
			RealmInput(EKeys::RightMouseButton,FVector2D(800,450));
			ensure(RealmUI.Page==RP::Character);
			Visit(EDiscovery::Caravan,1);
			break;
		case 32: Capture(TEXT("StoryMarket.png")); Hit(RA::Choose,1); break;
		case 34: ensure(Notes.Num()==2 && M.Leaders[1].Journal.Num()==1); Hit(RA::Reward); break;
		case 36:
			ensure(RealmUI.Page==RP::Character && RealmUI.Hero==1);
			Capture(TEXT("StorySerin.png"));
			RealmUI={}; RealmUI.Hero=0;
			M.Leaders[0].At=M.Sites[2].At;
			M.Territory.Reveal(M.Sites[2].At,1350);
			ensure(M.Explore(0,2)); M.Tick(1);
			break;
		case 38: ensure(Notes.Num()==3 && M.Leaders[0].Carries(0)); Hit(RA::ReadNote); break;
		case 40:
			Capture(TEXT("StoryChalice.png")); RealmUI={};
			M.Leaders[0].At=M.Cities[0].At;
			ensure(M.Interact({Ref::Actor(0),Ref::Town(0)},ERealmIntent::Offer)==ERealmEffect::Done);
			RealmUI.Page=RP::Character; RealmUI.Hero=0; break;
		case 42: Hit(RA::ReadNote); break;
		case 44:
			ensure(RealmUI.Note==2 && M.Works[0].Offered && !M.Leaders[0].Carries(0));
			Capture(TEXT("StoryOffered.png")); RealmUI={}; RealmUI.FocusTown=true; break;
		case 46:
			M.RewardTime=M.NoticeTime=0;
			break;
		case 47:
			Capture(TEXT("StoryTown.png"));
			M.Ending=ERealmEnding::Victory; bRealmFinish=true;
			break;
		case 48:
			Capture(TEXT("StoryEnding.png"));
			bRealmFinish=false; M.Title=true;
			break;
		case 49:
			Capture(TEXT("StoryOpening.png"));
			M.Title=false; Hit(RA::Restart);
			break;
		case 50:
			ensure(M.Leaders[0].Journal.IsEmpty() && M.Leaders[1].Journal.IsEmpty());
			UE_LOG(LogTemp,Display,TEXT("STORY-TEST Choice, reread, paging, heroes, offering and restart verified"));
			FPlatformMisc::RequestExit(false); break;
		}
		return;
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("EWHomecoming")))
	{
		if (M.Transition.Active()) { M.Tick(3); return; }
		switch (++Frame)
		{
		case 3:
			ensure(M.Round==8 && M.RaidCity==0 && M.RaidCount()==4 && M.Guard(0)==6 && M.HeroCount==2);
			Capture(TEXT("HomecomingStart.png")); Object(Ref::Actor(0)); break;
		case 5: Object(Ref::Town(0),EKeys::RightMouseButton); break;
		case 7:
			ensure(RealmUI.Page==RP::Assault && !M.SiegePlan(0,0).StoodDown.Total());
			Capture(TEXT("HomecomingBefore.png")); Hit(RA::Map); break;
		case 9:
			Object(Ref::Actor(1),EKeys::RightMouseButton);
			M.Tick(4); break;
		case 11:
			ensure(RealmUI.Page==RP::Meeting && M.Together(0,1) && M.NoticeTime<=0);
			Capture(TEXT("HomecomingMeeting.png"));
			Click(317,378); Release(455,683); break;
		case 13:
			ensure(RealmUI.Split.Amount==5 && RealmUI.Split.Pair.From.ActorId()==1 && RealmUI.Split.Pair.To.ActorId()==0 &&
				M.SiegePlan(1,0).StoodDown.Total()==5 && !M.SiegePlan(0,0).StoodDown.Total());
			Capture(TEXT("HomecomingGive.png")); Hit(RA::Transfer); break;
		case 15:
			ensure(M.Leaders[0].Total()==15 && !M.Leaders[1].Total() &&
				M.SiegePlan(0,0).StoodDown.Total()==5 && !M.SiegePlan(1,0).StoodDown.Total());
			RealmInput(EKeys::Escape); break;
		case 17: Object(Ref::Town(0),EKeys::RightMouseButton); break;
		case 19:
			ensure(RealmUI.Page==RP::Assault && M.SiegePlan(0,0).StoodDown.Total()==5 &&
				M.SiegePlan(0,0,true).StoodDown.Total()==1);
			Capture(TEXT("HomecomingAfter.png")); Hit(RA::Assault); M.Tick(4); break;
		case 21:
			ensure(M.DayBattle && M.Engagement().Battle.EnemyTotal==1);
			Capture(TEXT("HomecomingDraft.png")); Hit(RA::BeginFight); M.Tick(61); break;
		case 23:
			ensure(M.Phase==ERoundStage::Report && M.Cities[0].Friendly && M.Guard(0)==5 && !M.RaidCount());
			Capture(TEXT("HomecomingVictory.png")); Hit(RA::Organize); break;
		case 25:
			ensure(RealmUI.Page==RP::Exchange && RealmUI.City==0 && RealmUI.Visitor==0);
			Capture(TEXT("HomecomingSaved.png"));
			UE_LOG(LogTemp,Display,TEXT("HOMECOMING-UI: received five home troops, spared five before dispatch"));
			break;
		case 28: FPlatformMisc::RequestExit(false); break;
		}
		return;
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("EWMeetingChecks")))
	{
		switch (++Frame)
		{
		case 2:
			RealmUI={};
			M.Title=false;
			M.Started=true;
			M.Leaders[0].At=M.Cities[0].At;
			M.Leaders[1].At=FRealmGlobe::Canonical(M.Cities[0].At+FVector2D(1300,0));
			M.Leaders[0].Army.Put(0,{0,2,9});
			M.Leaders[1].Army.Put(0,{1,2,3});
			M.RevealField();
			break;
		case 4: Object(Ref::Actor(0)); break;
		case 6:
			Object(Ref::Actor(1),EKeys::RightMouseButton);
			ensure(M.Leaders[0].Remaining>0);
			M.Tick(5);
			break;
		case 8:
			ensure(RealmUI.Page==RP::Meeting && M.Together(0,1));
			Capture(TEXT("MeetingArmies.png"));
			Click(317,683); Release(455,378); break;
		case 10:
		{
			ensure(RealmUI.Split.Amount==9);
			// Move to the fourth of nine selectable quantities, inclusive of both ends.
			using Panel=HUD::FRealmPanel;
			const float X=Panel::SplitBarLeft+Panel::SplitBarWidth*(3.f/8.f);
			Click(X,Panel::SplitBarY); Release(X,Panel::SplitBarY); break;
		}
		case 12:
			ensure(RealmUI.Split.Amount==4);
			Capture(TEXT("MeetingTransfer.png")); Hit(RA::Transfer); break;
		case 14:
			ensure(M.Leaders[1].Total()==7 && M.Leaders[0].Total()==5);
			Capture(TEXT("MeetingReceived.png"));
			Click(317,378); Release(317,683); break;
		case 16:
			ensure(RealmUI.Split.Preview(M).Swap);
			Capture(TEXT("MeetingSwap.png")); Hit(RA::Transfer); break;
		case 18:
			ensure(M.Leaders[1].Total()==9 && M.Leaders[0].Total()==3 && M.Leaders[0].Army[0].City==1);
			RealmInput(EKeys::Escape); break;
		case 20:
			ensure(RealmUI.Page==RP::Map && RealmUI.Hero==0 && RealmUI.Visitor==INDEX_NONE);
			Capture(TEXT("MeetingTogether.png"));
			if (!ensure(M.Interact({Ref::Town(0),Ref::Actor(2)},ERealmIntent::Hire,
				M.Week(),M.Taverns[0].Seats[0])==ERealmEffect::Done && M.HeroCount==3))
			{ FPlatformMisc::RequestExit(false); return; }
			M.Leaders[2].At=M.Leaders[0].At;
			break;
		case 22: Hit(RA::HeroList); break;
		case 24:
			ensure(RealmUI.Page==RP::HeroList && RealmUI.Hero==0);
			Capture(TEXT("MeetingList.png"));
			Hit(RA::FocusHero,2,EKeys::RightMouseButton); break;
		case 26:
			ensure(RealmUI.Page==RP::Meeting && RealmUI.Hero==0 && RealmUI.Visitor==2 && M.Together(0,2));
			Capture(TEXT("MeetingThird.png"));
			Click(317,683); Release(317,378); break;
		case 28: Hit(RA::Transfer); break;
		case 30:
			ensure(!M.Leaders[0].Total() && M.Leaders[1].Total()==9 && M.Leaders[2].Total()==3);
			UE_LOG(LogTemp,Display,TEXT("MEETING-UI: movement, transfer, swap, return, third commander by roster"));
			break;
		case 33: FPlatformMisc::RequestExit(false); break;
		}
		return;
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("EWReclaimChecks")))
	{
		if (M.Transition.Active()) { M.Tick(3); return; }
		switch (++Frame)
		{
		case 2:
		{
			const auto& Map=Board->Session.View();
			M=FRealm(Map.Towns(),Map.Camps(),ERealmStart::NewGame,311);
			RealmUI={};
			FogRevision=0;
			M.Liberate(1);
			M.Works[1].Garrison={};
			M.Leaders[0].At=M.Cities[1].At;
			M.Leaders[0].Army.Put(0,{0,2,12});
			M.Leaders[0].Army.Put(1,{1,2,3});
			M.Leaders[1].At=M.Cities[0].At;
			M.Defense.Gate=1;
			M.Defense.Name=M.Cities[1].Name+TEXT(" 방어전");
			M.Round=7;
			M.Started=true;
			M.Assign(1,0);
			M.EndDay();
			break;
		}
		case 4: ensure(M.ConfirmDeployment()); M.Tick(61); break;
		case 6:
			ensure(M.Defense.CityLost && M.Defense.Conscripted==5);
			Capture(TEXT("ReclaimLoss.png")); Hit(RA::Next); break;
		case 8:
			ensure(M.Round==8 && M.RaidCity==1);
			Hit(RA::Forecast); break;
		case 10:
			Capture(TEXT("ReclaimForecast.png")); Hit(RA::RaidGoal); break;
		case 12:
			ensure(RealmUI.Page==RP::Assault && !M.SiegePlan(1,1).StoodDown.Total());
			Capture(TEXT("ReclaimAway.png")); Hit(RA::Map); break;
		case 14: Hit(RA::Forecast); break;
		case 15: Hit(RA::Assign,0); break;
		case 16: Hit(RA::RaidGoal); break;
		case 18:
			ensure(RealmUI.Page==RP::Assault && M.SiegePlan(0,1).StoodDown.Total()==3);
			Capture(TEXT("ReclaimPlan.png")); Hit(RA::Assault); break;
		case 20:
			ensure(M.DayBattle && M.Engagement().Battle.EnemyTotal==3);
			Capture(TEXT("ReclaimDraft.png")); Hit(RA::BeginFight); M.Tick(61); break;
		case 22:
			ensure(M.Phase==ERoundStage::Report && M.Cities[1].Friendly && M.Guard(1)==3);
			Capture(TEXT("ReclaimVictory.png")); Hit(RA::Organize); break;
		case 24:
			ensure(RealmUI.Page==RP::Exchange && RealmUI.City==1 && RealmUI.Visitor==0);
			Capture(TEXT("ReclaimExchange.png"));
			UE_LOG(LogTemp,Display,TEXT("RECLAIM-UI: loss, forecast, siege, rescue, exchange"));
			break;
		case 28: FPlatformMisc::RequestExit(false); break;
		}
		return;
	}
	const bool WildChecks=FParse::Param(FCommandLine::Get(),TEXT("EWWildsChecks"));
	if (WildChecks && !Frame) Frame=465;
	if (FParse::Param(FCommandLine::Get(),TEXT("EWConquestChecks")))
	{
		// Rehearse the same spell on opposite teams through the real plan and battle panels.
		if (M.Transition.Active()) { M.Tick(3); return; }
		switch (++Frame)
		{
		case 2:
		{
			const auto& Map=Board->Session.View();
			M=FRealm(Map.Towns(),Map.Camps(),ERealmStart::NewGame,310);
			RealmUI={};
			FogRevision=0;
			M.Visit(0,0); M.Tick(4);
			ensure(M.Visitor(0,0)==0);
			M.Interact({Ref::Town(0),Ref::Actor(0)},ERealmIntent::MoveStack,23,0,0);
			break;
		}
		case 3: Hit(RA::Forecast); break;
		case 4:
		{
			ensure(RealmUI.Page==RP::Plan && M.Round==1 && !M.TargetKnown());
			Capture(TEXT("ConquestOpening.png")); Hit(RA::Map);
			for (int Day=1;Day<=3;++Day)
			{
				M.Travel(0,M.Cities[1].At); M.Tick(4);
				M.EndDay(); M.Tick(1);
			}
			CastChecked<AEWFrontierController>(PlayerOwner)->LookAtMap(M.Cities[1].At);
			break;
		}
		case 6:
			ensure(M.Round==4 && M.Leaders[0].Total()==23 && M.Guard(1)==14);
			Capture(TEXT("ConquestMap.png")); Hit(RA::Forecast); break;
		case 8:
			ensure(RealmUI.Page==RP::Plan && M.RaidCount()==3);
			Capture(TEXT("ConquestForecast.png")); Hit(RA::InspectColumn,1); break;
		case 10:
			ensure(RealmUI.Page==RP::InspectUnit && RealmUI.UnitCity==1);
			Capture(TEXT("ConquestUnit.png")); Hit(RA::Back); break;
		case 12:
			ensure(RealmUI.Page==RP::Plan); Hit(RA::Map);
			M.EndDay(); M.Tick(1);
			M.Travel(0,M.Cities[1].At); M.Tick(4);
			ensure(M.AtCity(1,M.Leaders[0].At) && M.Guard(1)==11 && M.Column.Count==3);
			RealmUI.Page=RP::Plan;
			break;
		case 13: Hit(RA::RaidGoal);
			break;
		case 14:
			ensure(M.Leaders[0].Army.Fighters()==6 && RealmUI.Page==RP::Assault);
			Hit(RA::ArmySlot,0); Release(275,530);
			break;
		case 15:
			ensure(RealmUI.Split.Amount==23);
			Click(788,445); Release(788,445);
			break;
		case 16:
			ensure(RealmUI.Split.Amount==11);
			Capture(TEXT("ConquestSplit.png")); Hit(RA::Transfer);
			break;
		case 18:
			ensure(M.Leaders[0].Army.Fighters()==12 && M.Leaders[0].Total()==23);
			Capture(TEXT("ConquestSiege.png")); Hit(RA::Assault); break;
		case 20:
			ensure(M.DayBattle && M.Phase==ERoundStage::Draft);
			Capture(TEXT("ConquestDraft.png")); Hit(RA::BeginFight); M.Tick(5.2f); break;
		case 22:
			ensure(M.Phase==ERoundStage::Fight && M.Engagement().Battle.Units.Last().Stats.Skill==ECitySkill::Moonfall);
			Capture(TEXT("ConquestEnemy.png")); M.Tick(61); break;
		case 24:
			if (!ensure(M.Phase==ERoundStage::Report && M.Cities[1].Friendly && M.Engagement().Joined==3)) return;
			ensure(M.Engagement().Battle.EnemyFeat.Skill==ECitySkill::Moonfall);
			Capture(TEXT("ConquestReward.png")); Hit(RA::Organize); break;
		case 26:
			ensure(RealmUI.Page==RP::Exchange && RealmUI.City==1 && RealmUI.Visitor==0);
			Capture(TEXT("ConquestOrganize.png"));
			RealmInput(EKeys::Escape);
			ensure(RealmUI.Page==RP::Map);
			ensure(M.Round==5 && M.Cities[1].Friendly && M.Leaders[0].Army[2].City==1);
			for (int Day=5;Day<=6;++Day)
			{
				M.Visit(0,0); M.Tick(4);
				M.EndDay(); M.Tick(1);
			}
			M.Visit(0,0); M.Tick(4);
			break;
		case 28: Hit(RA::Plan); break;
		case 30: Capture(TEXT("ConquestBoth.png")); Hit(RA::Fight); break;
		case 32:
			ensure(!M.DayBattle && M.Phase==ERoundStage::Draft && M.Defense.Battle.SlotOrigin[2]==1);
			Hit(RA::BeginFight); M.Tick(5.2f); break;
		case 34: Capture(TEXT("ConquestAlly.png")); M.Tick(FMath::Max(0.f,6.47f-M.Defense.Battle.FightSeconds)); break;
		case 35:
			ensure(M.Defense.Battle.Strikes.ContainsByPredicate([](const auto& S){return S.Allied && S.Skill==ECitySkill::Moonfall;}));
			Capture(TEXT("ConquestImpact.png")); M.Tick(61); break;
		case 37:
			ensure(M.Defense.Won && M.Phase==ERoundStage::Report);
			ensure(M.Defense.Battle.FriendlyFeat.Skill==ECitySkill::Moonfall);
			Capture(TEXT("ConquestDefended.png"));
			UE_LOG(LogTemp,Display,TEXT("CITY-TEST Captured Moonfall and cast it against the departed column"));
			break;
		case 40: FPlatformMisc::RequestExit(false); break;
		}
		return;
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("EWProvinceChecks")))
	{
		// Compare the same gate before and after three guards leave, then fight for the regional bonus.
		if (M.Transition.Active()) { M.Tick(3); return; }
		switch (++Frame)
		{
		case 2:
		{
			const auto& Map=Board->Session.View();
			M=FRealm(Map.Towns(),Map.Camps(),ERealmStart::NewGame,310);
			RealmUI={};
			FogRevision=0;
			M.Round=4;
			M.RaidCity=5;
			for (const int I:{1,2}) { M.Works[I].Garrison={}; M.Liberate(I); }
			auto& H=M.Leaders[0];
			H.At=M.Approach(5,H.At);
			H.Army.Put(0,{0,2,12});
			H.Army.Put(1,{0,2,11});
			M.RevealField();
			RealmUI.Hero=0;
			RealmUI.City=5;
			RealmUI.Page=RP::Assault;
			CastChecked<AEWFrontierController>(PlayerOwner)->LookAtMap(M.Cities[5].At);
			break;
		}
		case 4:
			ensure(!M.UnionMask() && M.ProvincePrize(5) && M.Guard(5)==12 && M.RaidCount()==3);
			Capture(TEXT("CrownBefore.png")); M.EndDay(); M.Tick(1); break;
		case 6:
			ensure(M.Guard(5)==9 && M.Round==5 && M.ProvincePrize(5));
			Capture(TEXT("CrownAfter.png")); Hit(RA::Assault); M.Tick(4); break;
		case 8:
			ensure(M.DayBattle && M.Phase==ERoundStage::Draft);
			Hit(RA::BeginFight); M.Tick(61); break;
		case 10:
			if (!ensure(M.DayBattle && M.Phase==ERoundStage::Report && M.Cities[5].Friendly &&
				M.UnionMask()==(1<<int(EProvince::March)) && M.Engagement().Joined==3))
				{ FPlatformMisc::RequestExit(false); break; }
			ensure(!M.Engagement().Battle.Monsters.United(EProvince::March));
			Capture(TEXT("CrownUnited.png"));
			UE_LOG(LogTemp,Display,TEXT("CITY-TEST Region preview, dormant ember and union verified"));
			break;
		case 13: FPlatformMisc::RequestExit(false); break;
		}
		return;
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("EWBridgeChecks")))
	{
		switch (++Frame)
		{
		case 2:
		{
			const auto& Map=Board->Session.View();
			M=FRealm(Map.Towns(),Map.Camps(),ERealmStart::NewGame,Map.SeedValue());
			RealmUI={};
			M.Visit(0,0); M.Tick(4);
			M.Interact({Ref::Town(0),Ref::Actor(0)},ERealmIntent::MoveStack,23,0,0);
			ensure(!M.EarlierCrossing(0,2).IsSet());
			M.Territory.Reveal(M.Cities[2].At,600);
			for (const auto& Road:M.Roads)
				for (const auto& P:Road.Points) if (M.Terrain.Ground(P)==ERealmGround::Bridge) M.Territory.Reveal(P,250);
			M.NoticeTime=0;
			RealmUI.Hero=0;
			RealmUI.City=2;
			RealmUI.Page=RP::Assault;
			FogRevision=0;
			break;
		}
		case 4:
		{
			const auto Via=M.EarlierCrossing(0,2);
			if (!ensure(Via.IsSet() && Via->Day<M.ArrivalDay(0,2))) { FPlatformMisc::RequestExit(false); break; }
			Capture(TEXT("ConquestBridge.png"));
			Hit(RA::ViaBridge);
			ensure(RealmUI.Page==RP::Map && M.Leaders[0].Remaining>0 && M.Leaders[0].Assault==INDEX_NONE);
			M.Tick(4);
			break;
		}
		case 6:
			ensure(M.Phase==ERoundStage::Manage && !M.DayBattle);
			UE_LOG(LogTemp,Display,TEXT("CITY-TEST Earlier bridge selects the route without committing a siege"));
			break;
		case 9: FPlatformMisc::RequestExit(false); break;
		}
		return;
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("EWCitySkillChecks")))
	{
		// Four deployment examples, independent of which families a random map selected.
		auto Setup=[&](int First,int Second)
		{
			const auto& Map=Board->Session.View();
			M=FRealm(Map.Towns(),Map.Camps(),ERealmStart::NewGame,310);
			RealmUI={};
			static const TCHAR* Towns[]={TEXT("브랜포드"),TEXT("달샘"),TEXT("돌마루"),TEXT("왕의 관문"),
				TEXT("별의 첨탑"),TEXT("잿빛 성소"),TEXT("심연의 눈")};
			M.Cities[1].Family=First;
			M.Cities[1].Name=Towns[First];
			M.Cities[2].Family=Second;
			M.Cities[2].Name=Towns[Second];
			M.Defense.Leader=0;
			M.Started=true;
			M.Round=7;
			M.Defense.Battle.Stage=M.Phase=ERoundStage::Draft;
		};
		auto Deploy=[&](bool Friendly,int City,int Slot,int Count,float X,float Y,int Tier=2)
		{
			auto& Field=M.Defense.Battle;
			const auto Profile=M.Cities[City].RealmProfile(Tier);
			Field.Units.Add({Friendly ? City : INDEX_NONE,Tier,Slot,ERaidKind::Infantry,Profile,X,Count*Profile.Health,Y,Count});
			if (!Friendly) Field.Units.Last().EnemyFamily=City;
			else
			{
				Field.SlotOrigin[Slot]=City;
				Field.SlotSize[Slot]=Count;
				Field.SlotTier[Slot]=Tier;
				Field.Levy[City]+=Count;
			}
		};
		auto& B=M.Defense.Battle;
		auto Trigger=[&](ECitySkill Skill)
		{
			for (int Step=0;Step<320 && M.Phase==ERoundStage::Fight;++Step)
			{
				if (B.Tactics.ContainsByPredicate([=](const auto& T){ return T.Skill==Skill && T.Triggered && !T.Done; })) return true;
				M.Tick(.05f);
			}
			return false;
		};
		switch (++Frame)
		{
		case 2:
			Setup(3,4);
			Deploy(true,1,0,5,325,-159);
			Deploy(true,0,1,12,345,54);
			Deploy(false,0,0,9,945,62);
			Deploy(false,2,1,6,1155,-116);
			break;
		case 4:
			Capture(TEXT("TacticFlank.png"));
			Hit(RA::BeginFight); M.Tick(1.8f);
			ensure(B.Tactics.ContainsByPredicate([](const auto& T){return T.Skill==ECitySkill::Flank && T.Triggered;}));
			break;
		case 6:
			Capture(TEXT("TacticRide.png"));
			Setup(1,4);
			Deploy(true,1,0,4,305,-60);
			Deploy(true,2,1,4,247,83);
			Deploy(true,0,2,15,522,-41);
			Deploy(false,0,0,10,1020,-65);
			Deploy(false,0,1,12,1035,57);
			break;
		case 8:
			Capture(TEXT("TacticPair.png")); Hit(RA::BeginFight);
			ensure(Trigger(ECitySkill::Echo)); M.Tick(.95f); break;
		case 10:
			Capture(TEXT("TacticEcho.png"));
			Setup(5,3);
			Deploy(true,1,0,12,164,0,4);
			Deploy(true,2,1,6,389,0,1);
			Deploy(false,1,0,6,855,0,3);
			Deploy(false,0,1,6,918,115,3);
			break;
		case 12:
			Capture(TEXT("TacticBond.png")); Hit(RA::BeginFight);
			ensure(Trigger(ECitySkill::Rekindle)); M.Tick(1.4f); break;
		case 14: Capture(TEXT("TacticAsh.png")); M.Tick(1.75f); break;
		case 16:
			ensure(B.Strikes.ContainsByPredicate([](const auto& S){ return S.Skill==ECitySkill::Rekindle && S.Restored==1; }));
			Capture(TEXT("TacticReturn.png"));
			Setup(6,4);
			Deploy(true,1,0,5,455,0);
			Deploy(true,0,1,9,420,-180);
			Deploy(false,2,0,6,970,-35);
			Deploy(false,0,1,4,1020,115);
			break;
		case 18: Hit(RA::BeginFight); M.Tick(1.25f); break;
		case 20: Capture(TEXT("TacticGaze.png")); M.Tick(.95f); break;
		case 22:
			ensure(B.Strikes.ContainsByPredicate([](const auto& S){ return S.Skill==ECitySkill::Sway; }));
			Capture(TEXT("TacticTurn.png"));
			UE_LOG(LogTemp,Display,TEXT("CITY-TEST Four city tactics and telegraphs verified"));
			break;
		case 26: FPlatformMisc::RequestExit(false); break;
		}
		return;
	}
	const bool Record=FParse::Param(FCommandLine::Get(),TEXT("EWTransitionShots"));
	const bool RecordSiege=FParse::Param(FCommandLine::Get(),TEXT("EWSiegeShots"));
	if ((Record && Frame>=41 && Frame<=54) || (RecordSiege && Frame>=169 && Frame<=182))
	{
		// Let the field run for a short, uninterrupted preview at 24 fps.
		static int Shot=0, Held=0;
		if (M.Transition.Active() && M.Transition.Elapsed<.05f) UE_LOG(LogTemp,Display,TEXT("Realm transition cue frame %d"),Shot);
		const TCHAR* Prefix=RecordSiege ? TEXT("RealmCharge") : TEXT("RealmMotion");
		Capture(*FString::Printf(TEXT("%s%04d.png"),Prefix,Shot++));
		const int Hold=RecordSiege
			? (Frame==169 ? 14 : Frame==171 ? 9 : Frame==176 ? 74 : Frame==180 ? 21 : Frame==182 ? 16 : 0)
			: (Frame==41 ? 16 : Frame==45 ? 75 : Frame==52 ? 24 : Frame==54 ? 17 : 0);
		if (Held++<Hold) return;
		Held=0;
	}
	if (M.Transition.Active())
	{
		const auto& T=M.Transition;
		if (T.Sunrise)
		{
			ensure(RealmUI.Targets.IsEmpty() && M.Phase==ERoundStage::Manage && !M.CanEndTurn());
			if (Frame==276 && T.Elapsed>.32f && T.Elapsed<.45f) Capture(TEXT("RealmSunrise.png"));
			return;
		}
		if (!Record && !T.Offensive() && T.Elapsed>=.8f && T.Elapsed<1.0f && !T.Returning) Capture(TEXT("RealmInvasion.png"));
		if (!Record && !T.Offensive() && T.Elapsed>T.RevealAt()+.16f && T.Elapsed<T.RevealAt()+.24f)
			Capture(T.Returning ? TEXT("RealmReturn.png") : TEXT("RealmReveal.png"));
		// The previous room stays on screen until the curtain covers the ascent.
		const bool BetweenFloors=T.Offensive() && !T.Returning && T.Elapsed<EW::Frontier::FRealmTransition::Cover &&
			M.DayBattle && M.DayBattle->Won && M.DayBattle->Site==T.Site && M.Sites.IsValidIndex(T.Site) &&
			(M.Sites[T.Site].HasDepth() || (M.Sites[T.Site].Belfry() && M.Sites[T.Site].BellFloor<M.BellTop));
		ensure(!M.Engagement().Battle.FightSeconds || ((T.Returning || BetweenFloors) && M.Phase==ERoundStage::Report));
		ensure(RealmUI.Targets.IsEmpty());
		return;
	}
	switch (++Frame)
	{
	case 6: ensure(!M.Started && M.Round==4 && Board->TerrainAtlas() && FieldArt); Capture(TEXT("RealmMap.png")); break;
	case 7: Object(Ref::Town(0)); break;
	case 8:
		BeforeDrag=Board->Meridian;
		ensure(RealmUI.Page==RP::Map && RealmUI.Selected()==Ref::Town(0));
		Object(Ref::Town(0)); break;
	case 9:
		ensure(RealmUI.InCity());
		Click(1537,38);
		ensure(RealmUI.Page==RP::Map && RealmUI.Selected()==Ref::Town(0) && Board->Meridian==BeforeDrag);
		break;
	case 10: Hit(RA::OpenCity); break;
	case 11:
		ensure(RealmUI.Page==RP::City && M.Started);
		for (const auto& T:RealmUI.Targets)
		{
			if (T.Action==RA::Recruit || T.Action==RA::Tavern || T.Action==RA::Tech)
				ensure(T.Bounds.Max.X<=120 && T.Bounds.Min.Y>=77 && T.Bounds.Max.Y<=726);
			if (T.Action==RA::GarrisonCard) ensure(T.Bounds.Min.Y>=726 && T.Bounds.Max.Y<=900);
		}
		Capture(TEXT("RealmCity.png")); Hit(RA::Recruit); break;
	case 12:
		ensure(HUD::FRealmPanel::SliderCount(728,0)==0 && HUD::FRealmPanel::SliderCount(1252,1)==1);
		ensure(HUD::FRealmPanel::SliderCount(728,2)==1 && HUD::FRealmPanel::SliderCount(1252,2)==2);
		RealmInput(EKeys::MouseScrollDown);
		ensure(RealmUI.Quantity==1 && M.Wealth==162 && M.Works[0].Residents==120);
		M.Wealth=15;
		M.Works[0].Residents=108;
		break;
	case 13:
		ensure(M.MaxOrder(0)==2);
		Capture(TEXT("RealmRecruitTwo.png"));
		Click(1252,440);
		ensure(RealmUI.Quantity==2);
		Click(728,440);
		ensure(RealmUI.Quantity==1);
		M.Wealth=162;
		M.Works[0].Residents=120;
		break;
	case 14:
		Click(866,440);
		ensure(RealmUI.Quantity==6);
		RealmInput(EKeys::MouseScrollUp);
		ensure(RealmUI.Quantity==7);
		RealmInput(EKeys::MouseScrollDown);
		break;
	case 15: ensure(RealmUI.Quantity==6); Capture(TEXT("RealmRecruit.png")); Hit(RA::Order); break;
	case 17:
		ensure(RealmUI.Page==RP::City && M.Guard(0)==52 && M.Works[0].Garrison[0].Count==52);
		Capture(TEXT("RealmGarrison.png"));
		Hit(RA::GarrisonCard,0,EKeys::RightMouseButton);
		break;
	case 18: ensure(RealmUI.UnitTier==4 && RealmUI.Page==RP::InspectUnit); Hit(RA::Back); break;
	case 20: ensure(RealmUI.Page==RP::City); Hit(RA::Recruit); break;
	case 21: Click(1252,440); break;
	case 22: RealmInput(EKeys::MouseScrollUp); ensure(RealmUI.Quantity==M.MaxOrder(0)); break;
	case 23: ensure(RealmUI.Quantity==M.MaxOrder(0)); Capture(TEXT("RealmExtra.png")); Hit(RA::Back); break;
	case 25: Hit(RA::Tech); break;
	case 26: Hit(RA::Node,0); break;
	case 27: ensure(RealmUI.Node==0); Capture(TEXT("RealmBuilt.png")); Hit(RA::Node,7); break;
	case 28: Capture(TEXT("RealmTech.png")); Hit(RA::Build); break;
	case 30: M.Tick(12); break;
	case 32: ensure(M.Works[0].Building==7 && M.Works[0].BuildLeft==1 && M.Guard(0)==52); Capture(TEXT("RealmBuilding.png")); Hit(RA::Tech); break;
	case 34: ensure(RealmUI.Page==RP::Tech && RealmUI.Node==7); Capture(TEXT("RealmCityProgress.png")); Hit(RA::Back); break;
	case 35: ensure(RealmUI.Page==RP::City); Hit(RA::Recruit); break;
	case 36:
		ensure(RealmUI.Page==RP::Recruit && RealmUI.InCity());
		ensure(!RealmUI.Quantity && !RealmUI.Targets.ContainsByPredicate([](const auto& T){ return T.Action==RA::Slider; }));
		Click(1537,38);
		ensure(RealmUI.Page==RP::Map && M.Guard(0)==52 && !RealmUI.Sliding);
		break;
	case 37:
		for (int Day=4;Day<=6;++Day) { M.EndDay(); M.Tick(1); }
		ensure(M.Round==7 && M.WaveTonight());
		break;
	case 38:
		M.Leaders[0].At=M.Cities[0].At;
		M.Interact({Ref::Town(0),Ref::Actor(0)},ERealmIntent::MoveStack,18,0,0);
		M.Interact({Ref::Town(0),Ref::Actor(0)},ERealmIntent::MoveStack,12,0,1);
		Hit(RA::Plan); break;
	case 39: Hit(RA::Assign,1); break;
	case 40: ensure(M.Defender==1); Hit(RA::Assign,0); break;
	case 41: Capture(TEXT("RealmPlan.png")); Hit(RA::Assign,0); break;
	case 42: M.Tick(7); Hit(RA::Fight); break;
	case 43:
		ensure(M.Phase==ERoundStage::Draft && M.Defense.Sent()==52 && M.Defense.TownSlots[2]==1);
		M.Tick(120);
		ensure(!M.Defense.Battle.FightSeconds && !M.Cast(0));
		Hit(RA::Position,0);
		// The garrison now fills a third rank. Reject the occupied center before moving beyond it.
		Release(550,417);
		ensure(M.Defense.Battle.Units[0].At().Equals(FBattlefront::Formation(0,3,true,false),.1));
		Hit(RA::Position,0); Release(600,417);
		ensure(M.Defense.Battle.Units[0].At().Equals(EW::Frontier::HUD::FRealmField::Unproject({600,449}),.1));
		break;
	case 44:
		Capture(TEXT("RealmDeploy.png"));
		Click(590,825);
		RealmInput(EKeys::RightMouseButton);
		Release(320,580);
		ensure(M.Defense.Battle.Units[1].At().Equals(FBattlefront::Formation(1,3,true,false),.1));
		Click(590,825);
		Release(320,580);
		ensure(M.Defense.Battle.Units[1].At().Equals(EW::Frontier::HUD::FRealmField::Unproject({320,580}),.1));
		Hit(RA::BeginFight);
		break;
	case 45: ensure(M.Phase==ERoundStage::Fight && M.Defense.Leader==0); Hit(RA::Cast); break;
	case 46: ensure(M.Defense.SpellUsed && !M.Cast(0)); if (!Record) M.Tick(3.1f); break;
	case 48: if (!Record) Capture(TEXT("RealmFight.png")); break;
	case 50: M.Tick(65); break;
	case 53: ensure(M.Phase==ERoundStage::Report && M.Defense.Sent()==M.Defense.Survivors(true)+M.Defense.Battle.AlliedLosses);
		if (!Record) Capture(TEXT("RealmReport.png"));
		Hit(RA::Next); break;
	case 55: ensure(M.Round==8 && M.TurnsToWave()==7); Hit(RA::Restart); break;
	case 56:
	case 57:
	{
		ensure(RealmUI.Page==RP::Map && M.Round==4 && M.Wealth==162);
		const auto Pixel=(Screen(M.Leaders[0].At)-FVector2D(0,22))*Scale+FVector2D(Left,Top);
		ensure(BeginMapPress(Pixel));
		TrackMapPress(Pixel,true);
		break;
	}
	case 58:
		ensure(RealmUI.Page==RP::Character && RealmUI.Hero==0);
		Capture(TEXT("RealmDoubleHero.png"));
		RealmInput(EKeys::Escape);
		break;
	case 59: ensure(RealmUI.Hero==0); Capture(TEXT("RealmHero.png")); M.Sites[2].At=M.Cities[0].At+FVector2D(1600,0); M.Explore(0,2); M.Tick(18); break;
	case 60: ensure(M.Offer(0)); break;
	case 61: ensure(M.Leaders[0].Delivering); M.Tick(20); RealmUI.Hero=-1; RealmUI.Page=RP::City; break;
	case 62: ensure(M.CanOffer(0)); Capture(TEXT("RealmCityFullMenu.png")); Hit(RA::Offer); break;
	case 63: ensure(RealmUI.Page==RP::Offer && RealmUI.InCity() && M.Leaders[0].Carries(0)); Capture(TEXT("RealmOffer.png")); Hit(RA::Back); break;
	case 64: Hit(RA::Tech); break;
	case 65: Hit(RA::Node,8,EKeys::RightMouseButton,M.Cities[RealmUI.City].School); break;
	case 66: Hit(RA::Offer,-1,EKeys::RightMouseButton); break;
	case 67: Hit(RA::Deliver); break;
	case 68: ensure(M.Works[0].Offered && !M.Leaders[0].Carries(0) && RealmUI.Page==RP::Tech); Hit(RA::Back); break;
	case 69: Capture(TEXT("RealmVisit.png")); Hit(RA::Exchange); break;
	case 71: Hit(RA::GarrisonCard,0); Release(315,650); break;
	case 72: Hit(RA::Transfer); break;
	case 73: ensure(M.Leaders[0].Total()>0); Hit(RA::Back); break;
	case 75: Hit(RA::Magic,-1,EKeys::RightMouseButton); break;
	case 77: Capture(TEXT("RealmAcademy.png")); Hit(RA::Learn); break;
	case 79: ensure(M.Leaders[0].Spells==1); Hit(RA::Restart); break;
	case 80:
		for (const auto& Road:M.Roads) for (int J=0;J<Road.Points.Num();J+=8) M.Territory.Reveal(Road.Points[J],1250);
		CastChecked<AEWFrontierController>(PlayerOwner)->LookAtMap(M.Roads[0].At(.45));
		break;
	case 81:
		Capture(TEXT("RealmRoad.png"));
		CastChecked<AEWFrontierController>(PlayerOwner)->LookAtMap(M.Cities[0].At);
		break;
	case 82:
		M.Liberate(1);
		Object(Ref::Town(0));
		CastChecked<AEWFrontierController>(PlayerOwner)->LookAtMap(M.Cities[1].At);
		break;
	case 83: Object(Ref::Town(1),EKeys::RightMouseButton); break;
	case 85: Capture(TEXT("RealmSiege.png")); Hit(RA::Count,M.Guard(RealmUI.City)); break;
	case 87: Hit(RA::Reinforce); break;
	case 88: M.Tick(5); RealmUI.MarchSelected=true; break;
	case 89: Capture(TEXT("RealmMarch.png")); ensure(M.Expedition>=19); M.Tick(12); ensure(M.Cities[1].Friendly && M.Guard(1)>14); Hit(RA::Restart); break;
	case 91:
	{
		const auto P=Screen(M.Leaders[0].At)-FVector2D(0,22);
		const auto Pixel=P*Scale+FVector2D(Left,Top);
		ensure(BeginMapPress(Pixel));
		TrackMapPress(Pixel,true);
		ensure(RealmUI.Hero==0);
		RealmInput(EKeys::RightMouseButton,FVector2D(1180,580));
		ensure(M.Leaders[0].Remaining>0);
		M.Tick(.5f);
		break;
	}
	case 95:
	{
		const auto& H=M.Leaders[0];
		ensure(FRealmGlobe::Distance(H.From,H.At)>700 && !H.At.Equals(H.To,1.) && M.Territory.Known(H.At));
		Capture(TEXT("RealmMoving.png"));
		BeforeDrag=Board->Meridian;
		const auto Press=FVector2D(Left,Top)+FVector2D(500,560)*Scale;
		ensure(BeginMapPress(Press));
		TrackMapPress(Press+FVector2D(230,0)*Scale,true);
		break;
	}
	case 99:
		ensure(FMath::IsNearlyEqual(FRealmGlobe::Longitude(Board->Meridian-BeforeDrag),-230.*10600./1600.,1.));
		Click(441,797);
		break;
	case 104:
		ensure(RealmUI.ActiveHero==1 && FRealmGlobe::Distance({Board->Meridian,Board->CenterY},M.Leaders[1].At)<50);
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
		ensure(M.MaxPickup(0,0)==30);
		Object(Ref::Town(0),EKeys::RightMouseButton);
		break;
	case 115: ensure(M.Leaders[0].Remaining>0 && !M.Leaders[0].Total()); M.Tick(10); break;
	case 118: Capture(TEXT("RealmPickupReady.png")); Hit(RA::GarrisonCard,0); Release(595,651); break;
	case 119: Hit(RA::Transfer); break;
	case 121:
		ensure(M.Leaders[0].Total()==30 && M.Guard(0)==16 && !M.MaxPickup(0,0));
		Capture(TEXT("RealmPickupDone.png"));
		Hit(RA::ArmySlot,2); Release(869,370);
		break;
	case 122: Hit(RA::Transfer); break;
	case 123: ensure(!M.Leaders[0].Total() && M.Guard(0)==46); RealmInput(EKeys::Escape); break;
	case 125: ensure(RealmUI.Page==RP::Map && RealmUI.Hero==0); Object(Ref::Town(0)); break;
	case 127: Hit(RA::OpenCity); break;
	case 129:
		ensure(RealmUI.Page==RP::City && RealmUI.Hero<0);
		RealmInput(EKeys::Escape);
		ensure(RealmUI.Page==RP::Map);
		Hit(RA::Restart); break;
	case 131: Object(Ref::Actor(0)); break;
	case 134: Object(Ref::Town(0),EKeys::RightMouseButton); ensure(RealmUI.Page==RP::Map && M.Leaders[0].Remaining>0); M.Tick(8); break;
	case 137: ensure(RealmUI.Page==RP::Exchange && RealmUI.Visitor==0); Hit(RA::GarrisonCard,0); break;
	case 139: Release(731,650); break;
	case 141: ensure(RealmUI.Split.To==3 && RealmUI.Split.Amount==30 && !M.Leaders[0].Total()); Click(744,445); Release(744,445); break;
	case 144: ensure(RealmUI.Split.Amount==12 && M.Guard(0)==46); Capture(TEXT("RealmSplit.png")); Hit(RA::Transfer); break;
	case 147: ensure(M.Leaders[0].Army[3].Count==12 && M.Guard(0)==34); Hit(RA::GarrisonCard,0); Release(312,666); break;
	case 149: Hit(RA::SplitCancel); break;
	case 151: ensure(!M.Leaders[0].Army[0].Count && M.Guard(0)==34); Hit(RA::GarrisonCard,0); Release(317,370); ensure(RealmUI.Split.Picked); break;
	case 152: RealmInput(EKeys::RightMouseButton,FVector2D(312,666)); ensure(RealmUI.Split.Amount==18); break;
	case 153: Hit(RA::Transfer); break;
	case 155: ensure(M.Leaders[0].Army[0].Count==18 && M.Leaders[0].Army[3].Count==12); Capture(TEXT("RealmArmy.png")); Hit(RA::OpenCity); break;
	case 156: ensure(RealmUI.InCity()); Click(1537,38); break;
	case 157: ensure(RealmUI.Page==RP::Map && RealmUI.Hero==0); Capture(TEXT("RealmRoster.png")); break;
	case 159:
		M.Territory.Reveal(M.Sites[0].At,1100);
		M.Sites[0].Taken=true;
		RealmUI.Site=0; RealmUI.Hero=-1;
		break;
	case 161:
		Capture(TEXT("RealmSite.png"));
		ensure(!RealmUI.Targets.ContainsByPredicate([](const auto& T){return T.Bounds.Min.Y>=692 && T.Bounds.Min.X>=500;}));
		M.Territory.Reveal(M.Cities[1].At,1400);
		M.Leaders[0].At=FRealmGlobe::Canonical(M.Cities[1].At+FVector2D(1700,0));
		CastChecked<AEWFrontierController>(PlayerOwner)->LookAtMap(M.Cities[1].At);
		break;
	case 162:
	case 163:
		Click(Screen(M.Cities[1].At).X,Screen(M.Cities[1].At).Y-116);
		break;
	case 164:
		ensure(RealmUI.Page==RP::City && RealmUI.City==1 && !M.Cities[1].Friendly);
		ensure(!RealmUI.Targets.ContainsByPredicate([](const auto& T){return T.Action==RA::Recruit || T.Action==RA::Tech || T.Action==RA::GarrisonCard;}));
		Capture(TEXT("RealmEnemyInterior.png"));
		RealmInput(EKeys::Escape);
		break;
	case 165: Object(Ref::Actor(0)); break;
	case 167: Object(Ref::Town(1),EKeys::RightMouseButton); break;
	case 170:
		ensure(RealmUI.Page==RP::Assault && RealmUI.Hero==0 && RealmUI.City==1);
		if (!RecordSiege) Capture(TEXT("RealmAssault.png"));
		Hit(RA::Assault);
		break;
	case 172: ensure(M.Leaders[0].Assault==1); M.Tick(8); break;
	case 173:
		ensure(M.DayBattle && M.Phase==ERoundStage::Draft);
		Capture(TEXT("RealmSiegeDeploy.png"));
		Hit(RA::BeginFight);
		break;
	case 175:
		ensure(M.DayBattle && M.Phase==ERoundStage::Fight && M.AtCity(1,M.Leaders[0].At));
		Hit(RA::Cast);
		if (!RecordSiege) M.Tick(2.5f);
		break;
	case 178:
		if (!RecordSiege) Capture(TEXT("RealmAssaultFight.png"));
		M.Tick(65);
		break;
	case 181:
		ensure(M.DayBattle && M.Phase==ERoundStage::Report && M.Cities[1].Friendly);
		if (!RecordSiege) Capture(TEXT("RealmAssaultResult.png"));
		Hit(RA::Next);
		break;
	case 188: Hit(RA::Character); break;
	case 190: Hit(RA::Item,2); break;
	case 192: Capture(TEXT("RealmCharacter.png")); Hit(RA::ArmySlot,M.Leaders[0].Army[0].Count ? 0 : 3,EKeys::RightMouseButton); break;
	case 194: ensure(RealmUI.UnitTier==4 && RealmUI.Page==RP::InspectUnit); Capture(TEXT("RealmTier.png")); Hit(RA::Back); break;
	case 196: ensure(RealmUI.Page==RP::Character); Hit(RA::Back); break;
	case 198:
		M.Leaders[0].At=FRealmGlobe::Canonical(M.Sites[3].At+FVector2D(1200,0));
		M.RevealField();
		CastChecked<AEWFrontierController>(PlayerOwner)->LookAtMap(M.Sites[3].At);
		break;
	case 202: Object(Ref::Site(3),EKeys::RightMouseButton); M.Tick(5); break;
	case 205: ensure(M.EncounterHero==0 && RealmUI.Page==RP::Encounter); Capture(TEXT("RealmEncounter.png")); Hit(RA::Withdraw); break;
	case 207: ensure(M.EncounterHero<0 && !M.Sites[3].Taken); Object(Ref::Site(3),EKeys::RightMouseButton); M.Tick(2); break;
	case 209: Hit(RA::Engage); break;
	case 210:
		ensure(M.Phase==ERoundStage::Draft && M.Engagement().Site==FRealm::Den && !M.Leaders[0].Fang);
		Capture(TEXT("RealmDenDraft.png")); Hit(RA::BeginFight); break;
	case 211:
		ensure(M.Phase==ERoundStage::Fight && !M.Sites[3].Taken);
		Capture(TEXT("RealmDenFight.png")); M.Tick(61); M.Tick(1); break;
	case 212:
		ensure(M.Phase==ERoundStage::Report && M.Engagement().Won);
		Hit(RA::Next); break;
	case 213:
		ensure(M.Phase==ERoundStage::Manage && M.Leaders[0].Fang && M.Sites[3].Taken);
		Capture(TEXT("RealmLoot.png")); Hit(RA::Reward); break;
	case 214: Hit(RA::Item,0); break;
	case 216: Capture(TEXT("RealmEquipment.png")); Hit(RA::Back); break;
	case 218: Hit(RA::Settings); break;
	case 220: Hit(RA::Controls); break;
	case 222: Capture(TEXT("RealmSettings.png")); Hit(RA::Title); break;
	case 224: ensure(RealmConfirm==RA::Title); Hit(RA::Confirm); break;
	case 227: ensure(M.Title); Capture(TEXT("RealmTitle.png")); Hit(RA::NewRun); break;
	case 231:
		ensure(!M.Title && M.Started && M.Owned()==1 && M.HeroCount==1 && M.Round==1 && !RealmUI.FocusTown);
		{
			int Visible=0;
			for (int Id=FRealm::Landmarks;Id<M.Sites.Num();++Id)
			{
				const auto Center=Screen(M.Sites[Id].At);
				const auto* Marker=RealmUI.Targets.FindByPredicate([&](const auto& T){return T.Object==Ref::Site(Id);});
				if (!Marker) continue;
				++Visible;
				ensure(Center.Y>120 && Center.Y<655 && M.Territory.Known(M.Sites[Id].At));
				for (const auto& T:RealmUI.Targets)
					if (T.Action==RA::Object && &T!=Marker) ensure(!T.Bounds.Intersect(Marker->Bounds));
			}
			ensure(Visible>=6);
			UE_LOG(LogTemp,Display,TEXT("Opening estate hit targets verified: %d"),Visible);
		}
		Capture(TEXT("RealmNewGame.png")); Object(Ref::Town(0)); break;
	case 233: Capture(TEXT("RealmCitySelected.png")); Object(Ref::Town(0),EKeys::RightMouseButton); break;
	case 235: ensure(RealmUI.Page==RP::City); Capture(TEXT("RealmMilitia.png")); Hit(RA::Stock); break;
	case 237: ensure(RealmUI.Page==RP::Stock && RealmUI.InCity()); Capture(TEXT("RealmVault.png")); Hit(RA::Back); break;
	case 239: ensure(RealmUI.Page==RP::City); Hit(RA::GarrisonCard,0,EKeys::RightMouseButton); break;
	case 241: ensure(RealmUI.Page==RP::InspectUnit); Hit(RA::Back); break;
	case 242: Hit(RA::GarrisonCard,6); break;
	case 243:
		ensure(RealmUI.Page==RP::Recruit && RealmUI.RecruitAt==6);
		Hit(RA::Order);
		break;
	case 244:
		ensure(RealmUI.Page==RP::City && M.Works[0].Garrison[6].Count==1 && M.Guard(0)==24);
		Capture(TEXT("RealmHired.png"));
		Hit(RA::Map);
		break;
	case 245:
		ensure(RealmUI.Page==RP::Map);
		Object(Ref::Town(0),EKeys::RightMouseButton);
		break;
	case 246: Hit(RA::Tavern); break;
	case 247:
		ensure(RealmUI.InCity() && RealmUI.Page==RP::Tavern && M.HeroCount==1);
		Capture(TEXT("RealmTavern.png"));
		Hit(RA::Hire);
		break;
	case 248:
		ensure(RealmUI.Page==RP::City && RealmUI.ActiveHero==1 && M.HeroCount==2 &&
			M.Visitor(0,1)==1 && M.Wealth==162-FCityWorks::RecruitGold-FRealm::HireGold);
		Capture(TEXT("RealmHeroHired.png"));
		Hit(RA::Exchange);
		break;
	case 249:
		ensure(RealmUI.Page==RP::Exchange && RealmUI.Visitor==1);
		RealmUI.CloseWindow(true);
		for (int City=1;City<M.Cities.Num();++City) M.Liberate(City);
		M.Leaders[0].At=M.Cities[0].At;
		// Victory screen fixture after unification. The starting militia alone cannot beat the boss.
		M.Leaders[0].Army={};
		M.Leaders[0].Army.Put(0,{0,4,6});
		M.Leaders[0].Army.Put(1,{2,3,6});
		M.Leaders[0].Army.Put(2,{1,3,6});
		M.Leaders[0].Army.Put(3,{0,4,5});
		for (int Day=1;Day<=6;++Day) { M.EndDay(); M.Tick(1); }
		M.EndDay();
		M.Tick(3); M.ConfirmDeployment(); M.Cast(0); M.Tick(61); break;
	case 250: ensure(M.Ending==ERealmEnding::Victory && M.Defense.Won); Hit(RA::Finish); break;
	case 251: ensure(bRealmFinish); Capture(TEXT("RealmVictory.png")); Hit(RA::Title); break;
	case 254: Hit(RA::NewRun); break;
	case 257:
		ensure(M.Guard(0)==23);
		M.Leaders[0].At=M.Cities[1].At;
		for (int Day=1;Day<=6;++Day) { M.EndDay(); M.Tick(1); }
		M.EndDay();
		M.Tick(3); M.ConfirmDeployment(); M.Cast(0); M.Tick(61); break;
	case 260:
		ensure(M.Ending==ERealmEnding::Defeat && !M.Defense.Won && M.Defense.CityLost);
		Capture(TEXT("RealmCityLost.png")); Hit(RA::Finish); break;
	case 263:
		ensure(bRealmFinish); Capture(TEXT("RealmDefeat.png")); Hit(RA::Title); break;
	case 266: Hit(RA::NewRun); break;
	case 268:
		M.Leaders[0].Movement=3;
		RealmUI.Hero=0;
		break;
	case 269:
		Capture(TEXT("RealmReach.png"));
		M.Visit(0,0); M.Tick(12);
		M.Interact({Ref::Town(0),Ref::Actor(0)},ERealmIntent::MoveStack,23,0,0);
		for (int Day=1;Day<=6;++Day) { M.EndDay(); M.Tick(1); }
		M.EndDay();
		M.Tick(3); M.ConfirmDeployment(); M.Cast(0); M.Tick(61); break;
	case 272:
		ensure(M.Phase==ERoundStage::Report && M.Defense.Won && M.Guard(0)==0);
		Hit(RA::Next); break;
	case 275:
		ensure(M.Round==8 && M.Leaders[0].Movement==FCommander::DailyMove);
		Capture(TEXT("RealmDawn.png"));
		UE_LOG(LogTemp,Display,TEXT("Realm adventure, equipment, settings, new run, vault, victory and defeat checks complete"));
		break;
	case 276: case 277: case 278: case 279: case 280: case 281:
		ensure(RealmUI.Page==RP::Map && !M.WaveTonight() && M.Round==Frame-268);
		Hit(RA::EndDay);
		break;
	case 282:
		ensure(M.Round==14 && M.TurnsToWave()==1 && M.WaveTonight() && M.PreviewInvasion().EnemyTotal==8);
		Capture(TEXT("RealmWaveDay.png"));
		Hit(RA::Plan);
		break;
	case 283:
		ensure(RealmUI.Page==RP::Plan && !M.Transition.Active());
		Capture(TEXT("RealmSecondWeek.png"));
		Hit(RA::Map);
		break;
	case 284:
		ensure(RealmUI.Page==RP::Map && M.Round==14 && M.CanEndTurn());
		UE_LOG(LogTemp,Display,TEXT("Realm weekly defense, day 14 preview and return verified"));
		break;
	case 285:
		RealmUI.Hero=0;
		M.Leaders[0].RefreshMovement();
		CastChecked<AEWFrontierController>(PlayerOwner)->LookAtMap(M.Cities[0].At);
		break;
	case 289:
		Capture(TEXT("RealmEstateField.png"));
		Object(Ref::Site(FRealm::Landmarks),EKeys::RightMouseButton); M.Tick(5);
		break;
	case 291:
		ensure(M.EncounterSite==FRealm::Landmarks);
		Capture(TEXT("RealmEstateGuard.png")); Hit(RA::Engage); break;
	case 292:
		ensure(M.Phase==ERoundStage::Draft && M.Engagement().Site==FRealm::Landmarks);
		Capture(TEXT("RealmEstateDraft.png"));
		Hit(RA::Position,0); Release(590,441); break;
	case 293:
		ensure(M.Phase==ERoundStage::Draft && !M.Engagement().Battle.FightSeconds);
		Hit(RA::BeginFight); break;
	case 294:
		ensure(M.Phase==ERoundStage::Fight && M.Sites[FRealm::Landmarks].Guards);
		Hit(RA::Cast); M.Tick(1.35f); break;
	case 295:
		ensure(M.Engagement().SpellUsed && M.Engagement().Battle.FightSeconds>1 && M.Phase==ERoundStage::Fight);
		Capture(TEXT("RealmEstateFight.png")); M.Tick(61); M.Tick(1); break;
	case 296:
		ensure(M.Phase==ERoundStage::Report && M.Engagement().Won);
		Capture(TEXT("RealmEstateResult.png")); Hit(RA::Next); break;
	case 297:
		ensure(M.Round==14 && RealmUI.Site==FRealm::Landmarks && M.CanSettle(RealmUI.Site,0));
		Capture(TEXT("RealmEstate.png")); Hit(RA::Settle,0); break;
	case 298:
		ensure(M.Yield(0).Total==1);
		Capture(TEXT("RealmEstateRoad.png"));
		RealmUI.City=0; RealmUI.Page=RP::City; break;
	case 299: Hit(RA::Estates); break;
	case 301:
		ensure(RealmUI.Page==RP::Estates);
		Capture(TEXT("RealmEstateCity.png")); Hit(RA::Back); break;
	case 303:
		ensure(RealmUI.Page==RP::City);
		UE_LOG(LogTemp,Display,TEXT("Realm estate encounter, annexation, road and city panel verified"));
		break;
	case 304:
		RealmUI={};
		M.Works[0].Residents=500;
		for (int I=FRealm::Landmarks+1;I<M.Sites.Num();++I)
		{
			auto& S=M.Sites[I];
			if (!S.Estate() || M.EstateRegion(S.At)!=0) continue;
			S.Guards=0;
			M.Territory.Reveal(S.At,900);
			M.Interact({Ref::Site(I),Ref::Town(0)},ERealmIntent::Settle);
		}
		CastChecked<AEWFrontierController>(PlayerOwner)->LookAtMap(M.Cities[0].At);
		break;
	case 308:
		ensure(EstatesArt && M.Yield(0).Total==8);
		Capture(TEXT("RealmEstateNetwork.png"));
		break;
	case 309:
		RealmUI.Site=FRealm::Landmarks+2;
		M.Sites[RealmUI.Site].Guards=0;
		M.Territory.Reveal(M.Cities[2].At,3300);
		CastChecked<AEWFrontierController>(PlayerOwner)->LookAtMap(M.Cities[2].At);
		break;
	case 313:
		ensure(!M.CanSettle(RealmUI.Site,0) && !RealmUI.Targets.ContainsByPredicate(
			[](const auto& T){ return T.Action==RA::Settle; }));
		Capture(TEXT("RealmEstateForeign.png"));
		UE_LOG(LogTemp,Display,TEXT("Realm local estate network and blocked foreign settlement verified"));
		break;
	case 314:
	{
		ensure(CompaniesArt && PlacesArt && FellowshipArt && SanctuariesArt);
		RealmUI={};
		M.Leaders[0].At=M.Cities[0].At;
		M.Leaders[0].Army={};
		M.Leaders[0].Army.Put(0,{0,1,22});
		M.Leaders[0].RefreshMovement();
		const int Id=M.Sites.IndexOfByPredicate([](const auto& S){return S.Camp() && S.Guards==6;});
		ensure(Id>=0 && M.Territory.Known(M.Sites[Id].At));
		FirstCamp=M.Sites[Id].Company;
		RealmUI.Site=Id;
		CastChecked<AEWFrontierController>(PlayerOwner)->LookAtMap(M.Cities[0].At);
		break;
	}
	case 318:
		Capture(TEXT("RealmCampMap.png"));
		{
			const int Id=RealmUI.Site;
			RealmUI.Hero=0; RealmUI.Site=-1;
			Object(Ref::Site(Id),EKeys::RightMouseButton);
			M.Tick(5);
		}
		break;
	case 320:
		ensure(M.EncounterSite>=0 && M.Sites[M.EncounterSite].Camp());
		Capture(TEXT("RealmCampEncounter.png"));
		Hit(RA::Engage); break;
	case 321:
		ensure(M.Phase==ERoundStage::Draft);
		Capture(TEXT("RealmCampDraft.png")); Hit(RA::BeginFight); break;
	case 322:
		M.Tick(60); M.Tick(1); break;
	case 323:
		ensure(M.Phase==ERoundStage::Report && M.Engagement().Won && M.Sites[M.Engagement().Site].Taken);
		Capture(TEXT("RealmCampWon.png")); Hit(RA::Next); break;
	case 324:
		ensure(!M.DayBattle);
		RealmUI={}; RealmUI.Page=RP::City;
		M.Wealth=500; M.Works[0].Residents=300;
		for (auto& S:M.Sites) if (S.Camp()) { S.Taken=true; S.Guards=0; S.Recruits=M.CompanyLimit; }
		break;
	case 326: Hit(RA::Recruit); break;
	case 327: Hit(RA::RecruitUnit,int(FirstCamp)); break;
	case 328:
		ensure(RealmUI.Recruiting==FirstCamp);
		Hit(RA::Slider); break;
	case 329:
		Capture(TEXT("RealmCampRecruit.png"));
		Hit(RA::Order); break;
	case 331:
	{
		const int Slot=M.Works[0].FlashSlot;
		ensure(Slot>=0 && M.Works[0].Garrison[Slot].Company==FirstCamp);
		Hit(RA::GarrisonCard,Slot,EKeys::RightMouseButton); break;
	}
	case 333:
		ensure(RealmUI.Page==RP::InspectUnit && RealmUI.UnitCompany==FirstCamp);
		Capture(TEXT("RealmCampDetail.png"));
		Hit(RA::Back); break;
	case 334:
	{
		auto& Army=M.Leaders[0].Army;
		Army={};
		Army.Put(0,{0,1,6});
		int Slot=1;
		for (const auto& S:M.Sites) if (S.Camp()) Army.Put(Slot++,{0,1,4,S.Company});
		RealmUI={}; RealmUI.Page=RP::Character; RealmUI.Hero=0;
		break;
	}
	case 336:
		Capture(TEXT("RealmCompanyArmy.png"));
		RealmUI={}; M.EndDay(); break;
	case 337:
		ensure(M.Phase==ERoundStage::Draft);
		Capture(TEXT("RealmCompanyDraft.png")); Hit(RA::BeginFight); break;
	case 338: M.Tick(3.f); break;
	case 339:
		Capture(TEXT("RealmCompanyFight.png"));
		UE_LOG(LogTemp,Display,TEXT("Realm company encounter, recruitment, roster and deployment verified")); break;
	case 340: M.Tick(61); M.Tick(1); break;
	case 341: ensure(M.Defense.Won); Hit(RA::Next); break;
	case 342:
	{
		ensure(TreasuresArt);
		const int Id=M.Sites.IndexOfByPredicate([](const auto& S){return S.Discovery==EDiscovery::Beacon;});
		RealmUI={};
		RealmUI.Site=Id;
		auto& H=M.Leaders[0];
		H.At=FRealmGlobe::Canonical(M.Sites[Id].At+FVector2D(1040,0));
		M.RevealField();
		CastChecked<AEWFrontierController>(PlayerOwner)->LookAtMap(M.Sites[Id].At);
		break;
	}
	case 346:
	{
		Capture(TEXT("RealmDiscoveryMap.png"));
		const int Id=RealmUI.Site;
		RealmUI.Hero=0; RealmUI.Site=-1;
		Object(Ref::Site(Id),EKeys::RightMouseButton); M.Tick(4);
		break;
	}
	case 348:
		ensure(M.EncounterHero==0 && M.Sites[M.EncounterSite].OffersChoice());
		Capture(TEXT("RealmDiscovery.png"));
		Hit(RA::Choose,1); break;
	case 350:
		ensure(M.Leaders[0].Equipped(EDiscovery::Beacon));
		Capture(TEXT("RealmGift.png")); Hit(RA::Reward); break;
	case 352:
		M.Leaders[0].Equipment=15;
		M.Leaders[0].Spells=7;
		M.Leaders[0].Fang=true; M.Leaders[0].Relics=7;
		Hit(RA::Item,7); break;
	case 354:
		ensure(RealmUI.Item==7 && RealmUI.Page==RP::Character);
		Capture(TEXT("RealmTreasures.png"));
		UE_LOG(LogTemp,Display,TEXT("Realm discovery, reward and equipment verified"));
		break;
	case 355:
		RealmUI={}; RealmUI.Page=RP::City; M.Wealth=500;
		if (M.Cities[0].Population==1) { M.Construct(0,1,0); M.Construct(0,2,0); }
		M.Sites[1].Taken=false;
		break;
	case 357: Hit(RA::Tech); break;
	case 358: Hit(RA::Districts); break;
	case 359:
		ensure(RealmUI.Page==RP::Districts && RealmUI.InCity());
		Hit(RA::District,int(EDistrict::Exchange)); break;
	case 360:
		Capture(TEXT("RealmDistricts.png"));
		Hit(RA::Build); break;
	case 362:
		ensure(M.Works[0].Building==int(EDistrict::Exchange) && M.Works[0].BuildLeft==1 && M.MaxOrder(0)==0);
		Capture(TEXT("RealmDistrictProgress.png"));
		Hit(RA::Districts); break;
	case 363: Hit(RA::Back); break;
	case 364:
		ensure(RealmUI.Page==RP::Tech);
		Hit(RA::Map); break;
	case 365: Hit(RA::EndDay); break;
	case 366:
		ensure(M.Works[0].Has(EDistrict::Exchange) && M.MaxOrder(0)>0);
		RealmUI.Page=RP::City; break;
	case 368: Hit(RA::Tech); break;
	case 370: Capture(TEXT("RealmDistrictTech.png")); Hit(RA::Districts); break;
	case 372:
		ensure(RealmUI.Page==RP::Districts);
		Capture(TEXT("RealmDistrictBuilt.png"));
		UE_LOG(LogTemp,Display,TEXT("Realm district selection, build lock and completion verified"));
		break;
	case 373:
	case 384:
	{
		ensure(LandmarksArt && MooncourtArt && StonehallArt && GreenwayArt);
		const int City=Frame==373 ? 1 : 2;
		const int Id=M.Sites.IndexOfByPredicate([City](const auto& S){return S.RelicCity==City;});
		M.Liberate(City);
		RealmUI={};
		auto& H=M.Leaders[0];
		H.Relics=0;
		M.NoticeTime=M.RewardTime=0;
		H.Army={};
		H.Army.Put(0,{0,4,12});
		H.Army.Put(1,{1,4,6,ECompany::Ranger});
		H.Army.Put(2,{0,4,5,ECompany::Warden});
		H.At=FRealmGlobe::Canonical(M.Sites[Id].At+FVector2D(1040,0));
		H.RefreshMovement();
		M.RevealField();
		RealmUI.Site=Id;
		CastChecked<AEWFrontierController>(PlayerOwner)->LookAtMap(M.Sites[Id].At);
		break;
	}
	case 375:
	case 386:
	{
		const int Id=RealmUI.Site;
		Capture(Frame==375 ? TEXT("RealmMoonMap.png") : TEXT("RealmStoneMap.png"));
		RealmUI.Hero=0; RealmUI.Site=-1;
		Object(Ref::Site(Id),EKeys::RightMouseButton);
		M.Tick(5); break;
	}
	case 376:
	case 387:
		ensure(M.EncounterSite>=0 && M.Sites[M.EncounterSite].Shrine());
		Capture(Frame==376 ? TEXT("RealmMoonTrial.png") : TEXT("RealmStoneTrial.png"));
		Hit(RA::Engage); break;
	case 377:
	case 388:
		ensure(M.Phase==ERoundStage::Draft);
		Capture(Frame==377 ? TEXT("RealmMoonDraft.png") : TEXT("RealmStoneDraft.png"));
		Hit(RA::BeginFight); break;
	case 378:
	case 389: M.Tick(3.8f); break;
	case 379:
	case 390:
		Capture(Frame==379 ? TEXT("RealmMoonBattle.png") : TEXT("RealmStoneBattle.png"));
		M.Tick(60); M.Tick(1); break;
	case 380:
	case 391:
		ensure(M.Phase==ERoundStage::Report && M.Engagement().Won);
		Capture(Frame==380 ? TEXT("RealmMoonWon.png") : TEXT("RealmStoneWon.png"));
		Hit(RA::Next); break;
	case 381:
	case 392:
		RealmUI={}; RealmUI.City=Frame==381 ? 1 : 2; RealmUI.Page=RP::City;
		M.Leaders[0].At=M.Cities[RealmUI.City].At;
		ensure(M.CanOffer(0,RealmUI.City)); break;
	case 382:
	case 393: Hit(RA::Offer); break;
	case 383:
	case 394:
		Capture(Frame==383 ? TEXT("RealmMoonOffering.png") : TEXT("RealmStoneOffering.png"));
		Hit(RA::Deliver);
		ensure(M.Works[RealmUI.City].Offered && !M.Leaders[0].Carries(RealmUI.City));
		if (Frame==394) UE_LOG(LogTemp,Display,TEXT("Realm moon and stone trials, battlefields and relic offerings verified"));
		break;
	case 395:
	{
		for (int City=1;City<M.Cities.Num();++City) if (!M.Cities[City].Friendly) M.Liberate(City);
		M.Round=42;
		M.Started=true;
		RealmUI={};
		auto& H=M.Leaders[0];
		H.Army={};
		H.Army.Put(0,{0,3,8});
		H.Army.Put(1,{1,2,4,ECompany::Ranger});
		H.Army.Put(2,{0,2,6,ECompany::Warden});
		H.Army.Put(3,{2,2,5,ECompany::Alchemist});
		M.Defender=0;
		M.RewardTime=M.NoticeTime=0;
		break;
	}
	case 397: Hit(RA::Plan); break;
	case 398:
		ensure(RealmUI.Page==RP::Plan && M.PreviewInvasion().Units.Last().Company==ECompany::Warlord);
		Capture(TEXT("RealmLastNight.png")); Hit(RA::Fight); break;
	case 399:
		ensure(M.Phase==ERoundStage::Draft && M.FinalWave);
		Capture(TEXT("RealmLastDraft.png"));
		Hit(RA::BeginFight); break;
	case 400:
		for (int I=0;I<300 && M.Phase==ERoundStage::Fight;++I)
		{
			M.Tick(.05f);
			if (M.Defense.Battle.Units.ContainsByPredicate([](const auto& U){return U.ChargingSlam() && U.Cooldown<.74f;})) break;
		}
		break;
	case 401:
		ensure(M.Phase==ERoundStage::Fight && M.Defense.Battle.Units.ContainsByPredicate([](const auto& U){return U.ChargingSlam();}));
		Capture(TEXT("RealmLastSlam.png"));
		Hit(RA::Cast); break;
	case 402:
		ensure(M.Defense.SpellUsed);
		M.Tick(60); break;
	case 403:
		ensure(M.Phase==ERoundStage::Report);
		Capture(TEXT("RealmLastReport.png"));
		UE_LOG(LogTemp,Display,TEXT("Realm mixed weekly formation, final commander and warning verified"));
		break;
	case 404: Hit(RA::Restart); break;
	case 406:
	{
		M.Title=false;
		M.Started=true;
		M.Round=28;
		M.Wealth=500;
		RealmUI={}; RealmUI.Page=RP::City;
		int Id=0;
		auto& H=M.Leaders[0];
		H.Army={};
		for (auto& S:M.Sites)
		{
			if (!S.Camp()) continue;
			S.Company=ECompany(int(ECompany::Priest)+Id);
			S.Name=M.CompanyInfo(S.Company).Camp;
			S.Taken=true; S.Guards=0; S.Recruits=M.CompanyLimit;
			H.Army.Put(Id,{0,1,5,S.Company});
			++Id;
		}
		break;
	}
	case 407: Hit(RA::Recruit); break;
	case 408: Hit(RA::RecruitUnit,int(ECompany::Lancer)); break;
	case 409:
		ensure(RealmUI.Recruiting==ECompany::Lancer);
		Capture(TEXT("RealmFellowship.png"));
		Hit(RA::Order); break;
	case 410:
		ensure(M.Works[0].FlashSlot>=0 && M.Works[0].Garrison[M.Works[0].FlashSlot].Company==ECompany::Lancer);
		RealmUI={}; RealmUI.Page=RP::Character; RealmUI.Hero=0;
		break;
	case 411:
		Capture(TEXT("RealmFellowshipRoster.png")); RealmUI={}; M.EndDay(); break;
	case 412:
		ensure(M.Phase==ERoundStage::Draft);
		Capture(TEXT("RealmFellowshipDraft.png"));
		Hit(RA::BeginFight); break;
	case 413: M.Tick(3.4f); break;
	case 414:
		Capture(TEXT("RealmFellowshipBattle.png"));
		UE_LOG(LogTemp,Display,TEXT("Realm new company recruitment, portraits and combat verified"));
		break;
	case 415:
		// Enter through the title to get an uncommitted, tier-one town.
		M.Title=true;
		Hit(RA::Restart); break;
	case 417:
	{
		ensure(SchoolsArt);
		M.Title=false;
		M.Wealth=500;
		for (auto& Token:M.Tokens) Token=3;
		for (auto& S:M.Sites) if (S.Camp()) { S.Taken=true; S.Guards=0; S.Recruits=M.CompanyLimit; }
		ensure(M.Construct(0,1,0) && M.Construct(0,2,0) && M.Construct(0,3,0));
		RealmUI={}; RealmUI.Page=RP::City;
		break;
	}
	case 418: Hit(RA::Tech); break;
	case 419: Hit(RA::Node,4,EKeys::LeftMouseButton,0); break;
	case 420: Capture(TEXT("RealmAstronomer.png")); Hit(RA::Node,4,EKeys::LeftMouseButton,1); break;
	case 421: Capture(TEXT("RealmVowguard.png")); Hit(RA::Node,4,EKeys::LeftMouseButton,2); break;
	case 422: Capture(TEXT("RealmMedium.png")); Hit(RA::Node,4,EKeys::LeftMouseButton,3); break;
	case 423:
		ensure(RealmUI.Node==4 && RealmUI.School==3 && M.Cities[0].School<0);
		Capture(TEXT("RealmRiftblade.png")); Hit(RA::Build);
		ensure(M.Works[0].Building==4 && M.Cities[0].School==3 && M.Graduate(0)==ECompany::Regular);
		RealmUI={}; M.EndDay(); M.Tick(2);
		RealmUI.Page=RP::City;
		break;
	case 424: Hit(RA::Recruit); break;
	case 425: Hit(RA::RecruitUnit,int(ECompany::Riftblade)); break;
	case 426:
		ensure(RealmUI.Recruiting==ECompany::Riftblade &&
			RealmUI.Targets.FilterByPredicate([](const auto& T){return T.Action==RA::RecruitUnit;}).Num()==6);
		Capture(TEXT("RealmAcademyRecruit.png")); Hit(RA::Order); break;
	case 428:
	{
		ensure(M.Works[0].FlashSlot>=0 && M.Works[0].Garrison[M.Works[0].FlashSlot].Company==ECompany::Riftblade);
		Capture(TEXT("RealmAcademyGarrison.png"));
		RealmUI={};
		M.Round=35;
		auto& A=M.Leaders[0].Army;
		A={};
		for (int I=0;I<4;++I) A.Put(I,{0,3,3,M.Academies[I]});
		M.EndDay();
		break;
	}
	case 429: Capture(TEXT("RealmSchoolsDraft.png")); Hit(RA::BeginFight); break;
	case 430: M.Tick(.55f); break;
	case 431:
		ensure(M.Phase==ERoundStage::Fight);
		M.Tick(FMath::Max(0.f,.9f-M.Defense.Battle.FightSeconds)); break;
	case 432:
		Capture(TEXT("RealmRift.png"));
		ensure(M.Defense.Battle.Units.ContainsByPredicate([](const auto& U){return U.Company==ECompany::Riftblade && U.Shifted;}));
		M.Tick(1.5f); break;
	case 433:
		Capture(TEXT("RealmSchoolsBattle.png"));
		UE_LOG(LogTemp,Display,TEXT("Realm schools preview, exclusive local recruitment and rift strike verified"));
		break;
	case 434: Hit(RA::Restart); break;
	case 435:
	{
		ensure(BellChamberArt && BelfryArt);
		M.Title=false;
		M.Started=true;
		M.Round=12;
		const int Tower=M.Sites.IndexOfByPredicate([](const auto& S){return S.Belfry();});
		RealmUI={};
		RealmUI.Site=Tower;
		auto& H=M.Leaders[0];
		H.At=FRealmGlobe::Canonical(M.Sites[Tower].At+FVector2D(1350,0));
		H.Remaining=0;
		H.RefreshMovement();
		H.Army={};
		H.Army.Put(0,{0,4,6}); H.Army.Put(1,{0,4,6});
		H.Army.Put(2,{1,4,6}); H.Army.Put(3,{0,4,5,ECompany::Ranger});
		M.RevealField();
		CastChecked<AEWFrontierController>(PlayerOwner)->LookAtMap(M.Sites[Tower].At);
		break;
	}
	case 438:
	{
		Capture(TEXT("RealmBelfryMap.png"));
		const int Tower=RealmUI.Site;
		RealmUI.Hero=0; RealmUI.Site=-1;
		Object(Ref::Site(Tower),EKeys::RightMouseButton); M.Tick(3); break;
	}
	case 440:
		ensure(M.EncounterHero==0 && M.Sites[M.EncounterSite].Belfry());
		Capture(TEXT("RealmBelfryEnter.png")); Hit(RA::Engage); break;
	case 441: case 447: case 453: M.Tick(2); break;
	case 442: case 448: case 454:
		ensure(M.DayBattle && M.Phase==ERoundStage::Draft && !M.Engagement().Battle.FightSeconds);
		if (Frame==454) Capture(TEXT("RealmBelfryTop.png"));
		Hit(RA::BeginFight); break;
	case 443: case 449: case 455:
		M.Tick(2.2f); Hit(RA::Cast); M.Tick(.18f); break;
	case 444: case 450: case 456:
		if (Frame==450) Capture(TEXT("RealmBelfryFight.png"));
		M.Tick(61); M.Tick(1); break;
	case 446: case 452:
		ensure(M.Phase==ERoundStage::Report && M.Engagement().Won && !M.Leaders[0].EchoBell);
		Capture(Frame==446 ? TEXT("RealmBelfryChoice.png") : TEXT("RealmBelfryGamble.png"));
		Hit(RA::Ascend); break;
	case 458:
		ensure(M.Engagement().Won && M.Leaders[0].EchoBell);
		Capture(TEXT("RealmBelfryPrize.png")); Hit(RA::Next); break;
	case 459: M.Tick(2); break;
	case 460:
		ensure(M.Phase==ERoundStage::Manage && M.Round==12 && !M.DayBattle);
		Capture(TEXT("RealmBelfryCleared.png"));
		RealmUI={}; RealmUI.Page=RP::Character; RealmUI.Hero=0; RealmUI.Item=1;
		break;
	case 462:
		Capture(TEXT("RealmEchoBell.png"));
		RealmUI={}; M.Round=35; M.Defender=0; M.EndDay();
		break;
	case 463: ensure(M.Phase==ERoundStage::Draft); Hit(RA::BeginFight); break;
	case 464: Hit(RA::Cast); break;
	case 465:
		ensure(M.Engagement().EchoAt>0 && !M.Cast(0));
		Capture(TEXT("RealmEchoCast.png"));
		UE_LOG(LogTemp,Display,TEXT("Realm belfry visit, three deployments, prize and echo spell verified"));
		break;
	case 466: Hit(RA::Restart); break;
	case 467:
	{
		const auto& Map=Board->Session.View();
		M=FRealm(Map.Towns(),Map.Camps(),ERealmStart::NewGame,Map.SeedValue());
		RealmUI={};
		FogRevision=0;
		ensure(WildsArt && M.Owned()==1 && M.HeroCount==1 && M.Round==1);
		ensure(M.Visit(0,0)); M.Tick(4);
		ensure(M.Interact({Ref::Town(0),Ref::Actor(0)},ERealmIntent::MoveStack,18,0,0)==ERealmEffect::Done);
		const int Id=M.Sites.IndexOfByPredicate([&](const auto& Site){
			return Site.Habitat()==ECompany::BriarBoar && M.Territory.Known(Site.At) && M.EstateRegion(Site.At)==0;
		});
		if (!ensure(Id>=0)) break;
		CastChecked<AEWFrontierController>(PlayerOwner)->LookAtMap(M.Sites[Id].At);
		RealmUI.Site=Id;
		break;
	}
	case 469:
		Capture(TEXT("RealmWildGuard.png"));
		ensure(M.Interact({Ref::Actor(0),Ref::Site(RealmUI.Site)},ERealmIntent::Command)==ERealmEffect::Moving);
		M.Tick(4); break;
	case 471:
		ensure(M.EncounterHero==0 && M.Sites[M.EncounterSite].Habitat()==ECompany::BriarBoar);
		Capture(TEXT("RealmWildEncounter.png")); Hit(RA::Engage); break;
	case 472: Hit(RA::BeginFight); break;
	case 473:
		ensure(M.Phase==ERoundStage::Fight);
		M.Tick(2.55f); Hit(RA::Cast); M.Tick(62); M.Tick(1); break;
	case 474:
		ensure(M.Engagement().Won && !M.OffersUnit(0,ECompany::BriarBoar));
		Hit(RA::Next); break;
	case 476:
		ensure(M.Round==1 && M.CanSettle(RealmUI.Site,0));
		Capture(TEXT("RealmHabitat.png")); Hit(RA::Settle,0); break;
	case 477:
		ensure(M.WeeklyStock(0,ECompany::BriarBoar)==M.HabitatLimit);
		Capture(TEXT("RealmHabitatRoad.png")); Hit(RA::RecruitUnit,int(ECompany::BriarBoar)); break;
	case 478:
		ensure(RealmUI.Page==RP::Recruit && RealmUI.Recruiting==ECompany::BriarBoar &&
			RealmUI.City==0 && RealmUI.Selected()==Ref::Town(0) && RealmUI.InCity());
		Capture(TEXT("RealmTame.png")); Hit(RA::Order); break;
	case 480:
		ensure(M.WeeklyStock(0,ECompany::BriarBoar)==M.HabitatLimit-1 && M.Guard(0)==6 && M.Round==1);
		Capture(TEXT("RealmTameGarrison.png")); Hit(RA::Estates); break;
	case 481:
		ensure(RealmUI.Page==RP::Estates);
		Capture(TEXT("RealmHabitatOffers.png")); Hit(RA::RecruitUnit,int(ECompany::BriarBoar),EKeys::RightMouseButton); break;
	case 482:
		ensure(RealmUI.Page==RP::InspectUnit && RealmUI.UnitCompany==ECompany::BriarBoar);
		Hit(RA::Back); break;
	case 483:
		ensure(RealmUI.Page==RP::Estates);
		Hit(RA::RecruitUnit,int(ECompany::BriarBoar)); break;
	case 484:
		ensure(RealmUI.Page==RP::Recruit && RealmUI.Recruiting==ECompany::BriarBoar);
		Hit(RA::RecruitUnit,int(ECompany::Regular)); break;
	case 485:
		ensure(RealmUI.Recruiting==ECompany::Regular);
		Hit(RA::Back); break;
	case 486:
		ensure(RealmUI.Page==RP::Estates && M.WeeklyStock(0,ECompany::BriarBoar)==M.HabitatLimit-1);
		Hit(RA::Back); break;
	case 489:
		ensure(RealmUI.Page==RP::City);
		// A separate fixture covers every option, independent of the starting geography.
		M.Works[0].Residents=180;
		M.Wealth=600;
		for (auto& S:M.Sites)
		{
			if (S.Camp()) { S.Taken=true; S.Guards=0; S.Recruits=M.CompanyLimit; }
			if (M.IsBeast(S.Habitat()) && !M.OffersUnit(0,S.Habitat()))
			{
				S.City=0; S.Guards=0; S.Recruits=M.HabitatLimit;
			}
		}
		M.Works[0].Built|=1<<4;
		M.Cities[0].Population=4; M.Cities[0].School=0;
		break;
	case 490: Hit(RA::Recruit); break;
	case 491:
		ensure(RealmUI.Targets.FilterByPredicate([](const auto& T){return T.Action==RA::RecruitUnit;}).Num()==10);
		Hit(RA::RecruitUnit,int(ECompany::StormHawk)); break;
	case 492:
		Capture(TEXT("RealmWildRoster.png")); Hit(RA::Order); break;
	case 493:
	{
		ensure(M.WeeklyStock(0,ECompany::StormHawk)==M.HabitatLimit-1);
		RealmUI={};
		auto& Army=M.Leaders[0].Army;
		Army={};
		for (int I=0;I<4;++I) Army.Put(I,{0,2,3,M.Beasts[I]});
		M.Defender=0; M.Round=28; M.EndDay(); break;
	}
	case 495: Capture(TEXT("RealmBeastDraft.png")); Hit(RA::BeginFight); break;
	case 496:
		M.Tick(2.5f);
		for (int K=0;K<70 && M.Phase==ERoundStage::Fight;++K)
		{
			if (M.Engagement().Battle.Strikes.ContainsByPredicate([](const auto& S){return S.Company==ECompany::StormHawk;})) break;
			M.Tick(.05f);
		}
		break;
	case 497:
		ensure(M.Phase==ERoundStage::Fight && M.Engagement().Battle.Strikes.ContainsByPredicate([](const auto& S){return S.Company==ECompany::StormHawk;}));
		Capture(TEXT("RealmBeastBattle.png")); break;
	case 498:
		UE_LOG(LogTemp,Display,TEXT("Realm habitat, first-day migration, estate shortcuts, ten recruitment options and wild combat verified"));
		break;
	case 499:
		if (WildChecks) FPlatformMisc::RequestExit(false);
		break;
	case 185:
		ensure(!M.DayBattle && M.Phase==ERoundStage::Manage && M.Round==4 && M.Visitor(1,0)==0 && RealmUI.Hero==0);
		Capture(TEXT("RealmConquest.png"));
		UE_LOG(LogTemp,Display,TEXT("Realm hero siege, combat, capture and same wave resume verified"));
		UE_LOG(LogTemp,Display,TEXT("Realm selected pair, right click arrival, roster split, cancellation and site isolation verified"));
		UE_LOG(LogTemp,Display,TEXT("Realm live field, drag, hero travel and focus, exploration, siege, production, construction, single defense, report and restart verified"));
		UE_LOG(LogTemp,Display,TEXT("Realm pickup preview, travel, transfer, return and city access verified"));
		break;
	}
}
#endif
