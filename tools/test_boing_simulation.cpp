// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Standalone regression runner exercising the same C++ simulation used by Unreal.
#include "BoingSimulation.h"

#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

using namespace Boing;

/** Stop at the first unsuccessful assertion, even in an optimized build. */
static void Require(bool Condition, const char* Description)
{
    if (!Condition)
    {
        throw std::runtime_error(Description);
    }
}

/** Compare scalars in simulation units using an absolute error bound. */
static bool Near(double A, double B, double Tolerance = 1e-8)
{
    return std::abs(A - B) <= Tolerance;
}

/** Compute mechanical energy per unit mass using the floor as the datum. */
static double Energy(const Simulation& Run, double Gravity)
{
    const auto& State = Run.GetState();
    return 0.5 * (State.Velocity.X * State.Velocity.X + State.Velocity.Y * State.Velocity.Y
        + State.Velocity.Z * State.Velocity.Z) + Gravity * (State.Position.Z - Run.GetBounds().Min.Z);
}

/** Check radius offsets, exact free flight, and all six individual faces. */
static void TestFlightAndFaces()
{
    Simulation Run;
    Parameters Settings;
    Require(Run.Reset(Settings), "default parameters");
    const auto Bounds = Run.GetBounds();
    Require(Near(Bounds.Min.X, -487.68) && Near(Bounds.Max.X, 487.68)
        && Near(Bounds.Min.Y, -487.68) && Near(Bounds.Max.Y, 487.68)
        && Near(Bounds.Min.Z, 121.92) && Near(Bounds.Max.Z, 1097.28), "radius offsets");
    Require(Run.AdvanceFrame(0.1), "free flight step");
    Require(Near(Run.GetState().Position.X, 40) && Near(Run.GetState().Position.Y, 22)
        && Near(Run.GetState().Position.Z, 515.1) && Near(Run.GetState().Velocity.Z, 1102), "gravity and position integration");

    for (int Axis = 0; Axis < 3; ++Axis)
    {
        for (int Side = 0; Side < 2; ++Side)
        {
            Settings.StartPosition[Axis] = Side ? Bounds.Max[Axis] - 10 : Bounds.Min[Axis] + 10;
            Settings.StartVelocity = {};
            Settings.StartVelocity[Axis] = Side ? 200 : -200;
            Require(Run.Reset(Settings) && Run.AdvanceFrame(0.1), "single-face step");
            Require(Run.GetState().Impacts[2 * Axis + Side] == 1, "individual face including invisible front (-Y)");
            Require((Side ? -1 : 1) * Run.GetState().Velocity[Axis] > 0, "reflection direction");
            Settings.StartPosition = Parameters{}.StartPosition;
        }
    }
}

/** Check simultaneous contacts and continued motion after multiple events. */
static void TestCornersAndRestitution()
{
    Parameters Settings;
    Settings.Gravity = 0;
    Settings.StartPosition = {477.68, -477.68, 1087.28};
    Settings.StartVelocity = {200, -200, 200};
    Settings.Restitution = 0.5;
    Simulation Run;
    Require(Run.Reset(Settings) && Run.AdvanceFrame(0.1), "three-face corner step");
    const auto Corner = Run.GetState();
    Require(Corner.Impacts[1] == 1 && Corner.Impacts[2] == 1 && Corner.Impacts[5] == 1, "simultaneous contacts");
    Require(Near(Corner.Velocity.X, -100) && Near(Corner.Velocity.Y, 100) && Near(Corner.Velocity.Z, -100), "normal restitution");

    Settings.StartPosition = {0, 0, 400};
    Settings.StartVelocity = {20000, 0, 0};
    Settings.Restitution = 1;
    Require(Run.Reset(Settings) && Run.AdvanceFrame(0.25), "multiple events in one frame");
    const auto Multiple = Run.GetState();
    Require(Multiple.Impacts[0] == 2 && Multiple.Impacts[1] == 3 && Near(Multiple.Position.X, -123.2), "all repeated wall impacts");

    Settings = Parameters{};
    Settings.StartPosition.Z = 121.92;
    Settings.StartVelocity.Z = 0;
    Require(Run.Reset(Settings) && Run.AdvanceFrame(0.25), "initial trapped contact advances");
    Require(Near(Run.GetState().Position.Z, 121.92) && Near(Run.GetState().Velocity.Z, 0), "floor support");
}

