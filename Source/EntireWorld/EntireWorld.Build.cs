// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class EntireWorld : ModuleRules
{
	public EntireWorld(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		bEnableExceptions = true;
		// UBT discards a missing include directory before the project's PreBuildSteps
		// generate the headers. Keep that path on the very first compile too.
		var generatedHeaders = System.IO.Path.Combine(ModuleDirectory, "..", "..", "Intermediate", "Blueprint");
		System.IO.Directory.CreateDirectory(generatedHeaders);
		PrivateIncludePaths.Add(generatedHeaders);
	
		PublicDependencyModuleNames.AddRange(new string[] {
			"Core", "CoreUObject", "Engine", "InputCore",
			"EnhancedInput", "NavigationSystem", "AIModule",
			"GameplayTasks", "GameplayAbilities", "GameplayTags",
			"UMG", "Niagara", "NiagaraCore", "CascadeRuntime",
			"DeveloperSettings", "Foliage"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore", "RenderCore" });
		
		RuntimeDependencies.Add("$(ProjectDir)/Resources/Realm/field.png", StagedFileType.UFS);
		RuntimeDependencies.Add("$(ProjectDir)/Resources/Realm/Atlas/*.png", StagedFileType.UFS);
		RuntimeDependencies.Add("$(ProjectDir)/Resources/Realm/Heroes/*.png", StagedFileType.UFS);

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
