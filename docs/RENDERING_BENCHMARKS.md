# Rendering benchmarks

For current v0.7.0 render-pass costs and preset comparisons, see the [performance baseline](PERFORMANCE_BASELINE.md) and [optimization results](OPTIMIZATION_RESULTS.md).

Edward Teach Computing. Copyright (c) 2026 Edward Teach Computing. All rights reserved.

## v0.4.0 rendering corrections

The baseline for this pass is the original v0.4.0 candidate. Both 4K profiles use the centered 18 mm camera, EV100 6.25, 100% primary and secondary screen scale, dynamic resolution disabled, hardware Lumen, VSM and TSR. The revised profile changes the key from 5,600 to 7,000 lumens and from 530 × 430 to 430 × 350 cm. It reduces the fill from 2,850 to 2,100 lumens, skylight intensity from 0.9 to 0.72, and the 55 cm contact-shadow reach to 28 cm. The local VSM defaults remain eight rays and four samples per ray. Exposure, post-processing quality, camera placement, and sphere and room assets are common to both sides.

The comparison script requests one native viewport PNG per consecutive Unreal engine frame. Each 4K fixed-pose run has 120 frames after 180 settling frames. Each moving profile has two 120-frame replays of the same low bounce and rotation. It warms up through a complete motion cycle before capturing. The second replay starts with seven more settling frames to vary the sampling phase. The native solver stays paused during the diagnostic replays. The pose script moves the mesh and its floor reflection inputs together. The hardware gameplay timings use an uninterrupted live solver with screenshot capture off during the CSV sampling interval.

The motion video shows native crops side by side at 30 FPS, with the original on the left. The floor trace covers 4K pixels x = 1120–2719 and y = 2030–2089, averaged vertically. It subtracts each column's 95th-percentile luma to suppress the stationary grid and amplifies darkening 18×. Time runs downward within each half, with the original above the corrected run. The trace includes any shading or reflected color reaching that strip. Measurements use the native PNGs. The video is display evidence and uses H.264 compression.

### Fixed-pose noise and lighting trials

The table reports Rec.709 luma mean absolute adjacent-frame change in 8-bit code values. A 24% improvement in this metric can be smaller than one hundredth of a code. The floor shadow remains soft, and the absolute temporal differences in the fixed-pose samples were too small to distinguish unaided. The fixed floor-shadow mean temporal standard deviation increased from 0.02630 to 0.02788 code values (+6.0%), even as adjacent-frame variation fell. That distinction matters for L04.

| 4K region | Original v0.4.0 | Corrected | Absolute change | Relative change |
| --- | ---: | ---: | ---: | ---: |
| Floor shadow | 0.020993 | 0.015944 | −0.005049 | −24.0% |
| Broad floor | 0.018404 | 0.005349 | −0.013055 | −70.9% |
| Reflected sphere region | 0.017257 | 0.007200 | −0.010057 | −58.3% |
| Back wall | 0.015899 | 0.001140 | −0.014759 | −92.8% |
| Side wall | 0.015982 | 0.001783 | −0.014199 | −88.8% |
| Sphere | 0.017055 | 0.008578 | −0.008477 | −49.7% |

The 1080p trials each used 32 consecutive frames. Floor-shadow mean absolute change was 0.02418 with the original candidate, 0.02149 with the revised lighting, 0.01959 with 16 VSM rays, 0.01957 with contact shadows disabled at 16 rays, 0.01917 with ray-traced shadows, 0.01121 with TAA at 16 rays, 0.02036 with Lumen final gather 2 at 16 rays, and 0.02414 or 0.01928 with a five- or twenty-frame Lumen history limit at 16 rays. The ray-traced trial gave a fainter inspected floor shadow. The TAA result reduced fixed-pose changes but softened fine detail. These alternatives did not support a change in the shipped AA, VSM sampling or Lumen history. The earlier real-time matrix below establishes their comparative timing context.

The corrective evidence is in `Saved/v040/corrections` in development and `docs/evidence/rendering/corrections` in the candidate ZIP. `capture-settings.json` records the profile, camera, engine frame IDs and poses. `trial-metrics.json` and `sequence-metrics.json` retain absolute measurements and the exact pixel rectangles.

