# Profiling methods

Use the same Windows session, device, graphics driver, Unreal build, map and editor mode for a pair of trials. Record the editor’s focus and allow shaders and the renderer to settle. In a floating PIE window, take the viewport size from the player controller. The outer window size includes the title bar and border.

## Frame and pass timings

Review the [baseline environment](PERFORMANCE_BASELINE.md). Back up local demonstration preferences, apply Restore Defaults and enter floating PIE. The benchmark reads requests from `Saved/v070/bench-request.json`. Run `tools/boing_performance_session.py` in the active editor using the Unreal Remote CLI with `--project-root . --allow-write --script`. Use a new folder label for each run. The defaults are hidden UI, Ultra and a frozen start pose. This example requests one 4K uncapped trial.

```json
{
  "label": "final-fixed",
  "trials": [
    {"name": "2160p-open-1", "size": [3840, 2160], "cap": 0, "frames": 300}
  ]
}
```

The default pose has sphere center `(0, 0, 400)` cm and authored orientation. Once the exact viewport size is observed, the script settles for 150 frames and another 0.5 seconds. It records CVar values, the camera, post-process properties and preferences before each capture. Set `moving` to `true` for a deterministic reset followed by about 0.5 seconds of playback before capture. Compare its recorded simulation start and end times along with the frame count. Set `cap` to 120 for the capped condition. A zero explicit cap can still encounter editor or presentation limits. VSync and dynamic resolution are disabled during the measurements and the primary and secondary screen percentages are 100.

Use request fields `ui` with `hidden`, `controls`, `diagnostics` or `audio`, and `mute` with a Boolean. These controls use the production shortcuts with their defaults. To profile a preset in isolation, set `preset` to `Low`, `Medium`, `High` or `Ultra`. This applies the accepted gather and reflection values to PIE without persisting quality preferences. Restore the original local preferences after testing.

Run three independent captures for each condition and retain their CSV and trial metadata. For example, run `python tools/measure_boing_performance.py Saved/v070/baseline-fixed Saved/v070/final-fixed --output Saved/v070/benchmark-summary.json`. The analyzer uses the final header when Unreal adds columns mid-capture. It reports sample counts, means, medians and nearest-rank P95 and P99. Report the median of the per-trial summaries and the observed spread. Match frame caps, focus, viewport, camera and pose before interpreting deltas.

## Unreal Insights

Use the PIE console command `Trace.File "<absolute output path>.utrace" cpu,frame,gpu,bookmark,stats,log,audio` and finish with `Trace.Stop`. Use `Trace.Status` to check available channels. Retain raw traces separately if needed and record their SHA-256 and byte sizes. In Unreal Insights, inspect GameThread, RenderThread, RHIThread, the GPU queues, AudioDeviceThread and AudioMixerRenderThread. Inspect waits before diagnosing CPU saturation. Keep GPU queue overlapping scopes separate from CPU work sampled at dispatch.

Open the trace in Timing Insights or export it in batch mode with `-OpenTraceFile`, `-NoUI`, `-AutoQuit` and `-ExecOnAnalysisCompleteCmd`. Use a response file to export multiple reports. Example commands are `TimingInsights.ExportThreads "<output>.csv"`, `TimingInsights.ExportTimerStatistics "<output>.csv" -threads="GameThread"` and `TimingInsights.ExportTimingEvents "<output>.csv" -threads="GameThread" -timers="Boing*" -columns="ThreadName,TimerName,StartTime,EndTime,Duration,Depth"`.

Keep Insights traces and AV recording separate from the principal throughput samples. Use the ordinary PIE log for 30-second simulation records and WDDM/NVIDIA counters for periodic resource samples. See [Epic’s Trace Quick Start](https://dev.epicgames.com/documentation/unreal-engine/trace-quick-start-guide-in-unreal-engine) and [Timing Insights](https://dev.epicgames.com/documentation/unreal-engine/timing-insights-in-unreal-engine).

## Windows audio and resource captures

Start moving playback in a focused floating PIE window. Use `boing.AudioTrace 1`, reset the simulation and run `python tools/record_boing_loopback.py <new-evidence-directory>`. The recorder requires PyAudioWPatch and FFmpeg. Copy the matching Unreal log to that directory as `unreal.log`. Run `python tools/analyze_boing_audio.py --evidence <directory> --log <directory>/unreal.log` with NumPy and Pillow available. Compare the two capture folders using `tools/compare_boing_latency.py`. Disable logging using `boing.AudioTrace 0` before ordinary gameplay measurements.

Run `tools/boing_resource_monitor.ps1` with `EditorPid` set to the UnrealEditor process, a unique `OutputCsv`, and the default 1,840-second duration. Use `-Seconds 0 -State <label>` for a single lifecycle checkpoint. If the shell does not execute local script files directly, load the script into a PowerShell script block for that invocation.

Reproduce the standalone state comparison from the project root with `python tools/verify_boing_v060_equivalence.py --archive releases/Amiga-Boing-v0.6.0.zip`. Supply GCC on PATH or through `--cxx`. The tool checks the archive digest and compiles the accepted and current solver sources side by side.
