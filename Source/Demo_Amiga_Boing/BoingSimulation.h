// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Public data and operations for the engine-independent Boing simulation.
#pragma once

#include <array>
#include <cstdint>
#include <vector>

namespace Boing
{
/** Cartesian coordinates in X/Y/Z order. */
struct Vector
{
    double X = 0;
    double Y = 0;
    double Z = 0;

    /** Read a component on axis 0, 1, or 2. */
    double operator[](int Axis) const;

    /** Modify a component on axis 0, 1, or 2. */
    double& operator[](int Axis);
};

/** Unit quaternion representing rotation from the mesh's initial orientation. */
struct Quaternion
{
    double X = 0;
    double Y = 0;
    double Z = 0;
    double W = 1;
};

/** Room dimensions in cm, linear motion in cm and seconds, angular velocity in radians/s. */
struct Parameters
{
    Vector RoomSize{1219.2, 1219.2, 1219.2};
    double Radius = 121.92;
    double Gravity = 980;
    Vector StartPosition{0, 0, 400};
    Vector StartVelocity{400, 220, 1200};
    double Restitution = 1;
    Vector AngularVelocity{0.9, 1.7, 0.45};
};

/** Radius-inset center bounds, relative to a room centered horizontally at floor Z=0. */
struct CenterBounds
{
    Vector Min;
    Vector Max;
};

/** Current analytical pose and cumulative per-face observations for this run. */
struct State
{
    Vector Position;
    Vector Velocity;
    Quaternion Rotation;
    double Seconds = 0;
    double DroppedSeconds = 0;
    // Order is negative X, positive X, negative Y (open front), positive Y, floor, ceiling.
    std::array<std::uint64_t, 6> Impacts{};
};

/** Face identifiers follow the original six counters. */
enum class Boundary : std::uint8_t { NegativeX, PositiveX, Front, Back, Floor, Ceiling };

/** Exact solved contact observation. Speeds are nonnegative magnitudes in cm/s. */
struct CollisionEvent
{
    double Seconds;
    Boundary Face;
    Vector Center;
    Vector Contact;
    double IncomingSpeed;
    double OutgoingSpeed;
    std::uint64_t Sequence;
};

/** Advances a sphere in a closed rectangular room under constant acceleration. */
class Simulation
{
public:
    /** Validate new parameters and restart at the initial pose. Failure preserves the previous state. */
    bool Reset(const Parameters& NewParameters);

    /** Advance at most 0.25 seconds and optionally replace the interval's event observations. */
    bool AdvanceFrame(double FrameSeconds, std::vector<CollisionEvent>* Events = nullptr);

    /** Retrieve the most recent simulation state. */
    const State& GetState() const { return Current; }

    /** Retrieve the sphere center's permitted range. */
    const CenterBounds& GetBounds() const { return Bounds; }

private:
    Parameters Settings;
    CenterBounds Bounds;
    State Current;
    bool bReady = false;
};
}
