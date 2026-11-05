// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Project7 : ModuleRules
{
	public Project7(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"Project7",
			"Project7/Variant_Platforming",
			"Project7/Variant_Platforming/Animation",
			"Project7/Variant_Combat",
			"Project7/Variant_Combat/AI",
			"Project7/Variant_Combat/Animation",
			"Project7/Variant_Combat/Gameplay",
			"Project7/Variant_Combat/Interfaces",
			"Project7/Variant_Combat/UI",
			"Project7/Variant_SideScrolling",
			"Project7/Variant_SideScrolling/AI",
			"Project7/Variant_SideScrolling/Gameplay",
			"Project7/Variant_SideScrolling/Interfaces",
			"Project7/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
