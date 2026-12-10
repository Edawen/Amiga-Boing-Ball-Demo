# Qualification report format

Each `report.json` has schema version 1, a unique run ID, profile, application version, UTC timestamps, host and interpreter metadata, and a project fingerprint. Editor and performance tests add Unreal build, hardware and capture observations in their results and evidence files.

Each selected test has its own `status`, `observed_utc` when observed, and either `details` or a structured failure reason. Command records contain argument arrays, working directories, exit codes, timeout markers, elapsed seconds and transcript paths. Results are saved before the first test and after each outcome. The final evidence inventory records each file's byte size and SHA-256.

| Status | Meaning |
| --- | --- |
| PASS | An executed test met its criteria |
| FAIL | A command or observation failed |
| BLOCKED | A prerequisite prevented execution, including a dependency failure |
| NOT TESTED | The run did not reach the selected check |
| WAIVED | Release authority explicitly accepted an unmet requirement |

Historical waivers record both the waiver decision and original failed status, authoritative acceptance and its archive digest. Current v0.8.0 checks require PASS. The release gate validates the original output files, checksums, project fingerprint and expected result set.

Exit code 0 means all requested checks passed. Code 1 reports an executed failure or integrity or cleanup error. Code 2 reports missing prerequisites, an incomplete release or invalid CLI arguments. An interrupted run returns 130 with any saved partial results.
