#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "EW/Frontier/EWFrontierBoard.h"

using namespace EW::Frontier;

namespace OpeningSpec
{
using Result=FOpeningOrder::EResult;

FFrontUnit& Add(FBattlefront& B,bool Allied,int Slot,float X,float Y,int Range=400,ECitySkill Skill=ECitySkill::None)
{
	const FUnitProfile Profile{100,10,Range,1000,Skill};
	B.Units.Add({Allied ? 0 : INDEX_NONE,1,Slot,ERaidKind::Infantry,Profile,X,100,Y});
	return B.Units.Last();
}

FBattlefront Draft()
{
	FBattlefront B;
	B.Stage=ERoundStage::Draft;
	Add(B,true,6,500,0);
	Add(B,false,6,690,0);
	Add(B,false,2,820,120);
	return B;
}

void Begin(FBattlefront& B)
{
	B.PrepareRanks();
	B.Stage=ERoundStage::Fight;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWOpeningOrderTest,"EntireWorld.Map.FrontierOpeningOrder",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWOpeningOrderTest::RunTest(const FString& Parameters)
{
	using namespace OpeningSpec;
	auto B=Draft();
	const auto Auto=B;
	TestTrue(TEXT("A preview may change the aim but does not give an order"),
		B.OpeningTarget(B.Units[0],2)==2 && B.TargetFor(B.Units[0])==1 && !B.OpeningOrder().Active());
	TestTrue(TEXT("One order between two actual formation slots"),
		B.ToggleOpening(6,2) && B.OpeningOrder().Active() && B.TargetFor(B.Units[0])==2 && B.TargetFor(B.Units[1])==0);
	TestTrue(TEXT("Holes, negative and out-of-bounds slots cannot overwrite the order"),
		!B.ToggleOpening(1,2) && !B.ToggleOpening(6,3) && !B.ToggleOpening(-1,2) && !B.ToggleOpening(6,8) &&
		B.OpeningOrder().Target==2);
	TestTrue(TEXT("Right-clicking twice restores automatic combat"),B.ToggleOpening(6,2) && !B.OpeningOrder().Active());
	auto Control=Auto;
	Begin(B); Begin(Control);
	B.Step(2.5f);
	for (int I=0;I<50;++I) Control.Step(.05f);
	for (int I=0;I<B.Units.Num();++I)
		TestTrue(TEXT("Cancel does not alter position, damage, targeting or timing"),
			Control.Units.IsValidIndex(I) && B.Units[I].At()==Control.Units[I].At() &&
			B.Units[I].HP==Control.Units[I].HP && B.Units[I].Cooldown==Control.Units[I].Cooldown &&
			B.TargetFor(B.Units[I])==Control.TargetFor(Control.Units[I]));

	B=Auto;
	Add(B,true,3,410,115);
	TestTrue(TEXT("A different ally replaces the previous order"),B.ToggleOpening(3,6) && B.ToggleOpening(6,2) &&
		B.OpeningOrder().Source==6 && B.TargetFor(B.Units[3])==1);
	B.Units.Pop();
	B.Units.Pop();
	TestFalse(TEXT("A lone enemy needs no choice"),B.HasOpeningChoice() || B.ToggleOpening(6,6));
	B=Auto;
	B.Units.RemoveAt(0);
	TestFalse(TEXT("No selection on an empty battlefield"),B.HasOpeningChoice());

	B=Auto;
	B.ToggleOpening(6,2);
	B.Units[0].Company=ECompany::Ranger;
	Begin(B);
	TestFalse(TEXT("Fight fixes the pair"),B.ToggleOpening(6,6) || B.HasOpeningChoice());
	B.Step(.05f);
	TestTrue(TEXT("The existing first volley moves to the marked stack once"),
		B.Units[1].HP==100 && B.Units[2].HP==80 && B.OpeningOrder().Result==Result::Hit &&
		B.OpeningOrder().Damage==20 && !B.OpeningOrder().Active());
	B.Step(1);
	TestTrue(TEXT("The second shot uses normal damage and automatic aim"),
		B.Units[1].HP==90 && B.Units[2].HP==80 && B.OpeningOrder().Damage==20);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWOpeningCombatTest,"EntireWorld.Map.FrontierOpeningCombat",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWOpeningCombatTest::RunTest(const FString& Parameters)
{
	using namespace OpeningSpec;
	using S=ECitySkill;
	auto B=Draft();
	B.Units[1].Stats.Skill=S::Hold;
	B.Units[0].Stats.Range=100;
	B.ToggleOpening(6,2);
	TestEqual(TEXT("The preview respects melee protection"),B.TargetFor(B.Units[0]),1);
	B.Units[0].Stats.Range=400;
	TestEqual(TEXT("A ranged shot clears the guard"),B.TargetFor(B.Units[0]),2);
	B.Units[0].Stats.Range=100;
	B.Units[0].X=600;
	Begin(B); B.Step(.05f);
	TestTrue(TEXT("A guard can intercept, the order is spent on impact"),
		B.OpeningOrder().Result==Result::Intercepted && B.Units[1].HP==90 && B.Units[2].HP==100);

	B=Draft();
	B.Units[0].Stats.Range=300;
	B.ToggleOpening(6,2);
	Begin(B); B.Step(.05f);
	TestTrue(TEXT("A longer approach can cost a shot"),
		B.Units[0].X>500 && B.Units[1].HP==100 && B.Units[2].HP==100 && B.OpeningOrder().Active());
	B.Units[1].X=615;
	B.Step(.05f);
	TestTrue(TEXT("An enemy in contact interrupts the march"),B.OpeningOrder().Result==Result::Intercepted &&
		B.Units[1].HP==90);

	B=Draft();
	B.Units[0].Stats.Range=300+45;
	B.ToggleOpening(6,2);
	Begin(B); B.Step(.05f);
	TestTrue(TEXT("The same shot uses the unit's actual range"),
		B.Units[0].X==500 && B.OpeningOrder().Result==Result::Hit);

	B=Draft();
	B.Units[0].Stats.Skill=S::Moonfall;
	B.Units[2].X=740;
	Add(B,false,4,860,100);
	B.Units[3].EnemyFamily=B.Units[0].Origin;
	auto Auto=B;
	B.ToggleOpening(6,2);
	Begin(B); Begin(Auto);
	for (int I=0;I<19;++I) B.Step(.05f);
	TestTrue(TEXT("Charging is not an attack"),B.OpeningOrder().Active() && B.Units[2].HP==100);
	B.Step(.05f); Auto.Step(1);
	TestTrue(TEXT("A central first spell catches a third group without adding damage per victim"),
		B.OpeningOrder().Hits==3 && B.OpeningOrder().Damage==66 && B.Units[3].HP==78 &&
		Auto.Units[3].HP==100 && Auto.Units[1].HP==B.Units[1].HP && Auto.FriendlyFeat.Targets==2);
	TestEqual(TEXT("Collateral damage is not a hometown duel"),B.OpeningOrder().HomeClashCity,INDEX_NONE);

	B=Draft();
	B.Units[0].Origin=B.Units[2].EnemyFamily=FCity::Families-1;
	B.ToggleOpening(6,2);
	Begin(B); B.Step(.05f);
	TestEqual(TEXT("The hometown uses a city index through the last supported slot"),
		B.OpeningOrder().HomeClashCity,FCity::Families-1);

	for (bool TargetDies:{false,true})
	{
		B=Draft();
		B.Units[0].Cooldown=.1f;
		B.Units[TargetDies ? 2 : 1].HP=1;
		Add(B,true,7,TargetDies ? 820 : 690,TargetDies ? 220 : -100,120);
		B.ToggleOpening(6,2);
		Begin(B);
		B.Step(.05f);
		if (!TestEqual(TEXT("One opponent dies while the order waits"),B.Units.Num(),3)) return false;
		TestTrue(TEXT("Compaction neither loses the mark nor reassigns a fallen slot"),
			B.OpeningOrder().Active()!=TargetDies && B.Units[B.TargetFor(B.Units[0])].Slot==(TargetDies ? 6 : 2));
		B.Step(.05f);
		TestTrue(TEXT("The normal attack continues even if the intended target fell"),
			B.Units[1].HP==90 && B.OpeningOrder().Result==(TargetDies ? Result::TargetLost : Result::Hit));
	}

	B=Draft();
	B.Units[0].HP=1;
	B.Units[0].Cooldown=.1f;
	Add(B,true,0,350,0);
	B.ToggleOpening(6,2);
	Begin(B); B.Step(.05f);
	TestTrue(TEXT("A different stack cannot inherit a dead ally's command"),
		B.OpeningOrder().Result==Result::SourceLost && !B.OpeningOrder().Active());

	B=Draft();
	B.Units[1].Stats.Skill=S::Sway;
	B.Units[0].Cooldown=2;
	Add(B,true,1,350,0);
	B.ToggleOpening(6,2);
	Begin(B); B.Step(2.05f);
	TestTrue(TEXT("A forced strike supersedes the order"),B.OpeningOrder().Result==Result::Betrayed &&
		B.OpeningOrder().Damage==0 && B.Units.Last().HP==90);

	B=Draft();
	B.Units[0].Stats.Skill=S::Horizon;
	B.Units[0].Y=-245;
	B.Units[0].Stats.Range=350;
	B.Units[2].Y=245;
	B.ToggleOpening(6,2);
	Begin(B); B.Step(.05f);
	TestTrue(TEXT("The horizon unit uses its own wrapped reach"),
		B.OpeningOrder().Result==Result::Hit && B.Units[2].HP==90);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWOpeningCampaignTest,"EntireWorld.Map.FrontierOpeningCampaign",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWOpeningCampaignTest::RunTest(const FString& Parameters)
{
	using O=FRealmObject;
	TArray<FCity> Cities;
	Cities.SetNum(3);
	Cities[0].At={0,0};
	Cities[1].At={-8200,1000};
	Cities[2].At={8300,800};
	const TArray<FSite> Camps={{{4000,0},0,0},{{1200,900},0,0},{{6300,600},0,0},{{6000,2000},0,0}};
	FRealm M(Cities,Camps,ERealmStart::NewGame,310);
	M.Visit(0,0); M.Tick(4);
	for (int I=0;I<2;++I)
		M.Interact({O::Town(0),O::Actor(0)},ERealmIntent::MoveStack,I ? 11 : 12,0,I);
	if (!TestEqual(TEXT("Field army draws from the actual home garrison"),M.Leaders[0].Total(),23)) return false;
	TestFalse(TEXT("No commands on the map"),M.OrderOpening(0,1));
	for (int I=0;I<4;++I)
	{
		M.Travel(0,M.Cities[1].At); M.Tick(4);
		M.EndDay(); M.Tick(1);
	}
	M.Travel(0,M.Cities[1].At); M.Tick(4);
	M.Interact({O::Actor(0),O::Town(1)},ERealmIntent::Siege);
	M.Tick(.5f);
	TestTrue(TEXT("A covered draft rejects an order"),M.Transition.Active() && !M.OrderOpening(0,1));
	M.Tick(3);
	if (!TestTrue(TEXT("Day five siege is ready"),M.DayBattle && M.Round==5 && M.Engagement().Battle.HasOpeningChoice())) return false;
	// Compare a real army without changing its starting positions or casting a leader spell.
	for (const auto& Mark:M.Engagement().Battle.Units)
	{
		if (Mark.Friendly()) continue;
		auto Test=M;
		if (!TestTrue(TEXT("The upper company can try each occupied enemy slot"),
			Test.OrderOpening(0,Mark.Slot) && Test.ConfirmDeployment())) return false;
		Test.Tick(61);
		const auto& Siege=Test.Engagement();
		const auto& Command=Siege.Battle.OpeningOrder();
		UE_LOG(LogTemp,Display,TEXT("OPENING day 5 target %d: result=%d damage=%d at %.2f, survivors %d/%d vs %d"),
			Mark.Slot,int(Command.Result),Command.Damage,Command.ResolvedAt,Siege.Survivors(true),Siege.Sent(),Siege.Survivors(false));
	}
	const int Guard=M.Engagement().Battle.Units.Last().Slot;
	TestTrue(TEXT("Order and cancel during a real siege"),M.OrderOpening(0,Guard) && M.OrderOpening(0,Guard));
	if (!TestTrue(TEXT("Start the siege without an order"),M.ConfirmDeployment())) return false;
	M.Tick(61);
	if (!TestTrue(TEXT("No order is required to win the volunteers"),M.Engagement().Won && M.Engagement().Joined==3)) return false;
	UE_LOG(LogTemp,Display,TEXT("OPENING day 5 auto: survivors %d/%d vs %d"),
		M.Engagement().Survivors(true),M.Engagement().Sent(),M.Engagement().Survivors(false));
	M.ResumeDayBattle(); M.Tick(2);
	for (int I=0;I<2;++I) { M.EndDay(); M.Tick(1); }
	M.EndDay(); M.Tick(3);
	const auto& Field=M.Defense.Battle;
	const auto* Caster=Field.Units.FindByPredicate([](const auto& U){ return U.Friendly() && U.Stats.Skill==ECitySkill::Moonfall; });
	const auto* Column=Field.Units.FindByPredicate([](const auto& U){ return !U.Friendly() && U.EnemyFamily==1; });
	if (!TestTrue(TEXT("Both sides field the same city on day seven"),Caster && Column && M.Round==7 &&
		!Field.OpeningOrder().Active() && M.OrderOpening(Caster->Slot,Column->Slot))) return false;
	TestTrue(TEXT("The first order follows the slot after a formation change"),M.PlaceUnit(Caster->Slot,{560,0}) &&
		Field.TargetFor(*Caster)==Field.UnitAtSlot(false,Column->Slot));
	const int Sent=M.Defense.Sent();
	const bool AtGate=M.AtCity(M.Defense.Gate,M.Leaders[0].At);
	auto Control=M;
	if (!TestTrue(TEXT("Restore automatic targeting with the exact same deployment"),
		Control.OrderOpening(Caster->Slot,Column->Slot) && !Control.Defense.Battle.OpeningOrder().Active() &&
		Control.ConfirmDeployment())) return false;
	Control.Tick(61);
	if (!TestTrue(TEXT("Confirm once, orders then locked"),M.ConfirmDeployment() && !M.OrderOpening(0,0))) return false;
	M.Tick(61);
	const auto& Order=Field.OpeningOrder();
	TestTrue(TEXT("An actual charged spell against the departed column"),M.Phase==ERoundStage::Report &&
		Order.Result==FOpeningOrder::EResult::Hit && Order.Damage>0 && Order.HomeClashCity==1);
	TestEqual(TEXT("Battle results debit losses once"),M.Defense.Survivors(true)+Field.AlliedLosses,Sent);
	UE_LOG(LogTemp,Display,TEXT("OPENING day 7 gate=%d present=%d: hit %d groups, %d damage at %.2f s, survivors %d/%d vs auto %d/%d"),
		M.Defense.Gate,int(AtGate),Order.Hits,Order.Damage,Order.ResolvedAt,M.Defense.Survivors(true),Sent,
		Control.Defense.Survivors(true),Control.Defense.Sent());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWOpeningCoastTest,"EntireWorld.Map.FrontierOpeningCoast",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWOpeningCoastTest::RunTest(const FString& Parameters)
{
	{
		using namespace OpeningSpec;
		auto Rope=Draft();
		Rope.Units[0].Stats.Skill=ECitySkill::Hook;
		Add(Rope,true,1,400,0,100,ECitySkill::Hook);
		TestTrue(TEXT("Only one rope: the earlier slot has priority on a tie"),
			Rope.HookTarget(Rope.Units[0])<0 && Rope.HookTarget(Rope.Units[3])==2);
		Rope.Units[0].HP=200;
		TestTrue(TEXT("First attack and the farthest hook opponent are different decisions"),
			Rope.ToggleOpening(6,6) && Rope.TargetFor(Rope.Units[0])==1 &&
			Rope.HookTarget(Rope.Units[0])==2 && Rope.HookTarget(Rope.Units[3])<0);
		Rope.Units.RemoveAt(1);
		TestTrue(TEXT("The holder finds the new index after compaction"),Rope.HookTarget(Rope.Units[0])==1);
		Rope.Units[1].Company=ECompany::Warlord;
		Rope.Units[0].HP=100*(2*FUnitProfile::FrontRank+1);
		TestTrue(TEXT("A heavy warlord cannot be pulled even by a larger stack"),
			FBattlefront::HookDirection(Rope.Units[0],Rope.Units[1])==0);
	}
	// Keep the real town rosters unchanged. The proposed mixed 15-defender siege
	// is a battle fixture shared with the campaign design team.
	for (const bool Matched:{false,true})
	for (const int Back:{3,4,5})
		for (const bool MarkOtter:{false,true})
		{
			FBattlefront B;
			B.Stage=ERoundStage::Draft;
			auto Field=[&](int Town,int Family,int Tier,int Slot,int Count,FVector2D Point)
			{
				FCity C;
				C.Family=Family;
				C.School=-1;
				const auto Stats=C.RealmProfile(Tier);
				B.Units.Add({Town ? INDEX_NONE : 0,Tier,Slot,ERaidKind::Infantry,Stats,float(Point.X),
					Count*Stats.Health,float(Point.Y),Count});
				if (Town) B.Units.Last().EnemyFamily=Town;
			};
			Field(0,0,Matched ? 2 : 1,0,23-Back,{600,-12});
			Field(0,0,Matched ? 2 : 1,1,Back,{300,85});
			Field(1,Atlas::First+3,2,0,4,FBattlefront::Formation(0,3,false,false));
			Field(2,Atlas::First+4,Matched ? 2 : 3,1,6,FBattlefront::Formation(1,3,false,false));
			Field(2,Atlas::First+4,Matched ? 2 : 3,2,5,FBattlefront::Formation(2,3,false,false));
			if (!TestTrue(TEXT("Actual otter and anglerfish abilities"),B.Units[2].Stats.Skill==ECitySkill::Hook &&
				B.Units[3].Stats.Skill==ECitySkill::Maw && B.Units[4].Stats.Skill==ECitySkill::Maw)) return false;
			if (MarkOtter) TestTrue(TEXT("The front militia may aim for the otters"),B.ToggleOpening(0,0));
			TestTrue(TEXT("Count, direction and tie match the rear party before combat"),
				B.HookTarget(B.Units[2])==1 && FBattlefront::HookDirection(B.Units[2],B.Units[1])==4-Back);
			OpeningSpec::Begin(B);
			for (int I=0;I<32 && !B.Monsters.Spent[0];++I) B.Step(.05f);
			if (!TestTrue(TEXT("First pull happens before the first loss of a stack"),
				B.Monsters.Spent[0]!=0 && B.Units.Num()==5)) return false;
			const auto Center=B.Units[3].At();
			const int FrontGap=FMath::RoundToInt((B.Units[0].At()-Center).Size());
			const int BackGap=FMath::RoundToInt((B.Units[1].At()-Center).Size());
			const bool Trap=B.Units[3].UsedTrait;
			if (!MarkOtter)
				TestTrue(TEXT("At equal numbers the defending otters can no longer drag two groups into the mouth"),
					Trap==(Back==3) && (BackGap<185)==Trap);
			const auto Outcome=B.Step(58.f);
			UE_LOG(LogTemp,Display,TEXT("OPENING coast T%d %d+%d targetOtter=%d gaps=%d,%d trap=%d first=%d at %.2f won=%d alive=%d foe=%d"),
				Matched ? 2 : 1,23-Back,Back,int(MarkOtter),FrontGap,BackGap,int(Trap),int(B.OpeningOrder().Result),B.OpeningOrder().ResolvedAt,
				int(Outcome==EPhase::Won),23-B.AlliedLosses,15-B.EnemyLosses);
		}
	return true;
}

#endif
