#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "Engine/GameInstance.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "EW/Frontier/EWFrontierBoard.h"
#include "EW/Run/EWRunStateSubsystem.h"
#include "EWFrontier.hpp"

using namespace EW::Frontier;

namespace
{
// A reproducible route for the generated campaign. The driver knows the three
// destinations but never edits the map, rosters, funds, hero or clock.
struct FCampaignRoute
{
	using A=ERealmIntent;
	using E=ERealmEffect;
	using O=FRealmObject;
	FRealm& M;
	const O Hero=O::Actor(0), Home=O::Town(0);
	int Battles=0;
	int Acquired=0, Without=INDEX_NONE, WithoutSkill=INDEX_NONE;
	// Two controls before charging begins. Preserve commander, position and weapon cadence.
	int Replay(bool LeaveTroops) const
	{
		auto Copy=M;
		auto& B=Copy.Defense.Battle;
		if (LeaveTroops)
		{
			for (auto& U:B.Units)
				if (U.Friendly() && U.Origin>0) U.Stats.Skill=ECitySkill::None;
		}
		else B.Units.RemoveAll([](const auto& U){return U.Friendly() && U.Origin>0;});
		if (!Copy.ConfirmDeployment()) return INDEX_NONE;
		Copy.Tick(2.55f);
		Copy.Interact({Hero,O::Front()},A::Invoke);
		Copy.Tick(60);
		return Copy.Defense.Won ? Copy.Defense.Survivors(true) : 0;
	}
	bool Fight()
	{
		M.Tick(3);
		if (M.FinalWave && !M.DayBattle)
		{
			for (const auto& U:M.Defense.Battle.Units) if (U.Friendly() && U.Origin>0) Acquired+=U.Count();
			Without=Replay(false);
			WithoutSkill=Replay(true);
		}
		if (!M.ConfirmDeployment()) return false;
		++Battles;
		M.Tick(2.55f);
		M.Interact({Hero,O::Front()},A::Invoke);
		M.Tick(60); M.Tick(1);
		if (M.Phase!=ERoundStage::Report || !M.Engagement().Won) return false;
		if (M.Ending!=ERealmEnding::None) return M.Ending==ERealmEnding::Victory;
		if (M.DayBattle) M.ResumeDayBattle();
		else M.NextWave();
		M.Tick(3);
		return M.Phase==ERoundStage::Manage;
	}
	bool Rest()
	{
		if (!M.CanEndTurn() || M.Round>35 || M.Ending!=ERealmEnding::None) return false;
		const bool Battle=M.WaveTonight();
		const int Day=M.Round;
		M.EndDay();
		if (Battle) return Fight();
		M.Tick(1);
		return M.Round==Day+1;
	}
	bool Visit(int City)
	{
		if (M.Interact({Hero,O::Town(City)},A::Command)==E::None) return false;
		M.Tick(4);
		return M.Visitor(City,0)==0;
	}
	bool Conquer(int City)
	{
		const auto At=M.Cities[City].At;
		for (int Attempt=0;Attempt<10;++Attempt)
		{
			if (M.Territory.Known(At))
			{
				const FRealmPair Target{Hero,O::Town(City)};
				if (M.Interact(Target,A::Command)!=E::AssaultPreview) return false;
				M.Interact(Target,A::Siege);
			}
			else M.Interact({Hero,O::Field(At)},A::Command);
			M.Tick(4);
			if (M.Transition.Active() || M.Phase==ERoundStage::Draft) return Fight() && M.Cities[City].Friendly;
			if (!Rest()) return false;
		}
		return false;
	}
	bool Enlist(int City,int Count,int Slot,ECompany Kind=ECompany::Regular)
	{
		if (!M.Recruit(City,Count,INDEX_NONE,Kind)) return false;
		const auto Pair=FRealmPair{O::Town(City),Hero};
		return M.Interact(Pair,A::MoveStack,Count,M.Works[City].FlashSlot,Slot)==E::Done;
	}
	bool Expedition()
	{
		const int Camp=M.Sites.IndexOfByPredicate([](const auto& S){return S.Camp() && S.Guards==6;});
		if (Camp<0 || !Visit(0) || M.Interact({Home,Hero},A::MoveStack,23,0,0)!=E::Done) return false;
		const FRealmPair Site{Hero,O::Site(Camp)};
		if (M.Interact(Site,A::Command)!=E::Moving) return false;
		M.Tick(4);
		if (M.Interact(Site,A::Engage)!=E::Done || !Fight() || !Visit(0)) return false;
		if (M.Interact({Hero,Home},A::MoveStack,M.Leaders[0].Total(),0,0)!=E::Done) return false;
		for (int Node=1;Node<=4;++Node) if (!M.Construct(0,Node,0)) return false;
		if (!Rest() || M.Cities[0].Population!=3) return false;
		const auto Company=M.Sites[Camp].Company;
		if (!Enlist(0,3,1,Company)) return false;
		// Prepare the first defense without buying extra time or increasing the cap.
		while (M.Round<7) if (!Rest()) return false;
		if (!Enlist(0,12,0) || !Rest()) return false;
		while (M.Round<11) if (!Rest()) return false;
		const int Add=FMath::Min(7,M.Leaders[0].Capacity()-M.Leaders[0].Total());
		return Enlist(0,Add,0) && M.Leaders[0].Army[1].Company==Company;
	}
	bool Finish(int First,bool Divide)
	{
		if (Divide)
		{
			// Same army, two formations. All troop changes go through the normal split action.
			for (int Slot:{3,4})
				if (M.Interact({Hero,Hero},A::MoveStack,6,0,Slot)!=E::Done) return false;
		}
		if (!Conquer(First) || !Visit(First) || !M.Learn(First,0)) return false;
		const int Space=M.Leaders[0].Capacity()-M.Leaders[0].Total();
		const int Count=FMath::Min(Space,M.MaxOrder(First));
		if (Count>0 && !Enlist(First,Count,2)) return false;
		if (!Conquer(3-First)) return false;
		while (M.Ending==ERealmEnding::None) if (!Rest()) return false;
		return M.Ending==ERealmEnding::Victory && M.Owned()==3 && M.FinalWave;
	}
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmCampaignTest,"EntireWorld.Map.FrontierCampaign",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmCampaignTest::RunTest(const FString& Parameters)
{
	auto* Level=UWorld::FindWorldInPackage(LoadPackage(nullptr,TEXT("/Game/Levels/Frontier"),LOAD_None));
	if (!TestNotNull(TEXT("Campaign world"),Level)) return false;
	AEWFrontierBoard* Board=nullptr;
	for (auto Actor:Level->PersistentLevel->Actors)
		if (auto* Found=Cast<AEWFrontierBoard>(Actor)) Board=Found;
	if (!TestNotNull(TEXT("Campaign board"),Board)) return false;
	auto* Run=NewObject<UEWRunStateSubsystem>(NewObject<UGameInstance>());
	FSession Session;
	if (!Session.Start(Run,Board->Places,Board->Sites,310,{},ERules::Legions,ELevelSource::Generated)) return false;
	int ChangedBattle=0, ChangedLosses=0;
	for (int Seed:{310,0,1948,9})
	{
		if (!Session.Restart(Seed)) return false;
		FRealm World(Session.View().Towns(),Session.View().Camps(),ERealmStart::NewGame,Seed);
		FCampaignRoute Route{World};
		const bool Opening=Route.Expedition();
		if (!TestTrue(*FString::Printf(TEXT("Seed %d camp contract and first defense"),Seed),Opening)) continue;
		const auto* Camp=World.Sites.FindByPredicate([](const auto& S){return S.Camp() && S.Taken;});
		// The four branches start from the same day, camp, roster and gold.
		for (int First:{1,2})
			for (bool Divide:{false,true})
			{
				auto Branch=World;
				FCampaignRoute Plan{Branch};
				const bool Won=Plan.Finish(First,Divide);
				UE_LOG(LogTemp,Display,TEXT("Realm campaign seed %d camp %s first %d split %d day %d battles %d gold %d troops %d cities %d victory %d"),
					Seed,Camp ? *Camp->Name : TEXT("-"),First,Divide,Branch.Round,Route.Battles+Plan.Battles,Branch.Wealth,
					Branch.Leaders[0].Total(),Branch.Owned(),Won);
				UE_LOG(LogTemp,Display,TEXT("Realm comparison seed %d first %d split %d acquired %d survivors %d without %d plain %d"),
					Seed,First,Divide,Plan.Acquired,Branch.Defense.Survivors(true),Plan.Without,Plan.WithoutSkill);
				if (Won) TestTrue(TEXT("Both controls reached the final encounter with captured troops available"),
					Plan.Acquired>0 && Plan.Without>=0 && Plan.WithoutSkill>=0);
				if (Won && Plan.Without==0) ++ChangedBattle;
				if (Won && Plan.WithoutSkill<Branch.Defense.Survivors(true)) ++ChangedLosses;
				if (First==1 && !Divide)
					TestTrue(*FString::Printf(TEXT("Seed %d moon first with a deep line"),Seed),Won);
				if (First==2 && Divide)
					TestTrue(*FString::Printf(TEXT("Seed %d mountain first with divided rows"),Seed),Won);
				TestTrue(TEXT("All plans obey command and victory conditions"),Branch.Leaders[0].Total()<=Branch.Leaders[0].Capacity() &&
					(!Won || (Branch.Owned()==3 && Branch.FinalWave)));
			}
	}
	TestTrue(TEXT("At least one final defense turns on the captured troops"),ChangedBattle>0);
	TestTrue(TEXT("Their special attacks also save lives with equal headcounts"),ChangedLosses>0);
	return true;
}
#endif
