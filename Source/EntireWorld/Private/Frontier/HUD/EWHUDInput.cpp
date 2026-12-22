#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

using namespace EW::Frontier;

bool AEWFrontierHUD::BeginMapPress(FVector2D Pixel)
{
	using namespace EW::Frontier::HUD;
	if (!Board.IsValid() || bHelp || Board->Session.View().Encounter().Active() || Ended(Board->Session.View().Phase())) return false;
	const FVector2D P=(Pixel-FVector2D(Left,Top))/Scale;
	if (Board->Realm)
	{
		if (!FRealmPanel::OnMap(P)) return false;
		const int Hit=RealmUI.HitIndex(P);
		if (Hit>=0 && RealmUI.Targets[Hit].Action!=ERealmAction::Object) return false;
	}
	if (UnitOpen() || bBattlefront) return false;
	if (InDialog()) return ValidInteraction() && Interaction && Interaction->Friendly && BeginTroopPress(P);
	if (P.X<0 || P.X>1600 || P.Y<0 || P.Y>900 || MiniBounds.IsInsideOrOn(P) ||
		Chrome.ContainsByPredicate([&](const FBox2D& Bounds){return Bounds.IsInsideOrOn(P);})) return false;
	PressPixel=PanLast=Pixel;
	bPanning=false;
	return true;
}

void AEWFrontierHUD::CancelMapPress()
{
	Troops.Reset();
	PressPixel.Reset();
	bPanning=false;
	PanPixels=FVector2D::ZeroVector;
}

void AEWFrontierHUD::TrackMapPress(FVector2D Pixel,bool Released)
{
	using namespace EW::Frontier::HUD;
	if (!PressPixel && !Troops) return;
	if (!Board.IsValid() || bHelp || Board->Session.View().Encounter().Active() || Ended(Board->Session.View().Phase()))
	{
		CancelMapPress();
		return;
	}
	if (Troops)
	{
		if (Released)
		{
			DropTroops((Pixel-FVector2D(Left,Top))/Scale);
			Troops.Reset();
		}
		return;
	}
	const auto Start=*PressPixel;
	if ((Pixel-Start).Size()>6*Scale) bPanning=true;
	if (bPanning)
	{
		RealmUI.LastPickTime=-1;
		PanPixels+=PanLast-Pixel;
		PanLast=Pixel;
	}
	if (!Released) return;
	PressPixel.Reset();
	if (!bPanning)
	{
		const auto Point=(Start-FVector2D(Left,Top))/Scale;
		if (Board->Realm) RealmInput(EKeys::LeftMouseButton,Point);
		else Command(EKeys::LeftMouseButton,Point);
	}
	bPanning=false;
}

int32 AEWFrontierHUD::HitIndexAt(FVector2D P) const
{
	return Hits.FindLastByPredicate([&](const FHit& H){return H.Box.IsInsideOrOn(P);});
}

void AEWFrontierHUD::Deselect()
{
	Inspecting.Reset();
	bPanel = false;
	CloseInteraction();
	bPanorama=bRoadManagement=false;
	Draft = {};
	Subject = ESubject::City;
	SubjectId = INDEX_NONE;
}

void AEWFrontierHUD::Inspect(ESubject Next, int32 Id)
{
	CloseInteraction();
	bRoadManagement=false;
	bPanorama=false;
	Subject = Next;
	SubjectId = Id;
	Draft = {};
	bPanel = true;
}

const FColumn* AEWFrontierHUD::SelectedColumn() const
{
	if (Subject!=ESubject::Column) return nullptr;
	const auto& M = Board->Session.View();
	return M.Marches().FindByPredicate([&](const FColumn& G){ return G.Id==SubjectId && M.Visible(G); });
}

