// Copyright (c) 2026 GregOrigin. SPDX-License-Identifier: MIT

using UnrealBuildTool;

public class LocalVault : ModuleRules
{
	public LocalVault(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"UnrealEd",
			"EditorSubsystem",
			"DeveloperSettings",
			"Slate",
			"SlateCore"
		});

		PrivateDependencyModuleNames.AddRange(new[]
		{
			"ToolMenus",
			"InputCore",
			"WorkspaceMenuStructure",
			"Json",
			"JsonUtilities",
			"Projects",
			"DesktopPlatform",
			"Settings",
			"ApplicationCore"
		});
	}
}
