#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "EW/Frontier/EWFrontierBoard.h"

using namespace EW::Frontier;

namespace
{
FRealm ReclaimWorld()
{
	TArray<FCity> Towns;
	Towns.SetNum(3);
	Towns[0].At={0,0};
	Towns[1].At={-8200,1000};
	Towns[2].At={8300,800};
	const TArray<FSite> Camps={{{4000,0},0,0},{{1200,900},0,0},{{6300,600},0,0},{{6000,2000},0,0}};
	FRealm W(Towns,Camps,ERealmStart::NewGame,311);
	W.Liberate(1);
	W.Works[1].Garrison={};
	W.Round=7;
	W.Started=true;
	W.Defense.Gate=1;
	return W;
}

bool LoseAtNight(FRealm& W)
{
	W.EndDay();
	W.Tick(3);
	if (!W.ConfirmDeployment()) return false;
	W.Tick(61);
	return W.Defense.CityLost && W.Phase==ERoundStage::Report;
}

void ResumeAfterLoss(FRealm& W)
{
	W.NextWave();
	W.Tick(2);
}

bool StartReclaim(FRealm& W)
{
	W.Leaders[0].At=W.Cities[1].At;
	const FRealmPair Pair{FRealmObject::Actor(0),FRealmObject::Town(1)};
	if (W.Interact(Pair,ERealmIntent::Siege)!=ERealmEffect::Moving) return false;
	W.Tick(3);
	return W.DayBattle && W.ConfirmDeployment();
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWReclaimLossTest,"EntireWorld.Map.FrontierReclaimLoss",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWReclaimLossTest::RunTest(const FString& Parameters)
{
	auto W=ReclaimWorld();
	auto& Town=W.Works[1];
	Town.Residents=120;
	const int Built=Town.Built;
	if (!TestTrue(TEXT("Unattended town is taken"),LoseAtNight(W))) return false;
	TestTrue(TEXT("Only one invader plus five residents at existing tier"),!W.Cities[1].Friendly &&
		W.Ending==ERealmEnding::None && W.Defense.Conscripted==5 && Town.Residents==115 && W.Guard(1)==6 &&
		Town.Garrison[0].Fits(1,2) && Town.Built==Built && !W.MaxOrder(1));
	W.Tick(1);
	ResumeAfterLoss(W);
	TestTrue(TEXT("The fallen town musters next, once"),W.Round==8 && W.RaidCity==1 && W.RaidCount()==4 &&
		W.Guard(1)==6 && Town.Residents==115 && W.Cities[W.Defense.Gate].Friendly);
	const auto Forecast=W.PreviewInvasion();
	TestTrue(TEXT("Forecast uses former city's real specialty"),Forecast.Units.Last().Stats.Skill==ECitySkill::Moonfall &&
		Forecast.Units.Last().Initial==4 && Forecast.Units.Last().EnemyFamily==1);
	for (int I=0;I<4;++I) { W.EndDay(); W.Tick(1); }
	TestTrue(TEXT("Actual departure reduces those same ranks"),W.Round==12 && W.Column.Count==4 && W.Column.City==1 && W.Guard(1)==2);

	auto Thin=ReclaimWorld();
	Thin.Works[1].Residents=100;
	if (!TestTrue(TEXT("A town at its civilian floor can fall"),LoseAtNight(Thin))) return false;
	TestTrue(TEXT("No citizens below the floor"),Thin.Guard(1)==1 && !Thin.Defense.Conscripted && Thin.Works[1].Residents==100);
	ResumeAfterLoss(Thin);
	TestTrue(TEXT("Lone sentry leaves dispatch to another city"),Thin.RaidCity==2 && Thin.RaidCount()==4);
	auto Building=ReclaimWorld();
	Building.Works[1].Residents=105;
	Building.Works[1].Crew.People=4;
	Building.Cities[1].Population=3;
	Building.Cities[1].School=2;
	if (!TestTrue(TEXT("Occupation leaves construction crews alone"),LoseAtNight(Building))) return false;
	TestTrue(TEXT("The single available resident and the occupier use the town's current school"),
		Building.Works[1].Residents==104 && Building.Works[1].Crew.People==4 && Building.Defense.Conscripted==1 &&
		Building.Works[1].Garrison[0]==Building.NativeStack(1,3,2));
	auto Full=ReclaimWorld();
	for (int I=0;I<FRealmArmy::Size;++I) Full.Works[1].Garrison.Put(I,{0,1,1});
	TestTrue(TEXT("No replacement or press gang in a full foreign garrison"),LoseAtNight(Full) &&
		Full.Guard(1)==8 && !Full.Defense.Conscripted && Full.Works[1].Residents==120 && Full.Works[1].Garrison[7].City==0);
	auto Last=ReclaimWorld();
	Last.Cities[0].Friendly=false;
	TestTrue(TEXT("Last city still ends the game without raising troops"),LoseAtNight(Last) &&
		Last.Ending==ERealmEnding::Defeat && !Last.Guard(1) && !Last.Defense.Conscripted);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWReclaimReturnTest,"EntireWorld.Map.FrontierReclaimReturn",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWReclaimReturnTest::RunTest(const FString& Parameters)
{
	auto W=ReclaimWorld();
	if (!TestTrue(TEXT("Defeat"),LoseAtNight(W))) return false;
	ResumeAfterLoss(W);
	auto& Army=W.Leaders[0].Army;
	Army.Put(0,{0,3,12});
	Army.Put(1,{1,1,2});
	Army.Put(7,{1,2,1});
	const auto Preview=W.SiegePlan(0,1);
	TestTrue(TEXT("Count escorts across ranks, not slots, without touching the city"),
		Preview.Defenders.Total()==3 && Preview.StoodDown.Total()==3 && Preview.CanSave==5 &&
		W.Guard(1)==6 && W.SiegePlan(0,1).StoodDown.Total()==3 && W.SiegePlan(1,1).Defenders.Total()==6);
	auto Late=W;
	const auto Delayed=W.SiegePlan(0,1,true);
	TestTrue(TEXT("Dispatch forecast keeps original army intact"),Delayed.Defenders.Total()==1 &&
		Delayed.StoodDown.Total()==1 && !W.Column.Count && W.Guard(1)==6);
	for (int I=0;I<4;++I) { Late.EndDay(); Late.Tick(1); }
	if (!TestTrue(TEXT("Actual siege enters battle"),StartReclaim(W))) return false;
	TestTrue(TEXT("Those who stand down never enter combat"),W.Engagement().Battle.EnemyTotal==3 &&
		W.Engagement().Survivors(false)==3 && W.Engagement().Sent()==15 && W.Guard(1)==6);
	W.Tick(61);
	const auto& L=W.Engagement();
	TestTrue(TEXT("Victory restores existing people only"),W.Cities[1].Friendly && L.Won && !L.Joined && !L.Stationed &&
		L.Battle.EnemyLosses==3 && W.Guard(1)==3 && W.Works[1].Garrison[0].Fits(1,2) &&
		W.Works[1].Residents==115 && Army.Total()==L.Survivors(true) && W.HeroCount==2);
	const auto* Draft=W.Witness(ERealmWitness::Draft,1);
	const auto* Returned=W.Witness(ERealmWitness::Rescue,1);
	TestTrue(TEXT("Loss and homecoming leave separate dated entries"),
		W.Witness(ERealmWitness::Loss,1) && Draft && Draft->Count==5 &&
		W.Witness(ERealmWitness::Return,1) && Returned && Returned->Count==3 && Returned->Day>Draft->Day);
	W.ResumeDayBattle(); W.Tick(2);
	for (int I=0;I<4;++I) { W.EndDay(); W.Tick(1); }
	TestTrue(TEXT("Preempted dispatch cannot take saved soldiers"),W.Round==12 && !W.Column.Count && W.Guard(1)==3);
	if (!TestTrue(TEXT("Marching troops can no longer stand down"),Late.SiegePlan(0,1).StoodDown.Total()==1 && StartReclaim(Late))) return false;
	Late.Tick(61);
	TestTrue(TEXT("Occupation falls but the departed force remains hostile"),Late.Engagement().Won && Late.Guard(1)==1 &&
		Late.Column.Count==4 && Late.PreviewInvasion().Units.Last().EnemyFamily==1 &&
		Late.Guard(1)+Late.Column.Count+Late.Engagement().Battle.EnemyLosses==6);

	// Hero rescue must use the original school, including when the slot
	// still holds surviving soldiers and the town has a different academy.
	auto Relief=ReclaimWorld();
	if (!TestTrue(TEXT("A return march for Rakan"),LoseAtNight(Relief))) return false;
	ResumeAfterLoss(Relief);
	auto& Medic=Relief.Leaders[0];
	Medic.Id=EHeroId::Rakan;
	Medic.Army.Put(4,{1,3,4,ECompany::Regular,2});
	const auto Original=Medic.Army[4];
	if (!TestTrue(TEXT("Rakan enters with four veterans"),StartReclaim(Relief))) return false;
	auto& Field=Relief.DayBattle->Battle;
	Field.Units.RemoveAll([](const auto& U){ return !U.Friendly(); });
	Field.Units[0].HP-=Field.Units[0].Stats.Health;
	Field.AlliedLosses=1;
	Relief.Tick(1);
	TestTrue(TEXT("The hero restores one casualty to the surviving lineage"),
		Relief.DayBattle->Won && Relief.DayBattle->Recovered==1 && Medic.Army[4]==Original && Relief.Guard(1)==4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWReclaimRiskTest,"EntireWorld.Map.FrontierReclaimRisk",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWReclaimRiskTest::RunTest(const FString& Parameters)
{
	auto W=ReclaimWorld();
	auto& Guard=W.Works[1].Garrison;
	Guard.Put(0,{0,1,1});
	Guard.Put(1,{1,1,4});
	Guard.Put(4,{1,2,3});
	Guard.Put(7,{1,2,3,ECompany::Ranger});
	if (!TestTrue(TEXT("The reserve stays behind"),LoseAtNight(W))) return false;
	ResumeAfterLoss(W);
	auto& Army=W.Leaders[0].Army;
	Army.Put(0,{1,1,1,ECompany::Ranger});
	TestTrue(TEXT("Mercenaries cannot call the home guard"),!W.SiegePlan(0,1).StoodDown.Total());
	Army.Put(1,{1,1,10});
	const auto P=W.SiegePlan(0,1);
	TestTrue(TEXT("Regulars help senior locals first up to six"),P.StoodDown.Total()==6 && P.StoodDown[4].Count==3 &&
		P.StoodDown[1].Count==3 && P.Defenders[0]==Guard[0] && P.Defenders[7]==Guard[7] && P.Defenders[1].Count==1);
	auto First=W;
	First.Works[1].EverHeld=false;
	TestTrue(TEXT("First conquest and unknown heroes get no exemption"),!First.SiegePlan(0,1).StoodDown.Total() &&
		!W.SiegePlan(-1,1).StoodDown.Total() && !W.SiegePlan(0,0).StoodDown.Total());
	auto Defeat=W;
	Defeat.Leaders[0].Army={};
	Defeat.Leaders[0].Army.Put(7,{1,1,1});
	if (!TestTrue(TEXT("A weak attack is possible"),StartReclaim(Defeat))) return false;
	Defeat.Tick(61);
	TestTrue(TEXT("Failure gives nobody away"),!Defeat.Engagement().Won && !Defeat.Cities[1].Friendly &&
		Defeat.Guard(1)+Defeat.Engagement().Battle.EnemyLosses==11 && !Defeat.Leaders[0].Total());
	if (!TestTrue(TEXT("Withdraw before contact"),StartReclaim(W) && W.Retreat())) return false;
	W.Tick(3);
	TestTrue(TEXT("Withdrawal restores the exact mixed reserve"),W.Engagement().Retreated && !W.Cities[1].Friendly &&
		W.Guard(1)+W.Engagement().Battle.EnemyLosses==11 && Guard[4]==P.StoodDown[4] && Guard[7].Company==ECompany::Ranger);
	TestTrue(TEXT("No return recorded for a failed or abandoned siege"),
		!Defeat.Witness(ERealmWitness::Rescue) && !W.Witness(ERealmWitness::Rescue) &&
		!Defeat.Witness(ERealmWitness::Return) && !W.Witness(ERealmWitness::Return));
	W.ResumeDayBattle(); W.Tick(3);
	TestTrue(TEXT("Repeated preview creates no soldiers"),W.SiegePlan(0,1).StoodDown.Total()<=6 && W.Guard(1)<=11);

	auto Orders=ReclaimWorld();
	auto& Keep=Orders.Works[1];
	Keep.Residents=100;
	Keep.Garrison.Put(0,{0,1,1});
	Keep.Garrison.Put(3,{1,3,2,ECompany::Regular,2});
	Keep.Garrison.Put(7,{1,2,2});
	if (!TestTrue(TEXT("Mixed guard is occupied"),LoseAtNight(Orders))) return false;
	ResumeAfterLoss(Orders);
	auto& Leader=Orders.Leaders[0];
	Leader.At=Orders.Cities[1].At;
	Leader.Army.Put(0,{0,2,10});
	Leader.Army.Put(5,{1,2,2});
	if (!TestTrue(TEXT("Return to the mixed guard"),Orders.Interact({FRealmObject::Actor(0),FRealmObject::Town(1)},
		ERealmIntent::Siege)==ERealmEffect::Moving)) return false;
	Orders.Tick(3);
	if (!TestTrue(TEXT("The highest tier stands down and targeting uses the two remaining slots"),
		Orders.DayBattle && Orders.DayBattle->StoodDown[3].School==2 && Orders.DayBattle->StoodDown[3].Count==2 &&
		Orders.DayBattle->Battle.UnitAtSlot(false,3)==INDEX_NONE && !Orders.OrderOpening(5,3) &&
		Orders.OrderOpening(5,7) && Orders.PlaceUnit(5,{600,80}) && Orders.ConfirmDeployment())) return false;
	Orders.Tick(61);
	const auto& Order=Orders.DayBattle->Battle.OpeningOrder();
	TestTrue(TEXT("A real first strike reaches the selected hometown opponent while the saved school survives"),
		Orders.DayBattle->Won && Order.HomeClashCity==1 && Order.Target==7 && Order.Damage>0 &&
		Keep.Garrison[3]==Orders.DayBattle->StoodDown[3] && Keep.Garrison.Total()==2);
	const auto* Clash=Orders.Witness(ERealmWitness::Clash,1);
	TestTrue(TEXT("Aiming, hometown strike and standing down are distinct events"),
		Clash && Clash->Count==Order.Damage && !Orders.Witness(ERealmWitness::Clash,0) &&
		Orders.Witness(ERealmWitness::Rescue,1) && !Orders.Witness(ERealmWitness::Draft));
	return true;
}
#endif
