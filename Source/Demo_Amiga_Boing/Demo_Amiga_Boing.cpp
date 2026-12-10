// Copyright Epic Games, Inc. All Rights Reserved.

// Register the runtime module. Unreal discovers the map-scoped gameplay subsystem
// in this module through reflection when it initializes the world.
#include "Demo_Amiga_Boing.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_PRIMARY_GAME_MODULE( FDefaultGameModuleImpl, Demo_Amiga_Boing, "Demo_Amiga_Boing" );
