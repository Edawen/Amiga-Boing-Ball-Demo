// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Exact ballistic integration with analytical sphere-to-plane impact times.
#include "BoingSimulation.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace Boing
{
namespace
{
constexpr double MaxFrameSeconds = 0.25;
constexpr int MaxImpactsPerAxis = 4096;
constexpr double RoundoffCm = 1e-7;
constexpr double RestSpeed = 1e-4;
constexpr double TwoPi = 6.28318530717958647692;

/** Verify every component is finite. */
bool IsFinite(const Vector& Value)
{
    return std::isfinite(Value.X) && std::isfinite(Value.Y) && std::isfinite(Value.Z);
}

/** Return the first crossing into a face and its positive normal speed. */
double ImpactTime(double Distance, double Speed, double Acceleration, double& ImpactSpeed)
{
    const double NoImpact = std::numeric_limits<double>::infinity();
    if (Distance <= 0 && Speed > 0)
    {
        ImpactSpeed = Speed;
        return 0;
    }
    if (Acceleration == 0)
    {
        ImpactSpeed = Speed;
        return Speed > 0 ? Distance / Speed : NoImpact;
    }

    const double Discriminant = std::fma(2 * Acceleration, Distance, Speed * Speed);
    // A tangent at an apex does not cross the face or need a reflection.
    if (Discriminant <= 0)
    {
        return NoImpact;
    }
    ImpactSpeed = std::sqrt(Discriminant);
    const double Sum = Speed + ImpactSpeed;
    // Rationalize the positive-speed root for a short distance and outward velocity.
    // The direct form is stable for inward velocity and also covers a return to the same plane.
    const double Time = Speed > 0 ? 2 * Distance / Sum : (ImpactSpeed - Speed) / Acceleration;
    return Time >= 0 ? Time : NoImpact;
}

/** Integrate one independent Cartesian coordinate through its two opposing planes. */
bool AdvanceAxis(double& Position, double& Speed, double Min, double Max, double Acceleration,
    double Restitution, double Remaining, std::uint64_t& MinHits, std::uint64_t& MaxHits)
{
    for (int Iteration = 0; Iteration < MaxImpactsPerAxis; ++Iteration)
    {
        if (Position == Min && Speed == 0 && Acceleration < 0)
        {
            // A stationary sphere in contact with the floor is supported by its normal force.
            return true;
        }
        double MinSpeed = 0;
        double MaxSpeed = 0;
        const double MinTime = ImpactTime(Position - Min, -Speed, -Acceleration, MinSpeed);
        const double MaxTime = ImpactTime(Max - Position, Speed, Acceleration, MaxSpeed);
        const double Time = std::min(MinTime, MaxTime);
        if (Time > Remaining)
        {
            Position = std::fma(Remaining, std::fma(0.5 * Acceleration, Remaining, Speed), Position);
            Speed = std::fma(Acceleration, Remaining, Speed);
            if (!std::isfinite(Position) || !std::isfinite(Speed) || Position < Min - RoundoffCm || Position > Max + RoundoffCm)
            {
                return false;
            }
            // Remove only floating-point error at the already solved boundaries.
            Position = std::clamp(Position, Min, Max);
            return true;
        }

        if (MinTime < MaxTime)
        {
            Position = Min;
            Speed = Restitution * MinSpeed;
            ++MinHits;
            if (Acceleration < 0 && Restitution < 1 && Speed < RestSpeed)
            {
                Speed = 0;
            }
        }
        else
        {
            Position = Max;
            Speed = -Restitution * MaxSpeed;
            ++MaxHits;
        }
        Remaining -= Time;
        if (Remaining <= 0)
        {
            return true;
        }
    }
    return false;
}

/** Evaluate constant angular velocity as a unit axis-angle quaternion. */
Quaternion RotationAt(const Vector& AngularVelocity, double Seconds)
{
    const double Magnitude = std::hypot(AngularVelocity.X, AngularVelocity.Y, AngularVelocity.Z);
    if (Magnitude == 0)
    {
        return {};
    }
    // Reduce the half angle by a full period so quaternion sign is continuous across a 360-degree turn.
    const double HalfAngle = std::remainder(Magnitude * (0.5 * Seconds), TwoPi);
    const double Sine = std::sin(HalfAngle);
    return {AngularVelocity.X / Magnitude * Sine, AngularVelocity.Y / Magnitude * Sine,
        AngularVelocity.Z / Magnitude * Sine, std::cos(HalfAngle)};
}
}

double Vector::operator[](int Axis) const
{
    return Axis == 0 ? X : (Axis == 1 ? Y : Z);
}

double& Vector::operator[](int Axis)
{
    return Axis == 0 ? X : (Axis == 1 ? Y : Z);
}

bool Simulation::Reset(const Parameters& NewParameters)
{
    const auto& P = NewParameters;
    if (!IsFinite(P.RoomSize) || !IsFinite(P.StartPosition) || !IsFinite(P.StartVelocity)
        || !IsFinite(P.AngularVelocity) || !std::isfinite(P.Radius) || P.Radius <= 0
        || !std::isfinite(P.Gravity) || P.Gravity < 0 || !std::isfinite(P.Restitution)
        || P.Restitution < 0 || P.Restitution > 1
        || !std::isfinite(std::hypot(P.AngularVelocity.X, P.AngularVelocity.Y, P.AngularVelocity.Z)))
    {
        return false;
    }

    const CenterBounds NewBounds{{P.Radius - P.RoomSize.X * 0.5, P.Radius - P.RoomSize.Y * 0.5, P.Radius},
        {P.RoomSize.X * 0.5 - P.Radius, P.RoomSize.Y * 0.5 - P.Radius, P.RoomSize.Z - P.Radius}};
    for (int Axis = 0; Axis < 3; ++Axis)
    {
        if (NewBounds.Max[Axis] - NewBounds.Min[Axis] <= 2 * RoundoffCm
            || P.StartPosition[Axis] < NewBounds.Min[Axis] || P.StartPosition[Axis] > NewBounds.Max[Axis])
        {
            return false;
        }
    }

    Settings = P;
    Bounds = NewBounds;
    Current = {};
    Current.Position = P.StartPosition;
    Current.Velocity = P.StartVelocity;
    bReady = true;
    return true;
}

bool Simulation::AdvanceFrame(double FrameSeconds)
{
    if (!bReady || !std::isfinite(FrameSeconds) || FrameSeconds < 0)
    {
        return false;
    }
    if (FrameSeconds == 0)
    {
        return true;
    }
    const double Duration = std::min(FrameSeconds, MaxFrameSeconds);
    State Next = Current;
    for (int Axis = 0; Axis < 3; ++Axis)
    {
        if (!AdvanceAxis(Next.Position[Axis], Next.Velocity[Axis], Bounds.Min[Axis], Bounds.Max[Axis],
            Axis == 2 ? -Settings.Gravity : 0, Settings.Restitution, Duration,
            Next.Impacts[2 * Axis], Next.Impacts[2 * Axis + 1]))
        {
            return false;
        }
    }
    Next.Seconds += Duration;
    Next.DroppedSeconds += FrameSeconds - Duration;
    Next.Rotation = RotationAt(Settings.AngularVelocity, Next.Seconds);
    if (!std::isfinite(Next.Rotation.W) || !std::isfinite(Next.DroppedSeconds))
    {
        return false;
    }
    Current = Next;
    return true;
}
}
