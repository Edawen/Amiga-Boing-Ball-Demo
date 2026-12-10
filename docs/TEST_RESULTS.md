# Amiga Boing test results

Edward Teach Computing. Copyright © 2026 Edward Teach Computing. All rights reserved.

## v1.1.0-alpha.4 development verification

The alpha.3 archive matched the independently accepted SHA-256. Its workspace checklist records 27 PASS. A separate receipt records the extended four-ball live coverage and the 34.614 ms maximum native step in the archived 64-ball test.

The isolated offline profile passed Python, WAV, native GCC, exact 72,000-state and 897-event legacy comparison and preservation. Preservation covered 17 earlier ZIPs, all 440 MCP files and 57 protected runtime inputs. The initial integration probes reached all four stages, including Unreal automation and one-, four- and eight-ball custom geometry tests. That development run preceded the final Slate revision and recorded a fingerprint change. The current Release report provides the final evidence.

The actual 1080p input test used interface scale 0.75 with a four-ball 1,500 x 1,300 x 1,420 cm room. Changing width to 400 cm displayed a fit error and kept the original room. Cancel cleared the reset confirmation. Applying width 1,800 cm after confirmation changed the committed geometry and restarted playback. The 4K editor evidence uses the isolated Win64 Development cook and a 1.5 interface scale.

UE BuildCookRun compiled, cooked, staged and archived the portable Win64 Development project in 179.04 seconds. The actual cooked 4K client ran six colored ornaments and three festive lights. In 13.425 simulated seconds it recorded five pair impacts and zero bounds violations, overlaps, dropped time, or rejected work. That short check hit five room boundaries. The separate Release soak measures all six boundaries.

The final runtime matrix passed for actual 1, 4 and 8-ball gameplay in a 1,500 x 1,450 x 1,320 cm reflective room with three custom lights at 1080p. Each trial captured roughly 700 settled Slate frames under the existing cap and measured fixed-step scheduling and advancement through the native production Tick. Per-process memory includes the Unreal Editor and should not be read as a shipping-client footprint.

| Balls | Frame median (ms) | Frame P95 (ms) | Playback median (us) | Working set (GiB) | Private commit (GiB) |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 8.3231 | 9.0694 | 3.40 | 4.661 | 9.363 |
| 4 | 8.3291 | 9.0662 | 6.40 | 4.651 | 9.343 |
| 8 | 8.3274 | 9.0741 | 8.30 | 4.657 | 9.346 |

Normal/Wide complete-envelope clearances were 2.00/167.32 cm, 26.00/191.32 cm and 8.00/173.32 cm in count order. A seven-transition live matrix applied checkerboards, festive lighting, Metallic Ball Set, Reflective Studio, Original Room, Original Lighting and Modern Original. Applying a room retained the active balls. Returning to the original demonstration left zero custom room or lighting actors. The renderer reported Lumen hardware ray tracing enabled in all three short custom trials.

The final native 1080p Slate test moved the floor slider from 0.85 to 0.194268. Preview left the saved fraction at 0.85. Apply committed the new fraction. A subsequent red swatch applied the sRGB value #CA162F to the floor, with the other four surface values unchanged.

The visual matrix passed and was reviewed at native 1080p and 4K. It shows Modern Original, both checkerboard rooms, separately assigned faces, Solid Color, Chrome/Gold/Silver with Original Checkerboard in a reflective room, and six ornament colors under the festive lighting. Modern Original fixed-view mean RGB differences against the accepted reference were 0.291 at 1080p and 0.281 at 4K, with P99 of two RGB codes for both.

At a matched 1080p reflective-room pose, disabling Lumen scene reflections changed the sampled floor by 2.958 mean RGB codes and 14 at P99. Disabling hardware reflection rays changed it by 0.614 mean codes and 3 at P99. The shadow and reflection shapes are pose dependent. The sample includes all changes in the floor region. Median GPU time for the four-ball room was 4.426 ms at 1080p with the default reflections, 4.373 ms with hardware reflection rays disabled and 3.840 ms with scene reflections disabled. Those diagnostic timings are from 60, 150 and 150 frames respectively. The matched default 4K custom-room trial yielded a 13.030 ms frame median and 12.107 ms median GPU time.

The Modern Original standalone Unreal soak recorded 1,833.554 wall seconds and 1,802.325 simulated seconds. Counts in -X, +X, -Y, +Y, floor and ceiling order were 369, 370, 203, 204, 776 and 776. There were zero dropped seconds, bounds violations or audio buffer warnings. Live audio submissions ranged from one to two active voices and the run recorded 31 process samples.

The first current-runtime Release performance comparison retained a failure for fixed-1080p P99. Its three 300-frame trials recorded P99 of 10.5926, 10.8877 and 11.7301 ms. The median of those results was 30.256% above the 8.3587 ms reference and 0.021 ms above the existing 30% numerical threshold. All original performance evidence was preserved. The qualification kept both live soaks running so their evidence could be evaluated independently from the benchmark comparison.

Three native 1080p images captured about 0.89 seconds apart during the warm customized soak show the changing sphere positions, their wall and floor shadows, and the floor reflection of the near-floor checkerboard sphere. The capture wrote no temporary render or gameplay settings. These files and capture hashes are in the paired-soak evidence. The motion evidence is separate from the matched static Lumen comparison.

The separate customized standalone Unreal soak ran for 1,840.987 wall seconds and 1,805.483333 simulated seconds. It committed the 1,500 x 1,450 x 1,320 cm room at startup with six transient visual actors and three live lights. Four spheres produced 931 pair impacts in 1,379,400 candidate pair tests. Boundary hits in -X, +X, -Y, +Y, floor and ceiling order were 1,833, 1,793, 1,848, 1,856, 4,217 and 764. It recorded zero dropped time, out-of-bounds samples, unresolved overlaps, rejected frames, rejected steps and audio buffer warnings. The 31 process samples put settled working set at 3.538-3.568 GiB, private commit at 5.894-5.922 GiB and WDDM dedicated allocation at 2.450-2.451 GiB. The observed audio voice range was one to six at submission.

The paired-soak adoption check independently read both sessions' original logs and resource data. It verified the complete prior source inventory, exact editor module and Unreal executable hashes, and original report evidence. Two new Python regression cases reject changed runtime inputs and replaced evidence. The subsequent Release profile still evaluates visual quality, performance and all the other required checks independently.

The latest isolated cooked Win64 payload completed a 4K run after the slider and swatch changes. The room started with six ornaments, six custom visual actors and three lights. The native editor exercised light add, duplicate and remove, then changed the key light color in a draft. Its Preview changed the inspected room region by 30.248 mean RGB codes. Discard restored the lighting to within 0.400 mean codes at the same paused pose. The persisted arrangement contained the same three lights and original warm key before preview, during preview and after discard. Clean exit recorded 17.575 simulated seconds, five pair impacts and zero bounds violations, overlaps, dropped time or rejected work. The raw runtime log and executable checksum accompany the source candidate.