AEWFrontierHUD::EPointer AEWFrontierHUD::PointerAt(FVector2D P,const FMatch& M) const
{
	using namespace EW::Frontier::HUD;
	if (P.X<0 || P.Y<0 || P.X>1600 || P.Y>900) return EPointer::Default;
	const auto& Arena=M.Encounter();
	const int I=HitIndexAt(P);
	if (UnitOpen()) return I>=0 ? EPointer::Button : EPointer::Default;
	if (Arena.Active())
	{
		const auto Ground=P-Battlefield;
		if (Arena.Valid(Ground))
		{
			if (Arena.Stage==EStage::Formation)
			{
				if (SelectedFighter<0) return Arena.FighterAt(Ground)>=0 ? EPointer::Grab : EPointer::Default;
				int32 Other;
				return Arena.Placement(SelectedFighter,Ground,Other) ? EPointer::Move : EPointer::Blocked;
			}
			if (Arena.Stage==EStage::Live)
			{
				if (Aim>=0) return Arena.CanCast(Aim,Ground) ? EPointer::AimSpell : EPointer::Blocked;
				return EPointer::Attack;
			}
		}
		if (I>=0 && Hits[I].Action==EOrder::Engage) return EPointer::Attack;
		return I>=0 ? EPointer::Button : EPointer::Default;
	}
	if (bHelp || bBattlefront || Ended(M.Phase())) return I>=0 ? EPointer::Button : EPointer::Default;
	if (InDialog())
	{
		if (!ValidInteraction()) return EPointer::Default;
		if (!Interaction) return I<0 ? EPointer::Default : EPointer::Button;
		if (!Interaction->Friendly)
			return I<0 ? EPointer::Default : Hits[I].Action==EOrder::Visit ? EPointer::Attack : EPointer::Button;
		const int Slot=TroopSlot(P);
		if (Troops)
		{
			if (Slot==Troops->FromHero) return EPointer::Pan;
			const int Id=Troops->FromHero<0 ? Slot : Troops->FromHero;
			return Slot>=-1 && (Slot<0)!=(Troops->FromHero<0) && DropCount(HUD::ReadInteraction(M,*Interaction),Id)
				? EPointer::Drop : EPointer::Blocked;
		}
		if (Slot>=-1)
		{
			const auto View=ReadInteraction(M,*Interaction);
			return (View.Nearby && (Slot<0 ? View.Town.Guard>0 : Slot==View.Hero.Id && View.Available>0)) ? EPointer::Grab : EPointer::Blocked;
		}
		return I>=0 ? EPointer::Button : EPointer::Default;
	}
	if (bPanning || bMiniDrag || PlayerOwner->IsInputKeyDown(EKeys::MiddleMouseButton)) return EPointer::Pan;
	if (MiniBounds.IsInsideOrOn(P)) return EPointer::Move;
	if (I<0 || (I<MapHitCount && Chrome.ContainsByPredicate([&](const FBox2D& Box){return Box.IsInsideOrOn(P);})))
		return EPointer::Default;
	const auto& H=Hits[I];
	switch (H.Action)
	{
	case EOrder::Pick: return EPointer::City;
	case EOrder::Lead:
	case EOrder::InspectHero: return EPointer::Hero;
	case EOrder::InspectEnemy: return EPointer::Attack;
	case EOrder::Travel:
		if (M.Leader().Busy()) return EPointer::Blocked;
		return M.Camps()[H.Index].Known && !M.Camps()[H.Index].Taken ? EPointer::Attack : EPointer::Explore;
	case EOrder::InspectColumn:
		for (const auto& G : M.Marches()) if (G.Id==H.Index) return G.Friendly ? EPointer::Hero : EPointer::Attack;
		return EPointer::Default;
	case EOrder::School:
		if (!ReadManagement(M).Schools[H.Index].Enabled) return EPointer::Blocked;
		break;
	default: break;
	}
	return EPointer::Button;
}

