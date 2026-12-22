#if !UE_BUILD_SHIPPING

#include "EW/Frontier/EWFrontierBoard.h"
#include "UnrealClient.h"

using namespace EW::Frontier;

// EW: DP-REALM-HUD
void AEWFrontierHUD::OpeningChecks()
{
	using A=HUD::ERealmAction;
	using O=FRealmObject;
	using Field=HUD::FRealmField;
	static int Frame=0;
	auto& M=Board->Realm.GetValue();
	if (M.Transition.Active()) { M.Tick(3); return; }
	auto Capture=[](const TCHAR* Name)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name,false,false);
	};
	auto Find=[&](A Action,int Slot,bool Card=false)
	{
		for (const auto& T:RealmUI.Targets)
			if (T.Action==Action && T.A==Slot && (Action!=A::Position || Card==!T.B)) return T.Bounds.GetCenter();
		ensureAlwaysMsgf(false,TEXT("OPENING missing button %d slot %d frame %d"),int(Action),Slot,Frame);
		return FVector2D(-999,-999);
	};
	auto Release=[&](FVector2D P){ RealmRelease(FVector2D(Left,Top)+P*Scale); };
	auto Select=[&](int Slot,bool Card=false)
	{
		const auto P=Find(A::Position,Slot,Card);
		RealmInput(EKeys::LeftMouseButton,P);
		Release(P+FVector2D(1,1));
		ensureAlways(RealmUI.DeploySlot<0 && RealmUI.OpeningSlot==Slot);
	};
	auto Start=[&](){RealmInput(EKeys::LeftMouseButton,Find(A::BeginFight,0));};
	auto& B=M.Defense.Battle;
	const auto& Order=B.OpeningOrder();
	const auto Next=++Frame;
	switch (Next)
	{
	case 2:
	{
		const auto& Map=Board->Session.View();
		M=FRealm(Map.Towns(),Map.Camps(),ERealmStart::NewGame,310);
		RealmUI={};
		FogRevision=0;
		M.Visit(0,0); M.Tick(4);
		for (int I=0;I<2;++I)
			M.Interact({O::Town(0),O::Actor(0)},ERealmIntent::MoveStack,I ? 11 : 12,0,I);
		for (int Day=1;Day<=4;++Day)
		{
			M.Travel(0,M.Cities[1].At); M.Tick(4);
			M.EndDay(); M.Tick(1);
		}
		M.Travel(0,M.Cities[1].At); M.Tick(4);
		M.Interact({O::Actor(0),O::Town(1)},ERealmIntent::Siege); M.Tick(3);
		break;
	}
	case 4:
		if (!ensureAlways(M.DayBattle && M.Phase==ERoundStage::Draft && M.Round==5)) { FPlatformMisc::RequestExit(false); return; }
		Select(0,true);
		RealmInput(EKeys::RightMouseButton,Find(A::FirstTarget,M.Engagement().Battle.Units.Last().Slot));
		ensureAlways(M.Engagement().Battle.OpeningOrder().Active());
		RealmInput(EKeys::Escape);
		ensureAlways(!M.Engagement().Battle.OpeningOrder().Active() && RealmUI.OpeningSlot<0);
		Start(); M.Tick(61);
		break;
	case 6:
		if (!ensureAlways(M.Phase==ERoundStage::Report && M.Engagement().Joined==3)) { FPlatformMisc::RequestExit(false); return; }
		RealmInput(EKeys::LeftMouseButton,Find(A::Next,0)); M.Tick(2);
		for (int Day=5;Day<=6;++Day)
		{
			M.EndDay(); M.Tick(1);
		}
		M.EndDay(); M.Tick(3);
		break;
	case 9:
	{
		const int I=B.UnitAtSlot(true,2);
		if (!ensureAlways(M.Phase==ERoundStage::Draft && M.Round==7 && I>=0 && !Order.Active() &&
			B.Units[I].Stats.Skill==ECitySkill::Moonfall && B.Units.Last().EnemyFamily==1))
			{ FPlatformMisc::RequestExit(false); return; }
		Capture(TEXT("OpeningStart.png"));
		const auto Initial=B.Units[I].At();
		const int Slot=B.Units.Last().Slot;
		const auto Target=Find(A::FirstTarget,Slot);
		RealmInput(EKeys::RightMouseButton,Target);
		ensureAlways(!Order.Active());
		Select(2);
		ensureAlways(B.Units[I].At()==Initial);
		RealmInput(EKeys::RightMouseButton,Target);
		ensureAlways(Order.Source==2 && Order.Target==Slot);
		RealmInput(EKeys::RightMouseButton,Target);
		ensureAlways(!Order.Active());
		Select(0,true);
		RealmInput(EKeys::RightMouseButton,Find(A::FirstTarget,0));
		ensureAlways(Order.Source==0 && Order.Target==0);
		Select(2,true);
		RealmInput(EKeys::RightMouseButton,Target);
		ensureAlways(Order.Source==2 && Order.Target==Slot);
		const auto From=Find(A::Position,2);
		RealmInput(EKeys::LeftMouseButton,From);
		RealmInput(EKeys::RightMouseButton,Target);
		Release(From+FVector2D(125,0));
		ensureAlways(Order.Active() && B.Units[I].At()==Initial && RealmUI.DeploySlot<0 && RealmUI.OpeningSlot<0);
		RealmInput(EKeys::LeftMouseButton,Find(A::Position,2,true));
		Release(Field::Project(FBattlefront::Boulder(-1)));
		ensureAlways(B.Units[I].At()==Initial && RealmUI.OpeningSlot<0);
		RealmInput(EKeys::LeftMouseButton,Find(A::Position,2,true));
		Release(Field::Project({560,0}));
		ensureAlways(B.Units[I].At().Equals({560,0},.01) && Order.Active() && Order.Source==2);
		break;
	}
	case 11: Select(2); break;
	case 13:
		Capture(TEXT("OpeningDraft.png"));
		Start();
		ensureAlways(M.Phase==ERoundStage::Fight && RealmUI.OpeningSlot<0 && Order.Active());
		RealmInput(EKeys::RightMouseButton,Find(A::FirstTarget,0));
		ensureAlways(Order.Active() && Order.Target==B.Units.Last().Slot);
		for (int I=0;I<300 && Order.Active() && M.Phase==ERoundStage::Fight;++I) M.Tick(.05f);
		break;
	case 14:
		ensureAlways(Order.Result==FOpeningOrder::EResult::Hit && Order.HomeClashCity==1 && Order.Damage>0);
		Capture(TEXT("OpeningImpact.png"));
		break;
	case 17:
		M.Tick(61);
		ensureAlways(M.Phase==ERoundStage::Report && M.Defense.Won && Order.HomeClashCity==1);
		UE_LOG(LogTemp,Display,TEXT("OPENING-UI scale %.3f: clicked, replaced, cancelled, moved, confirmed, struck %d groups for %d, home city %d, survivors %d/%d"),
			Scale,Order.Hits,Order.Damage,Order.HomeClashCity,M.Defense.Survivors(true),M.Defense.Sent());
		break;
	case 20: FPlatformMisc::RequestExit(false); break;
	}
}

#endif