The final Release retry passed all 13 checks, including all 41 Python tests, both GCC and MSVC native suites, exact 72,000-state and 897-contact equivalence, Unreal compilation, automation, actual PIE and loopback audio. The runtime and asset fingerprints and compiled Unreal module/executable hashes matched the original paired-soak run. The unchanged gate passed with fixed-1080p P99 of 10.8242 ms, 29.496% above the reference and still a warning. Fixed 1080p median and P95 were 9.2912 and 10.2196 ms. Fixed 4K measured 10.7907 ms median, 11.8432 ms P99 and 9.958 ms median GPU time. The first failed comparison and its three raw fixed-1080p trials are retained in the adopted evidence. The final visual run measured Modern Original mean RGB differences of 0.300 and 0.263 at 1080p and 4K, with two codes at P99 for each. The final audible run matched 16 original submissions and three pair contacts, whose median submission-to-loopback offset was 60.200 ms.

## v1.1.0-alpha.3 development verification

The alpha.2 ZIP matched its independently accepted SHA-256 and remains frozen. The separate alpha.2 receipt records the external verification. The alpha.2 workspace checklist has 21 passing requirements.

Development Editor compiled. The isolated integration retry passed strict qualification, the existing control and preset suites, both Ball Set suites and real PIE fixture tests with independently assigned materials and both camera modes. A first integration attempt was interrupted when a second owned editor briefly became discoverable. Cleanup verified the original managed process was idle and closed only the owned editor.

The Release runtime matrix loaded four representative sets and a 64-ball stress scene. The stress scene measured 8.0 cm minimum normal camera clearance and 173.3 cm in Wide. Its short Slate tick sample measured 8.313 ms median on the qualification workstation. This sample includes the live editor workload and uses the existing frame cap. Repeated native factory changes presented 3 Metallic, 3 Checkerboard, 6 Ornaments, 3 Beach, 3 Metallic and finally zero transient actors for Factory Original. No previous actor remained tagged or visible after a switch. Each customized sphere had a private material instance.

A short live four-ball diagnostic recorded 30.633 simulated seconds, 17 sphere-pair contacts, all six boundaries and zero rejected steps, overlaps or out-of-bounds samples. It included first-run renderer warm-up and is not the timed Release soak. The first head-on contact in that fixture was logged at 0.345631068 s, consistent with a 356 cm initial gap and 1,030 cm/s closing speed. Native captures at 1080p and 4K confirm separate chrome, gold, silver and checkerboard surfaces and the Ball Set controls.

Matched Modern Original render differences averaged 0.334 RGB codes at 1080p and 0.263 at 4K, with two codes at P99 at both resolutions. On the RTX 4090 with driver 610.88, the fixed 4K trial measured 10.794 ms median, 11.370 ms P95 and 11.668 ms P99 frame time, with 9.892 ms median GPU time. The default performance gate passed and retained fixed-1080p P95 and P99 warnings at 9.862 and 10.191 ms. Those were 18.305% and 21.922% above the reference. The 4K frame median was 1.66% above its reference.

Windows WASAPI loopback matched 16 default boundary submissions and three pair event submissions. Median offsets from the Unreal voice submission to the recording were 56.746 ms for the default run and 60.169 ms for the joined pair events. Closely spaced pair submissions can overlap in the endpoint waveform. The original window-hook video produced an unchanged picture during the pair recording. It remains useful for its audio and timebase evidence. The separate 18-second 1080p desktop capture shows the four independently moving spheres and uses stereo 48 kHz WASAPI loopback. It contains 993 decoded video frames and 13 logged sphere-pair contacts, whose event IDs and positions on the video timeline are recorded. See `docs/evidence/run/multi-audible/gameplay-motion.mp4` and its sibling JSON in the source candidate.

UE BuildCookRun compiled and cooked a standalone Win64 Development application from an isolated copy using the established distribution transformation. A native startup and clean exit produced four sphere-pair contacts in 9.175 simulated seconds with all six boundaries hit, zero overlaps, zero dropped time and zero rejected work. The same cooked payload also ran Modern Original at native 4K with interface scale 1.5. It exited normally after 9.442 simulated seconds, all six boundaries hit and no dropped time or bounds violations. Original local preferences were restored. The separate 1080p native interface check opened via remapped F5 at 0.75 opacity and displayed the Windows unsaved-draft prompt. Applying an overlapping duplicate displayed a rejection and preserved the four applied IDs. Cancel returned to the running session. Discard cleared the draft, and the game then closed normally.

The fresh Modern Original live soak recorded 1,833.665 wall seconds and 1,804.308 simulated seconds. Hits in -X, +X, -Y, +Y, floor and ceiling order were 370, 370, 203, 204, 776 and 777. It recorded no dropped time, bounds violations or mixer buffer warnings. The run collected 31 process samples and observed a maximum of two active audio voices.

Fresh Release qualification passed 13 of 13 checks. Its separate four-ball live run measured 1,832.162 wall seconds and 1,802.592 simulated seconds. It performed 1,395,888 candidate pair tests and emitted 1,578 sphere-pair impacts. Hits in -X, +X, -Y, +Y, floor and ceiling order were 2,417, 2,406, 2,275, 2,271, 4,377 and 1,013. It recorded zero bounds violations, overlaps, dropped time, rejected steps, rejected frames and audio buffer warnings. There were 31 process samples and observed concurrency ranged from one to six voices at submission. The working set settled at 3.505-3.542 GiB, private commit at 5.862-5.902 GiB and per-process WDDM dedicated allocation at 2.450-2.451 GiB. See the [performance measurements](MULTI_BALL_PERFORMANCE.md) for comparison with Modern Original.

The native solver completed 216,000 steps each at 16, 32 and 64 balls on both GCC and MSVC. See the [simultaneous-contact results](SIMULTANEOUS_CONTACTS.md) for the native timing distribution, including a 64-ball 34.614 ms maximum host sample. That timing does not describe the Unreal render or audio workload.

## v1.1.0-alpha.2 development verification

The initial Integration profile completed editor compilation, the six strict checks, all seven Unreal automation groups and live PIE. PIE loaded all seven material paths and observed two analytical radius settings. The measured mesh radii were 121.919996 cm and 79.999998 cm. The analytical floor radiance parameter remained 38 for the original checkerboard and was zero for all six custom materials.

Matched factory comparisons were captured at 1920 ? 1080 with the authored pose and at 3840 ? 2160 with a translated, rotated 190 cm sphere. The 1080p median sampled RGB values for Chrome, Gold and Silver were (204, 204, 204), (215, 199, 151) and (210, 209, 207). Chrome's rectangular room-light edges were sharper than Silver's. The Beach Ball comparison showed three distinct colors at 1080p and four at the alternate pose, with the circular white cap visible at 4K. These metrics characterize those two scenes and hardware. The captures also show full descenders at native resolution and manual scales 0.75, 1.0 and 1.5.

