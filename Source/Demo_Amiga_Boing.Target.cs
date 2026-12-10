// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

/// <summary>Build target for the existing game runtime.</summary>
public class Demo_Amiga_BoingTarget : TargetRules
{
	/// <summary>Uses UE 5.8 include ordering and the project runtime module.</summary>
	public Demo_Amiga_BoingTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("Demo_Amiga_Boing");
	}
}
