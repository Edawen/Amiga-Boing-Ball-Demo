# Amiga Boing v1.1.0 RC 2

This Windows release candidate corrects Escape routing and clean exit, removes the active identity JSON dependency, and improves recovery after process interruption. Developer testing passed all 13 Release checks and extended stability runs of two hours each for default and customized gameplay and four hours for screensaver playlists. Fixed-1080p P99 was 9.8386 ms against the 10.8663 ms threshold and passed with a warning.

The frozen internal archive received independent technical acceptance. That review verified its reconstruction, manifests, portable tests and archived evidence. Windows execution, installer execution, MSVC compilation, and inspection of external evidence files were developer verification or outside the independent review. The release owner confirmed Escape exits the program. RC.2 still reads the About version and organizational fields from Unreal project settings.

Windows packages are unsigned. Clean-machine audio listening and guest OS shutdown verification remain blocked. Launch and clean exit without an audio endpoint passed separately. See the [RC.2 checklist](V110_RC2_ACCEPTANCE_CHECKLIST.md).