### Live gameplay performance

Each sample used 300 live Unreal CSV frames on the RTX 4090 with the authored renderer at exact viewport dimensions and 100% internal scale. Screenshot readback was outside the timing interval.

| Resolution | Original FPS | Corrected FPS | Corrected median frame ms | Corrected P95 frame ms | Corrected game-thread median ms | Original GPU median ms | Corrected GPU median ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1920 × 1080 | 119.81 | 119.95 | 8.334 | 8.338 | 6.135 | 3.681 | 3.766 |
| 3840 × 2160 | 93.41 | 92.84 | 10.866 | 11.413 | 6.232 | 9.823 | 9.888 |

The corrected profile averaged 0.57 FPS less at 4K (−0.61%) and added 0.065 ms to median GPU time (+0.66%). The 1080p profile remained near the 120 FPS limit and added 0.085 ms of GPU time (+2.30%). These workstation runs measure the practical cost of the visible shadow change.

### Moving-shadow stability

Compare the same indexed pose across repeat A and B within each configuration. The airborne floor strip includes 73 frames at sphere-center heights of at least 255 cm. The near-contact sample has 15 frames at center heights of 165 cm or less and can include the sphere edge. The repeats remove the intended position changes from the residual. They can miss a systematic artifact common to both runs.

| 4K replay measure | Original v0.4.0 | Corrected | Absolute change | Relative change |
| --- | ---: | ---: | ---: | ---: |
| Airborne mean absolute residual | 0.02943 | 0.05651 | +0.02708 codes | +92.0% |
| Airborne P95 frame mean | 0.04201 | 0.09004 | +0.04803 codes | +114.3% |
| Near-contact mean absolute residual | 0.04998 | 0.08226 | +0.03228 codes | +64.6% |
| Near-contact P95 frame mean | 0.07667 | 0.12118 | +0.04451 codes | +58.0% |
| Airborne samples over 3 codes | 0.00070% | 0.00199% | +0.00129 percentage points | +183.3% |
| Near-contact samples over 3 codes | 0.01138% | 0.02323% | +0.01186 percentage points | +104.2% |

The moving penumbra tracked the sphere through its arc, widened with height and stayed connected at the bounce. The extra contrast near the floor was visible; differences in stochastic flicker were below ordinary visibility in the inspected comparison. The floor trace shows a continuous darkening across time and no detached dark duplicate apparent in the floor strip. For ghosting, compare moving frames 0, 12, 45 and 108 against the same poses after settling. In the original, mean luma residuals ranged from 1.72 to 1.99 codes across the sphere/floor rectangle. In the corrected profile they ranged from 1.84 to 2.03 codes. This measures history dependence and includes configured motion blur. It cannot assign that residual specifically to ghosting.

The 48-frame 1080p replay trials measured airborne/near-contact residuals of 0.01599/0.03677 codes for the original, 0.04140/0.04438 with the corrected lighting, 0.01935/0.05764 at 16 VSM rays, 0.01382/0.04229 with 16 VSM rays and contact shadows off, 0.00962/0.03457 with TAA and 16 VSM rays, and 0.01400/0.04839 with hardware ray-traced shadows. For the same first 48 poses at 4K, TAA/16 rays recorded 0.02706/0.05562, compared with 0.03190/0.04156 original and 0.04764/0.06743 corrected with TSR. TAA also had a lower motion-to-rest residual at frame 12 (1.02 vs. 1.84), but showed noisier checker edges in the inspected 4K motion crops. Ray-traced shading in the reviewed trial weakened the floor shadow. Higher VSM sampling alone did not lower both measures. The chosen profile preserves TSR's moving edge quality and has a small measured increase in pose-matched residual. On 2026-12-08, the release authority explicitly waived L03 and L04. The original tests failed their requirements, and the measurements above remain the basis for the waivers. Further optimization is optional for v0.7.0.

### Shadow contrast and indirect light

Disabling only the key's shadow casting brightened the 4K floor-shadow region by 8.64 code values in the original profile and 10.78 in the corrected profile. The correction therefore deepened the mean shadow deficit by 2.14 code values (+24.7%). The unmasked broad-floor mean was 212.79 and 212.77 respectively. At ordinary playback the corrected floor contact is easier to see, with a gradual penumbra and saturated ball colors.

