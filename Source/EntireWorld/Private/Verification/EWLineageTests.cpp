#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "EW/Frontier/EWRealmAtlas.h"
#include "EW/Frontier/EWRealmLineage.h"

using namespace EW::Frontier;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWLineageTest,"EntireWorld.Map.LegendLines",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWLineageTest::RunTest(const FString& Parameters)
{
	using namespace Lineage;
	TSet<FString> Names,Landmarks,Abilities,Combos;
	for (int Family=0;Family<Atlas::End;++Family)
	{
		const int Start=Names.Num();
		TestTrue(TEXT("The city asks a question"),*Question(Family)!=0);
		for (int Tier=1;Tier<=2;++Tier)
		{
			const FString Native=Name(Family,Tier,-1);
			Names.Add(Native);
			TestTrue(TEXT("Native unit and attack"),!Native.IsEmpty() && !Skill(Family,Tier,-1).IsEmpty() && !Effect(Family,Tier,-1).IsEmpty());
			for (int S : DisplayOrder)
			{
				TestEqual(TEXT("Both native forms stay unaligned"),Bound(Tier,S),-1);
				TestEqual(TEXT("Building a shrine does not rename a recruit"),Name(Family,Tier,S),Native);
				TestEqual(TEXT("A school does not change a native skill"),Skill(Family,Tier,S),Skill(Family,Tier,-1));
			}
		}
		for (int S : DisplayOrder)
		{
			const auto* Branch=Path(Family,S);
			if (!TestNotNull(TEXT("Each school is selectable"),Branch)) return false;
			TestTrue(TEXT("Every branch has a story, condition and an ark"),*Branch->Story && *Condition(Branch->When) && *Branch->Ark);
			Landmarks.Add(Landmark(Family,S));
			Abilities.Add(Skill(Family,3,S));
			FString Sequence=Condition(Branch->When);
			FString Previous;
			TSet<FString> Unique;
			for (int Tier=3;Tier<=5;++Tier)
			{
				const FString UnitName=Name(Family,Tier,S);
				const FString New=Step(Family,Tier,S);
				const FString Full=Effect(Family,Tier,S);
				TestTrue(TEXT("No generic name after the fork"),!UnitName.IsEmpty() && !Skill(Family,Tier,S).IsEmpty());
				TestTrue(TEXT("Each upgrade adds to the previous effect"),!New.IsEmpty() && (Tier==3 || Full.StartsWith(Previous)) && Full.EndsWith(New));
				Names.Add(UnitName);
				Unique.Add(New);
				Sequence+=New;
				Previous=Full;
			}
			TestEqual(TEXT("Three distinct unlocks"),Unique.Num(),3);
			Combos.Add(Sequence);
		}
		TestEqual(Atlas::Origin(Family).Name,Names.Num()-Start,14);
	}
	TestEqual(TEXT("Unique landmark per ending"),Landmarks.Num(),4*Atlas::End);
	TestEqual(TEXT("Unique skill per branch"),Abilities.Num(),4*Atlas::End);
	TestEqual(TEXT("No duplicated battle sequence"),Combos.Num(),4*Atlas::End);
	TestTrue(TEXT("No fifth path or generic legendary"),Path(-1,0)==nullptr && Path(0,4)==nullptr && Name(0,5,-1).IsEmpty() && Landmark(0,-1).IsEmpty());
	TestEqual(TEXT("Faith keeps the story of the empty shield"),Name(0,5,1),FString(TEXT("태양 성기사")));
	TestEqual(TEXT("Ancient flight follows the horizon"),Name(12,5,3),FString(TEXT("천해곤붕")));
	return true;
}

#endif
