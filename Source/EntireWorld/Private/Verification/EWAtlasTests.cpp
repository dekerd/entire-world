#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "../Frontier/HUD/EWRealmStories.h"
#include "Engine/GameInstance.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "EW/Frontier/EWFrontierBoard.h"
#include "EW/Run/EWRunStateSubsystem.h"
#include "EWFrontier.hpp"

using namespace EW::Frontier;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmAtlasTest,"EntireWorld.Map.FrontierAtlas",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmAtlasTest::RunTest(const FString& Parameters)
{
	TSet<int> Origins;
	TSet<FString> Names;
	for (int Province=1;Province<=ProvinceCount;++Province)
		for (int Family:Atlas::Domain(EProvince(Province)).Families)
			if (Atlas::HasArt(Family)) Origins.Add(Family);
	if (!TestEqual(TEXT("Every monster lineage belongs to a province"),Origins.Num(),Atlas::Count)) return false;
	for (int Family:Origins)
	{
		FCity Town;
		Town.Family=Family;
		for (int Tier=1;Tier<=FCity::Tiers;++Tier)
		{
			const auto Stats=Town.RealmProfile(Tier);
			Names.Add(Town.Unit(Tier).Name);
			TestTrue(TEXT("Each stage has a profile and a real tactic"),Stats.Skill==Atlas::Line(Family).Skill &&
				Stats.Health>0 && Stats.Attack>0 && Stats.Range>0 && Stats.IntervalMs>0 && *Stats.Specialty()!=0);
		}
	}
	TestEqual(TEXT("Distinct recruits in all lines"),Names.Num(),Atlas::Count*FCity::Tiers);
	auto* Level=UWorld::FindWorldInPackage(LoadPackage(nullptr,TEXT("/Game/Levels/Frontier"),LOAD_None));
	if (!TestNotNull(TEXT("Atlas world"),Level)) return false;
	AEWFrontierBoard* Board=nullptr;
	for (auto Actor:Level->PersistentLevel->Actors)
		if (auto* Found=Cast<AEWFrontierBoard>(Actor)) Board=Found;
	if (!TestNotNull(TEXT("Atlas board"),Board)) return false;
	auto* Run=NewObject<UEWRunStateSubsystem>(NewObject<UGameInstance>());
	FSession Session;
	if (!Session.Start(Run,Board->Places,Board->Sites,310,{},ERules::Legions,ELevelSource::Generated)) return false;
	TSet<int> Different;
	for (int Seed:{310,0,9,1948})
	{
		if (!Session.Restart(Seed)) return false;
		FRealm M(Session.View().Towns(),Session.View().Camps(),ERealmStart::NewGame,Seed);
		if (!TestEqual(TEXT("One capital and every province"),M.Cities.Num(),WorldCityCount)) return false;
		const auto Same=Atlas::Generate(Session.View().Towns(),Session.View().Camps(),Seed);
		TestTrue(TEXT("Replay yields identical roads and cities"),M.Provinces.Origins==Same.Origins && M.Provinces.Places==Same.Places && M.Provinces.Routes==Same.Routes);
		Different.Add(M.Cities[Atlas::First].Family);
		TSet<int> Unique,Icons;
		for (int I=0;I<M.Cities.Num();++I)
		{
			const auto& C=M.Cities[I];
			const auto& D=Atlas::Origin(C.Family);
			Unique.Add(C.Family);
			Icons.Add(M.RelicIcon(I));
			TestTrue(TEXT("Relic, magic and defenders travel with family"),M.RelicName(I)==D.Relic && M.SpellName(I)==D.Spell &&
				M.SpellEffect(I)==D.Mastery && C.Name==D.Name && M.Guard(I)==D.Soldiers && M.Works[I].Garrison.Groups()==D.Groups);
			for (const auto& S:M.Works[I].Garrison.Stacks)
				if (S.Count) TestEqual(TEXT("Roster keeps physical location"),S.City,I);
			const auto* Shrine=M.ShrineFor(I);
			TestTrue(TEXT("One shrine for each town"),Shrine && Shrine->Name==D.Sanctuary && (!I || Shrine->Guards>0));
		}
		TestEqual(TEXT("No duplicate city"),Unique.Num(),WorldCityCount);
		TestEqual(TEXT("No colliding relics"),Icons.Num(),WorldCityCount);
		int Full=0;
		for (int I=1;I<=ProvinceCount;++I)
		{
			const auto Area=EProvince(I);
			const auto& Domain=Atlas::Domain(Area);
			const int A=M.Provinces.Slot(Area,0),B=M.Provinces.Slot(Area,1),C=M.Provinces.Slot(Area,2);
			if (!TestTrue(TEXT("Every domain is playable"),A>0 && B>0 && C>0)) return false;
			M.Cities[A].Friendly=M.Cities[B].Friendly=true;
			TestTrue(TEXT("Partial conquest grants no boon"),M.Held(Area)==2 && M.UnionMask()==Full && M.ProvincePrize(C)==&Domain);
			M.Cities[C].Friendly=true;
			TestEqual(TEXT("Control switches on at exactly three"),M.UnionMask(),Full | (1<<I));
			M.Cities[A].Friendly=false;
			TestEqual(TEXT("Losing a keep removes just its own boon"),M.UnionMask(),Full);
			M.Cities[A].Friendly=true;
			Full|=1<<I;
		}
		TestEqual(TEXT("All boons on final defense"),M.UnionMask(),Full);
		const int Last=WorldCityCount-1;
		auto& H=M.Leaders[0];
		H.At=M.Cities[Last].At;
		H.Relics=1u<<Last;
		TestTrue(TEXT("Highest relic bit can be delivered"),M.Offer(0,Last) && !H.Relics && M.Works[Last].Offered);
	}
	TestTrue(TEXT("Monster provinces change slots between seeds"),Different.Num()>1);
	return true;
}