For each light balance, toggle `r.Lumen.DiffuseIndirect.Allow` while holding the same pose, exposure, layout, materials and other rendering CVars. Subtract the disabled image from the enabled image within each balance. This estimates the resulting diffuse-GI contribution in encoded luma. The toggle changes skylight transport and can change ambient-occlusion fallback, and the tonemap is nonlinear. The subtraction therefore measures the output change attributable to enabling the diffuse path, including its interactions with the rest of the renderer.

| 4K wall measurement | Original v0.4.0 | Corrected | Change |
| --- | ---: | ---: | ---: |
| Lumen-on lift, back wall | 16.42 | 13.52 | −2.91 codes (−17.7%) |
| Lumen-on lift, side wall | 27.12 | 22.76 | −4.36 codes (−16.1%) |
| Side/back difference in Lumen-on lift | 10.69 | 9.24 | −1.45 codes (−13.6%) |
| Near-ball/opposite back-wall difference in Lumen-on lift | 1.81 | 0.91 | −0.90 codes (−49.5%) |
| Side/back luma gap, Lumen enabled | 1.98 | 1.70 | −0.28 codes (−14.3%) |

The Lumen-on lift is visibly apparent for both light balances, especially near the corners. Differences between the two enabled room images are subtle. In the mirrored near-ball and opposite wall samples, enabling diffuse Lumen changed mean red excess by −0.21 and −0.01 code values originally, and −0.09 and +0.02 after correction. These samples show no clearly perceptible red wall bleed. The corrected light balance makes the measured indirect lift more uniform while keeping the room and sphere color. The test covers sampled wall areas and provides no absolute irradiance or whole-scene color-bleed measurement.

### Converged static Path Tracer reference

The corrected light balance was rendered at 1920 × 1080 and 100% scale in the frozen comparison pose at EV100 6.25. The early 16-sample test displayed the progress bar. The separate 512- and 1,024-sample caps were captured after 608 and 1,120 engine frames respectively with `r.PathTracing.Denoiser=0`. The progress display remained enabled and disappeared after accumulation reached each cap. The cap-to-cap signed mean luma difference was below 0.03 code values in each sampled region. Remaining pixel differences were 0.60–1.16 mean absolute luma codes, including 1.16 in the floor-shadow region. The 1,024-sample image is suitable for comparing static composition, illumination and broad shadow shape. Path tracing uses a distinct lighting and reflection path and these captures are excluded from gameplay timing.

## Original v0.4.0 candidate evidence

## Method

The accepted v0.3.0 project was inspected before changing renderer settings. The baseline inventory records Lumen, VSM, TSR, post-process and exposure flags, actual material scalars, the live camera, and hardware capabilities.

The repeatable comparisons use a PIE-only ball pose at (110, -140, 285) cm and pitch/yaw/roll (19, 31, 17) degrees. Direct PIE viewport captures verify the pose. The preview is confirmed at the requested pixel dimensions, uses 100 percent internal screen scale, and settles for at least eight seconds before capture. The matching candidate comparison uses the accepted camera and the same EV100 as its comparison baseline. The authored final composition is evaluated separately.

Frame measurements use Unreal CSV Profiler. Average FPS is 1000 divided by mean frame time in milliseconds. P95 uses the nearest-rank sample. GPU memory samples report board-wide allocation. CPU timings are engine-reported thread metrics, and the editor preview can cap the observed FPS near 120.

Local temporal variation uses mean absolute encoded Rec.709 luma change between adjacent PNGs over fixed pixel rectangles. It documents variability in the chosen regions rather than an overall quality score. Paused temporal history and high-resolution screenshot behavior can differ from uninterrupted realtime display. Small rendering differences in these samples do not imply a platform-wide performance result.

| Original baseline | Average FPS | Median frame | P95 frame | Median GPU |
| --- | ---: | ---: | ---: | ---: |
| 1920 x 1080 | 119.3 | 8.33 ms | 8.34 ms | 3.33 ms |
| 3840 x 2160 | 103.8 | 9.58 ms | 10.48 ms | 8.65 ms |

## Final timings

