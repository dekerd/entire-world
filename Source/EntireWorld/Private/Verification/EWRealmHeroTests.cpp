#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "EW/Frontier/EWFrontierBoard.h"

using namespace EW::Frontier;

namespace
{
FRealm HeroTestWorld(int Seed=310)
{
	TArray<FCity> Cities;
	Cities.SetNum(3);
	Cities[0].At={0,0};
	Cities[1].At={-8200,1000};
	Cities[2].At={8300,800};
	const TArray<FSite> Camps={{{4000,0},0,0},{{1200,900},0,0},{{6300,600},0,0},{{6000,2000},0,0}};
	return FRealm(Cities,Camps,ERealmStart::NewGame,Seed);
}

bool HeroHire(FRealm& World,int City,int Profile,int Week)
{
	using Obj=FRealmObject;
	return World.Interact({Obj::Town(City),Obj::Actor(World.HeroCount)},ERealmIntent::Hire,Week,Profile)==ERealmEffect::Done;
}

bool SameSeats(const FTavern& Left,const FTavern& Right)
{
	for (int I=0;I<FTavern::SeatCount;++I) if (Left.Seats[I]!=Right.Seats[I]) return false;
	return true;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmTavernTest,"EntireWorld.Map.FrontierHeroTavern",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmTavernTest::RunTest(const FString& Parameters)
{
	auto M=HeroTestWorld();
	const auto Original=M.Taverns[0];
	auto Same=HeroTestWorld();
	TestTrue(TEXT("A fresh run on this seed repeats all seats"),SameSeats(Original,Same.Taverns[0]));
	TestFalse(TEXT("A second generated world has different faces"),SameSeats(Original,HeroTestWorld(1948).Taverns[0]));
	TestFalse(TEXT("Candidate rolls are local to the city"),SameSeats(Original,M.Taverns[1]));
	TestFalse(TEXT("No recruitment from a hostile city"),HeroHire(M,1,M.Taverns[1].Seats[0],1));
	int Missing=1;
	while (Original.Contains(Missing)) ++Missing;
	TestFalse(TEXT("Unlisted profiles are rejected"),HeroHire(M,0,Missing,1));
	M.Wealth=M.HireGold-1;
	TestTrue(TEXT("Insufficient funds cannot reroll"),!HeroHire(M,0,Original.Seats[1],1) && SameSeats(Original,M.Taverns[0]));
	M.Wealth=2000;
	const int Id=Original.Seats[1];
	const int Before=M.Wealth;
	if (!TestTrue(TEXT("Choose the middle card"),HeroHire(M,0,Id,1))) return false;
	TestTrue(TEXT("Debited once, correct commander at the counter"),M.Wealth==Before-M.HireGold && M.HeroCount==2 &&
		M.FindHero(EHeroId(Id))==1 && M.Visitor(0,1)==1 && M.Leaders[1].Name==FHeroProfile::Get(EHeroId(Id)).Name);
	TestTrue(TEXT("Seats 1 and 3 stay fixed, middle seat replaced"),M.Taverns[0].Seats[0]==Original.Seats[0] &&
		M.Taverns[0].Seats[2]==Original.Seats[2] && !M.Taverns[0].Contains(Id) && M.Taverns[0].Seats[1]>0);
	TestTrue(TEXT("Double click cannot recruit twice"),!HeroHire(M,0,Id,1) && M.Wealth==Before-M.HireGold);
	const auto Hired=M.Taverns[0];
	M.Liberate(1); M.Liberate(2);
	M.Cities[0].Friendly=false;
	M.Liberate(0);
	TestTrue(TEXT("Recapture never replaces the tavern or duplicates a companion"),SameSeats(Hired,M.Taverns[0]) && M.HeroCount==2);
	for (int Day=1;Day<7;++Day)
	{
		M.EndDay(); M.Tick(3);
		TestTrue(TEXT("The week's seats are stable through day seven"),M.Round==Day+1 && SameSeats(Hired,M.Taverns[0]));
	}
	M.EndDay(); M.Tick(3);
	if (!TestTrue(TEXT("Resolve the actual defense"),M.ConfirmDeployment())) return false;
	M.Tick(61); M.NextWave(); M.Tick(3);
	if (!TestTrue(TEXT("New week starts on day eight"),M.Round==8 && M.Taverns[0].Week==2)) return false;
	for (int NewFace:M.Taverns[0].Seats)
		TestTrue(TEXT("Three fresh heroes when enough remain"),NewFace>0 && !Hired.Contains(NewFace) && NewFace!=Id);
	TestFalse(TEXT("Stale week cannot book a candidate"),HeroHire(M,0,M.Taverns[0].Seats[1],1));
	UE_LOG(LogTemp,Display,TEXT("Hero tavern: seed 310 day 1 %d/%d/%d, signed %d, day 7 %d/%d/%d, day 8 %d/%d/%d"),
		Original.Seats[0],Id,Original.Seats[2],Id,Hired.Seats[0],Hired.Seats[1],Hired.Seats[2],
		M.Taverns[0].Seats[0],M.Taverns[0].Seats[1],M.Taverns[0].Seats[2]);
	auto Vacancy=HeroTestWorld();
	const int Last=Vacancy.Taverns[0].Seats[2];
	Vacancy.Taverns[0].Seats[0]=Vacancy.Taverns[0].Seats[1]=INDEX_NONE;
	TestTrue(TEXT("The last face on the right can be signed with the default action"),HeroHire(Vacancy,0,0,1) &&
		Vacancy.FindHero(EHeroId(Last))==1);
	auto All=HeroTestWorld();
	All.Liberate(1);
	TestTrue(TEXT("Serin volunteers once if nobody has been hired"),All.HeroCount==2 && All.Leaders[1].Id==EHeroId::Serin);
	All.Wealth=2500;
	for (int N=2;N<FHeroProfile::Count;++N)
	{
		const int Town=N%2, Seat=All.Taverns[Town].FirstCandidate();
		if (!TestTrue(TEXT("All unique heroes can be recruited"),Seat>0 && HeroHire(All,Town,Seat,1))) return false;
		for (const auto& Slate:All.Taverns)
		{
			TSet<int> Seen;
			for (int Face:Slate.Seats) if (Face>=0)
			{
				TestTrue(TEXT("No duplicate face or already employed hero"),!Seen.Contains(Face) && All.FindHero(EHeroId(Face))==INDEX_NONE);
				Seen.Add(Face);
			}
			TestEqual(TEXT("Every available seat filled"),Seen.Num(),FMath::Min(3,FHeroProfile::Count-All.HeroCount));
		}
	}
	TestTrue(TEXT("All 18 unique companions are present, the empty tavern charges nothing"),
		All.HeroCount==FHeroProfile::Count && All.Taverns[0].FirstCandidate()==INDEX_NONE &&
		!HeroHire(All,0,0,1) && All.Wealth==2500-16*All.HireGold);
	TestTrue(TEXT("Last commander can defend and visit"),All.Assign(All.HeroCount-1,0) && All.Visitor(1,All.Defender)==All.Defender &&
		All.NextVisitor(1,All.Defender)>=0 && All.NextVisitor(1,All.Defender)!=All.Defender);
	const FRealmVisitors Parties(All);
	TestTrue(TEXT("Two separate visitor lists, first hero outside the gate"),Parties.Grouped(0) && Parties.Grouped(1) &&
		Parties.AtTown(0)+Parties.AtTown(1)==All.HeroCount-1 && !Parties.InGroup(0) && Parties.InGroup(All.Defender));
	auto City=All;
	const int Leaving=All.Defender;
	City.Leaders[Leaving].Remaining=2;
	const FRealmVisitors Departing(City);
	TestTrue(TEXT("Travellers retain their own marker"),!Departing.InGroup(Leaving) &&
		Departing.AtTown(1)==Parties.AtTown(1)-1 && Departing.AtTown(0)==Parties.AtTown(0));
	City.Cities[1].Friendly=false;
	const FRealmVisitors Lost(City);
	TestTrue(TEXT("An occupied keep has no visitor button"),!Lost.Grouped(1) && !Lost.InGroup(1) && Lost.Grouped(0));
	City.HeroCount=7;
	for (int I=0;I<City.HeroCount;++I) City.Leaders[I].At=I<3 ? City.Cities[0].At : City.Cities[1].At;
	City.Cities[1].Friendly=true;
	const FRealmVisitors Split(City);
	TestTrue(TEXT("Three markers stay visible, four visitors share a button"),!Split.Grouped(0) &&
		Split.AtTown(0)==3 && !Split.InGroup(2) && Split.Grouped(1) && Split.InGroup(3));
	All.Leaders[All.Defender].Site=FRealm::Den;
	TestFalse(TEXT("A late hire also reserves an expedition site"),All.Available(FRealm::Den));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmSignaturesTest,"EntireWorld.Map.FrontierHeroSignatures",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmSignaturesTest::RunTest(const FString& Parameters)
{
	auto Base=HeroTestWorld();
	Base.Phase=Base.Defense.Battle.Stage=ERoundStage::Fight;
	Base.Defense.Leader=0;
	auto& Setup=Base.Defense.Battle;
	Setup.Units.Add({0,2,0,ERaidKind::Unknown,{50,5,90,1000},310,183,0,4,2.f});
	Setup.Units.Add({1,2,3,ERaidKind::Unknown,{30,9,330,1200},120,143,0,5,6.f});
	Setup.Units.Add({INDEX_NONE,2,0,ERaidKind::Infantry,{60,7,90,1500},840,360,0,6,2.f});
	Setup.Units.Add({INDEX_NONE,2,2,ERaidKind::Infantry,{60,8,315,1200},960,90,0,3,1.f});
	Setup.Units.Add({INDEX_NONE,2,6,ERaidKind::Infantry,{60,8,315,1100},1100,120,281,2,3.f});
	Setup.AlliedLosses=2; Setup.EnemyLosses=1;
	Setup.PrepareRanks();
	TSet<FString> Names,Spells,Traits;
	for (int ID=0;ID<FHeroProfile::Count;++ID)
	{
		auto M=Base;
		const auto Id=EHeroId(ID);
		auto& H=M.Leaders[0];
		H.Id=Id;
		const auto& Info=H.Profile();
		Names.Add(Info.Name); Spells.Add(Info.Spell); Traits.Add(Info.Trait);
		auto& L=M.Defense;
		auto& B=L.Battle;
		auto& U=B.Units;
		if (!TestTrue(*FString::Printf(TEXT("Only %s can command this army once"),Info.Name),
			!M.Cast(1) && M.Cast(0) && L.SpellUsed && !M.Cast(0) && L.LastPower==Info.Spell)) return false;
		TestTrue(TEXT("Only the combatant announces the spell"),L.PowerFlash>0 && M.NoticeTime==0);
		bool Effect=false;
		switch (Id)
		{
		case EHeroId::Leon: Effect=U[2].Cooldown==5 && U[3].Cooldown==4 && U[4].Cooldown==6; break;
		case EHeroId::Serin: Effect=U[0].Stats.IntervalMs==650 && U[1].Stats.IntervalMs==780; break;
		case EHeroId::Arin: Effect=U[1].Cooldown==0 && U[1].Stats.Range==410 && U[0].Cooldown==2; break;
		case EHeroId::Bor: Effect=U[0].HP==207 && U[0].Stats.Attack==7 && U[1].HP==143; break;
		case EHeroId::Yeonhwa: Effect=U[0].Stats.Attack==7 && U[1].Stats.Attack==11; break;
		case EHeroId::Kadir: Effect=U[2].Cooldown==8 && U[3].Cooldown==1 && L.PromisedGold==8; break;
		case EHeroId::Mire: Effect=U[2].X==1050 && U[2].Distance==0 && U[3].X==960; break;
		case EHeroId::Somok: Effect=U[2].Chilled==7 && U[2].Cooldown==2 && U[3].Cooldown==3; break;
		case EHeroId::Ciel: Effect=U[0].HP==231 && U[1].HP==203 && U[1].Stats.Health==42; break;
		case EHeroId::Rakan: B.Step(.05f); Effect=U[0].HP==200 && U[1].HP==150 && U[2].HP==333; break;
		case EHeroId::Noa: Effect=U[2].Cooldown==6.5f && U[3].Cooldown==5.5f && U[4].Cooldown==3; break;
		case EHeroId::Toran: B.Step(.05f); Effect=U[2].HP==306 && U[3].HP==90; break;
		case EHeroId::Yura: B.Step(.05f); Effect=U[2].HP==336 && U[3].HP==66 && U[4].HP==120; break;
		case EHeroId::Vian: Effect=U[1].Cooldown==0 && U[0].Cooldown==2 && U[1].Stats.IntervalMs==900; break;
		case EHeroId::Orba: Effect=U[0].Stats.IntervalMs==700 && U[1].Stats.IntervalMs==1200; break;
		case EHeroId::Heda: Effect=U[3].Stats.IntervalMs==1560 && U[2].Chilled==4; break;
		case EHeroId::Reve: Effect=U[0].Cooldown==0 && U[1].Cooldown==4 && U[2].Cooldown==3.5f; break;
		case EHeroId::Nisha: B.Step(.05f); Effect=U[3].HP==18 && U[2].HP==360; break;
		default: break;
		}
		TestTrue(*FString::Printf(TEXT("Signature %s has its own effect and never restores casualties"),Info.Spell),
			Effect && U[0].Count()==4 && U[1].Count()==5 && B.HeroBolts.IsEmpty());
	}
	TestTrue(TEXT("A unique name, passive and spell per hero"),Names.Num()==FHeroProfile::Count &&
		Spells.Num()==FHeroProfile::Count && Traits.Num()==FHeroProfile::Count);
	auto Blocked=Base;
	Blocked.Leaders[0].Id=EHeroId::Arin;
	Blocked.Defense.Battle.Units.RemoveAt(1);
	TestTrue(TEXT("No archers cannot spend the cast"),!Blocked.Cast(0) && !Blocked.Defense.SpellUsed);
	auto Ward=Base;
	Ward.Defense.Battle.Units[2].Company=ECompany::Warden;
	Ward.Leaders[0].Id=EHeroId::Nisha;
	if (!Ward.Cast(0)) return false;
	Ward.Defense.Battle.Step(.05f);
	TestTrue(TEXT("Hero damage respects nearby missile cover"),Ward.Defense.Battle.Units[3].HP==47);
	auto Finisher=Base;
	Finisher.Leaders[0].Id=EHeroId::Nisha;
	auto& Front=Finisher.Defense.Battle;
	Front.Units.RemoveAt(4); Front.Units.RemoveAt(2);
	Front.Units[2].HP=26;
	TestTrue(TEXT("Spell kill settles in the fixed combat tick"),Finisher.Cast(0) && Front.Step(.05f)==EPhase::Won &&
		Front.Units.Num()==2 && Front.EnemyLosses==2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmGrowthTest,"EntireWorld.Map.FrontierHeroGrowth",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmGrowthTest::RunTest(const FString& Parameters)
{
	auto M=HeroTestWorld();
	auto& H=M.Leaders[0];
	auto& G=H.Growth;
	H.Gain(7);
	if (!TestTrue(TEXT("Every level gets a separate claim"),H.Level==3 && H.Experience==1 && G.Pending.Num()==2 &&
		G.Pending[0].Level==2 && G.Pending[1].Level==3 && M.NextClaimant(1)==0)) return false;
	const auto First=G.Deal(M.HeroSeed,H.Id);
	if (!TestTrue(TEXT("One talent, a foreign spell, one new item"),First.Num()==3 && First[0].Kind==EHeroGift::Talent &&
		First[1].Kind==EHeroGift::Spell && First[1].Index!=int(H.Id) && First[2].Kind==EHeroGift::Gear)) return false;
	const auto Ticket=G.Pending[0].Number;
	H.Receive(EHeroGear::Fang);
	M.ToggleGear(0,EHeroGear::Fang);
	TestTrue(TEXT("Closing, later claims and gear changes leave the hand sealed"),G.Deal(M.HeroSeed,H.Id)==First &&
		!M.ClaimGift(1,Ticket,1) && !M.ClaimGift(0,Ticket,3) && !M.ClaimGift(0,Ticket+1,1));
	H.Remaining=1;
	TestTrue(TEXT("Cannot pick while moving"),!M.ClaimGift(0,Ticket,1));
	H.Remaining=0;
	auto Rank=M;
	TestTrue(TEXT("Owner cannot take two cards"),M.ClaimGift(0,Ticket,1) && !M.ClaimGift(0,Ticket,2) && H.HasSecondSpell() &&
		G.Knows(EHeroId(First[1].Index)) && !H.Owns(EHeroGear(First[2].Index)) && !G.Ranks[First[0].Index]);
	const auto Next=G.Deal(M.HeroSeed,H.Id);
	TestTrue(TEXT("No duplicate spell, no choice shared with another hero"),Next[1]!=First[1] &&
		!M.Leaders[1].Growth.Knows(G.Prepared) && M.ClaimGift(0,G.Pending[0].Number,2) && H.Wears(EHeroGear(Next[2].Index)) &&
		M.NextClaimant(0)==INDEX_NONE);
	TestTrue(TEXT("Talent is permanent"),Rank.ClaimGift(0,Ticket,0) && Rank.Leaders[0].Growth.Ranks[First[0].Index]==1);
	for (int I=1;I<int(EHeroSource::Count);++I)
	{
		auto Prize=HeroTestWorld();
		auto& Growth=Prize.Leaders[0].Growth;
		const auto Source=EHeroSource(I);
		Growth.Add(Source,1);
		const auto Hand=Growth.Deal(Prize.HeroSeed,H.Id);
		TSet<EKitSlot> Slots;
		for (const auto& C:Hand)
		{
			TestTrue(TEXT("Three actual treasures"),C.Kind==EHeroGift::Gear && !C.Effect().IsEmpty() && !C.Hint().IsEmpty());
			Slots.Add(FHeroCard::Slot(EHeroGear(C.Index)));
		}
		const EKitSlot Expected[]={EKitSlot::Armor,EKitSlot::Charm,EKitSlot::Weapon,EKitSlot::Boots,EKitSlot::Helm};
		TestTrue(TEXT("Three different parts with a local specialty"),Slots.Num()==3 && Slots.Contains(Expected[I-1]));
		TestTrue(TEXT("Treasures are granted exactly once"),Prize.ClaimGift(0,1,2) && !Prize.ClaimGift(0,1,1) &&
			Prize.Leaders[0].Wears(EHeroGear(Hand[2].Index)));
	}
	for (auto& N:G.Ranks) N=FHeroGrowth::MaxRank;
	G.Gear=(1u<<int(EHeroGear::Discovery))-1;
	G.Spells=(1u<<FHeroProfile::Count)-1;
	H.Gain(3);
	const auto End=G.Deal(M.HeroSeed,H.Id);
	TestTrue(TEXT("Exhausted decks have three distinct supplies"),End.Num()==3 && End[0]!=End[1] && End[0]!=End[2] &&
		End[1]!=End[2] && End[0].Kind==EHeroGift::Supply && End[1].Kind==EHeroGift::Supply &&
		End[2].Kind==EHeroGift::Supply && M.ClaimGift(0,G.Pending[0].Number,0));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmArmoryTest,"EntireWorld.Map.FrontierHeroArmory",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmArmoryTest::RunTest(const FString& Parameters)
{
	using G=EHeroGear;
	using S=EKitSlot;
	auto M=HeroTestWorld();
	auto& H=M.Leaders[0];
	H.Relics=5;
	const auto Beacon=FHeroCard::Find(EDiscovery::Beacon);
	const int Place=M.GearSite(Beacon);
	const int Tower=M.GearSite(G::EchoBell);
	if (!TestTrue(TEXT("A fixed item links to its own location"),M.Sites.IsValidIndex(Place) &&
		M.Sites[Place].Discovery==EDiscovery::Beacon && M.GearSite(G::Fang)==FRealm::Den &&
		M.Sites.IsValidIndex(Tower) && M.Sites[Tower].Belfry())) return false;
	TestTrue(TEXT("No fake map pins for random or absent rewards"),M.GearSite(G::Windbow)==INDEX_NONE &&
		!M.CanLocateGear(G::Watch) && M.GearSite(FHeroCard::Find(EDiscovery::Ferry))==INDEX_NONE &&
		!M.CanLocateGear(G::Count) && FHeroCard::FindAt(G::Count).IsEmpty());
	M.Territory={};
	TestFalse(TEXT("Catalog does not reveal an undiscovered beacon"),M.CanLocateGear(Beacon));
	M.Territory.Reveal(M.Sites[Place].At,600);
	TestTrue(TEXT("A discovered beacon can be shown"),M.CanLocateGear(Beacon));
	M.Sites[Place].Taken=true;
	TestFalse(TEXT("Already spent rewards cannot be targeted"),M.CanLocateGear(Beacon));
	M.Sites[Place].Taken=false;
	M.Sites[Place].Reopens=M.Round+1;
	TestFalse(TEXT("A closed location is not a live target"),M.CanLocateGear(Beacon));
	M.Sites[Place].Reopens=0;
	const G Slots[]={G::OwlMask,G::Windbow,G::TideScale,G::Boots,G::Watch,G::EchoBell};
	for (int I=0;I<int(S::Count);++I)
	{
		if (!TestTrue(TEXT("Auto-wear only in a free slot"),H.Receive(Slots[I]) && H.ItemAt(S(I))==Slots[I] &&
			!H.Receive(Slots[I]) && H.WornCount()==I+1)) return false;
	}
	TestTrue(TEXT("All six, no mission cargo displaced"),H.WornCount()==6 && H.Sight()==3200 &&
		H.MaxMovement()==13 && H.EchoSeconds()==3 && H.Relics==5);
	TestFalse(TEXT("Cannot equip something not owned"),M.ToggleGear(0,G::SteelSoles));
	TestTrue(TEXT("Second helm goes to this hero's bag"),H.Receive(G::RedHelm) && H.Owns(G::RedHelm) &&
		H.Wears(G::OwlMask) && !H.Wears(G::RedHelm) && !M.Leaders[1].Owns(G::RedHelm));
	TestTrue(TEXT("Helm trade replaces one effect"),M.ToggleGear(0,G::RedHelm) && H.Sight()==2600 &&
		H.Wears(G::RedHelm) && !H.Wears(G::OwlMask) && H.WornCount()==6 && H.Owns(G::OwlMask));
	TestTrue(TEXT("Removing the watch leaves only the bell"),M.ToggleGear(0,G::Watch) && H.EchoSeconds()==5 &&
		H.WornCount()==5 && H.ItemAt(S::Charm)==G::Count && H.Owns(G::Watch));
	const auto Feather=FHeroCard::Find(EDiscovery::Spring);
	H.Movement=4;
	H.StepProgress=111;
	TestTrue(TEXT("Stored discovery has no effect"),H.Receive(Feather) && !H.Equipped(EDiscovery::Spring) && H.MaxMovement()==13);
	TestTrue(TEXT("No free steps from juggling boots"),M.ToggleGear(0,Feather) && H.MaxMovement()==14 &&
		M.ToggleGear(0,G::Boots) && H.MaxMovement()==13 && H.Movement==4 && H.StepProgress==111);
	H.RefreshMovement();
	TestTrue(TEXT("Removing boots clamps at the new maximum"),M.ToggleGear(0,G::Boots) && H.Movement==12);
	const auto Horn=FHeroCard::Find(EDiscovery::Beacon);
	H.Receive(Horn);
	if (!TestTrue(TEXT("Replacing the bell also removes echo"),M.ToggleGear(0,Horn) && H.EchoSeconds()==0 && H.Capacity()==26)) return false;
	H.Army.Put(0,{0,1,26});
	TestTrue(TEXT("A full army needs its horn"),!M.ToggleGear(0,G::EchoBell) && !M.ToggleGear(0,Horn) && H.Wears(Horn));
	H.Army.Take(0,3);
	TestTrue(TEXT("After dropping troops, a free swap"),M.ToggleGear(0,G::EchoBell) && H.Capacity()==23 && H.Total()==23);
	H.Receive(G::GearCrown);
	H.Id=EHeroId::Noa;
	TestTrue(TEXT("Study discounts combine"),M.ToggleGear(0,G::GearCrown) && M.StudyCost(0)==12);
	M.Phase=ERoundStage::Draft;
	TestFalse(TEXT("The catalog cannot leave deployment for the map"),M.CanLocateGear(Beacon));
	TestTrue(TEXT("Deployment freezes all effects"),!M.ToggleGear(0,G::RedHelm) && H.Wears(G::GearCrown));
	TSet<FString> Names;
	int Distribution[int(S::Count)]={};
	for (int I=0;I<int(G::Count);++I)
	{
		const auto Item=G(I);
		const auto Card=FHeroCard::Gear(Item);
		Names.Add(Card.Title());
		TestFalse(TEXT("Every item has acquisition instructions"),FHeroCard::FindAt(Item).IsEmpty());
		TestTrue(TEXT("All items have full text and a real slot"),!Card.Category().IsEmpty() && !Card.Hint().IsEmpty() &&
			!Card.Effect().IsEmpty() && FHeroCard::Slot(Item)<S::Count);
		if (Item<G::Discovery) ++Distribution[int(FHeroCard::Slot(Item))];
		H.Receive(Item);
	}
	for (int N:Distribution) TestEqual(TEXT("Four new treasures per part"),N,4);
	TestTrue(TEXT("All 38 item names are distinct"),Names.Num()==38);
	int Worn=0;
	for (int I=0;I<int(G::Count);++I) Worn+=int(H.Wears(G(I)));
	TestTrue(TEXT("Owning everything cannot stack two in one slot"),Worn==6 && Worn==H.WornCount() && H.Relics==5);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmSpellbookTest,"EntireWorld.Map.FrontierHeroSpellbook",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmSpellbookTest::RunTest(const FString& Parameters)
{
	auto M=HeroTestWorld();
	auto& H=M.Leaders[0];
	auto& L=M.Defense;
	L.Leader=0;
	H.Receive(EHeroGear::SpiritStaff);
	H.Receive(EHeroGear::BellHood);
	H.Receive(EHeroGear::Watch);
	H.Receive(EHeroGear::EchoBell);
	H.Growth.Ranks[int(EHeroTalent::Drums)]=2;
	H.Growth.Spells=(1u<<int(EHeroId::Kadir))|(1u<<int(EHeroId::Arin));
	TestTrue(TEXT("Only learned, foreign spells can occupy the second page"),!M.PrepareSpell(0,H.Id) &&
		!M.PrepareSpell(0,EHeroId::Vian) && M.PrepareSpell(0,EHeroId::Arin));
	M.Phase=L.Battle.Stage=ERoundStage::Fight;
	auto& B=L.Battle;
	B.Units.Add({0,2,0,ERaidKind::Unknown,{50,5,90,1000},310,183,0,4,2.f});
	B.Units.Add({INDEX_NONE,2,0,ERaidKind::Infantry,{60,7,90,1500},840,360,0,6,2.f});
	B.AlliedLosses=2; B.EnemyLosses=1;
	B.PrepareRanks();
	TestTrue(TEXT("Invalid page or missing archers consumes no charge or proc"),!M.Cast(0,2) && !M.Cast(0,1) &&
		!L.SpellUsed && B.HeroBolts.IsEmpty() && !M.PrepareSpell(0,EHeroId::Kadir));
	H.Growth.Prepared=EHeroId::Kadir;
	const int Gold=M.Wealth;
	auto Practice=L;
	using O=FRealmObject;
	const FRealmPair Order={O::Actor(0),O::Front()};
	if (!TestTrue(TEXT("Prepared spell uses the combat button's page"),M.Interact(Order,ERealmIntent::Invoke,1)==ERealmEffect::Done &&
		L.PromisedGold==8 && L.EchoWait()==3 && !M.Cast(0) && !M.Cast(0,1) && B.HeroBolts.Num()==1 &&
		FMath::IsNearlyEqual(B.Units[1].Cooldown,8.7f) && FMath::IsNearlyEqual(B.Units[0].Cooldown,1.2f))) return false;
	TestTrue(TEXT("Rehearsal touches only a copied fight, never the campaign"),Practice.CastPower(H,1) && Practice.PromisedGold==8 &&
		L.PromisedGold==8 && Practice.Battle.HeroBolts.Num()==1 && B.HeroBolts.Num()==1 && M.Wealth==Gold);
	B.Step(.05f);
	TestTrue(TEXT("The staff resolves one strike for both sides' casualties"),B.HeroBolts.IsEmpty() && B.Units[1].HP==344);
	B.FightSeconds=3;
	TestTrue(TEXT("Watch plus bell doubles the cast count only once"),M.Cast(0) && L.LastPower==H.PowerName() &&
		L.Exhausted() && !M.Cast(0,1) && !M.Cast(0) && M.Wealth==Gold);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmExpeditionTest,"EntireWorld.Map.FrontierHeroExpedition",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmExpeditionTest::RunTest(const FString& Parameters)
{
	using G=EHeroGear;
	using T=EHeroTalent;
	using S=EHeroSource;
	auto M=HeroTestWorld();
	auto& H=M.Leaders[0];
	H.Id=EHeroId::Arin;
	H.Army.Put(0,{0,3,9,ECompany::Warden});
	H.Army.Put(3,{1,3,10,ECompany::Ranger});
	const auto Archer=M.UnitStats(1,3,true,ECompany::Ranger);
	const auto Guard=M.UnitStats(0,3,true,ECompany::Warden);
	H.Growth.Ranks[int(T::Archery)]=H.Growth.Ranks[int(T::Unity)]=H.Growth.Ranks[int(T::Shields)]=1;
	for (auto Item:{G::OwlMask,G::Windbow,G::DarkMail,G::SailorBoots,FHeroCard::Find(EDiscovery::Ferry)}) H.Receive(Item);
	H.At=M.Sites[M.Den].At; H.Movement=1;
	if (!TestTrue(TEXT("Visit the real wolf den"),M.Explore(0,M.Den))) return false;
	M.Tick(1);
	if (!TestTrue(TEXT("Take the fight"),M.ResolveEncounter(0,true))) return false;
	M.Tick(3);
	auto& Fight=M.Engagement();
	if (!TestTrue(TEXT("Deployed two distinct cities and their enemy"),Fight.Battle.Units.Num()==3 && M.ConfirmDeployment())) return false;
	auto& Team=Fight.Battle.Units;
	auto Mixed=Archer;
	Mixed.ScaleInterval(95);
	TestTrue(TEXT("Different origins, helm, bow and training all contribute once"),Team[1].Stats.Range==Archer.Range+115 &&
		Team[1].Stats.Attack==Archer.Attack+1 && Team[1].Stats.Health==Archer.Health+6 &&
		Team[1].Stats.IntervalMs==Mixed.IntervalMs && Team[0].Stats.Health==Guard.Health+9 &&
		Team[0].Stats.Attack==Guard.Attack && Team[0].HP==9*(Guard.Health+9));
	if (!TestTrue(TEXT("Windstring readies real archers"),M.Cast(0) && Team[1].Stats.Range==Archer.Range+195)) return false;
	M.Tick(61); M.Tick(1);
	const auto& Prizes=H.Growth.Pending;
	if (!TestTrue(TEXT("The den fills a sixth slot and queues both the level and the chest"),Fight.Won &&
		Prizes.Num()==2 && Prizes[0].Cause==S::Level && Prizes[1].Cause==S::Den && H.WornCount()==6 &&
		H.Wears(G::Fang) && H.Movement==6 && H.RowedDay==1 && !M.ClaimGift(0,Prizes[0].Number,0))) return false;
	M.ResumeDayBattle(); M.Tick(3);
	TestTrue(TEXT("No repeat den, one choice per ticket"),!M.Explore(0,M.Den) && M.ClaimGift(0,1,0) &&
		M.ClaimGift(0,2,0) && !M.ClaimGift(0,2,1) && H.Wears(G::DarkMail));
	auto Siege=HeroTestWorld();
	auto& C=Siege.Leaders[0];
	C.At=Siege.Cities[1].At;
	Siege.RevealField();
	C.Army.Put(0,{0,4,21,ECompany::Warden});
	for (auto Item:{G::RedHelm,G::SiegeHammer,G::Hook,G::SteelSoles}) C.Receive(Item);
	C.Growth.Ranks[int(T::Breach)]=2;
	Siege.Works[1].Garrison={};
	Siege.Works[1].Garrison.Put(0,{1,1,6});
	const FRealmPair Assault={FRealmObject::Actor(0),FRealmObject::Town(1)};
	for (int Win=0;Win<2;++Win)
	{
		if (!TestTrue(TEXT("Arrive at the gate"),Siege.Interact(Assault,ERealmIntent::Siege)==ERealmEffect::Moving)) return false;
		Siege.Tick(3);
		auto& B=Siege.Engagement().Battle;
		if (!TestTrue(TEXT("Deploy siege parties"),Siege.ConfirmDeployment() && !B.Units.IsEmpty())) return false;
		if (!Win)
		{
			const auto Bare=Siege.UnitStats(0,4,true,ECompany::Warden);
			TestTrue(TEXT("Hammer versus six, helmet, siege talent and boots"),B.Units[0].Stats.Attack==Bare.Attack+5 &&
				B.Units[0].Stats.Health==Bare.Health+4 && B.Units.Last().Cooldown>=1.5f);
		}
		Siege.Tick(61); Siege.Tick(1);
		if (!TestTrue(TEXT("One armory chest across conquest and recapture"),Siege.Engagement().Won &&
			Siege.Leaders[0].Growth.Draws[int(S::Keep)]==1)) return false;
		Siege.ResumeDayBattle(); Siege.Tick(3);
		if (!Win)
		{
			Siege.Cities[1].Friendly=false;
			Siege.Works[1].Garrison={};
			Siege.Works[1].Garrison.Put(0,{1,1,1});
		}
	}
	auto Night=HeroTestWorld();
	auto& K=Night.Leaders[0];
	K.Id=EHeroId::Kadir;
	K.At=Night.Cities[0].At;
	K.Army.Put(0,{0,5,22});
	K.Receive(G::Purse);
	K.Growth.Ranks[int(T::Bounty)]=1;
	Night.Round=7; Night.EndDay(); Night.Tick(3);
	const int Gold=Night.Wealth;
	if (!TestTrue(TEXT("Use the bounty in an actual defense"),Night.ConfirmDeployment() && Night.Cast(0))) return false;
	Night.Tick(61); Night.Tick(1);
	TestTrue(TEXT("One defense claim and one 23 gold payout"),Night.Defense.Won && K.Growth.Draws[int(S::Defense)]==1 &&
		Night.Defense.Bounty==23 && Night.Wealth==Gold+23);
	UE_LOG(LogTemp,Display,TEXT("Hero trip: den level %d, six slots, restored %d steps, keep claims %d, night bounty %d"),
		H.Level,H.Movement-1,Siege.Leaders[0].Growth.Draws[int(S::Keep)],Night.Defense.Bounty);
	return true;
}
#endif
