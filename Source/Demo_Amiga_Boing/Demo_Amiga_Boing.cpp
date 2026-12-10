// Copyright Epic Games, Inc. All Rights Reserved.

// Register the stock Unreal runtime module. Keeping scene construction in
// /Game/Boing avoids introducing gameplay behavior before the next release.
#include "Demo_Amiga_Boing.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_PRIMARY_GAME_MODULE( FDefaultGameModuleImpl, Demo_Amiga_Boing, "Demo_Amiga_Boing" );
