# Physics telemetry

The lower-right **Physics telemetry** panel shows simulated seconds and the observed sphere’s name and stable instance ID. The panel groups ball energy, system energy, momentum, and contact counters and places the trajectory legend on separate lines. Choose an individual sphere in Visualization to read its values, or select All to draw eligible annotations for every sphere. All mode uses the first stable ID for per-ball text and reports the system total when Energy is enabled.

World vectors use Unreal's X, Y and up Z axes. Populating the current state uses centimeter positions, centimeter-per-second linear velocity, and radian-per-second angular velocity supplied by the active solver. The velocity arrow follows the linear velocity vector and the spin arrow follows the signed spin axis. The gravity arrow depicts downward acceleration in m/s². Display vectors apply profile scale and a length cap; the numerical magnitudes retain their original measurement in SI units. The gravity arrow shares the selected ball’s horizontal frame and is offset to improve visibility.

The X, Y and Z counter pairs list their negative/positive faces in that order. Y-negative is the front wall, Y-positive is the back, Z-negative is the floor, and Z-positive is the ceiling. Pair counts in the HUD are for the displayed ball. The simulation separately records unique system pair events.

See [energy and momentum](ENERGY_AND_MOMENTUM.md) and [collision visualization](COLLISION_VISUALIZATION.md) for quantities and assumptions.