void AEWFrontierHUD::BattleCommand(FKey Key,TOptional<FVector2D> Pointer)
{
	using namespace EW::Frontier::HUD;
	auto& Session=Board->Session;
	const auto& Arena=Session.View().Encounter();
	EOrder Action=EOrder::Close;
	int Index=-1;
	if (Key==EKeys::RightMouseButton) { Aim=SelectedFighter=-1; return; }
	if (Key==EKeys::Enter)
		Action=Arena.Stage==EStage::Formation ? EOrder::Engage : EOrder::ContinueWorld;
	else if (Key==EKeys::LeftMouseButton)
	{
		FVector2D P=Mouse;
		float X,Y;
		if (Pointer) P=*Pointer;
		else if (PlayerOwner->GetMousePosition(X,Y)) P={(X-Left)/Scale,(Y-Top)/Scale};
		const auto Ground=P-Battlefield;
		if (FEncounter::Valid(Ground))
		{
			if (Arena.Stage==EStage::Formation)
			{
				if (SelectedFighter<0)
					SelectedFighter=Arena.FighterAt(Ground);
				else if (Session.Tactical(EOrder::Arrange,SelectedFighter,Ground)) SelectedFighter=-1;
			}
			else if (Aim>=0 && Session.Tactical(EOrder::Magic,Aim,Ground)) Aim=-1;
			return;
		}
		const int I=HitIndexAt(P);
		if (I<0) return;
		Action=Hits[I].Action;
		Index=Hits[I].Index;
	}
	else
	{
		const TArray<FKey> Keys{EKeys::Q,EKeys::W,EKeys::E,EKeys::R};
		Index=Keys.IndexOfByKey(Key);
		if (Index<0) return;
		Action=EOrder::Aim;
	}
	if (Action==EOrder::Aim)
	{
		if (Arena.Ready(Index))
			Aim=Aim==Index ? -1 : Index;
		return;
	}
	if (Session.Tactical(Action,Index))
	{
		Aim=SelectedFighter=-1;
		if (Action==EOrder::ContinueWorld) { Deselect(); Hits.Reset(); }
	}
}

void AEWFrontierHUD::UnitArea(float X,float Y,float W,float H,HUD::EUnitSource Source,int32 Index,int32 Stack)
{
	UnitHits.Add(FUnitHit{FBox2D({X,Y},{X+W,Y+H}),{Source,Index,Stack}});
}

bool AEWFrontierHUD::UnitCommand(FKey Key,TOptional<FVector2D> Pointer)
{
	const auto& M=Board->Session.View();
	if (!UnitOpen() && (Key!=EKeys::RightMouseButton || bHelp || HUD::Ended(M.Phase()) ||
		Troops || SelectedFighter>=0 || Aim>=0 || bPanning)) return false;
	float X,Y;
	if (!Pointer && PlayerOwner->GetMousePosition(X,Y)) Pointer=FVector2D((X-Left)/Scale,(Y-Top)/Scale);
	const auto P=Pointer.Get(Mouse);
	if (!UnitOpen())
	{
		const int I=UnitHits.FindLastByPredicate([&](const FUnitHit& H){return H.Bounds.IsInsideOrOn(P);});
		if (I<0) return false;
		Inspecting=UnitHits[I].Target;
		CancelMapPress();
		bMiniDrag=false;
	}
	else if (Key==EKeys::Escape || Key==EKeys::RightMouseButton) Inspecting.Reset();
	else if (Key==EKeys::LeftMouseButton)
	{
		const int I=HitIndexAt(P);
		if (I>=0 && Hits[I].Action==EOrder::UpgradeUnit)
		{
			const auto Current=HUD::ReadUnit(Board->Session,*Inspecting);
			if (Current && Current->CanBuy && Current->Origin==Hits[I].Index)
				Board->Session.Submit(EOrder::UpgradeUnit,Current->Origin);
		}
		else if ((I>=0 && Hits[I].Action==EOrder::Close) || !HUD::UnitBounds(Inspecting->Source==HUD::EUnitSource::Garrison || Inspecting->Source==HUD::EUnitSource::Company).IsInsideOrOn(P))
			Inspecting.Reset();
	}
	else return true;
	Hits.Reset();
	MapHitCount=0;
	UnitHits.Reset();
	return true;
}

