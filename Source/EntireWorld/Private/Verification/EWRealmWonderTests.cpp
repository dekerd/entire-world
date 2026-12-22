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
struct FWonderVisit
{
	using A=ERealmIntent;
	using O=FRealmObject;
	FRealm& W;
	int Site;
	FRealmPair Pair() const { return {O::Actor(0),O::Site(Site)}; }
	bool Input(A Action,int Value=0) { return W.Interact(Pair(),Action,Value)==ERealmEffect::Done; }
	bool Arrive(bool Equipped=true)
	{
		auto& H=W.Leaders[0];
		const auto P=W.Sites[Site].At;
		H.At=P;
		H.Army={};
		W.Territory.Reveal(P,800);
		if (Equipped)
		{
			H.Level=8;
			H.Army.Put(0,{0,5,10});
			H.Army.Put(1,{1,5,10});
			H.Army.Put(2,{2,5,10});
		}
		if (W.Interact(Pair(),A::Command)!=ERealmEffect::Moving) return false;
		W.Tick(1);
		return W.EncounterSite==Site && W.EncounterHero==0;
	}
	bool Face(bool Ascend=false)
	{
		if (!Input(Ascend ? A::Ascend : A::Engage)) return false;
		W.Tick(3);
		return W.Phase==ERoundStage::Draft && W.DayBattle && W.DayBattle->Site==Site &&
			W.Engagement().Battle.EnemyTotal==W.Sites[Site].Guards;
	}
	bool Fight()
	{
		if (!W.ConfirmDeployment()) return false;
		W.Tick(2.55f);
		W.Interact({O::Actor(0),O::Front()},A::Invoke);
		W.Tick(60); W.Tick(1);
		return W.Phase==ERoundStage::Report;
	}
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmWondersTest,"EntireWorld.Map.FrontierWonders",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmWondersTest::RunTest(const FString& Parameters)
{
	using K=EWonder;
	using A=ERealmIntent;
	auto* Level=UWorld::FindWorldInPackage(LoadPackage(nullptr,TEXT("/Game/Levels/Frontier"),LOAD_None));
	if (!Level) return false;
	AEWFrontierBoard* Board=nullptr;
	for (auto Actor:Level->PersistentLevel->Actors)
		if (auto* Found=Cast<AEWFrontierBoard>(Actor)) Board=Found;
	if (!TestNotNull(TEXT("Use the real frontier"),Board)) return false;
	auto* Run=NewObject<UEWRunStateSubsystem>(NewObject<UGameInstance>());
	FSession Session;
	if (!Session.Start(Run,Board->Places,Board->Sites,310,{},ERules::Legions,ELevelSource::Generated)) return false;
	TSet<int> Starts;
	for (int Seed:{310,11,1948,9,0,MAX_int32,MIN_int32})
	{
		if (!Session.Restart(Seed)) return false;
		FRealm W(Session.View().Towns(),Session.View().Camps(),ERealmStart::NewGame,Seed);
		auto Find=[&](K Kind,int Stone=0)
		{
			return W.Sites.IndexOfByPredicate([&](const auto& S){return S.Wonder==Kind && S.Stone==Stone;});
		};
		const int Gate=Find(K::Gate),Ark=Find(K::Ark),Hart=Find(K::Hart),Nest=Find(K::Nest),Crown=Find(K::Crown);
		int Landmarks=0;
		for (int I=0;I<W.Sites.Num();++I)
		{
			const auto& S=W.Sites[I];
			if (!S.ExpeditionSite()) continue;
			++Landmarks;
			if (!TestTrue(TEXT("Dry entrance and no blocked click"),W.Terrain.Dry(S.At,200) && W.Terrain.Passable(S.At))) return false;
			for (int J=0;J<W.Sites.Num();++J)
			{
				if (I==J) continue;
				const auto& Other=W.Sites[J];
				if (!TestTrue(*FString::Printf(TEXT("Room between %s and %s on seed %d"),*S.Name,*Other.Name,Seed),
					FRealmGlobe::Distance(S.At,Other.At)>=1000. &&
					((Other.Discovery!=EDiscovery::Ferry && Other.Wonder!=K::Ark) ||
					FRealmGlobe::Distance(S.At,Other.Landing)>=1000.))) return false;
			}
			if (S.Wonder!=K::Hart)
				TestTrue(TEXT("Accessible from its own province"),
					W.Provinces.RegionOf(W.EstateRegion(S.At))==W.WonderInfo(S.Wonder).Province);
		}
		if (!TestTrue(TEXT("One wonder per base province and two star stones"),
			Landmarks==int(K::None)+2 && Gate>=0 && Ark>=0 && Hart>=0 && Nest>=0 && Crown>=0 &&
			Find(K::Observatory)>=0 && Find(K::Observatory,1)>=0 && Find(K::Observatory,2)>=0)) return false;
		const auto Pool=W.Sites[Hart].At;
		const auto Spawn=W.Leaders[0].At;
		for (int I:{Hart,Nest,Gate,Ark,Crown})
		{
			const auto Entry=W.ExplorePoint(I,Spawn);
			const auto Travel=W.Terrain.Trace(Spawn,Entry);
			if (!TestTrue(*FString::Printf(TEXT("Can march to %s from home"),*W.Sites[I].Name),Travel.Reachable)) return false;
			UE_LOG(LogTemp,Display,TEXT("WONDER route seed %d kind %d cost %.2f day %d detour %d"),
				Seed,int(W.Sites[I].Wonder),Travel.Cost()/FCommander::StepDistance,
				FMath::CeilToInt32(Travel.Cost()/W.Leaders[0].Reach()),int(Travel.Detour));
		}
		Starts.Add(FMath::RoundToInt(Pool.X/100.));
		TestTrue(TEXT("A first lead, no free victory"),W.Territory.Known(Pool) && !W.Sites[Hart].Taken && W.Sites[Hart].Guards>0);
		// A living forest approach should always exist near the spring.
		bool Shade=false;
		for (int I=0;I<24;++I)
		{
			const double Angle=I*UE_DOUBLE_PI/12.;
			const auto P=FRealmGlobe::Canonical(Pool+FVector2D(FMath::Cos(Angle),FMath::Sin(Angle))*440.);
			if (W.Terrain.Ground(P)!=ERealmGround::Forest) continue;
			auto Copy=W;
			auto& H=Copy.Leaders[0];
			H.At=P;
			H.Movement=1;
			FWonderVisit Visit{Copy,Hart};
			const int Max=H.MaxMovement();
			TestFalse(TEXT("No remote harvesting"),Visit.Input(A::Choose));
			Copy.Interact(Visit.Pair(),A::Command);
			Copy.Tick(1);
			if (!TestTrue(TEXT("Forest approach gets the antler without a battle"),
				Copy.CanParley(0,Hart) && Visit.Input(A::Choose) && H.MaxMovement()==Max+1 &&
				H.Movement==H.MaxMovement() && !Visit.Input(A::Choose) && !Copy.Available(Hart))) return false;
			Shade=true;
			break;
		}
		TestTrue(*FString::Printf(TEXT("Seed %d forest entrance"),Seed),Shade);
		auto& S=W.Sites[Gate];
		const int Left=S.Ends.X,Right=S.Ends.Y;
		const auto P=W.Cities[Left].At,Q=W.Cities[Right].At;
		const double Closed=W.TravelCost(P,Q);
		const int Count=W.Roads.Num();
		TestFalse(TEXT("The sealed pass is a new link"),W.Roads.ContainsByPredicate([&](const auto& R){return R.Connects(Left,Right);}));
		FWonderVisit Trial{W,Gate};
		if (!TestTrue(TEXT("Win the mountain pass by fighting its mixed garrison"),
			Trial.Arrive() && Trial.Face() && Trial.Fight() && W.Engagement().Won && S.Taken)) return false;
		W.ResumeDayBattle(); W.Tick(3);
		const double Open=W.TravelCost(P,Q);
		const auto& Pass=W.Roads.Last();
		UE_LOG(LogTemp,Display,TEXT("WONDER gate seed %d road %d-%d sealed %.2f open %.2f"),
			Seed,Left,Right,Closed/FCommander::StepDistance,Open/FCommander::StepDistance);
		if (!TestTrue(TEXT("Opening the gate actually saves movement on this map"),
			W.Roads.Num()==Count+1 && Pass.Connects(Left,Right) && Open<Closed &&
			!W.Available(Gate) && !Trial.Input(A::Engage))) return false;
		for (auto At:Pass.Points) if (!W.Terrain.Passable(At)) { AddError(TEXT("Cliff inside the new pass")); return false; }
		if (Seed!=310) continue;
		{
			auto Port=W;
			FWonderVisit Ship{Port,Ark};
			if (!TestTrue(TEXT("An empty party may board the ship"),Ship.Arrive(false) && !Ship.Input(A::Engage))) return false;
			const int Gold=Port.Wealth;
			auto Money=Port;
			FWonderVisit Salvage{Money,Ark};
			TestTrue(TEXT("Retrieve the gold on this bank"),Salvage.Input(A::Choose) &&
				Money.Wealth==Gold+W.WonderInfo(K::Ark).Gold && Money.Leaders[0].At.Equals(Money.Sites[Ark].At,.01));
			Port.Leaders[0].Movement=0;
			const auto Landing=Port.Sites[Ark].Landing;
			TestTrue(TEXT("Sail without the gold and get three movement points"),
				Ship.Input(A::Choose,1) && Port.Wealth==Gold && Port.Leaders[0].At==Landing &&
				Port.Territory.Known(Landing) && Port.Leaders[0].Movement==3 && !Ship.Input(A::Choose) && !Port.Available(Ark));
		}
		for (bool Reverse:{false,true})
		{
			auto Sky=W;
			const int Sight=Sky.Leaders[0].Sight();
			for (int I=0;I<3;++I)
			{
				const int Id=Find(K::Observatory,Reverse ? 2-I : I);
				FWonderVisit Star{Sky,Id};
				if (!TestTrue(TEXT("Either end of the constellation can come first"),
					Star.Arrive(false) && Star.Input(A::Choose) && Sky.LitStars()==I+1 && !Star.Input(A::Choose))) return false;
				TestEqual(TEXT("Only the last light extends sight"),Sky.Leaders[0].Sight(),Sight+(I==2 ? 1050 : 0));
				for (const auto& Site:Sky.Sites)
					if (Site.Wonder==K::Observatory || (I==2 && Site.ExpeditionSite()))
						TestTrue(TEXT("The next destination is visible"),Sky.Territory.Known(Site.At));
			}
		}
		{
			auto Vault=W;
			FWonderVisit Claim{Vault,Crown};
			if (!TestTrue(TEXT("Royal guards turn away a stranger"),Claim.Arrive(false) && !Claim.Input(A::Choose))) return false;
			if (!Claim.Input(A::Withdraw)) return false;
			for (int I=0;I<KeepsPerProvince;++I) Vault.Liberate(Vault.Provinces.Slot(EProvince::Crown,I));
			const auto& H=Vault.Leaders[0];
			const int Spare=H.Capacity()-H.Level;
			if (!TestTrue(TEXT("Unifying the old capital opens the vault peacefully"),
				Claim.Arrive(false) && Claim.Input(A::Choose) && H.Capacity()-H.Level==Spare+4 && !Claim.Input(A::Choose))) return false;
		}
		{
			auto Trail=W;
			FWonderVisit Dragon{Trail,Nest};
			const int Gold=Trail.Wealth;
			if (!TestTrue(TEXT("Enter, withdraw without a loss and choose again"),
				Dragon.Arrive() && Dragon.Input(A::Withdraw) && Trail.Wealth==Gold && Trail.Available(Nest))) return false;
			if (!TestTrue(TEXT("Overcome the outer ring, no gold yet"),
				Dragon.Arrive() && Dragon.Face() && Dragon.Fight() && Trail.Engagement().Won &&
				Trail.Wealth==Gold && !Trail.Sites[Nest].Taken)) return false;
			auto Bank=Trail;
			Bank.ResumeDayBattle(); Bank.Tick(3); Bank.ResumeDayBattle();
			TestTrue(TEXT("Bank once, forfeit the heart"),Bank.Wealth==Gold+W.NestPurse &&
				!Bank.Available(Nest) && !Bank.Leaders[0].Gift(K::Nest));
			const int Survivors=Trail.Leaders[0].Total();
			if (!TestTrue(TEXT("Only the survivors face the second guard"),
				Dragon.Face(true) && Trail.Engagement().Sent()==Survivors && Trail.Sites[Nest].Chamber==2)) return false;
			auto Retreat=Trail;
			if (!TestTrue(TEXT("A retreat in the second chamber loses both purses"),
				Retreat.ConfirmDeployment() && Retreat.Retreat())) return false;
			Retreat.Tick(3.1f); Retreat.Tick(1); Retreat.ResumeDayBattle(); Retreat.Tick(3);
			TestTrue(TEXT("No new attempt before next week"),Retreat.Wealth==Gold && !Retreat.Available(Nest) &&
				!Retreat.Sites[Nest].Taken && Retreat.Sites[Nest].Chamber==1 && Retreat.Sites[Nest].Reopens==8);
			if (!TestTrue(TEXT("A prepared company can actually win the heart"),
				Dragon.Fight() && Trail.Engagement().Won && Trail.Leaders[0].Gift(K::Nest))) return false;
			Trail.ResumeDayBattle(); Trail.Tick(3);
			TestTrue(TEXT("Pay only the deep purse"),Trail.Wealth==Gold+W.WonderInfo(K::Nest).Gold && !Trail.Available(Nest));
			UE_LOG(LogTemp,Display,TEXT("WONDER nest troops %d to %d gold %d"),Survivors,Trail.Leaders[0].Total(),Trail.Wealth-Gold);
		}
	}
	return TestTrue(TEXT("New seeds move the spring"),Starts.Num()>1);
}
#endif
