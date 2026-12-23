// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class BalduboxEditorTarget : TargetRules
{
	public BalduboxEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("Baldubox");
	}
}
