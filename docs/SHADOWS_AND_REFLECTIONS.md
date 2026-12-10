# Shadows and reflections

Edward Teach Computing. Copyright (c) 2026 Edward Teach Computing. All rights reserved.

The key area light casts the primary soft shadow. The corrective pass uses a 430 × 350 cm source at 7,000 lumens, a non-shadow-casting fill at 2,100 lumens, skylight intensity 0.72 and a 28 cm screen-space contact-shadow reach measured in world units. The neutral light colors and locked EV100 6.25 preserve the ball colors and room tones. Hardware Lumen, TSR and VSM remain the gameplay modes. The [benchmarks](RENDERING_BENCHMARKS.md) record the motion and static trials.

MI_BoingFloor exposes Roughness and Specular, with defaults 0.24 and 0.40. Its parent M_BoingFloor copies the accepted world-space grid graph and adds a local reflected sphere contribution. The grid still uses 1219.2 cm divided by 20, giving 60.96 cm. The wall and ball materials retain their accepted graphs.

The reflection on a rough dielectric floor is broader and fainter than the ball. It follows the position of its reflected ray hit. The open front of the room also limits the visible reflection. For some high-ball poses the ideal reflected image falls partly or wholly beyond the front edge of the floor.

## Reflected ball pass

In this scene, conventional Lumen surface-cache and hit-lighting trials gave no dependable visible reflected ball in the inspected low poses. The floor material therefore evaluates a dedicated sphere reflection in addition to the ordinary real-time lighting. It reflects the world-space view ray around the floor normal, finds the intersection with the sphere, and reconstructs the checker orientation in ball-local axes. A smooth roughness-dependent silhouette and color blend soften the result. Specular sets the dielectric normal-incidence reflectance and a Schlick approximation raises it at grazing angles. A local radiance scale and distance attenuation keep the reflection subordinate to the ball.

The native presentation step updates the floor instance from the actual mesh transform each frame. The same implementation owns radius and orientation inputs in normal gameplay. The comparison tool similarly synchronizes the inputs when it overrides a paused PIE copy. The reflected-ray sphere approximation computes only the ball's local contribution. Full-scene ray-traced reflections would trace arbitrary scene geometry and occluders. The checker division synchronization remains on the [TODO list](../TODO.md).