void AEWFrontierHUD::Command(FKey Key, TOptional<FVector2D> Pointer)
{
	using namespace EW::Frontier::HUD;
	if (!Board.IsValid() || Board->Session.View().Towns().IsEmpty()) return;
	auto& M = Board->Session.View();
	if (InDialog() && !ValidInteraction()) { CloseInteraction(); return; }
	if (UnitCommand(Key,Pointer)) return;
	if (M.Encounter().Active()) { BattleCommand(Key,Pointer); return; }
	if (bHelp && InTown())
	{
		if (Key==EKeys::Escape || Key==EKeys::H) ExecuteOrder(EOrder::Help,-1,{});
		else if (Key==EKeys::LeftMouseButton) WorldCommand(Key,Pointer);
		return;
	}
	if (InDialog()) { InteractionCommand(Key,Pointer); return; }
	if (!bHelp && !Ended(M.Phase()) && M.FrontEnabled())
	{
		if (Key==EKeys::V || (bBattlefront && Key==EKeys::Escape))
		{
			ExecuteOrder(EOrder::SwitchMap,-1,{});
			return;
		}
		if (bBattlefront && Key!=EKeys::LeftMouseButton && Key!=EKeys::H && Key!=EKeys::SpaceBar && Key!=EKeys::Tab) return;
	}
	WorldCommand(Key,Pointer);
}

void AEWFrontierHUD::WorldCommand(FKey Key,TOptional<FVector2D> Pointer)
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Session.View();
	if (Key==EKeys::G && CityOpen() && !bHelp && !Ended(M.Phase()))
	{
		OpenInteraction(Subject==ESubject::City ? M.Chosen() : SubjectId);
		return;
	}
	EOrder Action = EOrder::Close;
	int32 Index = -1;
	FVector2D Point = FVector2D::ZeroVector;
	if (Key == EKeys::LeftMouseButton || Key == EKeys::RightMouseButton)
	{
		float X,Y;
		if (Pointer.IsSet())
		{
			X = Left+Pointer->X*Scale;
			Y = Top+Pointer->Y*Scale;
		}
		else if (!PlayerOwner->GetMousePosition(X,Y)) return;
		FVector2D P((X-Left)/Scale,(Y-Top)/Scale);
		if (!bBattlefront && !bHelp && !Ended(M.Phase()) && MiniBounds.IsInsideOrOn(P))
		{
			if (Key==EKeys::LeftMouseButton)
			{
				bMiniDrag = !Pointer.IsSet();
				NavigateMinimap(P,Board->Session.HomeLongitude());
			}
			return;
		}
		if (Key == EKeys::LeftMouseButton)
		{
			const int32 HitIndex = HitIndexAt(P);
			if (!bHelp && !Ended(M.Phase()) && HitIndex<MapHitCount &&
				Chrome.ContainsByPredicate([&](const FBox2D& B){ return B.IsInsideOrOn(P); })) return;
			if (HitIndex==INDEX_NONE)
			{
				if (!bHelp && !Ended(M.Phase())) Deselect();
				return;
			}
			const auto* Click = &Hits[HitIndex];
			Action = Click->Action;
			Index = Click->Index;
			// Repeated clicks cycle overlapping formations without issuing an order.
			if (Action==EOrder::InspectColumn && Subject==ESubject::Column)
			{
				bool Found = false;
				for (int I=HitIndex; I>=0; --I)
				{
					const auto& Candidate = Hits[I];
					if (Candidate.Action!=EOrder::InspectColumn || !Candidate.Box.IsInsideOrOn(P)) continue;
					if (Found) { Index=Candidate.Index; break; }
					Found = Candidate.Index==SubjectId;
				}
			}
			if (Action == EOrder::Travel) Point = M.Camps()[Index].At;
		}
		else
		{
			if (bHelp || Ended(M.Phase()) || P.Y < 0 || P.Y > 900 || P.X < 0 || P.X > 1600 ||
				Chrome.ContainsByPredicate([&](const FBox2D& B){ return B.IsInsideOrOn(P); })) return;
			const int HitIndex=HitIndexAt(P);
			if (M.Legions() && HitIndex>=0 && HitIndex<MapHitCount &&
				(Hits[HitIndex].Action==EOrder::Pick || Hits[HitIndex].Action==EOrder::InspectEnemy))
			{
				OpenInteraction(Hits[HitIndex].Index);
				return;
			}
			FVector Origin, Ray;
			if (!PlayerOwner->DeprojectScreenPositionToWorld(X,Y,Origin,Ray) || Ray.Z >= 0) return;
			const FVector World = Origin - Ray*(Origin.Z/Ray.Z);
			Action = EOrder::Travel;
			Point = FVector2D(World.Y,-World.X);
			for (const auto& S : M.Camps())
				if (M.Map().Known(S.At) && FVector2D::Distance(Screen(S.At),P)<55) Point = S.At;
		}
	}
	else if (Key == EKeys::SpaceBar) { Action = EOrder::Pace; Index = M.Phase()==EPhase::Playing ? 0 : M.Speed(); }
	else if (Key == EKeys::Tab) { Action = EOrder::Pace; Index = M.Speed()==1 ? 2 : 1; }
	else if (Key == EKeys::Q) Action = EOrder::Grow;
	else if (Key == EKeys::B) Action = EOrder::Wall;
	else if (Key == EKeys::E)
	{
		if (!bPanel || Subject==ESubject::Hero || Subject==ESubject::EnemyCity) return;
		if (Subject==ESubject::Column)
		{
			const auto* G = SelectedColumn();
			if (!G || !G->Friendly) return;
			Index = G->Id;
			Action = G->Halted ? EOrder::Resume : EOrder::Hold;
		}
		else Action = M.Marches().ContainsByPredicate([&](const FColumn& G){return G.Friendly && G.From==M.Chosen() && !G.Halted;})
			? EOrder::Hold : EOrder::Resume;
	}
	else if (Key == EKeys::R) Action = EOrder::Train;
	else if (Key == EKeys::H) Action = EOrder::Help;
	else if (Key == EKeys::Enter && Ended(M.Phase())) Action = EOrder::Restart;
	else
	{
		const TArray<FKey> Keys{EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
		Index = Keys.IndexOfByKey(Key);
		if (Index == -1) return;
		Action = M.Legions() && Index<2 && !CityOpen() ? EOrder::Lead : EOrder::School;
	}
	ExecuteOrder(Action,Index,Point);
}

