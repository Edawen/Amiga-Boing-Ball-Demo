# Multi-ball performance

The native benchmark runs three 2,400-step trials per count with 1, 2, 3, 4, 8, 16, 32 and 64 spheres in a deterministic separated grid. It reports median, P95 and P99 step times, pair tests, impacts, contact batches, impulse iterations and rejected steps. Pair tests count the work of repeated earliest-contact searches over the remaining timestep. They can exceed one pair pass during an active interval.

The live profiles record wall and simulated time, process working set and private commit, per-process WDDM allocations where available, pair and boundary counts, rejection counters and observed concurrent voices. Scene frame time includes rendering, audio and runtime presentation as well as simulation. Keep those measurements separate from the native step timings.

The solver initially enumerates all pairs in stable-ID order. A count limit must be justified with measured stress behavior. The live representative set and native stress grid exercise different workloads.

## Release native runs

GCC and MSVC both completed the short sweep at every requested count. The table reports the second of three 2,400-step trials per count for each compiler. Impact P95 covers complete steps that emitted one or more contacts, including both search and response.

| Balls | GCC P95 step μs | GCC P95 impact step μs | MSVC P95 step μs | MSVC P95 impact step μs |
| ---: | ---: | ---: | ---: | ---: |
| 1 | 0.3 | 0.6 | 0.5 | 1.0 |
| 2 | 0.5 | 0.9 | 0.8 | 1.3 |
| 3 | 1.0 | 1.2 | 1.2 | 1.7 |
| 4 | 1.4 | 1.6 | 1.5 | 1.7 |
| 8 | 3.0 | 5.3 | 3.6 | 5.2 |
| 16 | 11.8 | 14.7 | 10.6 | 16.1 |
| 32 | 37.0 | 41.5 | 30.5 | 34.6 |
| 64 | 117.9 | 125.1 | 115.8 | 118.7 |

There were zero rejected steps. Both toolchains also completed 216,000 steps each at 16, 32 and 64 balls. The 64-ball extended fixture reported 517,382,208 pair tests and 2,197 pair impacts on GCC, and 515,835,936 pair tests and 2,140 pair impacts on MSVC. Long chaotic trajectories diverge between toolchains. Determinism is verified under stable ordering within a toolchain and the original solver retains its separate exact comparison. The 64-ball implementation cap covers the measured layouts. The direct pair loop kept sufficient native timing headroom for the tested workload.


## Live Release soak

Both sessions used automatically started, isolated 1080p Unreal gameplay and the accepted default rendering, playback and audio settings. The Intel Core i9-13900K and RTX 4090 workstation collected 31 process resource samples per session. Reported GPU memory is per-process WDDM dedicated allocation. The four-ball fixture varies mass, diameter and spin and has Chrome, Gold, Silver and Original Checkerboard assigned independently.

| Measurement | Modern Original | Four-ball fixture |
| --- | ---: | ---: |
| Wall duration (s) | 1833.665 | 1832.162 |
| Simulated duration (s) | 1804.308333 | 1802.591667 |
| Settled working set (GiB) | 3.425-3.444 | 3.505-3.542 |
| Settled private commit (GiB) | 5.641-5.662 | 5.862-5.902 |
| Settled dedicated WDDM memory (GiB) | 2.318-2.319 | 2.450-2.451 |
| Maximum active voices at submission | 2 | 6 |
| Audio voice submissions | 2497 | 13883 |
| Pair searches | n/a | 1395888 |
| Resolved sphere-pair impacts | n/a | 1578 |

All six boundaries were hit in both sessions. No audio buffer warnings, dropped time or bounds violations were recorded. Four-ball playback recorded no rejected frames, rejected steps or unresolved overlaps. The short 64-ball PIE stress viewport measured 8.313 ms median Slate tick time under the existing cap. That includes the editor, presentation and rendering and is distinct from the native impact-step timings.
