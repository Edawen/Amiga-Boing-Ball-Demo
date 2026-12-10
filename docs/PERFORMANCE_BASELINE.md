# Accepted v0.6.0 performance baseline

The baseline is the independently accepted v0.6.0 release with SHA-256 `529002da94664342944c634d0aaab8c9c8cb7d4871c8df2e289b0bd1587c0efd`. The worktree’s game sources, Boing content, audio sources and normalized engine configuration were checked against that release before collecting the baseline.

| Item | Observed environment |
| --- | --- |
| Operating system | Windows 11 Pro 10.0.26200 |
| CPU | 13th Gen Intel Core i9-13900K, 24 physical cores, 32 logical processors |
| CPU frequency | WMI reported 3,000 MHz as MaxClockSpeed. Sustained clocks and boost were not sampled by this counter. |
| Memory | 192 GiB installed, approximately 191.69 GiB visible to Windows |
| GPU | RTX 4090, 24,564 MiB reported VRAM, NVIDIA driver 610.88, 450 W configured limit |
| Engine and graphics API | Unreal Engine 5.8.4 CL 58902052, D3D12 / PCD3D_SM6 |
| Renderer | Ultra with hardware Lumen, VSM, authored floor reflection, fixed exposure 6.25 and TSR at 200% history scale |
| Quality properties | Lumen final gather 4.0, scene lighting quality 2.0 and reflection quality 2.0 |
| Resolution | 1920 × 1080 and 3840 × 2160. Primary and secondary percentages were both 100 during capture. Dynamic resolution was off. |
| Frame pacing | VSync and Editor VSync off. Explicit trials at 120 FPS and `t.MaxFPS=0`. The 1080p PIE path reached approximately 120 FPS in both conditions. |
| Audio | WASAPIMixer, Klipsch R-40PM speakers. Windows reported shared-mode 48 kHz stereo 32-bit IEEE float with 10 ms default and 3 ms minimum device periods. Unreal used 1,024 callback frames, one queued buffer, four async source workers and a 32-voice mixer limit. |

Each condition used three 300-frame captures after settling with default preferences, the authored centered camera and the sphere stationary at the start pose. The table shows the median of the three trial results. The CSVs and environment JSON are in the performance evidence directory of the release.

| Viewport and explicit cap | FPS | Median frame ms | P95 ms | P99 ms | Median GPU ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1080p, 120 | 119.88 | 8.3335 | 8.3379 | 8.4241 | 3.6774 |
| 1080p, 0 | 119.41 | 8.3334 | 8.3366 | 8.3584 | 3.6722 |
| 4K, 120 | 93.90 | 10.6856 | 11.2627 | 11.4905 | 9.7562 |
| 4K, 0 | 94.64 | 10.5871 | 11.1408 | 11.3250 | 9.7195 |

The 4K GPU frame takes approximately 2.65 times the 1080p GPU frame. In the 4K GPU CSV capture with no explicit cap, median TSR was 1.903 ms, Lumen reflections 0.559 ms, shadow depth 0.248 ms and post-processing 0.328 ms. The Insights trace also identified Lumen screen-probe work and VSM projection. These pass measurements are individually scoped and some work overlaps.

The 4K capture is GPU constrained. The 1080p capture reaches the preview pacing ceiling with GPU headroom. Unreal Insights exposes CPU wait regions. Aggregate game and render CSV timings include scheduling and can show zero-valued render timing in this setup. Use the thread timeline to attribute actual activity.
