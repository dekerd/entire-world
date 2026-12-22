#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "EW/Frontier/EWFrontierBoard.h"

using namespace EW::Frontier;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWBattleReviewTest,"EntireWorld.Map.FrontierBattleReview",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWBattleReviewTest::RunTest(const FString& Parameters)
{
	using O=FRealmObject;
	TArray<FCity> Towns;
	Towns.SetNum(3);
	Towns[0].At={0,0}; Towns[1].At={-8200,1000}; Towns[2].At={8300,800};
	const TArray<FSite> Camps={{{4000,0},0,0},{{1200,900},0,0},{{6300,600},0,0},{{6000,2000},0,0}};
	FRealm M(Towns,Camps,ERealmStart::NewGame,310);
	auto& H=M.Leaders[0];
	H.Army.Put(0,{0,1,12});
	H.Army.Put(1,{0,1,11});
	H.At=M.Cities[1].At;
	H.SecondLife=true;
	H.Receive(EHeroGear::EchoBell);
	H.Growth.Spells=1u<<int(EHeroId::Kadir);
	if (!TestTrue(TEXT("Equip a spell that promises money"),H.Wears(EHeroGear::EchoBell) &&
		M.PrepareSpell(0,EHeroId::Kadir))) return false;
	M.RevealField();
	M.Interact({O::Actor(0),O::Town(1)},ERealmIntent::Siege);
	M.Tick(3);
	// A long frame used to simulate beyond the minute while a replay ended earlier.
	auto Stalemate=M;
	for (auto& U:Stalemate.Engagement().Battle.Units)
	{
		U.Stats.Skill=ECitySkill::None;
		U.Cooldown=90;
	}
	if (!TestTrue(TEXT("A stalemate can still be reviewed"),Stalemate.ConfirmDeployment())) return false;
	Stalemate.Tick(65);
	if (!TestTrue(TEXT("Stalemate resolved at the minute boundary"),
		!Stalemate.Engagement().Won && FMath::IsNearlyEqual(Stalemate.Engagement().Battle.FightSeconds,60.f,.002f) &&
		Stalemate.OpenReview() && Stalemate.Review.Play())) return false;
	Stalemate.Tick(61);
	TestTrue(TEXT("The trial and real battle expire on the very same tick"),
		Stalemate.Review.Current()->Battle.Stage==ERoundStage::Report && !Stalemate.Review.Current()->Won &&
		Stalemate.Review.Current()->Battle.FightSeconds==Stalemate.Engagement().Battle.FightSeconds);
	if (!TestTrue(TEXT("Cannot preview outcomes before real settlement"),
		M.DayBattle && !M.CanReview() && M.OrderOpening(0,1) && M.ConfirmDeployment() && !M.CanReview())) return false;
	M.Tick(1.137f);
	TestTrue(TEXT("A recorded power, a rejected repetition"),M.Cast(0) && !M.Cast(0));
	M.Tick(5.19f);
	TestTrue(TEXT("The second page uses the echo"),M.Cast(0,1) && !M.Cast(0) && M.Engagement().PromisedGold==8);
	M.Tick(61);
	if (!TestTrue(TEXT("Read the completed battle with exactly two commands"),
		M.Phase==ERoundStage::Report && M.CanReview() && M.Review.CastCount()==2 && !M.Leaders[0].SecondLife)) return false;
	const auto& L=M.Engagement();
	auto& LiveHero=M.Leaders[0];
	const int Total=LiveHero.Total(),Gold=M.Wealth,Guard=M.Guard(1),Heroes=M.HeroCount,XP=LiveHero.Experience;
	const bool Won=L.Won,Held=M.Cities[1].Friendly;
	const int Dead=L.Battle.AlliedLosses,Joined=L.Joined;
	// Deliberately alter the current hero after the battle. Only the captured loadout matters.
	LiveHero.Growth.Active[int(FHeroCard::Slot(EHeroGear::EchoBell))]=-1;
	LiveHero.Growth.Spells=0;
	if (!TestTrue(TEXT("Open an independent copy of the deployment"),M.OpenReview() && M.Review.Current())) return false;
	TestFalse(TEXT("Real field remains uneditable"),M.PlaceUnit(0,{450,0}) || M.ConfirmDeployment() || M.Cast(0) || M.OrderOpening(0,1));
	M.ResumeDayBattle();
	TestTrue(TEXT("Continuing the campaign is unavailable during review"),!M.Transition.Active() && M.DayBattle.IsSet());
	auto& Trial=*M.Review.Current();
	TestTrue(TEXT("Exact opening order and deploy-time effects"),Trial.Battle.OpeningOrder().Source==0 &&
		Trial.Battle.OpeningOrder().Target==1 && Trial.Battle.Monsters.SecondLife && !Trial.SpellUsed);
	if (!TestTrue(TEXT("Only the copy enters combat"),M.Review.Play() && !M.Review.Play() && !M.OpenReview())) return false;
	M.Tick(.9f);
	TestTrue(TEXT("Nothing fires early"),!Trial.SpellUsed && M.Review.CastsReplayed()==0);
	M.Tick(9.4f);
	M.Tick(61);
	TestTrue(TEXT("A long frame cannot drop commands or reroll a result"),Trial.Battle.Stage==ERoundStage::Report &&
		Trial.Won==Won && Trial.Battle.AlliedLosses==Dead && Trial.Battle.EnemyLosses==L.Battle.EnemyLosses &&
		M.Review.CastsReplayed()==2 && Trial.PromisedGold==8 && M.Wealth==Gold &&
		Trial.Battle.FightSeconds==L.Battle.FightSeconds &&
		Trial.Battle.Units.Num()==L.Battle.Units.Num());
	for (const auto& U:L.Battle.Units)
	{
		const int I=Trial.Battle.UnitAtSlot(U.Friendly(),U.Slot);
		TestTrue(TEXT("Every survivor has the same location, health and cooldown"),I>=0 &&
			U.At()==Trial.Battle.Units[I].At() && U.HP==Trial.Battle.Units[I].HP && U.Cooldown==Trial.Battle.Units[I].Cooldown);
	}
	if (!TestTrue(TEXT("Reopen to change one order"),M.OpenReview())) return false;
	auto& New=M.Review.Current()->Battle;
	TestTrue(TEXT("A different first target on an otherwise identical field"),
		M.Review.Select(0,2) && New.OpeningOrder().Target==2 && L.Battle.OpeningOrder().Target==1);
	M.Review.Play(); M.Tick(2);
	M.Review.Close();
	TestTrue(TEXT("Exit mid-replay without replacing the actual result"),
		M.Phase==ERoundStage::Report && !M.Review.Current() && M.Engagement().Won==Won &&
		M.Engagement().Battle.AlliedLosses==Dead && M.Engagement().Joined==Joined && M.Wealth==Gold &&
		M.Guard(1)==Guard && M.HeroCount==Heroes && LiveHero.Experience==XP && LiveHero.Total()==Total &&
		M.Cities[1].Friendly==Held && !LiveHero.SecondLife);
	M.ResumeDayBattle(); M.Tick(2);
	TestTrue(TEXT("Returning to the map ends access to that replay"),M.Phase==ERoundStage::Manage && !M.OpenReview());
	return true;
}

#endif
