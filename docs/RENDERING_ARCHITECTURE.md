# Rendering architecture

Edward Teach Computing. Copyright (c) 2026 Edward Teach Computing. All rights reserved.

## Ownership

The Boing map owns the CineCamera, local post-process volume, directional intent of the existing area lights, and surface assignments. The rough walls retain the accepted grid material. The floor instance uses a dedicated copy of that grid graph with an additional reflected sphere contribution. The new surround is a small lighting-independent view element, outside the movement box and excluded from collision, shadow, distance field and hardware tracing contributions.

UBoingWorldSubsystem presents the analytical pose and computes the minimum camera retreat. It also binds a unique per-world dynamic floor instance by asset package and supplies the mesh center, radius, and orientation. The reflected sphere is shading only. The solver and Boing GameMode source stay unchanged. The Boing GameMode retains the player controller with zero pawns. Authoring and rendering diagnostics run through editor Python. The renderer's trial overrides and fixed-pose diagnostics exist only in PIE.

Use the [rendering benchmarks](RENDERING_BENCHMARKS.md), [lighting and reflections](SHADOWS_AND_REFLECTIONS.md), and [camera composition](CAMERA_COMPOSITION.md) for the release evidence.

In v0.5.0, the local demonstration rendering adapter caches authored values and applies optional runtime overrides to the Boing playing world. Ultra restores the authored post-process overrides. Shadow and reflection switches use the existing light and dynamic floor parameters. See the [demonstration controls](DEMONSTRATION_CONTROLS.md) for preset values.
