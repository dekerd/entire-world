#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EW/Runtime/BVGameModeBase.h"
#include "EW/Orders/BVPlayerController.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWStartMap, "EntireWorld.Map.Startup",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-STARTMAP
bool FEWStartMap::RunTest(const FString& Parameters)
{
	const UWorld* Loaded = nullptr;
	for (const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		if (Context.WorldType == EWorldType::Editor)
		{
			Loaded = Context.World();
			break;
		}
	}
	if (!TestNotNull(TEXT("Editor world"), Loaded)) return false;
	TestEqual(TEXT("Startup level"), Loaded->GetOutermost()->GetName(), FString(TEXT("/Game/Levels/StartMap")));
	UClass* Mode = LoadClass<ABVGameModeBase>(nullptr, TEXT("/Game/5-GameCore/BP_GameMode.BP_GameMode_C"));
	UClass* Controller = LoadClass<ABVPlayerController>(nullptr, TEXT("/Game/5-GameCore/BP_PlayerController.BP_PlayerController_C"));
	TestNotNull(TEXT("Existing BV game mode Blueprint"), Mode);
	TestNotNull(TEXT("Existing BV player controller Blueprint"), Controller);
	return true;
}
#endif