Each reported timing used 300 frames after the viewport reached the measured resolution. The final rows measure animated gameplay with the final framing. The comparison rows are the fairer GPU cost comparison because both use the same fixed pose, accepted camera, EV100 6.25 and render scale.

| Configuration | Output | Average FPS | Median frame ms | P95 ms | Median game thread ms | Median GPU ms | Board sample MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| comparison-baseline | 1920x1080 | 118.61 | 8.334 | 8.722 | 7.258 | 3.436 | 14,738 |
| comparison-candidate | 1920x1080 | 118.70 | 8.334 | 8.341 | 6.751 | 3.554 | 13,773 |
| final | 1920x1080 | 119.81 | 8.333 | 8.337 | 6.171 | 3.681 | 12,258 |
| comparison-baseline | 3840x2160 | 104.05 | 9.550 | 10.334 | 7.022 | 8.454 | 15,406 |
| comparison-candidate | 3840x2160 | 99.32 | 10.016 | 10.665 | 6.704 | 9.124 | 14,549 |
| final | 3840x2160 | 93.41 | 10.700 | 11.380 | 6.224 | 9.823 | 14,449 |

The matched 4K median GPU time rose from 8.454 to 9.124 ms, about 0.67 ms or 7.9 percent. The final live 4K run averaged 93.41 FPS. These are workstation measurements, with a near-120 FPS cap apparent at 1080p. Board-level memory can include other software and changes in editor allocation, so the individual readings do not establish a game-only allocation cost.

## Renderer trials and selection

The exploratory 1080p matrix held the comparison pose and camera, EV100 5, 100 percent internal scale and eight-second settling fixed. GPU medians were 3.457 ms for hardware Lumen with VSM and TSR, 3.481 ms for software Lumen, 3.555 ms for hardware ray-traced shadows, 2.871 ms for TAA, and 3.255 ms for the screen-space reflection alternative. The hardware and software GPU timings are close enough to avoid a general speed claim. Hardware Lumen with VSM and TSR is the real-time choice. VSM gives usable soft contact at less measured GPU cost than the ray-traced shadow trial. TSR maintains the moving checkerboard and fine grid at higher quality, with a measured cost relative to TAA. Screen-space reflection trials did not provide a dependable reflected ball. The final floor pass supplies the local reflection while ordinary GI and scene reflections stay in Lumen.

Path Tracing produced a static progressive reference in the same PIE pose. Its photographed progress indicator shows that the captured reference was still converging. It was excluded from real-time performance and from the local temporal comparison.

## Regional temporal comparison

Four full-resolution frames yielded three adjacent pairs for each baseline and candidate at each resolution. The pixel rectangles below are in 1080p coordinates, with 4K coordinates doubled. Values are adjacent-frame luma mean absolute differences in 8-bit code values.

| Region | 1080p rectangle x, y, width, height | 1080p baseline | 1080p candidate | 4K baseline | 4K candidate |
| --- | --- | ---: | ---: | ---: | ---: |
| floor shadow | 794, 819, 72, 59 | 0.00665 | 0.01817 | 0.00953 | 0.01088 |
| back wall | 1055, 427, 72, 53 | 0.00048 | 0.00069 | 0.00213 | 0.00336 |
| side wall | 1300, 431, 48, 59 | 0.00068 | 0.00050 | 0.00197 | 0.00193 |
| sphere | 867, 672, 45, 45 | 0.01014 | 0.02533 | 0.02498 | 0.02254 |
| floor reflection | 877, 902, 54, 51 | 0.00414 | 0.00308 | 0.00195 | 0.00430 |

The floor-shadow sample registered more variation at both resolutions. Other regions were mixed, and the absolute differences are small. Fixed-pose snapshots cannot establish improvement to moving-shadow flicker or isolate the indirect component from total illumination. The matched side-wall/back-wall mean luma gap decreased from 1.61 to 1.44 code values at 1080p and from 2.02 to 1.56 at 4K.

Paired low-ball captures checked floor color at the predicted reflected hit. The mean red excess rose by 0.318 and 0.506 code values in the corresponding left and right rectangles when the reflected ball crossed to that side. Two unpaused samples verified that the floor's rendered center tracked the ball within 0.00003 cm. The white grid remains the dominant floor detail.
