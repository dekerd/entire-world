// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class EntireWorld : ModuleRules
{
	public EntireWorld(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		bEnableExceptions = true;
		// UnrealBuildTool discards missing include paths before the project pre-build generates its headers.
		var Contracts = System.IO.Directory.CreateDirectory(System.IO.Path.Combine(ModuleDirectory, "..", "..", "Intermediate", "Blueprint"));
		PrivateIncludePaths.Add(Contracts.FullName);
	
		PublicDependencyModuleNames.AddRange(new string[] {
			"Core", "CoreUObject", "Engine", "InputCore",
			"EnhancedInput", "NavigationSystem", "AIModule",
			"GameplayTasks", "GameplayAbilities", "GameplayTags",
			"UMG", "Niagara", "NiagaraCore", "CascadeRuntime",
			"DeveloperSettings", "Foliage"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore", "RenderCore", "ImageCore" });
		
		RuntimeDependencies.Add("$(ProjectDir)/Resources/Realm/field.png", StagedFileType.UFS);
		RuntimeDependencies.Add("$(ProjectDir)/Resources/Realm/Atlas/*.png", StagedFileType.UFS);
		RuntimeDependencies.Add("$(ProjectDir)/Resources/Realm/Cities/*.png", StagedFileType.UFS);
		RuntimeDependencies.Add("$(ProjectDir)/Resources/Realm/Heroes/*.png", StagedFileType.UFS);

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
