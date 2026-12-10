# Graphics Quality

Use **Graphics Quality** in F1 or load a named Rendering preset. These settings apply live to the playing map's post-process volume. No restart is required.

| Preset | Lumen Final Gather | Lumen Scene Detail | Reflection method | Lumen Reflection Quality | Maximum traced roughness |
| --- | ---: | ---: | --- | ---: | ---: |
| Low | 0.50 | 0.50 | Screen space | Inactive for this method | Inactive for this method |
| Medium | 1.00 | 0.75 | Lumen | 0.75 | 0.30 |
| High | 2.00 | 1.00 | Lumen | 1.00 | 0.45 |
| Ultra | Authored | Authored | Authored | Authored | Authored |

Gather quality controls the final indirect-light computation. Scene detail changes how many smaller objects Lumen can represent. For Lumen reflections, the roughness limit bounds where the reflection path traces. Screen-space reflections can omit objects outside the camera image. The room's hardware ray-tracing path and its polished-metal hit-lighting override remain available where supported.

Ultra restores the authored values and override flags. On the Modern Original map the authored Final Gather value is 4.00 and Reflection Quality is 2.00. The provider can select different fallback paths depending on GPU and engine configuration. Output resolution, internal render scale, anti-aliasing, shadow-map quality and temporal settings are independently controlled by the existing renderer and Display profile.

**Dynamic shadows** controls whether the eligible authored and custom lights cast dynamic shadows. **Additional floor reflection** toggles the analytical sphere projection in Modern Original or the extra clear-coat contribution on custom floors. Scene reflections from the base PBR material may remain visible.

The developer comparison loads each actual production Rendering preset in a fixed Modern Original scene and a metallic multi-ball scene with studio lights. It runs two matched 240-frame trials per quality level and resolution, in forward and reverse order. Screenshots retain the same pose and exposure. Pixel differences against Ultra quantify visual changes, while medians and tails are reported separately. See [Test results](TEST_RESULTS.md) for the measured disposition.

## First matched workstation comparison

| Scene and output | Low frame / GPU | Medium frame / GPU | High frame / GPU | Ultra frame / GPU |
| --- | ---: | ---: | ---: | ---: |
| Modern Original at 1080p | 8.334 / 3.313 ms | 8.334 / 3.436 ms | 8.334 / 3.847 ms | 8.334 / 3.852 ms |
| Modern Original at 4K | 8.532 / 7.536 ms | 8.964 / 7.978 ms | 10.717 / 9.803 ms | 10.667 / 9.794 ms |
| Metallic Showcase at 1080p | 8.334 / 3.386 ms | 8.334 / 3.952 ms | 8.334 / 4.272 ms | 8.334 / 4.344 ms |
| Metallic Showcase at 4K | 8.890 / 7.966 ms | 10.917 / 10.085 ms | 12.404 / 11.550 ms | 12.675 / 11.811 ms |

These are medians of two trials at native internal scale. The 1080p frame medians stayed near 8.334 ms despite the configured zero FPS cap. The GPU timer still distinguished the profiles, and the evidence does not isolate the source of that pacing floor. At 4K, Low and Medium improved the Modern Original frame median by 20.0% and 16.0%, and the Metallic Showcase median by 29.9% and 13.9%. High was within 0.5% of Ultra in Modern Original and 2.1% faster in Metallic Showcase. Those small gaps do not establish a general High-versus-Ultra speed advantage. The full results retain each trial, P95 and P99 frame times and absolute image differences.

The native stills show the strongest distinctions in reflections and local indirect-light shading. The silhouette and composition remain aligned, and the reduced-size comparison makes the lighting differences subtle. Whole-image mean differences versus Ultra topped out at about 0.55 RGB code values. Inspect reflection regions and amplified difference images for fine detail. These measurements are from the first Release run whose runtime settings verifier still expected the earlier preference schema. That run remains unqualified.

In the 4K Metallic Showcase central ball and floor region (39%?61% of viewport width and 48%?87% of height), Low, Medium and High differed from Ultra by 1.227, 0.748 and 0.172 mean RGB code values respectively. Their corresponding P99 distances were 9, 9 and 1 code values. Low omits some reflected information and Medium retains the Lumen path. The smaller High differences were harder to distinguish in the review captures.
