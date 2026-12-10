// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Native regression and scaling coverage against the production multi-ball solver.
#include "BoingMultiSimulation.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

using namespace Boing;

namespace
{
void Check(bool Condition, const char* Description)
{
    if (!Condition)
    {
        std::cerr << Description << '\n';
        std::exit(1);
    }
}

bool Near(double A, double B, double Tolerance = 1e-6)
{
    return std::abs(A - B) <= Tolerance;
}

MultiBallParameters Ball(std::uint64_t Id, double Radius, double Mass, double Restitution,
    Vector Position, Vector Velocity = {}, Vector AngularVelocity = {})
{
    return {Id, Radius, Mass, Restitution, Position, Velocity, AngularVelocity};
}

void TestPair(double Restitution)
{
    const MultiParameters P{{5000, 5000, 5000}, 980,
        {Ball(2, 2, 3, 1, {10, 0, 100}), Ball(1, 1, 1, Restitution, {-10, 0, 100}, {6000, 0, 0}, {0, 2, 0})}};
    MultiSimulation Solver;
    std::vector<MultiContact> Hits;
    Check(Solver.Reset(P) && Solver.AdvanceStep(&Hits), "advance unequal-radius high-speed pair");
    const auto& A = Solver.GetState().Balls[0];
    const auto& B = Solver.GetState().Balls[1];
    const double ImpactTime = 17.0 / 6000;
    Check(Hits.size() == 1 && Hits[0].BallA == 1 && Hits[0].BallB == 2 && Hits[0].Sequence == 1,
        "one canonical observation for a high-speed pair");
    Check(Near(Hits[0].Seconds, ImpactTime) && Near(Hits[0].Contact.X, 8), "exact pair impact time and point");
    Check(Near(A.Velocity.X + 3 * B.Velocity.X, 6000), "unequal-mass normal momentum conservation");
    Check(Near(B.Velocity.X - A.Velocity.X, Restitution * 6000), "pair restitution law");
    Check(Near(A.Velocity.X * A.Velocity.X + 3 * B.Velocity.X * B.Velocity.X,
        36000000 * (0.25 + 0.75 * Restitution * Restitution), 1e-4), "pair energy balance");
    Check(Near(A.Velocity.Z, -980 * MultiSimulation::StepSeconds) && A.Velocity.Z == B.Velocity.Z,
        "gravity is shared through pair impact");
    Check(Near(A.Rotation.Y, std::sin(MultiSimulation::StepSeconds)) && B.Rotation.W == 1,
        "angular motion is independent");
    Check(A.PairImpacts == 1 && B.PairImpacts == 1, "per-ball pair counters");
}

void TestCornerAndChain()
{
    MultiSimulation Solver;
    std::vector<MultiContact> Hits;
    const MultiParameters Corner{{100, 100, 100}, 1000,
        {Ball(1, 1, 1, 1, {49, -49, 1}, {1, -2, -3})}};
    Check(Solver.Reset(Corner) && Solver.AdvanceStep(&Hits), "solve three simultaneous boundary impacts");
    Check(Hits.size() >= 3 && Hits[0].Face == Boundary::PositiveX && Hits[1].Face == Boundary::Front
        && Hits[2].Face == Boundary::Floor, "stable corner ordering");
    Check(Hits[0].Seconds == 0 && Hits[1].Seconds == 0 && Hits[2].Seconds == 0, "common corner time");

    const MultiParameters Chain{{100, 100, 100}, 0,
        {Ball(1, 1, 1, 1, {-2, 0, 10}, {12, 0, 0}), Ball(2, 1, 1, 1, {0, 0, 10}),
            Ball(3, 1, 1, 1, {2, 0, 10})}};
    Check(Solver.Reset(Chain) && Solver.AdvanceStep(&Hits), "solve simultaneous touching chain");
    const auto& Balls = Solver.GetState().Balls;
    Check(Hits.size() == 1 && Balls[1].PairImpacts == 1 && Balls[2].Velocity.X > 0,
        "transmit the impact through the quiet chain without a second observation");
    Check(Near(Balls[0].Velocity.X + Balls[1].Velocity.X + Balls[2].Velocity.X, 12), "chain momentum");
    Check(Near(Balls[0].Velocity.X * Balls[0].Velocity.X + Balls[1].Velocity.X * Balls[1].Velocity.X
        + Balls[2].Velocity.X * Balls[2].Velocity.X, 144, 1e-5), "chain energy");
}

void TestSupport()
{
    MultiSimulation Solver;
    std::vector<MultiContact> Hits;
    const MultiParameters Stack{{100, 100, 100}, 980,
        {Ball(1, 1, 1, 0, {0, 0, 1}), Ball(2, 1, 2, 0, {0, 0, 3}), Ball(3, 1, 3, 0, {0, 0, 5.02})}};
    Check(Solver.Reset(Stack) && Solver.AdvanceStep(&Hits), "supported pair with differential acceleration");
    Check(Hits.size() == 1 && Hits[0].BallA == 2 && Hits[0].BallB == 3
        && Near(Hits[0].Seconds, std::sqrt(0.04 / Stack.Gravity)), "exact differential-acceleration pair impact");
    for (int Step = 0; Step < 240; ++Step)
    {
        Check(Solver.AdvanceStep(&Hits) && Hits.empty(), "silent stable gravity-supported contact chain");
    }
    const auto& Balls = Solver.GetState().Balls;
    Check(Near(Balls[0].Position.Z, 1) && Near(Balls[1].Position.Z, 3) && Near(Balls[2].Position.Z, 5),
        "resting chain retains valid separation");

    // Oblique sliding changes the normal during a ballistic segment. Checking only its
    // initial gap acceleration can leave a negative cubic term at an exactly touching pair.
    const double X = std::sqrt(4 - 0.2 * 0.2);
    const MultiParameters Slide{{100, 100, 100}, 980,
        {Ball(1, 1, 1, 0, {0, 0, 1}), Ball(2, 1, 1, 0, {X, 0, 1.2}, {-0.1 / X, 0, 0.5})}};
    Check(Solver.Reset(Slide) && Solver.AdvanceStep(&Hits), "advance oblique quiet contact without immediate reentry");
    const auto& Sliding = Solver.GetState().Balls;
    Check(std::hypot(Sliding[1].Position.X - Sliding[0].Position.X,
        Sliding[1].Position.Z - Sliding[0].Position.Z) >= 2 - 1e-9, "oblique support retains separation");

    MultiParameters Tall{{20, 20, 200}, 980, {}};
    for (unsigned i = 0; i < MultiSimulation::MaxBalls; ++i)
    {
        Tall.Balls.push_back(Ball(i + 1, 1, 1, 0, {0, 0, 2.0 * i + 1}));
    }
    Check(Solver.Reset(Tall), "reset a 64-ball touching stack");
    for (int Step = 0; Step < 120; ++Step)
    {
        Check(Solver.AdvanceStep(&Hits) && Hits.empty(), "support a 64-ball touching stack quietly");
    }
    const auto& TallBalls = Solver.GetState().Balls;
    Check(Near(TallBalls.back().Position.Z, 2 * MultiSimulation::MaxBalls - 1, 1e-8),
        "dense support preserves the stack height");
}

void TestMixedSimultaneousEnergy()
{
    MultiSimulation Solver;
    // The last sphere starts separating. A coupled restitution solve must not add kinetic energy.
    const MultiParameters P{{100, 100, 100}, 0,
        {Ball(1, 1, 1, 1, {-2, 0, 10}, {10, 0, 0}), Ball(2, 1, 1, 1, {0, 0, 10}),
            Ball(3, 1, 1, 1, {2, 0, 10}, {1, 0, 0})}};
    Check(Solver.Reset(P) && Solver.AdvanceStep(), "solve a mixed-arrival contact group");
    const auto& Balls = Solver.GetState().Balls;
    const double A = Balls[0].Velocity.X;
    const double B = Balls[1].Velocity.X;
    const double C = Balls[2].Velocity.X;
    Check(Near(A + B + C, 11) && A <= B + 1e-7 && B <= C + 1e-7, "mixed-arrival momentum and separation");
    Check(A * A + B * B + C * C <= 101 + 1e-6, "simultaneous restitution does not add kinetic energy");
}

void TestRollback()
{
    MultiSimulation Solver;
    MultiParameters P{{100, 100, 100}, 0, {Ball(1, 1, 1, 1, {0, 0, 50}, {1e9, 0, 0})}};
    Check(Solver.Reset(P), "valid high-speed state reaches budget validation");
    std::vector<MultiContact> Hits(1);
    Hits[0].Sequence = 123;
    Check(!Solver.AdvanceStep(&Hits), "event budget fails explicitly");
    Check(Solver.GetState().Seconds == 0 && Solver.GetState().Balls[0].Position.X == 0
        && Solver.GetState().Balls[0].BoundaryImpacts[0] == 0 && Solver.GetLastMetrics().ContactBatches == 0
        && Hits.size() == 1 && Hits[0].Sequence == 123, "failed step preserves state, metrics and caller events");
    P.Balls.push_back(Ball(2, 1, 1, 1, {0.5, 0, 50}));
    Check(!Solver.Reset(P) && Solver.GetState().Balls.size() == 1, "reject overlapped reset transactionally");

    const MultiParameters Overflow{{3e200, 3e200, 3e200}, 0,
        {Ball(1, 1e90, 1, 1, {-1e197, 1e90, 1e95}, {3e199, 0, 0}), Ball(2, 1e90, 1, 1, {0, 0, 1e95})}};
    Check(Solver.Reset(Overflow) && !Solver.AdvanceStep(&Hits) && Solver.GetState().Seconds == 0,
        "reject unrepresentable swept intersection instead of skipping it");
}

void TestCrossingsAndEnergy()
{
    MultiSimulation Solver;
    MultiParameters P{{2000, 2000, 2000}, 0,
        {Ball(1, 1, 1, 1, {-100, 2, 100}, {30000, 0, 0}), Ball(2, 1, 1, 1, {0, 0, 100})}};
    std::vector<MultiContact> Hits;
    Check(Solver.Reset(P) && Solver.AdvanceStep(&Hits) && Hits.empty(), "an exact sphere tangency has no impact");
    P.Balls[0].StartPosition.Y -= 0.0001;
    Check(Solver.Reset(P) && Solver.AdvanceStep(&Hits) && Hits.size() == 1, "detect a high-speed shallow crossing");
    Check(Near(Hits[0].Seconds, (100 - std::sqrt(4 - 1.9999 * 1.9999)) / 30000, 1e-10),
        "shallow sphere impact time");

    P = {{100, 100, 100}, 980, {Ball(1, 1, 2, 1, {0, 0, 20}, {800, 315, 460})}};
    Check(Solver.Reset(P), "reset elastic mechanical energy case");
    const auto Energy = [&P, &Solver]()
    {
        const auto& A = Solver.GetState().Balls.front();
        const auto V = A.Velocity;
        return 0.5 * P.Balls.front().Mass * (V.X * V.X + V.Y * V.Y + V.Z * V.Z)
            + P.Balls.front().Mass * P.Gravity * A.Position.Z;
    };
    const double Initial = Energy();
    for (int Step = 0; Step < 1200; ++Step)
    {
        Check(Solver.AdvanceStep(&Hits), "advance elastic wall and gravity trajectory");
        Check(Near(Energy(), Initial, 1e-5), "conserve mechanical energy across elastic room impacts");
    }
    P.Balls.front().StartVelocity = {50000, 0, 0};
    Check(Solver.Reset(P) && Solver.AdvanceStep(&Hits) && Hits.size() == 4, "resolve four distinct changes within one step");
    for (std::size_t Hit = 1; Hit < Hits.size(); ++Hit)
    {
        Check(Hits[Hit].Seconds > Hits[Hit - 1].Seconds && Hits[Hit].Sequence == Hits[Hit - 1].Sequence + 1,
            "separate impacts have ordered times and sequences");
    }
}

MultiParameters StressLayout(unsigned Count)
{
    MultiParameters P{{600, 600, 600}, 980, {}};
    for (unsigned i = 0; i < Count; ++i)
    {
        const double Radius = 9 + i % 5;
        const auto Coordinate = [i](unsigned Scale, unsigned Period){ return double((i * Scale) % Period); };
        P.Balls.push_back(Ball(i + 1, Radius, 0.5 + i % 7, 0.72 + 0.06 * (i % 5),
            {(-1.5 + (i % 4)) * 130, (-1.5 + ((i / 4) % 4)) * 130, 45.0 + (i / 16) * 130},
            {Coordinate(491, 641) - 320, Coordinate(289, 557) - 278, Coordinate(587, 701) - 350}));
    }
    return P;
}

void TestDeterminism()
{
    MultiParameters P = StressLayout(16);
    MultiSimulation First;
    MultiSimulation Second;
    Check(First.Reset(P), "reset deterministic fixture");
    std::reverse(P.Balls.begin(), P.Balls.end());
    Check(Second.Reset(P), "reset deterministic fixture in reverse ID order");
    std::vector<MultiContact> A;
    std::vector<MultiContact> B;
    for (int Step = 0; Step < 1200; ++Step)
    {
        Check(First.AdvanceStep(&A) && Second.AdvanceStep(&B), "advance deterministic fixture");
        Check(A.size() == B.size(), "deterministic observation count");
        for (std::size_t i = 0; i < A.size(); ++i)
        {
            Check(A[i].BallA == B[i].BallA && A[i].BallB == B[i].BallB && A[i].Face == B[i].Face
                && A[i].Seconds == B[i].Seconds && A[i].Impulse == B[i].Impulse && A[i].Sequence == B[i].Sequence,
                "deterministic event values and ordering");
        }
        for (std::size_t i = 0; i < First.GetState().Balls.size(); ++i)
        {
            const auto& Left = First.GetState().Balls[i];
            const auto& Right = Second.GetState().Balls[i];
            Check(Left.Id == Right.Id && Left.BoundaryImpacts == Right.BoundaryImpacts && Left.PairImpacts == Right.PairImpacts,
                "deterministic state order and counters");
            for (int Axis = 0; Axis < 3; ++Axis)
            {
                Check(Left.Position[Axis] == Right.Position[Axis] && Left.Velocity[Axis] == Right.Velocity[Axis],
                    "deterministic trajectory samples");
            }
        }
    }
}

void TestScaling(unsigned Count, int Steps)
{
    MultiSimulation Solver;
    Check(Solver.Reset(StressLayout(Count)), "reset scaling layout");
    std::uint64_t Tests = 0;
    std::uint64_t Pairs = 0;
    std::uint64_t Walls = 0;
    std::uint64_t MaxBatches = 0;
    std::uint64_t ImpulsePasses = 0;
    std::uint64_t SupportPasses = 0;
    std::vector<double> Samples;
    Samples.reserve(Steps);
    std::vector<double> ImpactSamples;
    std::vector<MultiContact> Contacts;
    for (int Step = 0; Step < Steps; ++Step)
    {
        const auto Start = std::chrono::steady_clock::now();
        if (!Solver.AdvanceStep(&Contacts))
        {
            std::cerr << "scaling failed for balls=" << Count << " requested_steps=" << Steps
                << " completed_steps=" << Step << " failed_step=" << Step + 1 << '\n';
            std::exit(1);
        }
        const double Elapsed = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - Start).count();
        Samples.push_back(Elapsed);
        const auto& Metrics = Solver.GetLastMetrics();
        if (Metrics.ContactBatches > 0) ImpactSamples.push_back(Elapsed);
        Tests += Metrics.PairTests;
        Pairs += Metrics.PairImpacts;
        Walls += Metrics.BoundaryImpacts;
        MaxBatches = std::max(MaxBatches, Metrics.ContactBatches);
        ImpulsePasses += Metrics.ImpulseIterations;
        SupportPasses += Metrics.SupportIterations;
    }
    Check(Solver.GetState().Seconds == Steps * MultiSimulation::StepSeconds && Walls > 0 && Pairs > 0,
        "scaling fixture advances every requested step and exercises both collision kinds");
    std::sort(Samples.begin(), Samples.end());
    std::sort(ImpactSamples.begin(), ImpactSamples.end());
    std::cout << std::fixed << std::setprecision(2) << "balls=" << Count << " steps=" << Steps
        << " median_us=" << Samples[Samples.size() / 2] << " p95_us=" << Samples[(Samples.size() * 95) / 100]
        << " max_us=" << Samples.back() << " pair_tests=" << Tests << " pair_impacts=" << Pairs
        << " wall_impacts=" << Walls << " max_batches=" << MaxBatches << " impact_steps=" << ImpactSamples.size()
        << " impact_step_p95_us=" << ImpactSamples[(ImpactSamples.size() * 95) / 100]
        << " impulse_passes=" << ImpulsePasses << " support_passes=" << SupportPasses << '\n';
}
}

int main(int ArgCount, char** Args)
{
    TestPair(1);
    TestPair(0.25);
    TestCornerAndChain();
    TestSupport();
    TestMixedSimultaneousEnergy();
    TestRollback();
    TestCrossingsAndEnergy();
    TestDeterminism();
    for (const unsigned Count : {8u, 16u, 32u, 64u}) TestScaling(Count, 2400);
    if (ArgCount == 2 && std::string(Args[1]) == "--soak")
    {
        for (const unsigned Count : {16u, 32u, 64u}) TestScaling(Count, 216000);
    }
    std::cout << "Multi-ball simulation tests passed\n";
}