/** Compare close-to-real render cadences and a deliberately stalled frame. */
static void TestTimingAndRotation()
{
    Simulation Slow, Fast;
    const Parameters Settings;
    Require(Slow.Reset(Settings) && Fast.Reset(Settings), "timing initialization");
    for (int Frame = 0; Frame < 3000; ++Frame)
    {
        const double Duration = Frame % 2 ? 0.027 : 0.013;
        Require(Slow.AdvanceFrame(Duration), "variable frame advance");
        for (int Part = 0; Part < 4; ++Part)
        {
            Require(Fast.AdvanceFrame(Duration / 4), "subdivided frame advance");
        }
    }
    const auto A = Slow.GetState();
    const auto B = Fast.GetState();
    for (int Axis = 0; Axis < 3; ++Axis)
    {
        Require(Near(A.Position[Axis], B.Position[Axis], 1e-6), "frame-rate independence");
        Require(Near(A.Velocity[Axis], B.Velocity[Axis], 1e-6), "partitioned velocity");
    }
    Require(A.Impacts == B.Impacts, "partitioned collision counts");
    const double Dot = A.Rotation.X * B.Rotation.X + A.Rotation.Y * B.Rotation.Y
        + A.Rotation.Z * B.Rotation.Z + A.Rotation.W * B.Rotation.W;
    Require(Near(std::abs(Dot), 1) && std::abs(A.Rotation.X) > 0.01, "quaternion partitioning and rotation");

    Require(Slow.Reset(Settings) && Fast.Reset(Settings), "reset after flight");
    Require(Near(Slow.GetState().Position.Z, 400) && Near(Slow.GetState().Velocity.Z, 1200)
        && Near(Slow.GetState().Rotation.W, 1) && Slow.GetState().Impacts[0] == 0
        && Near(Slow.GetState().Seconds, 0), "reset state");
    Require(Slow.AdvanceFrame(3600) && Fast.AdvanceFrame(0.25), "stall policy");
    Require(Near(Slow.GetState().Seconds, 0.25) && Near(Slow.GetState().Position.Z, Fast.GetState().Position.Z)
        && Near(Slow.GetState().DroppedSeconds, 3599.75), "bounded catch-up");
}

/** Reject malformed parameters without overwriting the last good state. */
static void TestInvalidInputs()
{
    Simulation Run;
    Parameters Settings;
    Require(!Run.AdvanceFrame(0.01) && Run.Reset(Settings), "advance requires successful reset");
    Settings.Radius = 700;
    Require(!Run.Reset(Settings), "oversized radius");
    Settings = Parameters{};
    Settings.Restitution = 1.01;
    Require(!Run.Reset(Settings), "invalid restitution");
    Settings = Parameters{};
    Settings.StartPosition.X = 600;
    Require(!Run.Reset(Settings), "initial penetration");
    Settings = Parameters{};
    Settings.AngularVelocity.X = std::numeric_limits<double>::infinity();
    Require(!Run.Reset(Settings), "nonfinite settings");
    Require(!Run.AdvanceFrame(-1) && !Run.AdvanceFrame(std::numeric_limits<double>::quiet_NaN()), "invalid elapsed time");
    Require(Near(Run.GetState().Position.Z, 400) && Near(Run.GetState().Seconds, 0), "transactional rejection");
}

/** Exercise 600 simulated seconds at 120 Hz and report measured conservation. */
static void TestLongRun()
{
    Parameters Settings;
    Simulation Run;
    Require(Run.Reset(Settings), "long-run initialization");
    const auto Bounds = Run.GetBounds();
    const double InitialEnergy = Energy(Run, Settings.Gravity);
    double MaximumError = 0;
    for (int Frame = 0; Frame < 72000; ++Frame)
    {
        Require(Run.AdvanceFrame(1.0 / 120), "long-run step");
        const auto& State = Run.GetState();
        for (int Axis = 0; Axis < 3; ++Axis)
        {
            Require(State.Position[Axis] >= Bounds.Min[Axis] && State.Position[Axis] <= Bounds.Max[Axis], "containment");
        }
        MaximumError = std::fmax(MaximumError, std::abs(Energy(Run, Settings.Gravity) - InitialEnergy));
    }
    Require(MaximumError / InitialEnergy < 1e-9, "energy conservation");
    std::cout << "seconds=" << Run.GetState().Seconds << " samples=72000 max_relative_energy_error="
              << MaximumError / InitialEnergy << " impacts=";
    for (auto Count : Run.GetState().Impacts)
    {
        Require(Count > 0, "all six faces encountered during soak");
        std::cout << ' ' << Count;
    }
    std::cout << '\n';
}

/** Run all suites and exit with a status usable from a build script. */
int main()
{
    try
    {
        TestFlightAndFaces();
        TestCornersAndRestitution();
        TestTimingAndRotation();
        TestInvalidInputs();
        TestLongRun();
        std::cout << "5 native simulation suites passed\n";
        return 0;
    }
    catch (const std::exception& Error)
    {
        std::cerr << Error.what() << '\n';
        return 1;
    }
}