The matched Modern Original comparison passed. Mean whole-frame differences were 0.300 and 0.269 RGB codes at 1080p and 4K, respectively. Whole-frame and floor P99 stayed at two codes at both resolutions. The Draft 2020-12 schema and six observed v1/v2 library, bundle or example documents also passed validation.

The native structural test rejected a 180 cm sphere with its center 50 cm above the floor. It accepted that diameter with the center at (?170, 0, 90) cm and reset to floor tangency. The following 5.217 simulated seconds recorded two floor hits, three side-wall hits and zero dropped time or out-of-bounds samples. Applying the seven material choices at a fixed pose did not record extra resets.

A Win64 Development cook from the active development workspace failed on the editor-plugin GameFeatureData Asset Manager rule. The established portable-source transformation disables the editor automation plugins. An isolated copy prepared with those transformations compiled, cooked, staged and archived in 124.51 seconds. The original workspace configuration remained intact. The actual cooked Development executable loaded all seven presets, saved and reloaded an independent matte snapshot, duplicated it and exported a portable bundle. A second cooked session imported the four ornament materials and exited normally. Both sessions used temporary preferences with byte-for-byte restoration afterward. The cooked Beach Ball screenshot at yaw ?90? shows the wrapped longitude boundary across the visible face. A separate cooked session previewed a red surface while the saved value remained blue. Apply saved red and Discard left that applied value intact after a second edit.

The current Release revision passed 37 Python tests, all native regression suites under GCC and MSVC, and the seven Unreal automation groups. GCC and MSVC matched all 72,000 states and 897 collision events against the accepted v0.6.0 reference. The preservation run verified 15 prior ZIP files, the three v1.0.0 records, 43 protected runtime inputs and all 440 MCP fixtures.

At fixed 4K the RTX 4090 measured 10.678 ms median frame time, 11.795 ms P99 and 9.823 ms median GPU time. The performance gate passed with fixed-1080p warnings at 9.706 ms P95 and 10.367 ms P99. Those are default-scene trials. Polished-metal runtime comparisons are visual. Windows loopback matched 16 collision sounds with a 57.61 ms median submission-to-recording offset, including the output and recording path.

The fresh Release profile passed 13 of 13 checks. Its continuous game soak ran for 1,832.965 wall seconds and 1,803.508 simulated seconds. Boundary hits were 370, 370, 203, 204, 776, 777 in negative X, positive X, negative Y, positive Y, floor and ceiling order. No dropped time, out-of-bounds samples or audio buffer warnings were recorded. The monitor collected 31 process samples. The settled working set was 3.413–3.434 GiB, private commit was 5.661–5.690 GiB and dedicated WDDM allocation was 2.317–2.318 GiB.

## v1.1.0-alpha.1 independent review corrections

The corrected Integration profile passed Unreal compilation, strict qualification, all five automation groups and live PIE. PresetReview exercised full-library and working exports, protected IDs, non-default links, dependent naming, Keep Existing, Replace, Import as New, cancellation, default remapping, stale previews and restore. Independent snapshots retained their previous gravity after an edit to the shared component.

In the native game, Export Library produced four named records and the selected physics default. Export Working Configuration produced one independent demonstration. Merge preview named the dependent Linked Review demonstration. The selected decisions added one copied record and retained four records on full restore. The linked editor changed Stage Physics to Alternate Physics and the loaded demonstration used 700 cm/s², while User Default Physics remained assigned.

Native Windows Close and Alt+F4 opened the same confirmation; Cancel left the pending field and current simulation active. Applying at the demonstration load prompt saved the 707 cm/s² working value and kept that configuration open. Discard Changes on a component load produced 360 cm/s². Cancel preserved the current values at the factory confirmation, and Discard Changes restored the 980 cm/s² factory state. Exit cancelled once, then discarded an unapplied edit and closed with 980 cm/s² still saved. Native Windows Close at 4K applied 900 cm/s² and exited with code zero.

The new captures retain the 34-unit control layout at native 1080p and 4K and at manual scales 0.75, 1 and 1.5. Independent Floor Reflection toggling affected 1,676 floor pixels by over eight RGB codes, compared with five pixels in an enabled repeat.

The first Release attempt exposed a stale preservation allowlist for the control header that now holds the native close delegate. The failed report and interrupted soak are retained. The revised check allowed that header and verified 14 prior archives, three v1.0.0 receipt and summary files, protected runtime inputs and all 440 MCP fixtures. The replacement Release run matched 72,000 states and 897 ordered contacts under GCC and MSVC.

The corrected Release visual comparisons measured 0.312 and 0.274 mean RGB codes at 1080p and 4K, respectively. Both whole-frame P99 values were two codes. The performance check passed with fixed-1080p warning values of 9.319 ms P95 and 9.867 ms P99. Fixed 4K measured 10.692 ms median and 11.585 ms P99. Windows loopback matched 16 analytical contacts at a median submission-to-recording offset of 54.70 ms.

The fresh `v110-alpha1-corrected-release` profile passed 13 of 13 checks. Its soak covered 1,833.654 wall seconds and 1,803.892 simulated seconds. The six boundary counts were 370, 370, 203, 204, 776 and 777 in negative X, positive X, negative Y, positive Y, floor and ceiling order. The run recorded zero out-of-bounds samples, zero dropped simulation time and no audio buffer warnings. The 31 process samples measured a settled working set of 3.41–3.46 GiB, private commit of 5.64–5.68 GiB and dedicated WDDM allocations of 2.315–2.317 GiB.

## v1.1.0-alpha.1 first candidate

Offline qualification passed the 35 Python regressions, the GCC solver, playback and collision-audio suites, and exact comparison of 72,000 states and 897 collisions. The preservation gate checked all 13 prior archive files, three v1.0.0 receipt and summary files, the accepted runtime inputs outside the alpha.1 edit scope and all 440 MCP fixtures. Unreal 5.8.4 compiled the Development Editor target. Integration passed strict qualification, four native automation groups and live PIE covering camera fit, playback, pause, audio preview and settings migration.

On native 1080p and 4K Windows game clients, the 34-unit action and entry layout retained complete descenders at manual scales 0.75, 1 and 1.5. The first draft layout still clipped short buttons because several rows split available space. Switching those rows to content-driven height corrected the observed clipping. The native walkthrough applied opacity 0.825, remapped reset to F5, and returned the ball from 132.80 pixels away to within 0.011 pixels of its reference centroid. Creating a demonstration, setting it as default and confirming a later load worked through the live F1 panel. The first Load action retained the modified working quality and displayed the warning.

