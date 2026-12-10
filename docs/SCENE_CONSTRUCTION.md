# Scene construction

Edward Teach Computing — Copyright © 2026 Edward Teach Computing. All rights reserved.

## Coordinates and dimensions

Unreal units are centimeters. X runs left to right, Y runs from the open front toward the back wall, and Z runs upward. The room interior spans X = −609.6 to 609.6, Y = −609.6 to 609.6, and Z = 0 to 1219.2. Thus each interior dimension is 1219.2 cm. The front at Y = −609.6 is intentionally open.

Five 100 cm Engine cubes form 2 cm thick surfaces. The floor top is Z = 0, the ceiling bottom is Z = 1219.2, and the back wall inner face is Y = 609.6. Side wall inner faces are X = ±609.6. The surface scales are 12.192 along the full-length axes and 0.02 through the thickness. The generated 100 cm sphere uses scale 2.4384 for a 243.84 cm diameter. Its center is (0, 0, 400) cm.

## Materials

`M_RoomGrid` divides world position by 60.96 cm and masks the surface-normal axis. It measures the distance to the nearest cell boundary and smooths the matte gray lines with screen derivatives. `M_BoingBall_Checkerboard` uses the sphere's own UVs and derivative-smoothed checker waves. Both materials are procedural.

## Camera and light

`BoingCamera` is at (0, −1300, 650), yaw 90°, pitch −6°, with an 18 mm lens and 16:9 framing. It auto-activates for Player 0 in PIE. See [lighting](LIGHTING.md) for the key, fill, SkyLight and post-process settings.

These values describe the saved editor level. The v0.3.0 gameplay copy computes a one-time camera retreat and enables movement on the existing ball component. See [physics design](PHYSICS_DESIGN.md).

## Empty-map reconstruction

In a disposable project copy, create and open an empty `/Game/Boing/Maps/L_Boing`. Load `tools/boing_scene.py` as a module in Unreal Editor Python and call `reconstruct_empty_level()`. It rejects other levels and populated maps, resolves the Engine cube, creates the missing materials and procedural sphere package, then spawns, configures and saves the scene. Running the script directly configures an existing Boing scene.

The verification run redirected the four package paths to a fresh `/Game/BoingAcceptanceV020` namespace. It started with an empty map and generated all 12 actors, both materials and the mesh, then saved and reloaded the result. SHA-256 hashes of the development Boing assets and MCP fixtures matched before and after reconstruction.
