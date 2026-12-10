# Benchmark statistics

A sample spans consecutive world-frame observations on the platform's monotonic clock. The settle-to-measure observation establishes a timestamp and collision baseline. It contributes no frame sample. The final sample reaches or passes the configured duration. Reported measurement seconds include the last whole frame. A very long frame therefore remains visible in the results even when it extends past the requested duration.

| Reading | Calculation |
| --- | --- |
| Average FPS | Frame count divided by measured elapsed seconds. Averaging each frame's reciprocal would overweight short frames. |
| Median, P95 and P99 | Sort elapsed frame milliseconds from shortest to longest. Interpolate linearly at zero-based rank `(n - 1) × p`, using `p` of 0.50, 0.95 or 0.99. Larger values indicate slower frames. |
| 1% low and 5% low FPS | From the slowest `ceil(n × 0.01)` or `ceil(n × 0.05)` frames, divide 1000 by their mean duration in milliseconds. |
| GPU, game and render time | Mean of available Unreal frame timers, in milliseconds. A backend or build that supplies no nonzero timer values leaves the reading unavailable. Unreal publishes these timers asynchronously relative to the world update. The samples do not imply that all timers describe the same frame. |
| Simulation time | Mean of available playback-update timing from the runtime simulation bridge, in milliseconds. It covers live solver work observed in each world frame. A world frame may advance multiple fixed steps. |
| Collisions and dropped time | Changes in cumulative runtime counters across the measured window. Dropped time is unavailable for a solver that does not maintain a comparable counter. |
| Tracked voices | Mean and peak of observed active collision-audio voices supplied by the runtime. A zero is valid when an available observer finds no voices. |
| Resident memory | Process working set in bytes before settling and after measurement, where available. These snapshots cannot establish a high-water mark, allocation ownership or GPU memory use. |

Timing means omit unavailable samples. A reported frame duration includes real waiting and scheduling effects. Thread and GPU timings may overlap and should not be added to estimate the elapsed frame. Short trials have few tail samples, especially at capped frame rates. Use repeated matched trials to distinguish a persistent performance difference from ordinary variance.

Output dimensions describe the actual game viewport. A positive screen percentage reports the configured internal scale. When Unreal chooses a scale automatically the panel shows automatic scale, JSON carries null, and CSV leaves the field empty. Effective resolution can depend on temporal rendering and adaptive policies. Keep camera, scene, output dimensions, scale, cap, VSync and settling consistent when comparing settings.
