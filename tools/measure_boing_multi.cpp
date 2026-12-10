// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Repeatable stress timings against the same multi-ball code used by Unreal.
#include "BoingMultiSimulation.h"

#include <algorithm>
#include <chrono>
#include <iostream>
#include <vector>

namespace
{
/** Spawn a separated grid with deterministic mixed radius, velocity and mass. */
Boing::MultiParameters Grid(int Count)
{
    Boing::MultiParameters Parameters;
    for (int I = 0; I < Count; ++I)
    {
        const int X = I % 4, Y = (I / 4) % 4, Z = I / 16;
        Parameters.Balls.push_back({static_cast<std::uint64_t>(I + 1), 36.0 + I % 7, 1.0 + I % 5, 0.96,
            {-315.0 + 210 * X, -315.0 + 210 * Y, 125.0 + 235 * Z},
            {(I % 2 ? 1.0 : -1.0) * (105 + 2 * I), (I % 3 ? 1.0 : -1.0) * (85 + 3 * I),
                200.0 + 2 * I}, {0.4, 1.2, 0.5}});
    }
    return Parameters;
}
}

int main()
{
    using Clock = std::chrono::steady_clock;
    constexpr int Samples = 2400;
    std::cout << "balls,trial,steps,step_median_us,step_p95_us,step_p99_us,impact_step_p95_us,pairs_tested,pair_impacts,boundary_impacts,contact_batches,impulse_iterations,rejected_steps\n";
    for (const int Count : {1, 2, 3, 4, 8, 16, 32, 64})
    {
        for (int Trial = 1; Trial <= 3; ++Trial)
        {
            Boing::MultiSimulation Solver;
            if (!Solver.Reset(Grid(Count))) return 1;
            std::vector<double> Times;
            Times.reserve(Samples);
            std::vector<double> ImpactTimes;
            Boing::MultiStepMetrics Total{};
            std::vector<Boing::MultiContact> Events;
            int Rejected = 0;
            for (int S = 0; S < Samples; ++S)
            {
                const auto Start = Clock::now();
                const bool Advanced = Solver.AdvanceStep(&Events);
                Times.push_back(std::chrono::duration<double, std::micro>(Clock::now() - Start).count());
                if (!Advanced)
                {
                    ++Rejected;
                    break;
                }
                const auto& M = Solver.GetLastMetrics();
                if (!Events.empty()) ImpactTimes.push_back(Times.back());
                Total.PairTests += M.PairTests;
                Total.PairImpacts += M.PairImpacts;
                Total.BoundaryImpacts += M.BoundaryImpacts;
                Total.ContactBatches += M.ContactBatches;
                Total.ImpulseIterations += M.ImpulseIterations;
            }
            std::sort(Times.begin(), Times.end());
            std::sort(ImpactTimes.begin(), ImpactTimes.end());
            const double ImpactP95 = ImpactTimes.empty() ? 0 : ImpactTimes[static_cast<std::size_t>((ImpactTimes.size() - 1) * .95)];
            const auto At = [&](double Fraction) { return Times[static_cast<std::size_t>((Times.size() - 1) * Fraction)]; };
            std::cout << Count << ',' << Trial << ',' << Times.size() << ',' << At(.50) << ',' << At(.95) << ','
                << At(.99) << ',' << ImpactP95 << ',' << Total.PairTests << ',' << Total.PairImpacts << ',' << Total.BoundaryImpacts
                << ',' << Total.ContactBatches << ',' << Total.ImpulseIterations << ',' << Rejected << '\n';
        }
    }
}
