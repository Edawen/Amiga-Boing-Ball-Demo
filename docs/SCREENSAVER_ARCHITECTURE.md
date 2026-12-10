# Screensaver architecture

The application screensaver uses the same world subsystem, preset resolver, scene preparation and fixed-step simulation as ordinary play. Screensaver preferences describe a temporary input, audio and display policy. Playlists provide ordered references to complete demonstrations. Each transition goes through the normal scene transaction so the runtime can retain the last valid scene if resolution, validation or resource preparation fails.

`FBoingScreensaverPolicy` handles wall-clock idle detection, eligibility and dismissal, and supplies the next demonstration ID when due. It has no access to the world, display or preset library. The world owns the transaction guard, reference resolution, scene changes and restoration. The Slate input layer reports activity and consumes dismissal events before they reach ordinary shortcuts. Production automation tests advance a virtual clock to exercise the same activation and scheduling functions used by gameplay.

The idle clock starts when the application supplies ordinary focused activity. The same monotonic clock measures dwell times. Dwell starts after the corresponding scene commits. A late frame defers the next transition without playing several scenes back to back. A shuffle is a seeded permutation of entry slots, so each cycle visits each eligible slot once. Across shuffled cycles the first slot differs from the preceding cycle's last slot when there is a choice. Distinct slots may reference the same demonstration and use different durations.

An entry whose scene transaction fails is skipped for the remainder of the session. A repeating playlist therefore attempts a failing slot at most once per session. A nonrepeating playlist holds the last successfully presented demonstration after it reaches the end. If every entry fails, the scheduler has no further requests. [Demonstration playlists](DEMONSTRATION_PLAYLISTS.md)

The audio policy produces temporary copies of resolved `Boing::AudioOptions`. Muted suppresses impact output. Reduced multiplies linear master gain by the configured fraction. Original keeps the demonstration's settings. The policy is applied once at the demonstration master gain. The existing mixer multiplies per-ball gains by that master gain, so ball overrides also respect the temporary policy. The selected sound banks, spatial settings and bounded voice policy still come from the demonstration. [Audio profiles](AUDIO_PROFILES.md)

The screensaver can limit rendered frames while the fixed-step clock retains its ordinary step size. Benchmark sampling, screenshot publication and modal or pending settings transactions are handled by their existing owners and guard entry. [Runtime restoration](SCREENSAVER_RESTORATION.md)

### Release verification

The Release profile requires a third fresh live session for beta.1. An opted-in Development runtime logs chronological activation, committed scenes, periodic samples and shutdown. Verify at least 30 minutes each of wall and aggregate simulated time, all six boundaries, no rejected contacts or dropped time, bounded scene resource counts, audio-buffer warnings and periodic process memory. The qualifier retains raw logs and independently verifies the summary. This development path is separate from the normal application preference. [Beta.1 checklist](V110_BETA1_ACCEPTANCE_CHECKLIST.md)
