# Memory and resources

Record the UnrealEditor PID and the active PIE viewport before measuring. The editor, tools and gameplay share the UnrealEditor process in this workflow.

| Counter | Scope |
| --- | --- |
| Working set | Pages resident in the current process, including shareable pages |
| Private commit | Memory privately committed for the editor process |
| NVIDIA `memory.used` | Board-wide VRAM, including other processes |
| WDDM dedicated, shared and committed | Per-PID Windows GPU process allocations across matching adapters |
| SoundWave data | Original PCM size, loaded asset checks and UE SoundWave object reporting where available |
| Slate data | Draw timings, cache observations and total-process resource deltas while changing panel state |

The three authored mono, 48 kHz, 16-bit sources contain 78,720 bytes of PCM payload over 0.82 seconds. Their three Unreal asset files occupy 48,394 bytes on disk. The project measures loaded SoundWave presence separately from compressed file size and mixer working memory.

Sample every minute during at least 30 minutes of continuous default playback. Keep the monitor external. Record lifecycle checkpoints before and after multiple PIE restarts and changes to reset, panel, preset and audio states. Allow the editor to settle at the same state before comparing memory. For the in-process resource readings use an Unreal object report and Insights or CSV counters.

A working-set increase can reflect resident caches, while private commit can include renderer arenas and the editor’s retained resources. A board-wide change can come from unrelated processes. A leak conclusion requires attributable growth that persists across repeated equivalent states. See the [test results](TEST_RESULTS.md) for the measured run and its limits.

## Continuous default playback

The session ran for 1,851.32 wall seconds and 1,851.383 simulated seconds. The default floating PIE viewport measured 3840 × 1988 in this desktop layout, using the preview’s automatic resolution scale. The exact 1080p and 4K performance trials ran separately at 100% scale. The process monitor collected 33 samples, including the final snapshots.

| Counter | Initial | Settled range | Final |
| --- | ---: | ---: | ---: |
| Working set, GiB | 4.514 | 4.499–4.517 | 4.517 |
| Private commit, GiB | 9.251 | 9.011–9.036 | 9.035 |
| WDDM dedicated, GiB | 4.816 | 4.816–4.819 | 4.819 |
| WDDM shared, GiB | 0.235 | 0.235–0.239 | 0.239 |
| WDDM total committed, GiB | 5.157 | 5.157–5.164 | 5.164 |
| NVIDIA board total, MiB | 12,208 | 12,150–12,212 | 12,154 |

The settled counters stayed within these ranges with all six impacts, zero out-of-bounds samples and zero dropped simulation time. The observations apply to this editor session and device.

## Lifecycle and Unreal allocations

The repeated cycles exercised PIE stop/start, reset, the visible panel, Low/Ultra switches, audio enable/disable, settings migration, persistence and Restore Defaults. Three idle snapshots after separate cycles reported private commit between 9.302 and 9.323 GiB, and WDDM dedicated allocations between 4.650 and 4.656 GiB. The live snapshots had higher allocations than these idle states, including caches from the preceding resolution and preset trials.

Unreal’s named RHI allocation summary reported 1,991.15 MB with Lumen in the resource name and 1,267.65 MB with Shadow in the name, out of 4,740.99 MB of listed non-transient RHI resources. The two classifications describe named allocations and are separate from WDDM physical residency. Unreal’s object listing reported 2.12 KB of exclusive resource accounting for each Boing SoundWave object. That figure covers the Unreal object query. The source payload and output buffers add different kinds of resource usage.

Slate workload measurements and panel-state process checkpoints are in the timing and resource evidence. Shared editor font and widget resources cannot be attributed to an individual project control with these process counters.
