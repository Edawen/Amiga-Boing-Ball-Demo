// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Measure standalone collision observation across identical fixed-step workloads.
#include "BoingSimulation.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <iostream>

/** Alternate nine observed and unobserved solver runs and report their median cost. */
int main()
{
    std::array<double, 9> Plain, Observed;
    std::uint64_t Check = 0;
    for (int Run = 0; Run < 18; ++Run)
    {
        bool Trace = Run % 2 != 0;
        Boing::Simulation Value;
        Value.Reset({});
        std::vector<Boing::CollisionEvent> Events;
        const auto Start = std::chrono::steady_clock::now();
        for (int I = 0; I < 72000; ++I)
        {
            if (!Value.AdvanceFrame(1.0 / 120, Trace ? &Events : nullptr)) return 1;
        }
        const double Millis = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - Start).count();
        (Trace ? Observed : Plain)[Run / 2] = Millis;
        Check += Value.GetState().Impacts[4];
    }
    std::sort(Plain.begin(), Plain.end());
    std::sort(Observed.begin(), Observed.end());
    std::cout << "{\"steps_per_batch\":72000,\"batches_each\":9,\"plain_median_ms\":" << Plain[4]
              << ",\"observed_median_ms\":" << Observed[4] << ",\"floor_count_total\":" << Check << "}\n";
}
