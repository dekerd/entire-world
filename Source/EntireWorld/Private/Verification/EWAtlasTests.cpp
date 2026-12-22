#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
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
	const auto West=Atlas::Choose(ERealmRegion::West,310);
	TestEqual(TEXT("Historic opening stays small"),West.Size(),3);
	TSet<int> Origins;
	TSet<FString> Names;
	for (int Seed=0;Seed<24;++Seed)
	{
		const auto P=Atlas::Choose(ERealmRegion::Atlas,Seed);
		const auto Same=Atlas::Choose(ERealmRegion::Atlas,Seed);
		TestTrue(TEXT("Two different regions, repeatable selection"),P.Left!=P.Right && Same.Left==P.Left && Same.Right==P.Right);
		for (int I=1;I<P.Size();++I) Origins.Add(P.OriginAt(I));
		const auto Mix=Atlas::Choose(ERealmRegion::World,Seed);
		TestTrue(TEXT("One old and one monster province"),(Mix.OriginAt(1)>=Atlas::First)!=(Mix.OriginAt(2)>=Atlas::First));
	}
	if (!TestEqual(TEXT("All lineages can appear"),Origins.Num(),Atlas::Count)) return false;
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
	for (auto Mode:{ERealmRegion::Crown,ERealmRegion::Atlas,ERealmRegion::World})
	{
		FRealm M(Session.View().Towns(),Session.View().Camps(),ERealmStart::NewGame,310,Mode);
		if (!TestEqual(TEXT("Seven cities, including the home keep"),M.Cities.Num(),7)) return false;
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
		TestEqual(TEXT("No duplicate city"),Unique.Num(),7);
		TestEqual(TEXT("No colliding relics"),Icons.Num(),7);
		M.Cities[1].Friendly=M.Cities[4].Friendly=true;
		TestTrue(TEXT("Partial conquest grants no boon"),M.Held(M.Provinces.Left)==2 && !M.UnionMask());
		M.Cities[3].Friendly=true;
		const int LeftMask=1<<int(M.Provinces.Left);
		TestEqual(TEXT("Control switches on at exactly three"),M.UnionMask(),LeftMask);
		M.Cities[1].Friendly=false;
		TestEqual(TEXT("Losing a keep removes the boon"),M.UnionMask(),0);
		for (auto& City:M.Cities) City.Friendly=true;
		TestEqual(TEXT("Both boons on final defense"),M.UnionMask(),LeftMask | (1<<int(M.Provinces.Right)));
	}
	return true;
}
#endif