namespace
{
// The same fixture is mirrored to test the defenders as well as liberated creatures.
struct FMonsterScene
{
	FBattlefront Battle;
	bool Left=true;
	int Slots[2]{};
	int Add(int Family,bool Home,int Count,float X,float Y,int Tier=3,bool Enhanced=false)
	{
		const bool Allied=Home==Left;
		FCity City;
		City.Family=Family;
		auto Profile=Family<0 ? FUnitProfile{100,5,80,1500} : City.RealmProfile(Tier);
		Profile.Empowered=Enhanced;
		const int Slot=Slots[int(Allied)]++;
		const int Index=Battle.Units.Num();
		Battle.Units.Add({Allied ? 0 : INDEX_NONE,Tier,Slot,ERaidKind::Raiders,Profile,
			Left ? X : FBattlefront::Length-X,Count*Profile.Health,Y,Count});
		if (Family<0) Battle.Units.Last().Cooldown=20;
		return Index;
	}
	void Fight(float Seconds=.05f,EProvince Province=EProvince::None)
	{
		if (Province!=EProvince::None) Battle.Monsters.Boons|=1<<int(Province);
		Battle.PrepareRanks();
		Battle.Step(Seconds);
	}
	FFrontUnit& operator[](int I) { return Battle.Units[I]; }
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWLegendTest,"EntireWorld.Map.LegendCombat",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWLegendTest::RunTest(const FString& Parameters)
{
	for (bool Left:{true,false})
	{
		for (bool Master:{false,true})
		{
			FMonsterScene Fold{{},Left};
			Fold.Add(7,true,3,420,0,3,Master);
			Fold.Add(-1,false,4,640,0);
			Fold.Add(-1,false,4,1010,220);
			Fold.Fight();
			TestEqual(TEXT("Wider fold reaches diagonal reserve"),(Fold[1].At()-Fold[2].At()).Size()<160.,Master);

			FMonsterScene Tale{{},Left};
			Tale.Add(8,true,4,450,0,3,Master);
			Tale.Add(-1,false,5,700,0);
			Tale.Add(-1,false,5,870,0);
			const int ThreadPower=4*Tale[0].Stats.Attack;
			Tale.Fight();
			TestEqual(TEXT("Thread echoes one wound without a feedback loop"),500-Tale[2].HP,(ThreadPower*(Master ? 55 : 35)+50)/100);
			TestEqual(TEXT("There is no return echo"),500-Tale[1].HP,ThreadPower);

			FMonsterScene House{{},Left};
			House.Add(9,true,4,320,0,3,Master);
			House.Add(-1,true,5,840,0);
			House.Add(-1,false,5,980,0);
			House[1].HP=220;
			House.Fight(.05f,EProvince::Peaks);
			TestEqual(TEXT("Stilt legs swap a wounded ally within reach"),(House[0].At()-House[2].At()).Size()<210.,Master);
			TestEqual(TEXT("Only united player receives a paper stand-in"),House[1].PaperGuard,Master && Left);

			FMonsterScene Harpoon{{},Left};
			Harpoon.Add(10,true,4,300,0,3,Master);
			Harpoon.Add(-1,false,2,1100,0);
			Harpoon.Battle.FightSeconds=1.5f;
			Harpoon.Fight();
			TestTrue(TEXT("The smaller distant stack moves towards the hook"),(Harpoon[0].At()-Harpoon[1].At()).Size()<(Master ? 180 : 390));
			TestTrue(TEXT("Short rope stops at normal reach"),Master || (Harpoon[1].At()-Harpoon[0].At()).Size()>320.);

			FMonsterScene Whale{{},Left};
			Whale.Add(11,true,4,600,0,3,Master);
			Whale.Add(-1,false,5,725,0);
			Whale.Add(-1,false,5,805,90);
			Whale.Fight();
			TestEqual(TEXT("The mouth must contain two victims"),Whale[0].UsedTrait,Master);
			TestEqual(TEXT("Closing the mouth hits a second stack"),Whale[2].HP<500,Master);

			FMonsterScene Sky{{},Left};
			Sky.Add(12,true,4,600,-280,3,Master);
			Sky.Add(-1,false,5,810,280);
			Sky.Add(-1,false,5,900,-280);
			TestEqual(TEXT("Nearest target is across the sky seam"),Sky.Battle.TargetFor(Sky[0]),1);
			const int SkyPower=Sky[0].Stats.Attack*4;
			Sky.Fight();
			TestEqual(TEXT("Only cross-edge fire benefits from mastery"),500-Sky[1].HP,SkyPower*(Master ? 3 : 2)/2);

			FMonsterScene Iron{{},Left};
			Iron.Add(13,true,6,600,0,3,Master);
			Iron.Add(-1,false,5,678,0);
			Iron[1].Cooldown=0;
			Iron[1].Stats.IntervalMs=50;
			Iron[1].Stats.Attack=1;
			Iron.Fight(.3f);
			TestEqual(TEXT("Iron teeth are capped even against rapid hits"),Iron[0].Teeth,Master ? 5 : 3);

			FMonsterScene Lion{{},Left};
			Lion.Add(14,true,5,400,0,3,Master);
			Lion.Add(-1,false,6,640,0);
			Lion.Add(-1,false,6,815,0);
			Lion.Add(-1,false,6,820,170);
			Lion.Fight();
			TestEqual(TEXT("Manticore pierces one body behind its target"),600-Lion[2].HP,(5*Lion[0].Stats.Attack*(Master ? 9 : 6)+5)/10);
			TestEqual(TEXT("Staggered lines evade the spike"),Lion[3].HP,600);

			FMonsterScene Snake{{},Left};
			Snake.Add(15,true,5,620,0,3,Master);
			Snake.Add(-1,false,5,710,0);
			Snake.Add(-1,false,5,650,-155);
			Snake.Add(-1,false,5,650,155);
			Snake[0].HP-=2*Snake[0].Stats.Health;
			Snake.Fight();
			for (int J:{2,3})
				TestEqual(TEXT("Lost bodies grow two heads at most"),500-Snake[J].HP,(3*Snake[0].Stats.Attack*(Master ? 3 : 2)+2)/4);

			FMonsterScene Baku{{},Left};
			Baku.Add(16,true,2,600,0,3,Master);
			Baku.Add(-1,true,4,535,-130);
			Baku.Add(-1,false,6,679,0);
			Baku[2].Cooldown=0;
			Baku.Fight();
			const int Absorbed=Master ? 26 : 16;
			TestEqual(TEXT("Only part of an oversized first hit enters the dream"),2*Baku[0].Stats.Health-Baku[0].HP,30-Absorbed);
			TestEqual(TEXT("The nearby ally carries the dream"),Baku[1].StoredDream,Absorbed);
			Baku[1].Stats.Range=350;
			Baku[1].Cooldown=0;
			const int Old=Baku[2].HP;
			Baku.Battle.Step(.05f);
			TestTrue(TEXT("Dream is spent once on the next strike"),Baku[1].StoredDream==0 && Old-Baku[2].HP==20+Absorbed);

			FMonsterScene Judge{{},Left};
			Judge.Add(17,true,4,610,0,3,Master);
			Judge.Add(-1,false,6,690,0);
			Judge.Add(-1,false,6,610,92);
			Judge[2].HP=250;
			TestEqual(TEXT("Weight changes which target the judge pursues"),Judge.Battle.TargetFor(Judge[0]),Master ? 2 : 1);
			Judge.Fight();
			TestEqual(TEXT("Only the condemned target takes double"),250-Judge[2].HP,Master ? Judge[0].Stats.Attack*8 : 0);

			FMonsterScene Fire{{},Left};
			Fire.Add(18,true,4,505,0,3,Master);
			Fire.Add(-1,false,6,760,0);
			Fire.Add(-1,false,6,760,152);
			Fire[1].Stats.Range=Fire[2].Stats.Range=500;
			Fire.Fight(1.1f);
			TestEqual(TEXT("Fire remains on the ground with a fixed radius"),Fire[2].HP<600,Master);
			Fire.Battle.Step(2.15f);
			TestEqual(TEXT("Fire expires after three pulses"),Fire.Battle.Monsters.Flames.Num(),0);
		}
		FMonsterScene Reverse{{},Left};
		Reverse.Add(10,true,3,300,0);
		Reverse.Add(-1,false,9,1080,0);
		Reverse.Battle.FightSeconds=1.5f;
		const auto Start=Reverse[0].At();
		Reverse.Fight();
		TestTrue(TEXT("A heavy rear guard reels the hook back"),(Start-Reverse[0].At()).Size()>425.);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWJourneyTest,"EntireWorld.Map.LegendJourneys",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWJourneyTest::RunTest(const FString& Parameters)
{
	using D=EDiscovery;
	using A=ERealmIntent;
	using O=FRealmObject;
	using R=ERealmEffect;
	auto* Level=UWorld::FindWorldInPackage(LoadPackage(nullptr,TEXT("/Game/Levels/Frontier"),LOAD_None));
	if (!TestNotNull(TEXT("Frontier"),Level)) return false;
	AEWFrontierBoard* Board=nullptr;
	for (auto Actor:Level->PersistentLevel->Actors)
		if (auto* Found=Cast<AEWFrontierBoard>(Actor)) Board=Found;
	if (!TestNotNull(TEXT("Map generator"),Board)) return false;
	auto* Run=NewObject<UEWRunStateSubsystem>(NewObject<UGameInstance>());
	FSession Session;
	if (!Session.Start(Run,Board->Places,Board->Sites,310,{},ERules::Legions,ELevelSource::Generated)) return false;
	TSet<D> Seen;
	TSet<int> Icons;
	for (int Seed:{310,7,1948,0,654,33,815,143})
	{
		if (!Session.Restart(Seed)) return false;
		FRealm M(Session.View().Towns(),Session.View().Camps(),ERealmStart::NewGame,Seed);
		TSet<D> Here;
		int Estates[WorldCityCount]{};
		for (int I=0;I<M.Sites.Num();++I)
		{
			const auto& S=M.Sites[I];
			if (S.Estate()) ++Estates[M.EstateRegion(S.At)];
			const auto Kind=S.Discovery;
			if (!S.OffersChoice() || Kind<D::Ferry) continue;
			TestFalse(TEXT("Site is unique in this world"),Here.Contains(Kind));
			Here.Add(Kind);
			TestTrue(TEXT("Always on solid ground"),M.Terrain.Dry(S.At,200));
			if (Kind==D::Post) TestTrue(TEXT("The mail coach follows a road"),M.Terrain.Ground(S.At)==ERealmGround::Road);
			if (Kind==D::Hunt) TestTrue(TEXT("Hunting in cover"),M.Terrain.Ground(S.At)==ERealmGround::Forest);
			for (int J=0;J<M.Sites.Num();++J)
			{
				if (J==I) continue;
				TestTrue(TEXT("Keep a usable approach between neighbors"),FRealmGlobe::Distance(S.At,M.Sites[J].At)>=999.9);
				if (Kind==D::Ferry) TestTrue(TEXT("Exit is also reserved"),FRealmGlobe::Distance(S.Landing,M.Sites[J].At)>=999.9);
			}
			if (Seen.Contains(Kind)) continue;
			Seen.Add(Kind);
			auto W=M;
			const FRealmPair Pair{O::Actor(0),O::Site(I)};
			auto& H=W.Leaders[0];
			H.At=S.At;
			H.Movement=4;
			H.Army.Put(0,{0,1,5});
			H.Relics=3;
			W.Works[0].Building=1;
			W.Works[0].BuildLeft=3;
			W.Territory.Reveal(S.At,900);
			TestTrue(TEXT("No remote selection"),W.Interact(Pair,A::Choose,1)==R::None);
			TestTrue(TEXT("Use the normal visit action"),W.Interact(Pair,A::Command)==R::Moving);
			W.Tick(1);
			if (!TestEqual(TEXT("Open two-way visit"),W.EncounterSite,I)) return false;
			const auto Info=W.JourneyChoice(0,I);
			TestFalse(TEXT("Player sees consequence"),Info.Description.IsEmpty());
			auto Alt=W;
			const int Guard=W.Guard(0);
			TestTrue(TEXT("Immediate reward"),W.Interact(Pair,A::Choose,0)==R::Done && !W.Available(I));
			TestTrue(TEXT("No double claim"),W.Interact(Pair,A::Choose,1)==R::None && !H.Equipped(Kind));
			TestTrue(TEXT("Equipment replaces instant effect"),Alt.Interact(Pair,A::Choose,1)==R::Done && Alt.Leaders[0].Equipped(Kind));
			for (const auto* World:{&W,&Alt})
			{
				const auto& Notes=World->Leaders[0].Journal;
				if (!TestTrue(TEXT("Exactly one travel note for the actual visitor"),Notes.Num()==1 &&
					Notes[0].Site==I && Notes[0].Day==World->Round && World->Leaders[1].Journal.IsEmpty())) return false;
				const FString Ending=Stories::Outcome(*World,I);
				TestFalse(TEXT("The chosen ending is readable"),Ending.IsEmpty());
				TestTrue(TEXT("The note preserves the selected branch"),Ending==(World==&W ? Stories::Visit(Kind).Used : Stories::Visit(Kind).Kept));
			}
			TestNotEqual(TEXT("Using and keeping tell different stories"),FString(Stories::Outcome(W,I)),FString(Stories::Outcome(Alt,I)));
			TestEqual(TEXT("Equipment icon"),Alt.RewardIcon,FRealm::GiftIcon(Kind,true));
			Icons.Add(W.RewardIcon);
			Icons.Add(Alt.RewardIcon);
			switch (Kind)
			{
			case D::Ferry:
				TestTrue(TEXT("Ferry crosses the river with four extra steps"),H.At.Equals(S.Landing,.01) && H.Movement==8 &&
					M.Terrain.Dry(S.Landing,200) && FRealmGlobe::Distance(S.Landing,S.At)>1040.);
				break;
			case D::Post:
				TestTrue(TEXT("Mail to friendly keep only"),W.AtCity(0,H.At) && Alt.Works[0].Offered &&
					!Alt.Leaders[0].Carries(0) && Alt.Leaders[0].Carries(1) && !Alt.Works[1].Offered);
				Alt.Liberate(1);
				TestTrue(TEXT("Stamped relic arrives on liberation"),Alt.Works[1].Offered && !Alt.Leaders[0].Carries(1));
				break;
			case D::Hunt:
				TestTrue(TEXT("Four join from forest, preserving their origin"),W.Guard(0)==Guard+4 &&
					W.Works[0].Garrison[Info.Slot].City==Info.Source && Info.Source!=0 && Alt.Guard(0)==Guard);
				break;
			case D::Shelf: TestEqual(TEXT("Book matches the preview"),H.Spells,1<<Info.City); break;
			case D::Light:
				for (const auto& Shrine:W.Sites) if (Shrine.Shrine()) TestTrue(TEXT("Lit shrine"),W.Territory.Known(Shrine.At));
				TestEqual(TEXT("Lantern sight"),Alt.Leaders[0].Sight(),3300);
				break;
			case D::Anvil: TestTrue(TEXT("No hidden conversion"),H.Army[0].Tier==2 && H.Army[0].Count==5 && Alt.Leaders[0].Army[0].Tier==1); break;
			case D::Sleep: TestTrue(TEXT("One night bought"),H.SecondLife && !Alt.Leaders[0].SecondLife); break;
			case D::Orchard:
				TestTrue(TEXT("Construction without extra economic turns"),W.Works[0].BuildLeft==1 && Alt.Works[0].BuildLeft==3 && W.Round==Alt.Round);
				Alt.Leaders[0].At=Alt.Cities[0].At;
				Alt.Visit(0,0);
				TestEqual(TEXT("Frost apple ripens at first rest"),Alt.Works[0].BuildLeft,2);
				break;
			default: break;
			}
		}
		for (int N:Estates) TestEqual(TEXT("Eight estates around each keep"),N,8);
		TestTrue(TEXT("Regional and roaming choices"),Here.Num()==FRealm::JourneyCount && Here.Contains(D::Post));
	}
	TestEqual(TEXT("All eight places available across seeds"),Seen.Num(),FRealm::JourneyCount);
	TestEqual(TEXT("Distinct equipment and site icons"),Icons.Num(),2*FRealm::JourneyCount);
	return true;
}
#endif
