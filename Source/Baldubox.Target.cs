// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class BalduboxTarget : TargetRules
{
	public BalduboxTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("Baldubox");
	}
}
