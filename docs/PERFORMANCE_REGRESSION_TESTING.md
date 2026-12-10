# Performance regression testing

Performance uses the v0.7.0 windowed methodology and the existing Unreal CSV analyzer. It repeats each scenario three times for 300 frames. The matrix includes fixed 1080p and 4K Ultra, 1080p motion, and 4K controls, diagnostics and Audio views. It also compares muted and audible 1080p motion. The native CSVs retain frame, GPU, game-thread, render-thread and RHI measurements where Unreal exposes them.

Conditions match the accepted camera, authored settings, playback reset, resolution and 100% scale. The zero explicit cap can still encounter the preview's pacing ceiling. Compare only like conditions. Candidate per-trial medians, P95 and P99 are calculated from complete captures. The analyzer handles CSV columns discovered after capture starts.

The published automated comparison uses the accepted RTX 4090, 610.88 driver, i9-13900K and UE 5.8.4 CL 58902052. Other machines still run the benchmark and receive measurements and a hardware mismatch warning. Their results need a comparable locally accepted reference before trend changes can be attributed to the project. On matching hardware the runner warns if the median of trial metrics increases by more than 10% and all current trials exceed the accepted trial range. It fails above 30% when even the best current trial exceeds the worst accepted trial by more than 20%. These margins screen for repeatable regression beyond timing noise in a deliberately small sample.

The accepted 1080p moving series has a documented elevated P99 in the v0.7.0 retest. The moving comparison uses that accepted retest as its reference. The 512-frame setting and the exploratory sub-50 ms audio target retain their approved meaning. Loopback evidence reports speaker-mix timing and recording alignment together.
