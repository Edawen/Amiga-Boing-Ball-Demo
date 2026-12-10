# Audio controls

Edward Teach Computing. Copyright © 2026 Edward Teach Computing. All rights reserved.

Focus the gameplay viewport, press F1, and scroll to **Audio** in the existing control panel. Audio starts enabled, unmuted and spatial. Master is 0.80 and Bounce is 0.75. The invisible front plane starts silent. Move either volume slider and select **Apply audio levels** to save and use both displayed values. **Test sound** uses the saved gains and spatial choice to preview the floor sound, including while the simulation is paused.

Use **Muted** or **F4** to stop and suppress voices without changing either level. The Keyboard section can remap Mute. The same focus rules as the playback shortcuts apply. Audio Enabled disables output independently of mute. **Restore audio defaults** restores the six audio preferences without resetting the demonstration or changing keyboard bindings. **Restore Defaults** also restores factory bindings and simulation settings.

In normal play, the selected sound starts at the collision point. Clearing Spatial audio switches to stereo-compatible 2D playback. The front toggle controls the invisible −Y plane only. Pause stops playing voices and retains no pending collision sound. A new collision while taking one paused step can still sound. The simulation rate changes when impacts occur, with fixed sound pitch. Timing and sound evidence is recorded in `docs/TEST_RESULTS.md` in the source distribution.
