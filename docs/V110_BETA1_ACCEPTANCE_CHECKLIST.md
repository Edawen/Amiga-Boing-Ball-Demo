# v1.1.0-beta.1 acceptance checklist

Reread after context compaction. Statuses are PASS, FAIL, BLOCKED, NOT TESTED and WAIVED. WAIVED requires explicit release-owner authorization.

| ID | Requirement | Status | Evidence |
| --- | --- | --- | --- |
| A01 | Record alpha.7 independent acceptance and preserve its frozen archive. | PASS | Verified the exact frozen digest and recorded the release-owner decision. |
| A02 | Preserve prior archives, 440 MCP fixtures, solvers, audio and rendering baselines. | PASS | Offline preservation verified 21 historical payloads, 440 fixtures and 136 accepted runtime inputs. |
| S01 | Activate manually and through optional application-local idle detection. | PASS | Cooked Win64 manual start at native 1080p and automatic five-second local idle start at native 4K. The factory auto setting is off. |
| S02 | Protect drafts, modal operations, display confirmation, benchmarks and screenshots. | PASS | Cooked 4K held typed text and an unapplied draft beyond the five-second idle timeout. Original preferences remained intact. Unreal policy and transaction tests passed. |
| S03 | Hide controls and cursor and apply optional diagnostic, audio and display policies. | PASS | Windows cursor flags confirmed hidden and restored. Cooked 60 FPS, muted, reduced and restored global policy checks passed. |
| S04 | Dismiss through enabled input with movement threshold and no action leakage. | PASS | Cooked Escape and R dismissal restored controls and ordinary play. Policy automation checked jitter, event guard and dismissal settings. |
| S05 | Restore exact ordinary runtime state, solver, camera, UI, display and audio. | PASS | Cooked paused sphere bounds matched before and after at both native resolutions. Previous controls, cursor, display mode and working library were restored. |
| P01 | Create and edit named playlists with reorder, duplicate and per-entry durations. | PASS | The cooked editor saved a custom playlist, duplicated and reordered an entry with a fresh ID, removed it and saved the remaining stable entries. |
| P02 | Support sequential, repeat and randomized scheduling and bounded failed transitions. | PASS | Cooked sequential and shuffled cycles observed. The policy automation verified repeat, duration and bounded failed-slot handling. |
| P03 | Use transactional demonstration staging and clean up obsolete resources. | PASS | Transactional scene switching and cleanup verified. 91 committed scenes with stable resource counts by demonstration. |
| P04 | Integrate library defaults, dependency protection, conflict handling and portable transfers. | PASS | Playlist automation verified same-format recovery, dependency transfer, conflict remapping, default assignments and protected references. |
| P05 | Provide immutable duplicable factory playlist and migrate alpha.7 without data loss. | PASS | Playlist automation verified factory protection and alpha.7 migration. Factory Showcase has five stable entries. |
| F01 | Expose accessible 1080p and 4K screensaver and playlist controls. | PASS | Reviewed native 1920 x 1080 and 3840 x 2160 F1 playlist editor captures. Main actions and descenders remained accessible. |
| W01 | Evaluate native SCR compatibility and record precise disposition. | PASS | Native Windows invocation and Unreal embedding requirements reviewed. Native integration is deferred. See [Windows integration](SCREENSAVER_WINDOWS_INTEGRATION.md). |
| T01 | Run production behavioral tests for lifecycle, scheduling, display and audio policies. | PASS | All 38 Unreal automation tests passed, including activation and dismissal, playlist scheduling, temporary audio and existing display confirmation and rollback. |
| T02 | Run playlist persistence, compatibility and dependency tests. | PASS | Unreal PlaylistPersistence and PlaylistTransfer passed. |
| T03 | Run all existing regressions and exact 72,000-state and 897-contact comparison. | PASS | Final Release ran 50 Python tests, the GCC and MSVC suites, and exact 72,000-state and 897-contact comparison. |
| L01 | Compile and verify PIE and cooked Win64 operation with native captures and video. | PASS | Successful Unreal Editor compile, Release PIE runtime checks and an independently staged cooked Win64 build. Reviewed native captures and the decoded three-scene transition recording. |
| L02 | Verify live idle, dismissal, audio, display, monitor and runtime restoration. | PASS | Cooked Win64 verified idle and keyboard dismissal, 25% gain, muting, primary and secondary monitor preview and restoration, and unavailable-monitor fallback. |
| L03 | Verify live playlist editing, scheduling, persistence and portability. | PASS | Cooked Win64 verified live sequential and randomized scenes, saved preferences, portable export and import, and exact library preservation when an invalid reference was rejected. |
| Q01 | Pass Release with the unchanged performance gate and isolated sampling window. | PASS | All 13 current Release checks passed with the unchanged performance gate. |
| Q02 | Complete fresh default and customized gameplay soaks. | PASS | The same compiled runtime passed the default case, whose raw files the Release profile revalidated through its default-soak evidence option. The customized case ran fresh. |
| Q03 | Complete at least 30 minutes of continuous live screensaver operation and record resources. | PASS | Current Release verified a 30-minute screensaver and live resource soak. |
| N01 | Document runtime design, presets, migration, limits and beta.2 usability observations. | PASS | [Screensaver guide](SCREENSAVER_MODE.md), [playlists](DEMONSTRATION_PLAYLISTS.md), [migration](PRESET_MIGRATION.md), and [usability review](../TODO.md#beta2-usability-review). |
| Z01 | Verify the temporary beta.1 archive and promote with current evidence. | PASS | Temporary verification, promotion, fresh extraction and all 1124 manifest entries passed. |
| Z02 | Obtain independent beta.1 technical review. | PASS | The release owner identified the exact archive as the latest accepted baseline. See the [post-review receipt](V110_BETA1_TECHNICAL_ACCEPTANCE_RECEIPT.md). |
