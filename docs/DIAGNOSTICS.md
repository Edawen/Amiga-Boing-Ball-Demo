# Demonstration diagnostics

Edward Teach Computing. Copyright © 2026 Edward Teach Computing. All rights reserved.

Use **F2** or the Diagnostics and performance stats checkbox to show the top-right overlay. Every quarter-second it refreshes FPS and mean frame time from elapsed real time and observed world frames, and the latest reported GPU frame time from Unreal's active RHI. A missing or zero GPU timing is shown as unavailable. The GPU time is an engine measurement for the rendered application frame. It includes other active editor rendering during PIE.

The remaining fields come from the active simulation: elapsed simulated seconds, position in cm, velocity in cm/s, effective angular velocity in rad/s, six impact counts, out-of-bounds presentations, and active preset. While paused, rendering statistics continue updating and the simulation values remain fixed until a step or reset. Rotation disabled corresponds to zero effective angular velocity.

The runtime presentation checks every presented pose against the collision envelope. Timing text is rebuilt only while the overlay is enabled. Release performance comparisons use separate same-resolution 300-frame Unreal CSV captures.