The rendering walkthrough observed independent shadow and reflection toggles and cycled Low, Medium, High and Ultra. At a paused near-floor pose, switching off Floor Reflection changed 1,643 measured floor pixels by more than eight RGB codes in at least one channel. Comparing the enabled frame with a re-enabled repeat gave five such pixels. The floor tooltip explains the reflected sphere image and its distinction from the cast shadow. The authored shadow, reflection and Lumen behavior remains the same as v1.0.0.

Release fixed-pose captures had full-scene mean differences of 0.300 and 0.261 RGB codes at 1080p and 4K, with no region over two codes at P99. The performance gate passed and retained the fixed-1080p P99 warning at 9.457 ms. Fixed 4K measured 10.671 ms median and 11.599 ms P99. Windows loopback matched 16 analytical contacts, with a median submission-to-capture offset of 54.36 ms and a range of 50.03–61.03 ms. The measurement includes the Windows output and recording path.

The fresh `v110-alpha1-release` report passed all 13 checks. The native suites and exact state and collision comparison passed with both GCC and MSVC. The standalone Unreal soak measured 1,833.378 wall seconds and 1,804.233 simulated seconds. All six boundaries registered impacts. It recorded zero out-of-bounds samples, zero dropped time and no audio-buffer warnings. The 31 resource samples included settled working sets of about 3.42–3.46 GiB and approximately 2.32 GiB of process-dedicated GPU memory.

## v1.0.0 production review

The Win64 Shipping target compiled with UE 5.8.4 from clean portable source inputs. UAT completed the Win64 cook, stage, Pak and IoStore archive. The extracted Shipping game ran from a separate install directory at native 1920 × 1080 windowed and 3840 × 2160 fullscreen on Windows 11 Pro x64 build 26200, using an RTX 4090 and driver 610.88. The native game reported 192 Windows DPI. The reviewed viewport remained usable with the panel visible and hidden, and the walkthrough resized it to 1600 × 900. About showed version 1.0.0 and the Edward Teach Computing copyright.

The Shipping walkthrough exercised single-step, four playback rates, changed gravity, switched camera, applied all four rendering presets and toggled dynamic shadows and reflections. It remapped reset to F5, changed UI scale and opacity, verified first startup, legacy migration, malformed preference recovery, restart persistence and Restore Defaults, and exited through the interface with code 0. During the five-minute standalone desktop run, a diagnostic sample showed all six boundaries exercised and zero out-of-bounds samples. The default speaker capture recorded nonzero signed 16-bit stereo PCM at 48 kHz.

The exact Shipping process had no listening TCP sockets or UDP endpoints at the sampled inspection. UnrealPak inspection confirmed the Boing startup map, game DPI flag, disabled remote Python settings, absence of the Android File Server credential, version 1.0.0 and the 512-frame audio callback. See the [security scope](SECURITY.md).

The current Release profile passed 35 Python regressions, five native simulation suites, fixed-step playback and collision-audio tests with GCC and MSVC. Both compilers matched all 72,000 states and 897 ordered collisions against the accepted v0.6.0 numerical reference. The profile passed all six strict checks, Unreal automation and live control checks. The default and Wide camera views cleared the movement envelope by 2.00 cm and 167.32 cm, respectively. Live checks observed mute persistence, a guarded test preview and a voice for the front boundary when explicitly enabled.

At native 1080p and 4K, the fixed-pose captures differed from the accepted reference by 0.337 and 0.274 mean RGB codes, respectively. All reported region P99 differences were two codes. Manual review of the matched captures and amplified differences confirmed the room framing, grid, checkerboard and floor shadow. The real-time loopback matched 16 analytical impacts with submission-to-recording offsets of 48.33–63.99 ms and a 54.99 ms median. It confirmed default front-impact suppression. The measured offset includes the Windows output and recording path.

Fixed 4K frame time measured 10.647 ms median and 11.539 ms P99. Median GPU time was 9.754 ms. Fixed 1080p measured 8.334 ms median and 9.877 ms P99. The latter was 18.2% above the reference and 0.372 ms above the later v0.9.0 observation. The qualification warning persisted and the performance gate passed. The historical moving 1080p limitation remains documented.

The fresh `v100-release` run passed all 13 checks. Its continuous Unreal game soak measured 1,838.210 wall seconds and 1,804.892 simulated seconds. Boundary totals were 370, 370, 203, 204, 777 and 777 in −X, +X, −Y, +Y, floor and ceiling order. It recorded zero out-of-bounds samples, zero dropped simulation time and no audio-buffer warnings. The 31 resource samples included settled working set of 3.41–3.43 GiB and process-specific WDDM dedicated allocations of 2.32 GiB. The Release run did not adopt a historical soak.

The verified Windows bootstrapper launched the exact extracted Shipping executable. On the completed desktop probe the checkerboard centroid moved 0.02 px while paused and 235.38 px after resume. Test Sound loopback peaks were 3,109 PCM counts at the default volume, one count while muted and 1,102 at a master-volume setting of 0.283. The game closed with exit code zero.

The Windows Sandbox guest identified Windows 11 Enterprise x64 build 26100, found no development tools, and reported a virtual RTX 4090 adapter (10.0.26100.1150) and a 3840 × 2160 Remote Display Adapter (10.0.26100.9711). CIM listed no audio endpoint. Two attempts returned `0x80370106`. In recovered sessions the signed Microsoft Visual C++ x64 14.52.37029 installer stalled, including from guest-local storage while applying `vcRuntimeMinimum_x64.msi`. The prerequisite failure prevented a clean standard-user Shipping launch, DirectX capability measurement and guest audio and DPI verification.

The exact source ZIP passed a separate Linux extraction, which reproduced the distribution fingerprint and reconstructed the development fingerprint. A fresh Windows extraction compiled the Development Editor target and passed both Quick checks. Unreal opened `L_Boing` by default. The owned PIE session displayed the F1 control panel, showed a 400.29 px checkerboard displacement in successive running captures, and recorded 48 kHz stereo loopback with a peak of 3,259 PCM counts. PIE stopped and the editor exited with code zero. In the Release audio evidence, matched +X wall events had left/right peak ratios of 1.34–1.53, while −X wall events measured 0.69–0.72.

In a separate Shipping run, switching the Windows default output from the Klipsch speakers to the NVIDIA monitor endpoint and back produced loopback peaks of 3,258, 3,232 and 4,172 PCM counts. The same game process stayed active, closed with exit code zero and left the original default output selected. This exercise covers that device pair on the workstation.

## v0.9.0 release preparation

The accepted v0.8.0 archive matched its published SHA-256 and compiled as a fresh Development Editor project using UE 5.8.4, MSVC 14.51.36260 and Windows SDK 10.0.28000.0. Build Tool generated its intermediate data locally without using the original workspace's `Binaries` or `Intermediate`. The first live attempt exposed an MCP server auto-start preference normally supplied by the development workspace. The second reached strict and UE automation checks and identified the external v0.7.0 settings fixture dependency. After supplying both, the extracted project passed strict, runtime, Unreal automation, WAV, audible output and Python checks. Follow the [source build instructions](BUILD_FROM_SOURCE.md) to reconstruct these inputs.

