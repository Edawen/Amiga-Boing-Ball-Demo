// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Engine-independent fixed-step settings, state and contact observations.
#pragma once

#include "BoingSimulation.h"

#include <cstddef>

namespace Boing
{
/** Independent sphere settings in cm, kg, seconds and radians. IDs are nonzero and unique. */
struct MultiBallParameters
{
    std::uint64_t Id = 0;
    double Radius = 0;
    double Mass = 1;
    double Restitution = 1;
    Vector StartPosition;
    Vector StartVelocity;
    Vector AngularVelocity;
};

/** Centered rectangular room with floor at Z=0 and shared downward gravity. */
struct MultiParameters
{
    Vector RoomSize{1219.2, 1219.2, 1219.2};
    double Gravity = 980;
    std::vector<MultiBallParameters> Balls;
};

/** Current pose, independent spin and cumulative impact counts for one sphere. */
struct MultiBallState
{
    std::uint64_t Id = 0;
    Vector Position;
    Vector Velocity;
    Vector AngularVelocity;
    Quaternion Rotation;
    std::array<std::uint64_t, 6> BoundaryImpacts{};
    std::uint64_t PairImpacts = 0;
};

/** Last committed fixed-step state, ordered by increasing stable ball ID. */
struct MultiState
{
    double Seconds = 0;
    std::vector<MultiBallState> Balls;
};

/** One observed impact. BallB=0 identifies a boundary and makes Face meaningful. */
struct MultiContact
{
    double Seconds = 0;
    std::uint64_t BallA = 0;
    std::uint64_t BallB = 0;
    Boundary Face = Boundary::NegativeX;
    Vector Contact;
    Vector Normal; // Points into BallA, away from BallB or the boundary.
    double IncomingSpeed = 0;
    double OutgoingSpeed = 0;
    double Impulse = 0;
    std::uint64_t Sequence = 0;
    Vector CenterA;
};

/** Work and impact counts for the last committed fixed step. */
struct MultiStepMetrics
{
    std::uint64_t PairTests = 0;
    std::uint64_t BoundaryTests = 0;
    std::uint64_t PairImpacts = 0;
    std::uint64_t BoundaryImpacts = 0;
    std::uint64_t ContactBatches = 0;
    std::uint64_t ImpulseIterations = 0;
    std::uint64_t SupportIterations = 0;
};

/** Advances independent spheres through continuous, frictionless contacts. */
class MultiSimulation
{
public:
    static constexpr double StepSeconds = 1.0 / 120.0;
    static constexpr std::size_t MaxBalls = 64;

    /** Restart from validated, nonoverlapping data. Failure preserves the previous run. */
    bool Reset(const MultiParameters& NewParameters);

    /** Advance one complete step. On failure state, metrics and caller events are preserved. */
    bool AdvanceStep(std::vector<MultiContact>* Events = nullptr);

    /** Return the most recent complete state. */
    const MultiState& GetState() const { return Current; }

    /** Return work and impact counts for the last complete step. */
    const MultiStepMetrics& GetLastMetrics() const { return LastMetrics; }

private:
    MultiParameters Settings;
    MultiState Current;
    MultiStepMetrics LastMetrics;
    std::uint64_t StepIndex = 0;
    std::uint64_t Sequence = 0;
};
}
