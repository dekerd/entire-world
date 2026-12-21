// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class EntireWorld : ModuleRules
{
	public EntireWorld(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		bEnableExceptions = true;
		PrivateIncludePaths.Add(System.IO.Path.Combine(ModuleDirectory, "..", "..", "Intermediate", "Blueprint"));
	
		PublicDependencyModuleNames.AddRange(new string[] {
			"Core", "CoreUObject", "Engine", "InputCore",
			"EnhancedInput", "NavigationSystem", "AIModule",
			"GameplayTasks", "GameplayAbilities", "GameplayTags",
			"UMG", "Niagara", "NiagaraCore", "CascadeRuntime",
			"DeveloperSettings", "Foliage"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore", "RenderCore" });
		
		foreach (string Art in new[] { "valley.png", "field.png" })
			RuntimeDependencies.Add("$(ProjectDir)/Resources/Realm/" + Art, StagedFileType.UFS);

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
