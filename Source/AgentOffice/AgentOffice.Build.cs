// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

using UnrealBuildTool;

public class AgentOffice : ModuleRules
{
	public AgentOffice(ReadOnlyTargetRules Target) : base(Target)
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
			"Slate",
			"SlateCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { "HTTP", "Json" });

		PublicIncludePaths.AddRange(new string[] {
			"AgentOffice",
			"AgentOffice/Variant_Platforming",
			"AgentOffice/Variant_Platforming/Animation",
			"AgentOffice/Variant_Combat",
			"AgentOffice/Variant_Combat/AI",
			"AgentOffice/Variant_Combat/Animation",
			"AgentOffice/Variant_Combat/Gameplay",
			"AgentOffice/Variant_Combat/Interfaces",
			"AgentOffice/Variant_Combat/UI",
			"AgentOffice/Variant_SideScrolling",
			"AgentOffice/Variant_SideScrolling/AI",
			"AgentOffice/Variant_SideScrolling/Gameplay",
			"AgentOffice/Variant_SideScrolling/Interfaces",
			"AgentOffice/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
