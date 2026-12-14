# Demonstration interface

Edward Teach Computing. Copyright © 2026 Edward Teach Computing. All rights reserved.

Click the playing viewport to give it keyboard focus. Press **F1** to show the controls. The panel opens along the left edge so the main demonstration remains visible. Its playback, physics, camera, rendering, appearance, keyboard, and About sections scroll within the viewport. The Close button stays visible while the contents scroll. **Escape** dismisses the currently active dropdown, dialog or runtime mode first. With those clear it dismisses the panel, including when an editable field has focus. In standalone gameplay, a subsequent press requests a normal exit and protects unsaved changes. The demonstration starts with the panel hidden.

The interface uses Unreal Slate and inherits the game viewport's automatic DPI scaling. The Scale slider multiplies that scale from 0.75 to 1.50, and Opacity controls the panel background from 0.65 to 1.00. Apply interface settings writes both values. The current draft values appear next to the sliders. The diagnostic overlay follows the same scale and can remain visible with the controls hidden.

Physics and shortcut entries apply as groups. The panel displays a validation message if the group contains an unsupported value or the preferences file cannot be saved. About displays the version, organization and copyright notice from Unreal's General Project Settings.

The [Audio section](AUDIO_CONTROLS.md) adds volume, sound preview, spatial settings, mute and a front-plane switch within the same scroll area. See [demonstration controls](DEMONSTRATION_CONTROLS.md) and [keyboard bindings](INPUT_BINDINGS.md).

Open Benchmarks, Screenshots, Display or Graphics Quality from the same scroll area. A display confirmation remains above the scroll area so Keep Changes and Revert stay reachable while testing a different window size. See [the user guide](USER_GUIDE.md).
