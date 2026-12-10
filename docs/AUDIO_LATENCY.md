# Audio latency

The Windows callback request changes from 1,024 to 512 frames at 48 kHz. Unreal logs confirm both requested values were used. The callback blocks represent 21.33 ms and 10.67 ms of source audio respectively. The endpoint reported a 480-frame default device period. Its requested stream buffers were 1,920 frames with 1,024-frame callbacks and 1,440 frames with 512-frame callbacks. The endpoint buffer figures describe initialization requests.

The Windows target reads the callback size at audio-device initialization. Restart Unreal after adjusting `AudioCallbackBufferFrameSize` in `Config/DefaultEngine.ini`.

## Measured output

The controlled capture used the same Klipsch R-40PM WASAPI endpoint in two focused PIE sessions, with default spatial sound and the same playback reset. The Windows loopback stream records the mix presented to the endpoint. The onset estimate aligns a 65 ms source waveform against signed 16-bit stereo output and uses the Unreal voice-submission log time and the recorder’s first callback clock anchor. Both trials used the same [30, 150] ms search interval and a minimum normalized correlation of 0.90. One overlapped Back impact in each capture fell below the gate.

| Unreal frames per callback | Matched impacts | Minimum ms | Median ms | Maximum ms | Peak left / right PCM |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1,024 | 17 | 84.71 | 98.38 | 109.04 | 0.129 / 0.109 |
| 512 | 17 | 50.15 | 58.82 | 64.15 | 0.129 / 0.109 |

The median decreased by 39.56 ms, or 40.21%. The accepted v0.6.0 evidence reported approximately 79–102 ms. The focused baseline measured here is the control for the new percentage comparison. The candidate did not meet the exploratory sub-50 ms threshold in this capture. The audio and image streams, recorded loopback, waveform comparison and event measurements accompany the release.

## Interpreting the clocks

The analytical timestamp is in simulated seconds. The game thread processes its fixed steps at a rendered update and submits eligible sounds before the frame returns. In the candidate logging interval, all 27 submitted voices were observed and submitted in the same frame. The two suppressed events were at the default-silent front boundary. Log timestamps resolve to whole milliseconds. They measure observation-to-submission, while the Insights `BoingAudioSubmit` scope covers the actual Unreal call. Analytical collision time can precede that frame’s observation by part of a fixed step and by render scheduling. The simulation clock has no independent speaker-time epoch.

The measured output offset includes Unreal command handling, mixer scheduling, Windows buffering and recorder clock alignment. The loopback point precedes any unmeasured conversion and acoustic timing at the physical speaker. Engine and capture logs cannot isolate each downstream stage. Smaller blocks increase callbacks per second and can increase mixer CPU use. At 48 kHz the nominal frequency doubles from about 47 to 94 callbacks per second.

Initial post-restart recordings for multiple buffer sizes yielded near-silent data with no reliable waveform correlation. A three-way check found the same symptom at the accepted buffer size and traced it to editor focus muting. Those captures were excluded. Verify foreground focus before measuring. The high-correlation focused trials retained the same recorded peak and showed no clipping.
