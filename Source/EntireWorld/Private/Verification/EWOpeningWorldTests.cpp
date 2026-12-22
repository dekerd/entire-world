#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "Engine/GameInstance.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "EW/Frontier/EWFrontierBoard.h"
#include "EW/Run/EWRunStateSubsystem.h"
#include "EWFrontier.hpp"

using namespace EW::Frontier;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWOpeningWorldTest,"EntireWorld.Map.FrontierOpeningWorld",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWOpeningWorldTest::RunTest(const FString& Parameters)
{
	auto* World=UWorld::FindWorldInPackage(LoadPackage(nullptr,TEXT("/Game/Levels/Frontier"),LOAD_None));
	if (!TestNotNull(TEXT("Frontier map"),World)) return false;
	AEWFrontierBoard* Board=nullptr;
	for (auto Actor:World->PersistentLevel->Actors)
		if (auto* Found=Cast<AEWFrontierBoard>(Actor)) Board=Found;
	if (!TestNotNull(TEXT("Frontier board"),Board)) return false;
	auto* Run=NewObject<UEWRunStateSubsystem>(NewObject<UGameInstance>());
	FSession Session;
	if (!TestTrue(TEXT("Generate a full map"),Session.Start(Run,Board->Places,Board->Sites,310,{},ERules::Legions,ELevelSource::Generated))) return false;
	FRealm M(Session.View().Towns(),Session.View().Camps(),ERealmStart::NewGame,310);
	const int Capacity=UE_ARRAY_COUNT(M.Defense.Battle.Fallen);
	const bool Expanded=Capacity>FCity::Families;
	if (!TestTrue(TEXT("The generated map fills the world slots"),Expanded ? M.Cities.Num()==Capacity : M.Cities.Num()>=3)) return false;
	// Pick an outer town whose identity differs from its map position. On the
	// original three-town campaign this is the familiar Moonwell control.
	int Town=1;
	if (Expanded)
	{
		for (int I=M.Cities.Num()-1;I>=FCity::Families;--I)
			if (M.Cities[I].Family!=I && M.Cities[I].RealmProfile(2).Range>150)
			{
				Town=I;
				break;
			}
		if (!TestTrue(TEXT("A shuffled ranged lineage outside the original cities"),
			Town>=FCity::Families && M.Cities[Town].Family!=Town)) return false;
	}
	// Leave a gap on both sides of a siege. The city's own volunteers can fight
	// a garrison from home, independent of the visible enemy rank or its family.
	auto& H=M.Leaders[0];
	H.At=M.Approach(Town,H.At);
	H.Army.Put(5,M.NativeStack(Town,2,5));
	M.Works[Town].Garrison={};
	M.Works[Town].Garrison.Put(1,M.NativeStack(Town,2,2));
	M.Works[Town].Garrison.Put(6,M.NativeStack(Town,2,3));
	M.RevealField();
	using O=FRealmObject;
	M.Interact({O::Actor(0),O::Town(Town)},ERealmIntent::Siege);
	M.Tick(3);
	if (!TestTrue(TEXT("Deploy the remote siege"),M.DayBattle && M.Phase==ERoundStage::Draft)) return false;
	const auto& B=M.Engagement().Battle;
	auto Automatic=M;
	auto HasClash=[Town](const FRealm& World){return World.Witness(ERealmWitness::Clash,Town);};
	if (!TestTrue(TEXT("Unmarked control with the same troops"),
		Automatic.PlaceUnit(5,{600,80}) && Automatic.ConfirmDeployment())) return false;
	Automatic.Tick(61);
	const int Notes=Automatic.Memories.Num();
	if (!TestTrue(TEXT("A real unmarked battle has no hometown witness"),
		!HasClash(Automatic) && Automatic.OpenReview() && Automatic.Review.Select(5,6) &&
		Automatic.Review.Play())) return false;
	Automatic.Tick(61);
	TestTrue(TEXT("A direct hometown hit in the trial cannot add a witness to the actual expedition"),
		Automatic.Review.Current()->Battle.OpeningOrder().HomeClashCity==Town &&
		!HasClash(Automatic) && Automatic.Memories.Num()==Notes);
	Automatic.Review.Close();
	if (!TestTrue(TEXT("Order addresses two actual slots, not rank or family"),B.SlotOrigin[5]==Town &&
		B.UnitAtSlot(false,6)>=0 && B.Units[B.UnitAtSlot(false,6)].EnemyFamily==Town &&
		!M.OrderOpening(5,2) && M.OrderOpening(5,6) && M.PlaceUnit(5,{600,80}) && M.ConfirmDeployment())) return false;
	M.Tick(61);
	const auto& Order=B.OpeningOrder();
	TestTrue(TEXT("A direct hometown hit survives field compaction and settlement"),M.Phase==ERoundStage::Report &&
		Order.Result==FOpeningOrder::EResult::Hit && Order.HomeClashCity==Town && Order.Damage>0 &&
		B.Fallen[Town]==B.AlliedLosses && M.Engagement().Survivors(true)+B.AlliedLosses==5);
	UE_LOG(LogTemp,Display,TEXT("OPENING-WORLD cities=%d origin=%d family=%d source=%d target=%d hometown=%d damage=%d"),
		M.Cities.Num(),Town,M.Cities[Town].Family,Order.Source,Order.Target,Order.HomeClashCity,Order.Damage);
	const int Gold=M.Wealth,Guard=M.Guard(Town),Total=M.Leaders[0].Total();
	const int Entries=M.Memories.Num();
	if (!TestTrue(TEXT("Only a real, direct hit records the damage as a first meeting"),
		HasClash(M) && HasClash(M)->Count==Order.Damage && HasClash(M)->Day==M.Round)) return false;
	if (!TestTrue(TEXT("Review can retarget around a gap in a distant city's garrison"),
		M.OpenReview() && !M.Review.Select(5,2) && M.Review.Select(5,1) && M.Review.Play())) return false;
	M.Tick(61);
	const auto& Trial=M.Review.Current()->Battle;
	TestTrue(TEXT("Original hometown evidence and city stocks survive a new first target"),
		Trial.Stage==ERoundStage::Report && Trial.OpeningOrder().Target==1 && Order.Target==6 &&
		Order.HomeClashCity==Town && M.Wealth==Gold && M.Guard(Town)==Guard && M.Leaders[0].Total()==Total &&
		HasClash(M) && HasClash(M)->Count==Order.Damage && M.Memories.Num()==Entries);
	M.Review.Close();
	return true;
}

#endif
