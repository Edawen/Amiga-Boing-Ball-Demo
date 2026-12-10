# Performance regression testing

Performance uses the v0.7.0 windowed methodology and the existing Unreal CSV analyzer. It repeats each scenario three times for 300 frames. The matrix includes fixed 1080p and 4K Ultra, 1080p motion, and 4K controls, diagnostics and Audio views. It also compares muted and audible 1080p motion. The native CSVs retain frame, GPU, game-thread, render-thread and RHI measurements where Unreal exposes them.

Conditions match the accepted camera, authored settings, playback reset, resolution and 100% scale. The zero explicit cap can still encounter the preview's pacing ceiling. Compare only like conditions. Candidate per-trial medians, P95 and P99 are calculated from complete captures. The analyzer handles CSV columns discovered after capture starts.

The published automated comparison uses the accepted RTX 4090, 610.88 driver, i9-13900K and UE 5.8.4 CL 58902052. Other machines still run the benchmark and receive measurements and a hardware mismatch warning. Their results need a comparable locally accepted reference before trend changes can be attributed to the project. On matching hardware the runner warns if the median of trial metrics increases by more than 10% and all current trials exceed the accepted trial range. It fails above 30% when even the best current trial exceeds the worst accepted trial by more than 20%. These margins screen for repeatable regression beyond timing noise in a deliberately small sample.

The accepted 1080p moving series has a documented elevated P99 in the v0.7.0 retest. The moving comparison uses that accepted retest as its reference. The 512-frame setting and the exploratory sub-50 ms audio target retain their approved meaning. Loopback evidence reports speaker-mix timing and recording alignment together.


## Alpha.5 corrective investigation

The fixed-1080p sequence used the same authored camera and sphere pose in four isolated editor blocks, ordered alpha.4, alpha.5, alpha.5, alpha.4. Each block included three 300-frame trials per hidden, visible, and reclosed F1 state. The same RTX 4090 workstation, Unreal executable, scene assets, audio settings, zero explicit cap, disabled VSync and 100% internal scale were used. The preview still delivered a common approximately 120 Hz pacing ceiling. A first alpha.5 launch had a transient editor-discovery failure before any samples and is retained separately.

A second diagnostic held the alpha.5 executable, control state and 538 historical-style CSV names fixed. It alternated the old per-frame directory scan with a post-capture scan. The scan ran inside a Python Slate post-tick callback. Unreal Insights captured CPU, Slate and frame channels for six named regions. Median inclusive Slate Time and Widgets fell from 6.000 to 3.795 ms. Prepass moved from 1.847 to 1.795 ms. The Boing world tick remained 0.00095 ms per Slate widget tick in both variants. These scopes are inclusive and should not be summed.

The qualification runner now waits until the sampled frame count plus three frame boundaries before looking for the completed CSV. It retains the existing 300-frame captures, settling sequence, rendered state, three-trial gate, and thresholds. Historical captures remain untouched. The live world, UI widgets, diagnostics and camera still run during capture as before.

## Isolate the measurement infrastructure

Keep directory enumeration, screenshots, serialization, report aggregation and other capture administration outside measured frame windows unless those operations are part of the experiment. When a profiler attributes cost to a broad game-thread scope, use an identical executable and an interleaved control that toggles only the instrumentation. Preserve failed observations and compare repeated results at the unchanged gate. Alpha.5 fixed 1080p P99 was 8.6728 ms and the final Release recorded no performance warnings or failures.
