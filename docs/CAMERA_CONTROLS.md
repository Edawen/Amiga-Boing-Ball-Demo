# Camera controls

Press **F1** and expand **Camera**. Choose a named profile and select **Load camera profile** to replace the applied camera. This uses the preset load review for unsaved edits. Changing the mode, projection, or numeric fields stages a draft. Select **Apply camera** to commit it while playback continues, or **Discard edits** to return to the applied profile.

| Mode | View |
| --- | --- |
| Original | The authored view with envelope-safe framing. |
| Wide | The authored view pulled back farther. |
| Front, Left Side, Right Side | Room-relative perspectives from three sides. |
| Overhead | A top-down orthographic view. |
| Orbit | An angled view you can rotate and pan around the room. |
| Automatic Fit | Frames the complete permitted movement envelope. |
| Follow Ball | A close view that tracks the selected ball, with room framing if the ball is unavailable. |
| Inspection | An absolute camera position and orientation for close inspection. |

The eight protected camera presets cover Original through Automatic Fit. Follow Ball and Inspection are selectable modes. **Reset camera** stages the protected Original profile. **Auto fit** stages the protected Automatic Fit profile. Select **Apply camera** after either action.

## Framing and optics

Expand **Camera optics** to choose perspective or orthographic projection, set lens values and mouse sensitivity, or select centered 4:3 presentation. The camera crop produces side mattes on widescreen output. Clear the option to fill the native viewport. Orthographic views use width and near clip in centimeters. Perspective views use a horizontal field of view in degrees. In envelope-safe modes, the camera can pull back or widen the orthographic view as needed to keep the full permitted ball movement visible.

Expand **Camera position and aim** to enter pitch, yaw, and roll, together with distances and offsets in Unreal centimeters. Inspection uses the absolute camera coordinates plus pan. Other advanced views aim relative to the room center or the followed ball. **Allow inspection cropping** permits a closer view where the profile offers that option. Follow Ball and Inspection can crop the room or ball.

In Follow Ball mode, choose an instance by name and stable ID. Reordering the Ball Set leaves that identity in place. You can select **Original Ball** for the original single-ball demonstration. If the selected ID is unavailable, the camera frames the room until a matching ball is available or you select a different instance.

Follow Ball is a close-up inspection view. As the camera tracks one sphere, nearby spheres can grow rapidly in perspective, appear to rush toward the viewer, or leave the frame. A camera above or beside the room can expose the area beyond the opened faces. A fixed Orbit view can give a similar room cutaway with a stationary viewpoint. Automatic Fit keeps the permitted movement envelope in view.

## Mouse controls and saving

Hide the panel and focus the game viewport to use mouse camera controls on an advanced view.

| Gesture | Action |
| --- | --- |
| Right mouse button drag | Rotate the camera. |
| Middle mouse button drag | Pan the camera. |
| Mouse wheel | Dolly the perspective camera or change orthographic width. |
| Shift + mouse wheel | Change the perspective field of view. |

Reopen **Camera**, select **Stage live camera**, and then select **Apply camera** to retain the mouse changes. To save them under a new name, expand **Presets**, select **Camera**, enter a preset name, and choose **Save working as new**.

## Demonstrations

The **Demonstration** section identifies the active demonstration and lets you load a complete configuration. Choose from Modern Original, Classic Amiga, Color Spectrum, Christmas Ornaments, Metallic Showcase, Physics Laboratory, and available custom demonstrations. Loading a demonstration applies the complete configuration together, including its camera and Ball Set.

Choose **Manage demonstrations** for component linking, independent snapshots, and transfer. A linked demonstration resolves each selected component by ID when loaded. An independent snapshot retains the effective values at the time it was saved. A preset bundle carries the custom records required by the selected demonstration. [Preset import and export](PRESET_IMPORT_EXPORT.md)
