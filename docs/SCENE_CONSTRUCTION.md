# Scene construction

Edward Teach Computing — Copyright © 2026 Edward Teach Computing. All rights reserved.

## Coordinates and dimensions

Unreal units are centimeters. X runs left to right, Y runs from the open front toward the back wall, and Z runs upward. The room interior spans X = −609.6 to 609.6, Y = −609.6 to 609.6, and Z = 0 to 1219.2. Thus each interior dimension is 1219.2 cm. The front at Y = −609.6 is intentionally open.

Five 100 cm Engine cubes form 2 cm thick surfaces. The floor top is Z = 0; the ceiling bottom is Z = 1219.2. The back wall inner face is Y = 609.6. Side wall inner faces are X = ±609.6. Mesh scales are 12.192 on full length axes and 0.02 on thickness axes. The sphere uses an Engine 100 cm sphere scaled uniformly by 2.4384, giving 243.84 cm diameter; its center is (0, 200, 400).

## Materials

`M_RoomGrid` uses a TextureCoordinate node and one Custom HLSL expression. Each cube face spans UV 0–1, so multiplying UV by 20 creates 20 cells over 1219.2 cm: 60.96 cm per cell. The expression computes distance to the nearest UV cell boundary, blends a gray line into a white base, and requires no texture. `M_TemporaryBall` uses a constant red base color and 0.72 roughness. The materials have no animation or time input.

## Camera and light

`BoingCamera` is a CineCameraActor at (0, −1300, 650), yaw 90°, pitch −6°, focal length 23.4 mm, 16:9 aspect. It auto activates for Player 0 in PIE. Its position lies outside the front opening. A key RectLight uses 9000 intensity, 500 × 400 cm source, and 2600 cm attenuation; a 4500 intensity, 350 × 300 cm fill light does not cast a second shadow. Both are neutral white. A SkyLight uses 0.6 intensity. An unbound post process volume is present. The project config already enables Lumen GI and reflections and virtual shadow maps; no renderer setting was changed for this release.
