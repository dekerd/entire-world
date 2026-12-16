#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "UObject/CoreRedirects.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "EW/Runtime/EWGameModeBase.h"
#include "EW/Orders/EWPlayerController.h"
#include "EW/Contracts/EWPlayerPorts.h"
#include "EW/Contracts/EWUnitInterface.h"
#include "EW/Contracts/EWCombatTargetInterface.h"
#include "EW/Forces/EWUnitBase.h"
#include "EW/City/EWCityBase.h"
#include "EW/Hero/EWHero.h"
#include "EW/Forces/EWUnitData.h"
#include "EW/Hud/EWMainHUDWidget.h"
#include "EW/Construction/EWConstructionSite.h"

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
	UClass* Mode = LoadClass<AEWGameModeBase>(nullptr, TEXT("/Game/5-GameCore/BP_GameMode.BP_GameMode_C"));
	UClass* Controller = LoadClass<AEWPlayerController>(nullptr, TEXT("/Game/5-GameCore/BP_PlayerController.BP_PlayerController_C"));
	TestNotNull(TEXT("Existing game mode Blueprint"), Mode);
	if (!TestNotNull(TEXT("Existing player controller Blueprint"), Controller)) return false;
	const UObject* Defaults = Controller->GetDefaultObject();
	TestNotNull(TEXT("Viewer"), Cast<IEWPlayerView>(Defaults));
	TestNotNull(TEXT("World events"), Cast<IEWWorldEvents>(Defaults));
	TestNotNull(TEXT("Menu actions"), Cast<IEWMenuActions>(Defaults));
	const AEWUnitBase* Unit = GetDefault<AEWUnitBase>();
	TestNotNull(TEXT("Unit navigation"), Cast<IEWUnitNavigation>(Unit));
	TestNotNull(TEXT("Unit animation"), Cast<IEWUnitAnimation>(Unit));
	const AEWCityBase* City = GetDefault<AEWCityBase>();
	TestNotNull(TEXT("Inherited combat target"), Cast<IEWCombatTargetInterface>(City));
	TestFalse(TEXT("Missing building is never valid"), City->CanCommission(City->GetGenericTeamId(), nullptr));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWScriptMigration, "EntireWorld.Map.ScriptMigration",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-STARTMAP
bool FEWScriptMigration::RunTest(const FString& Parameters)
{
	TArray<FString> Entries;
	if (!TestTrue(TEXT("Read project redirects"), FFileHelper::LoadFileToStringArray(
		Entries, *(FPaths::ProjectConfigDir() / TEXT("DefaultEngine.ini"))))) return false;
	const auto CheckPaths = [this, &Entries](const TCHAR* Key, ECoreRedirectFlags Type, UClass* Kind)
	{
		const FString Prefix = FString(TEXT("+")) + Key + TEXT("=");
		int32 Checked = 0;
		for (const FString& Entry : Entries)
		{
			if (!Entry.StartsWith(Prefix)) continue;
			FString From, To;
			if (!FParse::Value(*Entry, TEXT("OldName="), From) ||
				!From.StartsWith(TEXT("/Script/brain_in_a_vat."))) continue;
			if (!TestTrue(TEXT("Target path"), FParse::Value(*Entry, TEXT("NewName="), To))) continue;
			const auto Name = FCoreRedirects::GetRedirectedName(Type, FCoreRedirectObjectName(From));
			TestEqual(*From, Name.ToString(), To);
			const UObject* Target = FindObject<UObject>(nullptr, *To);
			TestTrue(*To, Target && Target->IsA(Kind));
			++Checked;
		}
		TestTrue(Key, Checked > 0);
	};
	CheckPaths(TEXT("ClassRedirects"), ECoreRedirectFlags::Type_Class, UClass::StaticClass());
	CheckPaths(TEXT("StructRedirects"), ECoreRedirectFlags::Type_Struct, UScriptStruct::StaticClass());
	CheckPaths(TEXT("EnumRedirects"), ECoreRedirectFlags::Type_Enum, UEnum::StaticClass());
	CheckPaths(TEXT("FunctionRedirects"), ECoreRedirectFlags::Type_Function, UFunction::StaticClass());
	TestNotNull(TEXT("Former Autobot parent"), LoadClass<AEWUnitBase>(nullptr,
		TEXT("/Game/1-Units/StoneGolem/BP_StoneGolem.BP_StoneGolem_C")));
	TestNotNull(TEXT("Existing unit data"), LoadObject<UEWUnitData>(nullptr,
		TEXT("/Game/1-Units/StoneGolem/DA_StoneGolem.DA_StoneGolem")));
	TestNotNull(TEXT("Hero parent"), LoadClass<AEWHero>(nullptr,
		TEXT("/Game/4-Character/Wingman/BP_PlayerWingman.BP_PlayerWingman_C")));
	TestNotNull(TEXT("Construction site parent"), LoadClass<AEWConstructionSite>(nullptr,
		TEXT("/Game/2-Building/BP_ConstructionSite.BP_ConstructionSite_C")));
	TestNotNull(TEXT("Main HUD parent"), LoadClass<UEWMainHUDWidget>(nullptr,
		TEXT("/Game/3-Widgets/WBP_MainHUD.WBP_MainHUD_C")));
	FSoftClassPath Legacy(TEXT("/Script/brain_in_a_vat.BVUnitBase"));
	TestTrue(TEXT("Resolve legacy soft path"), Legacy.FixupCoreRedirects());
	TestEqual(TEXT("Legacy class path"), Legacy.TryLoadClass<AActor>(), AEWUnitBase::StaticClass());
	return true;
}
#endif
