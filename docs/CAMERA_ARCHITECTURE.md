# Camera architecture

A playing world retains its authored camera and an immutable copy of its optical view. Original and Wide use the same authored lens and movement-envelope calculation as earlier releases. Advanced profiles use a separate planner. The player controller keeps viewing the existing camera actor, without a pawn.

Profiles persist reusable values. Viewport gestures modify a transient live profile. Staging the live view in F1 makes those gestures available to the save workflow. Camera presentation does not modify gravity, fixed-step timing or contacts. A complete demonstration publishes its camera after the scene transaction succeeds.

The planner derives framing from room dimensions, active sphere radii and viewport aspect. Follow Ball uses the analytical position resolved by stable instance ID. If a set replacement leaves that ID unavailable, the camera frames the room until another ball is selected. Pausing holds the target. Reset tracks the new physical pose.

Camera cutaways affect presentation meshes. Side views open the near side, overhead opens the ceiling, and a camera behind the back wall opens the wall and backdrop. Original and Wide restore authored visibility. Boundaries stay active behind open faces. Open faces can alter shadow occlusion and reflected detail.

Original and Wide skip per-frame advanced camera work. Other static views update on aspect changes. Follow Ball updates when its target changes. Unreal Insights exposes the BoingCameraPresentation scope. Perspective uses the engine near plane. The explicit near distance applies to orthographic optics and conservatively bounds perspective framing.

See [Camera controls](CAMERA_CONTROLS.md) and [Camera framing](CAMERA_FRAMING.md).
