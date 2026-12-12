# Integrated benchmarks

Open the F1 **Benchmarks** section to select a profile, choose fixed or moving trials where applicable, set the measurement duration, and start or cancel a run. Results remain available in the section. Export JSON for a compact summary, or CSV for the measured frames. Both exports accept an output directory and create unique filenames. [Report format](BENCHMARK_REPORT_FORMAT.md)

Use **Jump to category → Benchmarks** from anywhere in the F1 panel. The description under the controls follows the selected profile. The separate setup note explains settling, the moving start, and what the game restores after the run.

Leave the output field empty to use the project `Saved/Benchmarks` directory in PIE or `%LOCALAPPDATA%/Demo_Amiga_Boing/Saved/Benchmarks` in the cooked game. Relative paths are resolved beneath that default directory.

| Profile | Trial configuration | Default duration per trial |
| --- | --- | --- |
| Quick | One trial of the current demonstration | 15 seconds |
| Standard | One longer trial of the current demonstration | 60 seconds |
| Extended | One sustained trial of the current demonstration | 300 seconds |
| Multi-ball scaling | One, four and eight spheres in the same grid room | 15 seconds |
| Graphics quality comparison | Low, Medium, High and Ultra in the current scene at the same output and scale | 15 seconds |
| Audio comparison | Audio enabled and disabled in two matched moving trials of the current demonstration | 15 seconds |
| Current demonstration | One trial using the current demonstration settings | 15 seconds |

Custom measurement durations range from 1 to 300 seconds per trial. Each trial settles for three seconds. A fixed trial holds the configured initial pose. A moving trial starts the same configured sequence before settling. Audio comparison requires moving trials. A Silent profile or sounds below its impact threshold may yield no active voices even in the enabled trial.

The measured phase follows settling and uses a separate monotonic clock from simulated motion. Sample capacity is 512 frames per requested second plus two boundary frames. Exceeding that capacity safely ends the run and retains prior completed trials. Temporary scenes return to the pre-benchmark working configuration, camera, solver state and educational history. Audio voices already in flight are stopped when the trial changes. Named presets and defaults are unaffected.

The app captures live frame observations with preallocated storage. It calculates statistics between trials and exports only after the run ends. Compare output at matching resolution, internal rendering scale, VSync and frame cap. Native benchmarks run in the game and use the instrumentation available in the current executable. [Measurement definitions](BENCHMARK_STATISTICS.md)
