# Benchmark report format

The benchmark results panel exports a UTF-8 JSON summary or a UTF-8 CSV frame table. Filenames use the UTC run start and a new random identifier per export. Reports from the same run share an internal run identifier. Exports go to the selected directory and publish a complete file from a temporary path after writing succeeds. The report contents exclude the output path and account information.

## JSON schema version 1

The top-level record contains `schema`, `run_id`, `started_utc`, `application_version`, `engine_version`, `profile`, `status`, both requested durations, the planned trial count and `trials`. Status is `complete`, `cancelled` or `failed`. A partial run may export its previously completed trials.

Each trial records the applied configuration, actual durations, counts, elapsed frame statistics, optional thread and GPU means, simulation time, audio voice activity and endpoint resident memory. Missing metrics are JSON `null`. The data separates elapsed frame times and means reported by different timing providers.

## CSV frame table

CSV contains one row per measured frame. Run and trial configuration columns identify the profile, versions, scene, motion, quality and measured durations. Frame indices begin at one for each trial. The timing columns use milliseconds. Optional measurements that are unavailable are empty. User-provided labels are quoted and formula-like prefixes are escaped for spreadsheet import. Use JSON for trial-total collisions, aggregate statistics and resident memory snapshots.

See [Benchmark statistics](BENCHMARK_STATISTICS.md) for calculation details and [Integrated benchmarks](INTEGRATED_BENCHMARKS.md) for operation.
