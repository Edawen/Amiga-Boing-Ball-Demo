// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

/// <summary>
/// Runtime dependencies for the authored scene and the Boing world subsystem.
/// The analytical simulation uses the standard C++ library.
/// </summary>
public class Demo_Amiga_Boing : ModuleRules
{
	/// <summary>Configures explicit/shared precompiled headers and engine modules.</summary>
	public Demo_Amiga_Boing(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput" });

		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore", "Json", "RHI", "RenderCore", "EngineSettings", "CinematicCamera", "ApplicationCore" });
		RuntimeDependencies.Add("$(ProjectDir)/etc-identity.json", StagedFileType.NonUFS);

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });
		
		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