The initial v0.9.0 cook failed because an unused asset scan referenced `GameFeatureData` with its owning plugin unavailable in the sanitized project. Removing that configuration entry allowed Development and Shipping builds to cook. Native display checks at 200% Windows DPI exposed scaling of a nominal 1920 × 1080 window to 3840 × 2160 physical pixels. Enabling Unreal's high-DPI game mode restored a native 1920 × 1080 client while retaining the native 4K client. Scrolling to the About panel also exposed a clipped copyright line, leading to an explicit wrapping width and height based on the text.

The final independently extracted Shipping game passed 1920 × 1080 windowed and 3840 × 2160 fullscreen startup, animation, pause and reset. The walkthrough applied and measured single-step, four playback speeds, all four rendering presets, gravity, shadow and reflection switches, mute, volume, camera changes and diagnostics. It remapped Reset to F5, resized the client to 1600 × 900, applied display scale and opacity, verified the full About notice and exited through the UI with code 0. First run, restart persistence, version-1 preference migration, malformed recovery and Restore Defaults passed. The WASAPI recording contained 12.26 seconds of signed 16-bit stereo PCM at 48 kHz, with peak absolute sample 4,216 and no flagged callbacks.

The Windows 11 Pro x64 build 26200 workstation used an RTX 4090 with NVIDIA driver 610.88. The Shipping process reported 192 Windows DPI. The same extracted payload ran from a read-only UDF CD-ROM image under a medium-integrity Windows account. A write probe to the volume failed, and the preference-backed diagnostics toggle worked. The signed Microsoft XAudio redistributable validated, and the Shipping executable's dependency list contained the documented Microsoft Visual C++ runtime imports. The exact extracted Shipping process had no TCP listener or UDP endpoints during the runtime spot check.

The independently extracted Shipping executable then ran with default preferences for 600.0 wall-clock seconds after the Boing scene began rendering. The desktop probe made 20 periodic process and window checks with game screenshots and observed a clean exit. This Shipping check uses visible game behavior rather than enabling development telemetry in the production executable. The Release profile separately measures simulation time, collision counts, bounds, discarded time, voices and resources on the development revision.

Release qualification ran 34 Python regressions and the native simulation, fixed-step playback and collision-audio suites under GCC and MSVC. Both compilers matched all 72,000 states and 897 analytical collision events against the accepted v0.6.0 reference. The native 1080p and 4K fixed views passed the visual thresholds and manual review. The whole-frame mean differences were 0.337 and 0.274 RGB codes, respectively. Every reported region P99 was two codes.

The pawn-free Release PIE test reported minimum camera envelope clearance of 2.00 cm for the default view and 167.32 cm for Wide. It observed the unchanged 1/120-second step, reset while paused, resumed playback, ready impact SoundWaves and a live enabled front-boundary voice. The recorded default loopback included floor, wall and ceiling voices and the expected front-boundary suppression.

The matched performance gate passed. Fixed 4K frame time measured 10.780 ms median and 11.642 ms P99. Fixed 1080p P99 measured 9.288 ms against 8.359 ms in the reference, an 11.1% increase that triggered the warning band. No failure threshold was reached. The original v0.7.0 moving 1080p P99 limitation remains part of the accepted moving reference.

All 13 checks in `v090-release-final` passed. The new live soak recorded 1,831.366 wall seconds and 1,801.833 simulated seconds. The six counters ended at 369, 370, 203, 203, 775 and 776 for −X, +X, −Y, +Y, floor and ceiling. There were zero out-of-bounds samples, zero unexplained dropped simulation time, no audio-buffer warnings and 31 resource samples. This report contains current observations and references the historical L03 and L04 waiver evidence without changing the original outcomes.

The documented root executable launched the extracted Shipping game. The measured Shipping pause drift was 0.02 pixels and resume moved the sphere centroid by 407.98 pixels between captures. Its on-screen diagnostics showed 13, 13, seven, eight, 27 and 28 impacts across the same six boundaries with zero outside samples after 64.467 simulated seconds.

The first source packaging verification rejected generated files under `soak/user/` in the live report's evidence inventory. The packager now keeps hashes for those files in the external inventory and embeds the actual soak log, resource readings, launch record and summary. A regression checks both behaviors. No candidate was promoted from the rejected stage. The application was unchanged by this packaging correction.

The `v090-release-staging-fix` rerun passed all 13 checks and validated the recorded 1,801.833 simulated-second soak through `--soak-evidence`. All 35 Python regressions passed on Windows and Ubuntu under WSL. The rerun used fresh matching visual captures and speaker loopback. Fixed 4K measured 10.808 ms median and 11.644 ms P99. Fixed 1080p P99 measured 9.505 ms, 13.7% above the 8.359 ms reference and within the warning band. The earlier live report remains available with its original fingerprint and unmodified evidence.

After the source ZIP passed staging verification, a separate clean extraction compiled the Development Editor target in 54.15 seconds. The extracted editor loaded L_Boing on startup, ran PIE and stopped cleanly. Ubuntu independently recomputed the portable source fingerprint. Both verified review ZIPs were promoted byte-for-byte. Post-promotion verification confirmed 366 source and 40 binary manifest records. The source verification also checked 15 PNGs, five WAVs, one decoded video and the binding between the source report's Shipping executable digest and the binary manifest.

## v0.8.0 independent regression correction

The review of the first candidate found TEST-080-001 in `test_failure_timeout_missing_and_cleanup`. Two independent Linux runs passed 27 of 28 tests. The ordinary child was expected to exit with code 7, but its 0.3-second deadline expired and termination returned −9. A separate Python startup measurement took about 0.67 seconds.

The fixture now gives ordinary children 10 seconds and explicitly gives the deliberately delayed child 0.3 seconds. Exit handling, dependency blocking, timeout detection, cleanup, report generation and duplicate report protection retain their original assertions. Production timeout handling is unchanged.

Six consecutive Windows runs and three Ubuntu runs under WSL with Python 3.14.4 passed all 28 tests. The sixth Windows run added a 0.75-second startup delay to Python `-c` children, exercising the timing condition reported by the independent reviewer. Per-run logs are in `Saved/Qualification/v080-test-080-001-regressions/`.

The release gate rejected the original qualification report because its project fingerprint differed from the corrected revision. The original archive still matched its published SHA-256 after the rejection.

The new `v080-test-080-001-release` report passed all 13 Release checks for the corrected fingerprint. It includes fresh Python, GCC, MSVC, exact simulation comparison, Unreal build and live PIE, visual, performance and recorded audio evidence. It used `--soak-evidence` to revalidate the existing 1,803.536-second live soak for the exact preserved runtime. The fresh fixed-pose captures passed their regional thresholds and were inspected against the references. The manual review records the current image hashes.