void AEWFrontierHUD::ExecuteOrder(EOrder Action,int32 Index,FVector2D Point)
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Session.View();
	if (Action == EOrder::Help)
	{
		bHelp = !bHelp;
		if (bHelp)
		{
			bResume = M.Phase()==EPhase::Playing;
			if (bResume) Board->Session.Submit(EOrder::Pace,0);
		}
		else if (bResume) Board->Session.Submit(EOrder::Pace,M.Speed());
		return;
	}
	if (Action == EOrder::Restart && (Ended(M.Phase()) || bHelp))
	{
		bHelp = false;
		bBattlefront=false;
		Board->Restart();
		FogRevision = 0;
		Deselect();
		LastEvent = 0;
		return;
	}
	if (bHelp || Ended(M.Phase())) return;
	if (Action==EOrder::SplitRank || Action==EOrder::MergeRank || Action==EOrder::RoundNext || Action==EOrder::LevyLess || Action==EOrder::LevyMore)
	{
		if (bBattlefront && Board->Session.Submit(Action,Index) && Action==EOrder::RoundNext)
		{
			bBattlefront=!M.Managing();
			Hits.Reset();
		}
		return;
	}
	if (Action==EOrder::SwitchMap && M.Managing() && M.FrontEnabled() && !InDialog() && !UnitOpen())
	{
		CancelMapPress();
		bMiniDrag=false;
		Deselect();
		bBattlefront=!bBattlefront;
		Hits.Reset();
		UnitHits.Reset();
		MapHitCount=0;
		return;
	}
	if (Action==EOrder::Pick && M.Legions())
	{
		OpenTown(Index);
		return;
	}
	if (Action==EOrder::Lead)
	{
		if (Board->Session.Submit(Action,Index)) Inspect(ESubject::Hero);
		return;
	}
	if (Action==EOrder::Panorama)
	{
		if (CityOpen()) bPanorama=!bPanorama;
		return;
	}
	if (Action==EOrder::HeroStack || Action==EOrder::CityStack || Action==EOrder::Visit) return;
	if (Action==EOrder::Interact) { OpenInteraction(Index); return; }
	if (Action==EOrder::Target && M.Legions()) return;
	if (Action==EOrder::Manage)
	{
		if (!M.Legions() && bPanel && Subject==ESubject::City)
		{
			bRoadManagement=Index!=0;
			bPanorama=bRoadManagement && M.Chosen()==0;
		}
		return;
	}
	if (Action==EOrder::InspectEnemy)
	{
		if (M.Towns().IsValidIndex(Index) && !M.Towns()[Index].Friendly && M.Map().Known(M.Towns()[Index].At))
			Inspect(ESubject::EnemyCity,Index);
		return;
	}
	if (Action==EOrder::InspectHero) { Inspect(ESubject::Hero); return; }
	if (Action==EOrder::InspectColumn)
	{
		if (M.Marches().ContainsByPredicate([&](const FColumn& G){return G.Id==Index && M.Visible(G);}))
			Inspect(ESubject::Column,Index);
		return;
	}
	if ((!bPanel || Subject!=ESubject::City) && (Action==EOrder::Grow || Action==EOrder::Wall || Action==EOrder::Watch || Action==EOrder::School)) return;
	if (Action == EOrder::Close)
	{
		Deselect();
		return;
	}
	if (Action==EOrder::PrepareFrom)
	{
		if (Subject!=ESubject::EnemyCity || !M.Towns().IsValidIndex(Index) || !M.Towns()[Index].Friendly ||
			M.Towns()[SubjectId].Friendly || !M.Adjacent(Index,SubjectId) || !Board->Session.Submit(EOrder::PrepareFrom,Index)) return;
		Index = SubjectId;
		Action = EOrder::Target;
	}
	if (Action==EOrder::Target)
	{
		if (M.CanRoute(M.Chosen(),Index))
		{
			const auto& C = M.Towns()[M.Chosen()];
			const int Count = Draft.Source==M.Chosen() ? Draft.Count :
				C.Repeat.IsSet() ? C.Repeat->Count : FMath::Max(1,C.Guard/2);
			Inspect(ESubject::City);
			Draft = {M.Chosen(),Index,Count};
		}
		return;
	}
	if (Action==EOrder::Hold || Action==EOrder::Resume)
	{
		for (const auto& G : M.Marches())
			if (G.Friendly && (Index<0 ? G.From==M.Chosen() : Index==G.Id) && G.Halted==(Action==EOrder::Resume))
				Board->Session.Submit(Action,G.Id);
		return;
	}
	if (Action==EOrder::Adjust)
	{
		if (Draft.Source!=M.Chosen()) return;
		Draft.Count = Index==0 ? FMath::Max(1,M.Towns()[M.Chosen()].Guard) :
			int32(FMath::Clamp<int64>(int64(Draft.Count)+Index,1,MAX_int32));
		return;
	}
	if (Action==EOrder::Dispatch || Action==EOrder::Repeat)
	{
		if (Draft.Source!=M.Chosen() || !bPanel || Subject!=ESubject::City || bRoadManagement) return;
		const bool Ok = Action==EOrder::Dispatch ? Board->Session.Dispatch(Draft.Destination,Draft.Count)
			: Board->Session.SetRepeat(Draft.Destination,Draft.Count);
		if (!Ok) return;
	}
	else if (!Board->Session.Submit(Action,Index,Point)) return;
	if (Action==EOrder::Pick)
	{
		Inspect(ESubject::City);
	}
	if (Board->Sounds.Num()>=2)
		UGameplayStatics::PlaySound2D(this,Board->Sounds[M.Price(Action) > 0 ? 1 : 0],.32f);
}
