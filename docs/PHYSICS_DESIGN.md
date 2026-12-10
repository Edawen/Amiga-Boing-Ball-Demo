# Boing physics design

Edward Teach Computing. Copyright © 2026 Edward Teach Computing. All rights reserved.

`Boing::Simulation` owns the position, velocity, angular pose, simulation clock and per-face contact counts. The solver uses the C++ standard library and shares its production sources with the standalone regression runner. `UBoingWorldSubsystem` resolves the authored mesh once in the playing copy of the Boing map. It makes the mesh movable, disables Chaos simulation and component collision, and applies the analytical pose. The room dimensions, mesh scale, pivot, UVs, material assignments, and light actors come from the accepted map. Editor worlds never bind the simulation.

| Setting | Default |
| --- | --- |
| Interior dimensions | 1219.2 cm on each axis |
| Sphere radius | 121.92 cm |
| Downward gravity | 980 cm/s² |
| Initial center | (0, 0, 400) cm |
| Initial velocity | (400, 220, 1200) cm/s |
| Normal restitution | 1.0 |
| Linear and angular damping | 0 |
| World-space angular velocity | (0.9, 1.7, 0.45) rad/s |

The proposed vertical speed of 900 cm/s has an unobstructed apex of 813.27 cm, below the 1097.28 cm ceiling contact height. An initial speed of 1200 cm/s yields an unobstructed apex of 1134.69 cm. The native soak verifies repeated ceiling contacts with this adjustment. Live gameplay evaluation remains tracked in the acceptance checklist.

To override simulation parameters for development, add `[/Script/Demo_Amiga_Boing.BoingWorldSubsystem]` to `Config/DefaultGame.ini`. Use `RoomSize`, `BallRadius`, `Gravity`, `InitialPosition`, `InitialVelocity`, `Restitution`, and `AngularVelocity`. Vector values use Unreal's `(X=…,Y=…,Z=…)` syntax. Keep the room and radius settings consistent with the authored geometry. Restart gameplay after changing settings. Reset rejects nonfinite settings, out-of-range restitution, invalid room or radius, negative gravity and starting positions outside the center bounds.

The gameplay camera preserves the authored heading, pitch, lens and aspect ratio. At gameplay startup, the subsystem projects the center envelope against the side planes of the fixed camera frustum. The extreme of each plane equation occurs at a corner of that envelope. The runtime camera retreats along its optical axis by the largest required distance, with a 2 cm margin beyond the sphere radius. The authored camera pose is preserved in the editor. The pawn-free [Boing GameMode](ARCHITECTURE.md#player-startup-and-camera-ownership) preserves the authored Player 0 camera selection. The [PIE probe](../tools/verify_boing_pie.py) checks the live camera planes against the complete sphere envelope.

See [collision detection](COLLISION_DETECTION.md), [simulation timing](SIMULATION_TIMING.md), and [ball rotation](BALL_ROTATION.md).