## v0.8.0 original automated qualification

The qualification infrastructure verifies dependency ordering, missing compiler classification, child exit failures, timeouts, cleanup, duplicated report protection, stale or invalid evidence, unauthorized waivers and manual image review binding. An actual promotion invocation using a deliberately failed qualification report returned a failure and left the release path untouched.

The standalone suites and exact v0.6.0 comparison ran under GCC and MSVC. The comparison retained all 72,000 states and 897 analytical collision records. Unreal Build Tool freshly compiled the unchanged v0.8.0 Development Editor sources using the installed Windows toolchain.

An initial live soak shared the workstation with a second Unreal instance and logged 0.103483 seconds of dropped simulation time. The failed evidence remains in `Saved/Qualification/early-live-v080`. The repeated soak used an exclusive standalone game process. A first live Integration attempt exposed the editor console's single-statement script transport. Cleanup stopped its PIE session and closed its owned editor. The retained report is under `Saved/Qualification/v080-integration-observed`.

The exclusive run lasted 1,803.536 wall seconds and 1,802.858333 simulated seconds. It exercised all six boundaries with zero out-of-bounds samples, zero dropped time and no recorded audio-buffer warnings. It submitted 2,495 voices. The logged active count at submission ranged from one to two, showing earlier voices cleared. The 31 resource samples showed settled private commit of approximately 5.49–5.54 GiB and per-process WDDM dedicated allocation of approximately 2.31–2.32 GiB. The Soak profile independently evaluated the retained raw log and resource CSV.

A cross-check of the live collision and voice identifiers found 2,698 unique analytical impacts and 2,495 unique voice submissions. The 203 omitted submissions were the default-suppressed front contacts.

Integration passed the six strict editor checks, three Unreal automation cases and the owned PIE runtime checks. The live rate observations were 0.2494×, 0.4988×, 0.9898× and 1.9963× for the four configured rates. With front sound enabled, the trace recorded a front voice at 6.6502 simulated seconds. Legacy preferences migrated, mute survived a fresh PIE session, and the original preference bytes were restored.

The Visual profile passed at both native resolutions. The whole-frame mean differences were 0.312 RGB codes at 1080p and 0.258 at 4K. All measured region P99 values were at most two codes. The Release run captures its own matched images for the promotion review.

The Performance profile collected 21 complete native timing trials on the matching RTX 4090 workstation. Median/P99 frame times were 8.334/8.682 ms at fixed 1080p, 10.529/11.366 ms at fixed 4K and 8.334/8.830 ms at moving 1080p. All repeatable threshold checks passed. The accepted v0.7.0 moving P99 limitation remains recorded as its reference.

All seven profiles were exercised. The final Release profile completed 13 checks, including all 28 Python tests, the standalone suites and equivalence checks under GCC and MSVC, a fresh Win64 editor compilation and actual Unreal integration. Its 21 current performance trials produced no threshold warnings. Current fixed 4K median/P99 was 10.734/11.465 ms.

The Release loopback matched 16 floor, wall and ceiling impacts. Submission-to-recorded-output offsets ranged from 49.80 to 64.55 ms with a 56.97 ms median. The recording verified default front suppression and used the accepted 512-frame callback. The manual fixed-pose review covered the exact Release image hashes. The release archive includes the qualification report, its evidence and the review record.

## v0.7.0 performance

Unreal Engine 5.8.4 compiled and linked the Win64 Development Editor target, including the new trace scopes. The five GCC simulation suites, standalone playback and collision-audio tests passed. The v0.6.0 equivalence check matched all 72,000 states and 897 collision records exactly. The original 14 Python tests and the new profiling tests exercise the release and timing tools.

The matched WASAPI loopback comparison measured 98.38 ms median at 1,024 frames and 58.82 ms at 512 frames, with the same recorded peak level. All 27 submitted voices in the candidate dispatch sample corresponded to an observed collision in the same gameplay frame. See [audio latency](AUDIO_LATENCY.md).

The uninterrupted default run lasted 1,851.32 wall seconds and 1,851.383 simulated seconds. It presented 221,993 poses with zero dropped time, zero out-of-bounds samples, zero maximum presentation error and no logged audio-buffer warnings. Collision counts in −X, +X, −Y, +Y, floor and ceiling order were 379, 380, 209, 209, 797 and 797. The next PIE session began at the configured initial state.

In the next PIE start, all three SoundWave objects were resident at 0.00833 simulated seconds, before the first default collision at about 0.94817 seconds. During the extended run, 23 of 37 sparse voice checks found zero active project voices, 12 found one and two found two. The event records reported no eligible drops in the matched dispatch window. See [memory and resources](MEMORY_AND_RESOURCES.md).

The 19 Python checks include all 14 existing regressions. All three Unreal controls automation cases passed in the 512-frame configuration. Live PIE verified no pawn, both camera envelopes, a single 1/120-second paused step, a paused reset, the preview sound and its mute guard, the panel and diagnostic bindings, Escape and resumed playback. Native Slate actions switched Low/Ultra and audio enablement. A version-1 preferences file loaded with default audio, migrated to version 2 when saved, and retained its muted state after restart. Restore Defaults restored the original preferences.

Final strict qualification passed all six checks with PIE stopped and the clean 13-actor Boing level loaded. All 440 MCP fixture digests and all six previous release digests matched.

## v0.6.0 collision audio

UE 5.8.4 compiled the Win64 Development Editor build. The five native simulation suites, the standalone playback tests and collision-audio tests passed. A GCC comparison against the independently accepted v0.5.0 source matched all 72,000 solver states through 600 seconds with observation enabled and verified 897 ordered events. All 14 Python regressions and three Unreal automation cases passed.

The 12-second gameplay recording carries actual Windows 48 kHz stereo loopback audio. In its measured interior, 17 submitted floor, wall and ceiling voices matched the source waveform, and the default-silent front contact remained in the analytical trace. Stereo peaks were below 0.12 full scale. The 17 estimated submission-to-loopback offsets ranged from 79 to 102 ms. Overlapping strikes weakened two correlations, and the comparison estimates operating-system buffering and the recording clock together. The archive provides the video, uncompressed loopback, waveform annotations, source matches and original assets.

The uninterrupted default run lasted 611.383 simulated seconds and presented 72,300 poses with zero out-of-bounds samples and zero maximum position error. Impacts in −X, +X, −Y, +Y, floor and ceiling order were 125, 126, 69, 69, 263 and 263. A new PIE session began at the configured initial state. The camera probe verified the accepted framing and no pawns, and all 440 MCP fixture hashes matched. Strict qualification passed six of six with PIE stopped.

