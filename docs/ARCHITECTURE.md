# Architecture

See the [performance architecture](PERFORMANCE_ARCHITECTURE.md) for the runtime profiling boundaries and Windows audio callback configuration.

Edward Teach Computing — Copyright © 2026 Edward Teach Computing. All rights reserved.

## Owners

| Owner | Responsibility |
| --- | --- |
| `/Game/Boing/Maps/L_Boing` | Static actor transforms, material assignments, camera, lights |
| `/Game/Boing/Materials/M_RoomGrid` | White base color and procedural gray UV grid |
| `/Game/Boing/Materials/M_BoingBall_Checkerboard` | Red-and-white UV checkerboard on the approved sphere |
| [tools/boing_scene.py](../tools/boing_scene.py) | Rebuild material graphs and configure selected actor components in the open Boing level |
| `BoingSimulation.h` and `BoingSimulation.cpp` | Engine-independent position, collision, rotation, and clock |
| `ABoingGameMode` | Pawn-free startup for the Boing demonstration |
| `UBoingWorldSubsystem` | Gameplay world lifecycle, pose presentation, camera fit, and runtime evidence |
| `Boing::Playback` | Pause, rate, reset and fixed-step scheduling around the qualified solver |
| Camera profile and scene presentation | [Advanced projection, stable-ID following and room cutaways](CAMERA_ARCHITECTURE.md) |
| `FBoingDemoSettings` | Validated versioned user preferences and key mapping |
| `FBoingPresetLibrary` | Named component records, working configuration, linked demonstration resolution, migration and atomic library persistence |
| `FBoingRendering` | World-local light, floor reflection and Lumen profile changes |
| `FBoingControls`, `FBoingInput`, `SBoingPanel` | Local viewport lifecycle, focus-scoped input and Slate interface |
| `Unreal-Remote-CLI-v1.0.0/` | Supplemental editor automation, screenshots, PIE, qualification |

The Python module has one guarded entry point, `main()`. `require_asset()` fails on missing assets. `actors_by_label()` indexes the current level. `build_grid_material()` and `build_ball_material()` own material graph construction. `configure_meshes()`, `configure_lighting()`, and `configure_camera()` own authored component settings. Their docstrings explain each function and material decision. Unreal discovers the C++ subsystem through reflection without a separate level actor or a change to the accepted map package.

See [rendering architecture](RENDERING_ARCHITECTURE.md) for v0.4.0 scene authoring, floor materials and PIE-only renderer diagnostics.

## Player startup and camera ownership

Unreal creates an `AGameModeBase` for the playing world. The GameMode sets the player startup policy, including the controller and pawn classes. A `PlayerController` owns the local view and can possess a `Pawn` when a game needs a player-controlled actor. Boing runs autonomously in `UBoingWorldSubsystem`, so it needs a controller for the view and no possessed actor.

The earlier `GameModeBase` path spawned `DefaultPawn_0` with a visible Engine Sphere at `BoingPlayerStart`. The authored camera originally occupied the same location. Fitting the movement envelope moved the PIE camera back and exposed the pawn in front of the ball's path.

`ABoingGameMode` keeps Unreal's standard `PlayerController`. It starts the controller as a viewer and clears both `DefaultPawnClass` and `SpectatorClass`, so neither startup path creates a pawn. `Config/DefaultEngine.ini` uses Unreal's `GameModeMapPrefixes` rule with the reserved `L_Boing` map-name prefix. MCP fixture maps use different names and retain the existing default mode. A future map beginning with `L_Boing` will also select this mode.

The authored `BoingCamera` auto-activates for Player 0 and becomes the controller's deterministic view target. The world subsystem fits that camera in the gameplay copy to keep the complete sphere inside its frustum. The map package retains the authored transform. See [physics design](PHYSICS_DESIGN.md) for the movement envelope and camera adjustment. [Unreal GameMode and map selection](https://dev.epicgames.com/documentation/en-us/unreal-engine/game-mode-and-game-state-in-unreal-engine?application_version=5.8)


The script requires the native MCP authored actor labels and assets to exist. It verifies the active map before changes. It clears and recreates only the two Boing material graphs, then saves those assets. The map itself is saved separately through the CLI. This separates authored content from the editor automation source and avoids modifying MCP fixtures.

In v0.5.0, the world subsystem alone presents poses, observes the collision envelope and gathers diagnostic data. The UI calls the world adapter and reads its preferences and cached diagnostics. The solver remains engine-independent. See [demonstration controls](DEMONSTRATION_CONTROLS.md) and [settings](SETTINGS.md).

In v0.6.0, the analytical solver optionally exposes collision observations and the fixed-step driver publishes the committed batch. The per-world audio adapter owns voices and the Slate panel owns user preferences. See the [audio architecture](AUDIO_ARCHITECTURE.md).
