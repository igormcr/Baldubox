// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class RulesCore : ModuleRules
{
	public RulesCore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Módulo puro: sem UE, sem floating point, sem relógio.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
		});
	}
}