The live paused test crossed a wall and then an enabled front plane in two independent runs at 0.100 simulated seconds. Each produced one voice through 16 single steps, including the intervening nonimpact steps. The 2D preview emitted gain 0.25 using both sliders set to 0.50. Mute and disabling audio suppressed the preview. Preferences survived PIE restart, audio-only defaults kept the custom physics values, and full defaults restored the original demonstration. Live measurements returned approximately 0.249×, 0.498×, 0.996×, and 1.991×. Remapping mute to F6 worked in PIE and restoring defaults returned F4.

### Preliminary overhead

Two 300-frame 1080p samples on the same RTX 4090 project compared audio enabled and muted at 100% scale. Median total frame time was 8.3335 versus 8.3334 ms, median GPU time 3.877 versus 3.855 ms, and median game-thread time 7.569 versus 6.952 ms. These short moving-gameplay samples include frame-to-frame and run-order effects. The game-thread difference is an observed sample difference and does not isolate mixer cost.

Nine batches of 72,000 native steps per condition measured 4.679 ms median without event collection and 4.736 ms with it. This isolates observer cost from Unreal voice creation and rendering. Comprehensive profiling remains v0.7.0 work.

## v0.5.0 demonstration controls

The Win64 Development Editor target compiled and linked under UE 5.8.4. Automatic startup loaded the clean 13-actor Boing map. The live camera probe measured 390.781201 cm horizontal and 2.000002 cm vertical full-sphere clearance with BoingCamera and zero pawns.

The standalone fixed-step driver passed its playback and parameter tests. The five accepted GCC solver suites, including the 600-second standalone run, and the 14 existing Python regressions passed. Unreal automation exercised settings round-trip, invalid files, Restore Defaults, preset mapping and shortcut handling.

The [v0.5.0 checklist](V050_ACCEPTANCE_CHECKLIST.md) records live control readbacks and the native-resolution UI verification. The accepted Boing map, assets, mathematical solver, GameMode and renderer configuration matched the v0.4.0 baseline. All 440 MCP fixture file hashes matched the prior inventory.

The release build ran continuously for 623.350 simulated seconds over 625.103 wall seconds. It presented 74,066 poses with zero outside the envelope and zero maximum presentation error. Impact counts in −X, +X, −Y, +Y, floor and ceiling order were 128, 128, 70, 71, 268 and 268. A new PIE session reset the configured pose and counters. Strict qualification then passed all six checks with PIE stopped.

Final live checks exercised the controls, alternate camera, rendering presets, persisted settings, Restore Defaults and text-focus shortcut suppression. A live F3 remap opened and closed the panel, and Restore Defaults reinstated F1. The 1080p diagnostic capture showed simulation time 0, the default position and velocities, six zeroed counters and Ultra.

### Interface performance

Each RTX 4090 sample used 300 Unreal CSV frames at native output and 100% render scale. The matched 4K samples froze the default ball pose and held the camera, renderer and resolution constant.

| Mode | Average FPS | Median GPU ms | Median frame ms |
| --- | ---: | ---: | ---: |
| 1080p live, hidden | 119.29 | 4.025 | 8.334 |
| 1080p live, controls | 119.94 | 3.807 | 8.333 |
| 4K live, hidden | 86.67 | 10.397 | 11.429 |
| 4K live, controls | 94.31 | 9.751 | 10.852 |
| 4K matched, hidden | 91.65 | 9.764 | 10.832 |
| 4K matched, controls | 92.26 | 9.818 | 10.862 |
| 4K matched, diagnostics | 95.78 | 9.559 | 10.651 |

In the matched runs, the visible panel added about 0.053 ms median GPU time and 0.030 ms median frame time. The diagnostics-only observation was lower than the hidden sample. Short sequential samples include run-to-run variability, and live paired figures also reflect different ball poses. The raw timing CSVs are included in the candidate.

## v0.4.0 rendering acceptance corrections

Fresh GCC and MSVC builds each passed all five native simulation suites and independently reproduced a 600-second standalone run with 72,000 samples and a maximum relative energy error of 2.71741e-14. All 14 Python regressions passed. The capture, analysis, scene-authoring and packaging scripts passed Python compilation.

Unreal Build Tool returned exit code 0 for the Win64 Development Editor target and found it up to date. The restarted UE 5.8.4 editor loaded the clean 13-actor Boing map. The runtime probe confirmed zero pawns, BoingCamera as view target, and 390.781201 cm horizontal and 2.000002 cm vertical minimum clearance.

The uninterrupted PIE run lasted 627.837 wall seconds and 625.969235 simulated seconds. It presented 73,898 poses with zero out of bounds and 0 cm maximum position error. The six impact counts were 128, 129, 70, 71, 269 and 270. A new PIE session reproduced the exact initial position, orientation, timer and contact counts. The corrected map stayed byte-identical across gameplay and the 440 MCP fixtures retained their original digests.

Strict qualification passed all six checks with PIE stopped. The final live 1080p, 4K and rotation images were inspected. See the [rendering benchmarks](RENDERING_BENCHMARKS.md) for the matched motion and diffuse diagnostics, native-resolution timing and Path Tracer convergence.

On 2026-12-08, independent review verified ZIP integrity, 157 of 157 manifest entries, 14 of 14 Python tests, five of five GCC suites, 45 of 45 PNGs and six of six archived strict qualification checks. The reviewer accepted the final 4K gameplay screenshot. The release authority explicitly waived L03 and L04. Their original failed test results and evidence were retained.

## v0.4.0 rebuilt release candidate

Approved Unreal Build Tool compilation of the final reflected-floor presentation adapter passed for Win64 Development Editor. The restarted UE 5.8.4 editor opened clean L_Boing. All five native solver suites passed after fresh MSVC and GCC builds, and all 14 Python regressions passed. The pure solver and accepted sphere and checkerboard assets match v0.3.0.

The uninterrupted final run presented 73,901 poses in 617.825846 simulated seconds with zero out of bounds and 0.000000000 cm maximum position error. All six impact counts were positive, including 69 at the invisible front boundary. Reset reproduced the initial state. The authored map remained stable and all 440 MCP fixture hashes matched.

Strict qualification passed all six checks with PIE stopped. Final 1080p and 4K gameplay images, same-pose comparisons, floor reflection readback and measured renderer costs are linked from the [v0.4.0 checklist](V040_ACCEPTANCE_CHECKLIST.md) and [benchmarks](RENDERING_BENCHMARKS.md).

## v0.3.0 corrected release candidate

Approved Remote CLI compilation of the Win64 Development Editor target succeeded. Unreal Engine 5.8.4 started without a map override and opened the clean Boing map with 12 actors. In PIE, the local PlayerController selected BoingCamera and no pawn spawned. A representative MCP fixture session retained GameModeBase. The full movement envelope cleared the fixed camera planes by at least 453.188 cm horizontally and 2.000 cm vertically. Three distinct inspected gameplay frames show the unobscured rotating sphere and moving shadows.

