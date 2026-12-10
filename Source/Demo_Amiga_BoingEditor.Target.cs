// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

/// <summary>Build target for the Unreal Editor project configuration.</summary>
public class Demo_Amiga_BoingEditorTarget : TargetRules
{
	/// <summary>Loads the project runtime module into the UE 5.8 editor.</summary>
	public Demo_Amiga_BoingEditorTarget( TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("Demo_Amiga_Boing");
	}
}
