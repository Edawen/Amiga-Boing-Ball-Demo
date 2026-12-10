# Simultaneous contacts

At each event time, the multi-ball solver assembles geometric wall and pair contacts in increasing stable ball ID order, with wall faces in their established order followed by higher-ID sphere partners. Including already touching neighbors allows a simultaneous impact to transmit impulses down a chain or into a room face. Space and velocity tolerances define simultaneous contact in floating-point arithmetic.

Projected Gauss–Seidel iterates accumulated nonnegative normal impulses against a pre-batch restitution target. Separating constraints can release accumulated impulse during subsequent passes. Contact groups with at least 16 constraints and eight pairs use overrelaxation to avoid slow load propagation in long chains. The solver checks normal-velocity complementarity before committing the result. In a mixed group with arriving and separating contacts, independent restitution targets can add kinetic energy or be incompatible. The solver checks the net impulse work and retries with reduced restitution, starting from unchanged pre-impact velocities and ending with a zero-restitution attempt. An isolated elastic collision and an elastic touching chain with quiet neighbors retain full restitution when their constraints and energy balance permit it.

Quiet contacts can carry persistent load. The solver projects the free acceleration field into a nonpenetrating normal acceleration field. For a sphere pair, the support calculation includes the outward gap acceleration due to relative tangential velocity and sphere curvature. If the curvature calculation cancels the quadratic separation term and the turning contact normal would create inward cubic motion, the solver retries with a radial acceleration bound for that contact. It then runs continuous detection with the supported acceleration field. These reactions support resting stacks under gravity without recurrent impact observations. The model is frictionless and uses constant acceleration on each solved segment.

The native implementation caps a step at 256 impact batches. Each projection permits 4096 passes, and a simultaneous impact allows up to nine restitution attempts. A nonfinite result, excessive overlap, nonconvergence, or exhausted budget returns failure with no advance in simulation time, state, counters, committed metrics, or caller events. The fixed-step caller can surface the failure without discarding simulation time.

Each continuous search compares `N(N-1)/2` candidate pairs and `6N` boundary faces. The same step can search several times. `MultiStepMetrics` tracks candidate tests, committed impact counts, contact batches, and projection passes. The native scaling regression runs 2400 fixed steps each at 8, 16, 32, and 64 spheres. Its `--soak` option advances 216,000 steps at each of 16, 32, and 64 spheres offline. The runner reports whole-step timings and the 95th percentile for steps with impact batches. Those figures measure solver work independently of rendering, Unreal runtime timing, and audio playback. See [the acceptance checklist](V110_ALPHA3_ACCEPTANCE_CHECKLIST.md) for live verification.

## Native scaling results

The 216,000-step fixtures completed with MSVC x64 C++17 `/O2 /W4 /WX` on an Intel Core i9-13900K. Each run simulated 30 minutes. Times are observed wall-clock measurements of `AdvanceStep` with event collection enabled.

| Balls | Pair tests | Pair impacts | Boundary impacts | Median | P95 | Impact step P95 | Maximum |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 16 | 26,886,360 | 263 | 7,792 | 3.60 μs | 5.70 μs | 46.60 μs | 469.50 μs |
| 32 | 116,553,056 | 753 | 18,235 | 9.10 μs | 15.20 μs | 127.90 μs | 3956.80 μs |
| 64 | 515,835,936 | 2,140 | 37,739 | 26.80 μs | 55.30 μs | 477.30 μs | 34614.00 μs |

The 64-ball run encountered up to 37 impact batches in one step. Its 20-second active fixture recorded a 393.20 μs P95 and 1112.80 μs maximum. The longest extended wall-clock sample exceeded the 8333.33 μs simulation quantum, so the offline result establishes 64-ball stability for the tested layout without a hard real-time guarantee. The native suite separately checks 120 quiet steps of a 64-ball touching stack.
