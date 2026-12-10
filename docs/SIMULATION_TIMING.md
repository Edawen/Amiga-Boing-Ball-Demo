# Simulation timing

Edward Teach Computing. Copyright © 2026 Edward Teach Computing. All rights reserved.

Free flight uses the exact constant-acceleration equations `p(t)=p0+v0*t+a*t²/2` and `v(t)=v0+a*t`, split at analytically computed contacts. Given the same total elapsed time, different partitions produce the same solution within floating-point tolerance. This accounts for frame rate variation without fixed-step interpolation. The renderer receives one pose per gameplay tick regardless of how many impacts were solved inside it.

Each call advances at most 250 ms and records any excess as dropped time. That policy prevents a debugger pause or long stall from producing a long catch-up loop or a large visual jump. Typical frames advance by their complete duration. World time supplied by Unreal respects gameplay pause and dilation. Any engine-side frame-time limits apply before the simulation receives the delta.

Position and velocity use double precision. Time to a contact, its normal velocity and the interval remainder describe the same ballistic trajectory. Using a fused multiply-add for flight and for the discriminant reduces rounding in frequently repeated calculations. The frame update applies all axes and the quaternion as one state commit.

The native regression runner compares two partitions of a 60-second variable-cadence interval. It also runs 600 simulated seconds sampled at 120 Hz, checks all bounds at every sample, and records the maximum relative energy error. The independent Unreal check requires at least 600 simulated seconds during continuous PIE and records contact counts, observed presentation errors, and out-of-bounds samples. The native result cannot establish live editor behavior.
