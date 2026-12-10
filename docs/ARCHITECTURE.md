# Architecture

Edward Teach Computing — Copyright © 2026 Edward Teach Computing. All rights reserved.

## Owners

| Owner | Responsibility |
| --- | --- |
| `/Game/Boing/Maps/L_Boing` | Static actor transforms, material assignments, camera, lights |
| `/Game/Boing/Materials/M_RoomGrid` | White base color and procedural gray UV grid |
| `/Game/Boing/Materials/M_TemporaryBall` | Matte red temporary sphere |
| [tools/boing_scene.py](../tools/boing_scene.py) | Rebuild material graphs and configure selected actor components in the open Boing level |
| `Source/Demo_Amiga_Boing/` | Existing stock runtime module; no v0.1.0 gameplay classes |
| `Unreal-Remote-CLI-v1.0.0/` | Supplemental editor automation, screenshots, PIE, qualification |

The Python module has one guarded entry point, `main()`. `require_asset()` fails on missing assets; `actors_by_label()` indexes the current level; `build_grid_material()` and `build_ball_material()` own material graph construction; `configure_meshes()`, `configure_lighting()`, and `configure_camera()` own component settings. Their docstrings explain each function and material decision. The stock C++ `FDefaultGameModuleImpl` has no project gameplay methods; target and module rule classes only configure Unreal builds.

The script requires the native MCP authored actor labels and assets to exist. It verifies the active map before changes. It clears and recreates only the two Boing material graphs, then saves those assets. The map itself is saved separately through the CLI. This separates authored content from the editor automation source and avoids modifying MCP fixtures.