The continuous first run reached 631.195903 simulated seconds in 631.780 wall seconds, presenting 75,498 poses with zero out-of-bounds samples and 0.000000000 cm maximum position error. Impact counts in -X, +X, -Y, +Y, floor, ceiling order were 129, 130, 71, 71, 271, 272. The second session reset to the initial pose, identity quaternion, zero timer and zero contact counts. The saved map, all six approved Boing assets, and the 440-file MCP inventory matched their baselines.

Fresh MSVC 14.51.36260 and GCC 16.2.0 builds passed the five standalone native suites on each compiler. Both logged 72,000 samples and a 2.71741e-14 maximum relative energy error. All 13 Python regressions and the two legacy remote smoke tests passed. The strict UE Remote CLI v1.0.0 qualification passed all six checks with PIE stopped. See the [v0.3.0 checklist](V030_ACCEPTANCE_CHECKLIST.md) for both runs and artifact paths.

## v0.2.0 accepted evidence

## Final corrective pass

- The existing gameplay camera and ball transform were preserved. Unreal loaded `SM_BoingBall_UV128` with 8,383 LOD0 render vertices and 16,128 triangles. The origin pivot and 50 cm local bounds yield a 243.84 cm diameter at scale 2.4384.
- The 1080p gameplay capture shows the entire ball, floor, back wall and both side walls. Dedicated upper, lower and +X views show orderly pole convergence and no visible gap at the longitude seam. A PIE-only rotation at pitch 24°, yaw 45°, roll 15° produced separate attachment evidence.
- Empty-map reconstruction and reload passed in `/Game/BoingAcceptanceV020`. All 12 actors were present after reload. The development Boing and MCP file SHA-256 inventories matched before and after reconstruction. The development level was reloaded afterward.
- Six scene tests and four packaging verifier tests passed. The new geometry test checks export counts, normals, the shared seam position with split UV indices, and distinct positions in every face.

| Capture | Resolution | Current report in Saved |
| --- | --- | --- |
| Editor | 1920 × 1080 | `boing-v020-final-editor.json` |
| Gameplay | 1920 × 1080 | `boing-v020-final-gameplay.json` |
| Gameplay 4K | 3840 × 2160 | `boing-v020-final-gameplay-4k.json` |
| Rotation | 1920 × 1080 | `boing-v020-final-rotation.json` |
| Both poles and seam | 1920 × 1080 | `boing-v020-final-north.json`, `boing-v020-final-south.json`, `boing-v020-final-seam.json` |
| Grain pairs | 1920 × 1080 | `boing-v020-grain-{baseline,release}-{a,b}.json` |

The grain comparison used two fresh PIE sessions, the same camera, identical 1920 × 1080 capture settings, fixed EV100 5, and an eight-second settling wait before each capture sequence. The baseline ran Lumen final-gather/scene-lighting quality 1/1. The release ran 3/2. Mean absolute frame-to-frame difference in the green channel, on a 0–255 scale, fell from 0.307 to 0.163 in the floor/shadow region (x 900–1019, y 970–1039) and from 0.291 to 0.124 on the back wall (x 775–814, y 320–359). This measures temporal variation in those regions for one pair per setting. The PIE overrides were discarded when the sessions ended.

Independent PowerShell qualification passed all six checks in 3.673 seconds, with zero failures, zero skips, and `qualified: true`. The verified report is `boing-v020-final-20261207-145542.json` in development and `docs/evidence/qualification.json` in the accepted v0.2.0 ZIP. It postdates the final map and mesh writes. It identifies UE 5.8.4, the project's descriptor, `/Game/Boing/Maps/L_Boing`, 12 actors, no dirty packages, stopped PIE, a build environment with no blockers, and a 1920 × 1080 screenshot.

The report validates the configured editor startup map `/Game/Boing/Maps/L_Boing.L_Boing`. The effective startup value in the current editor process remains `/Game/MCPTests/L_MCP_Original.L_MCP_Original`. Confirm startup behavior at the next editor restart. Compilation and opening the archive's extracted project in Unreal were not part of this pass.

The final local attempt returned 5 passes, 1 failure and 0 skips in 3.710 seconds. WinError 5 prevented local DotNet discovery. The independent passing report is the release evidence.

## Earlier v0.2.0 corrective pass

- PIE selected `CineCameraActor_0` at (0, −1300, 650) cm, pitch −6°, yaw 90°, roll 0°. The lens reported 18 mm and the camera manager reported 66.85° FOV. A default pawn spawned at the camera location, while the view target remained the camera.
- The editor and PIE both reported the ball centered at (0, 0, 0) cm before correction, level with the floor surface. Moving it to Z = 400 cm while retaining the same camera restored the composition. The final PIE scale was 2.4384 on each axis. At a measured 50 cm mesh radius this gives a 243.84 cm diameter.
- The LOD0 mesh reported 559 render vertices and 960 triangles via `StaticMesh.get_num_vertices(0)` and `get_num_triangles(0)`.
- The material-only 1080p PIE capture showed stronger matte grid lines and saturated red. The subsequent lighting capture showed reduced side-wall bands and visible soft floor shadow. The full ball, floor, back wall and both sides are visible.
- Current captures in development are recorded below. Archive filenames are assigned by the packager on a successful release run.

| Role | Resolution | CLI report under Saved |
| --- | --- | --- |
| Editor | 1920 × 1080 | `boing-v020-pass2-editor.json` |
| Gameplay | 1920 × 1080 | `boing-v020-pass2-gameplay.json` |
| Gameplay 4K | 3840 × 2160 | `boing-v020-pass2-gameplay-4k.json` |
| Rotation | 1920 × 1080 | `boing-v020-pass2-rotation-verified.json` |

The first rotation attempt returned false because PIE treated the mesh as static. A second attempt changed mobility in the PIE copy, confirmed pitch 24°, yaw 45°, roll 15°, and showed the checkerboard turning with the mesh. Stopping PIE discarded the temporary pose.

Five scene tests and four packaging verifier tests passed. The packager rejected the failed qualification report and left the existing candidate intact.

Earlier strict qualification in `Saved/boing-v020-pass2-qualification.json` returned 5 passes, 1 failure, 0 skips and `qualified: false` in 3.717 seconds. Build-environment discovery failed with WinError 5 at the Unreal Engine DotNet directory.

Run from regular Windows PowerShell for independent qualification:

```powershell
$project = '[workstation path omitted] Projects\Demo_Amiga_Boing'
$report = Join-Path $project ('Saved\boing-v020-strict-independent-' + [guid]::NewGuid() + '.json')
python (Join-Path $project 'Unreal-Remote-CLI-v1.0.0\ue_remote.py') --project-root $project --qualify --qualification-screenshot --strict-qualification --progress --width 1920 --height 1080 --report $report
```

See the [acceptance checklist](V020_ACCEPTANCE_CHECKLIST.md) for remaining verification.

## Historical v0.1.0 only

The independently accepted v0.1.0 qualification passed six checks in 3.794 seconds. It applies to the initial scene release.
