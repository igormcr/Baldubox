// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Baldubox : ModuleRules
{
	public Baldubox(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"RulesCore",
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
		});
	}
}
