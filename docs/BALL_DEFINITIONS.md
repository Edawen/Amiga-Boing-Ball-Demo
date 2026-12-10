# Ball definitions

Alpha.2 runs one sphere. A Ball preset stores a stable ID, a name, diameter, mass or density, starting center, orientation, initial velocity, angular velocity and a named material ID. Gravity, restitution and whether spin is enabled remain in Physics. In a linked demonstration a named custom Ball supplies velocity and angular velocity. Selecting the authored ball retains control of those values in the selected Physics profile, including alpha.1 imports. A linked demonstration can choose a different explicit Material preset for that demonstration.

| Value | Units and range |
| --- | --- |
| Diameter | 10–600 cm, strictly smaller than every room dimension |
| Initial center | Centimeters. Between the radius-inset walls, floor and ceiling |
| Mass | 0.001–1,000,000 kg |
| Density | 1–50,000 kg/m³ |
| Initial linear velocity | ±5,000 cm/s per axis |
| Initial angular velocity | ±20 rad/s per axis |
| Initial roll, pitch and yaw | ±360° per axis in Unreal rotator conventions |

Density multiplies sphere volume, 4πr³/3, with radius converted from centimeters to meters. The UI shows the applied mass. For this single sphere against immovable frictionless planes, gravitational acceleration and normal rebound at a given coefficient of restitution are independent of mass. Momentum, kinetic energy and the mechanical impulse inferred from the velocity change scale with mass. The solver has no mass-dependent drag or angular contact impulse.

Apply Ball validates all staged values before persistence and reset. One diameter drives both the unchanged mesh scale and the analytical collision radius. The room never changes. The static camera is fitted from its authored position again when diameter changes. Materials can preview or apply while playback continues.
