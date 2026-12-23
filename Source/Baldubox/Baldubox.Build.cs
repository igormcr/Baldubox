// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Baldubox : ModuleRules
{
	public Baldubox(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// O smoke da ponte UE <-> RulesCore é opcional (§2.6). Ative com
		// PublicDefinitions.Add("WITH_BALDUBOX_SMOKE_TEST=1") numa build de verificação.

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
