# Sphere collision detection

`Boing::MultiSimulation` advances one fixed 1/120-second step per call. Within each step, it searches the six room faces and each unordered sphere pair, advances every sphere to the earliest time of impact, resolves the contacts there, and searches the rest of the interval. The room is centered horizontally and has its floor at Z = 0. Each sphere's center range is inset by its own radius.

## Sphere pairs

Let `p` and `v` be relative center displacement and velocity, and `R` the sum of the radii. Shared gravity cancels from relative motion. A first approaching contact then satisfies

```text
|p + v t|² - R² = 0
```

For a separated pair, the solver rejects stationary and separating relative paths, computes the discriminant from perpendicular separation, and uses the rationalized entry root to avoid cancellation near contact. A zero discriminant describes a tangency and produces no impulse. An axis-aligned swept bound cheaply excludes pairs that cannot come within `R` during this segment.

When sustained support changes one sphere's acceleration, let `a` be the relative acceleration. The solver searches the quartic `|p + v t + a t²/2|² - R²` in normalized time across the remaining segment. It recursively isolates derivative roots to partition the interval into monotone pieces and bisects the first entry crossing. This covers a moving sphere approaching a sphere supported by the floor and contacts between differently supported spheres.

## Room faces

For a signed outward speed `u`, outward acceleration `a`, and distance `d` to the inset face, the wall crossing satisfies `u t + a t²/2 = d`. The solver selects a root with outward velocity, including a return from a bounce under gravity. Immediately approaching contacts are resolved at the current time. Every free segment uses ballistic position and velocity updates.

The solver gathers contacts within `1e-7` cm at an impact time, checks separation again at every segment and the step endpoint, and accepts position projection only for roundoff within that distance. A failed check preserves the previous committed step. See [simultaneous contacts](SIMULTANEOUS_CONTACTS.md) for the solver limits and [the native regression runner](../tools/test_boing_multi_simulation.cpp) for production-code cases.


Position correction targets a spatial residual of 1e-9 cm. Contact velocities and support accelerations use residuals of 1e-8 cm/s and 1e-7 cm/s². The geometry tolerance is small relative to both the native test diameters and 1,219.2 cm room dimension, yet larger than one floating-point unit at room scale. The quiet-impact threshold is 1e-4 cm/s. Inelastic contacts below 0.1 cm/s settle without bounce; this cutoff bounds repeated low-energy contacts and does not apply to the original solver.
