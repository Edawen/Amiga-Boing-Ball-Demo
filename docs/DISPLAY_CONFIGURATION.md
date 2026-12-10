# Display configuration

Display is an independent preset category in F1. The protected **Factory Default** inherits the current engine display settings and the selected Camera preset's aspect. Modern Original uses it to retain the appearance and startup behavior of earlier releases.

| Control | Effect |
| --- | --- |
| Monitor | Discovers connected Windows displays. Automatic uses the startup display, with primary as a fallback. |
| Output resolution | Requests physical viewport pixels. Automatic uses a suitable window size or the selected monitor's desktop dimensions. |
| Window mode | Inherit retains the startup mode. Windowed fits the work area. Borderless fills the selected monitor's desktop. Fullscreen requests a supported enumerated output mode. |
| VSync | Inherit preserves startup behavior. On and Off request synchronization through Unreal. The display and driver may also enforce their own policies. |
| Frame cap | Inherit preserves the startup cap. Uncapped requests zero. Explicit caps range from 15 to 1000 FPS. |
| Render scale | Separately requests primary rendering at 50 to 100 percent of output dimensions, or inherits engine policy. It does not resize the native viewport. Unreal's temporal reconstruction and other rendering policy still apply. |
| Aspect | Camera profile preserves the chosen lens composition, Native removes the 4:3 crop, and Classic 4:3 uses an undistorted inner frame with mattes when the output aspect differs. |

Apply stages the output. Keep Changes accepts a disruptive physical preview into working settings. Revert or the timeout restores the previous configuration. A name saved into the library refers to the portable request, independent of the machine's fallback. See [Display recovery](DISPLAY_RECOVERY.md).

## Mode discovery

Windowed modes are limited by the selected monitor's usable work area and reserved frame space. Borderless uses desktop dimensions. Fullscreen mode choices are derived from Windows mode enumeration for that display. Refresh rate, HDR, bit depth and driver-specific display controls are outside this interface. A mode listed by Windows may still be mediated by the graphics driver or the active desktop session.

The physical window and monitor settings are available only to the independently owned Windows game window. Unreal Editor owns the PIE viewport and its window. PIE can apply the camera aspect and live engine tuning. The editor may mediate effective VSync and render percentage through its viewport policy. Benchmark or screenshot measurements should distinguish the requested percentage from an instrumented effective value.

## Presets

Save display values as a named reusable component with the ordinary preset controls. A linked demonstration chooses a named Display explicitly. A snapshot includes its values directly. Loading a Display component does not replace the active camera, room, balls or other unrelated component. A demonstration's explicitly linked Display choice is independent of the Display user default.

Unreal applies explicit live tuning at its game-override priority and restores the previous value when the profile inherits it again. A higher-priority host setting can take precedence. The controls report that substitution and preserve the requested preset.

## Live Windows observations

The native test moved a 1280 ? 720 window from the primary monitor to the secondary monitor and back after the confirmation expired. The measured client top-left moved from desktop coordinate (1280, 672) to (4480, 416) during the preview and returned to (1280, 672). The 1080p benchmark verified configured VSync on, a 60 FPS limit and 75% internal scale. It measured 900 frames in 15 seconds while the physical viewport remained 1920 ? 1080. A Win64 4K run also applied a 4:3 crop with side mattes at native 3840 ? 2160. Monitor placement and the list of available output modes depend on the local Windows topology.
