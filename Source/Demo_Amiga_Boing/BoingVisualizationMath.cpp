// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Mathematical readouts and bounded trajectory sampling for educational visualization.
#include "BoingVisualization.h"

namespace
{
constexpr double CentimetersToMeters = 0.01;
constexpr int32 PredictionSampleEvery = 8;
constexpr int32 PredictionPairBudget = 24000;

/** Copy a solver vector into Unreal's double-precision world coordinates. */
FVector FromSimulation(const Boing::Vector& Value)
{
    return FVector(Value.X, Value.Y, Value.Z);
}

/** Map the six faces in solver order to their exact inward axes. */
FVector FaceNormal(Boing::Boundary Face)
{
    const int32 Index = static_cast<int32>(Face);
    FVector Normal = FVector::ZeroVector;
    Normal[Index / 2] = Index % 2 == 0 ? 1.0 : -1.0;
    return Normal;
}
}

Boing::Visualization::FEnergyMomentum Boing::Visualization::Measure(double MassKg, double RadiusCm,
    const FVector& CenterCm, const FVector& VelocityCm, const FVector& SpinRadians, double GravityCm)
{
    const FVector Velocity = VelocityCm * CentimetersToMeters;
    const double Radius = RadiusCm * CentimetersToMeters;
    const double Inertia = 0.4 * MassKg * Radius * Radius;
    return {0.5 * MassKg * Velocity.SquaredLength(), MassKg * (GravityCm * CentimetersToMeters)
            * (CenterCm.Z * CentimetersToMeters), 0.5 * Inertia * SpinRadians.SquaredLength(), MassKg * Velocity};
}

FVector Boing::Visualization::GravityVector(double GravityCm)
{
    return FVector(0, 0, -GravityCm * CentimetersToMeters);
}

double Boing::Visualization::SingleImpulse(double MassKg, double IncomingCm, double OutgoingCm)
{
    // Before the impact velocity points against the inward normal. After it points inward.
    return MassKg * (IncomingCm + OutgoingCm) * CentimetersToMeters;
}

bool Boing::Visualization::IsMarkerRecent(double ContactSeconds, double CurrentSeconds, double LifetimeSeconds)
{
    const double Age = CurrentSeconds - ContactSeconds;
    return Age >= -1e-9 && Age <= LifetimeSeconds;
}

Boing::Visualization::FContactObservation Boing::Visualization::ObserveContact(const CollisionEvent& Event, double MassKg)
{
    return {Event.Sequence, Event.Seconds, 0, 0, Event.Face, FromSimulation(Event.Contact), FaceNormal(Event.Face),
        Event.IncomingSpeed * CentimetersToMeters, Event.OutgoingSpeed * CentimetersToMeters,
        SingleImpulse(MassKg, Event.IncomingSpeed, Event.OutgoingSpeed)};
}

Boing::Visualization::FContactObservation Boing::Visualization::ObserveContact(const MultiContact& Event)
{
    return {Event.Sequence, Event.Seconds, Event.BallA, Event.BallB, Event.Face,
        FromSimulation(Event.Contact), FromSimulation(Event.Normal), Event.IncomingSpeed * CentimetersToMeters,
        Event.OutgoingSpeed * CentimetersToMeters, Event.Impulse * CentimetersToMeters};
}

void Boing::Visualization::FContactHistory::Configure(bool bEnabled)
{
    Samples.SetNum(bEnabled ? Capacity : 0);
    WriteIndex = Count = 0;
    LastSequence = 0;
}

void Boing::Visualization::FContactHistory::Add(const FContactObservation& Observation)
{
    if (Samples.IsEmpty() || Observation.Sequence <= LastSequence) return;
    Samples[WriteIndex] = Observation;
    LastSequence = Observation.Sequence;
    WriteIndex = (WriteIndex + 1) % Samples.Num();
    Count = FMath::Min(Count + 1, Samples.Num());
}

void Boing::Visualization::FContactHistory::Expire(double Seconds, double Lifetime)
{
    while (Count && !IsMarkerRecent(At(0).Seconds, Seconds, Lifetime)) --Count;
}

const Boing::Visualization::FContactObservation& Boing::Visualization::FContactHistory::At(int32 Index) const
{
    check(Index >= 0 && Index < Count);
    return Samples[(WriteIndex + Samples.Num() - Count + Index) % Samples.Num()];
}

void Boing::Visualization::FTrajectoryHistory::Configure(int32 Capacity)
{
    Samples.SetNumUninitialized(FMath::Clamp(Capacity, 0, 301));
    Reset();
}

void Boing::Visualization::FTrajectoryHistory::Add(const FVector& Position, double Seconds)
{
    if (Samples.IsEmpty()) return;
    Samples[WriteIndex] = {Position, Seconds};
    WriteIndex = (WriteIndex + 1) % Samples.Num();
    Count = FMath::Min(Count + 1, Samples.Num());
}

void Boing::Visualization::FTrajectoryHistory::DiscardBefore(double Cutoff)
{
    while (Count > 0 && Samples[(WriteIndex + Samples.Num() - Count) % Samples.Num()].Seconds < Cutoff)
        --Count;
}

void Boing::Visualization::FTrajectoryHistory::Reset()
{
    Count = WriteIndex = 0;
}

const FVector& Boing::Visualization::FTrajectoryHistory::At(int32 Index) const
{
    check(Index >= 0 && Index < Count);
    return Samples[(WriteIndex + Samples.Num() - Count + Index) % Samples.Num()].Position;
}

int32 Boing::Visualization::PredictionSteps(double Horizon, int32 Balls)
{
    if (!FMath::IsFinite(Horizon) || Horizon <= 0 || Balls <= 0 || Balls > MultiSimulation::MaxBalls) return 0;
    const int32 Requested = FMath::FloorToInt(FMath::Min(Horizon, 2.0) / Playback::FixedStep);
    // This bounds initial all-pair scans, while the production solver caps repeated contact work per step.
    return FMath::Min(Requested, PredictionPairBudget / (Balls * Balls));
}

int32 Boing::Visualization::Predict(const Playback& Live, double Horizon,
    TFunctionRef<void(uint64, int32, FVector)> Point)
{
    const int32 Limit = PredictionSteps(Horizon, 1);
    Playback Copy = Live;
    Copy.SetPaused(true);
    Point(0, 0, FromSimulation(Copy.GetState().Position));
    int32 Step = 0;
    while (Step < Limit)
    {
        if (!Copy.Step()) break;
        ++Step;
        if (Step % PredictionSampleEvery == 0 || Step == Limit)
            Point(0, Step, FromSimulation(Copy.GetState().Position));
    }
    return Step;
}

int32 Boing::Visualization::Predict(const MultiPlayback& Live, double Horizon,
    TFunctionRef<void(uint64, int32, FVector)> Point)
{
    const int32 Limit = PredictionSteps(Horizon, static_cast<int32>(Live.GetState().Balls.size()));
    MultiPlayback Copy = Live;
    Copy.SetPaused(true);
    const auto Emit = [&Copy, &Point](int32 Step)
    {
        for (const auto& Ball : Copy.GetState().Balls) Point(Ball.Id, Step, FromSimulation(Ball.Position));
    };
    Emit(0);
    int32 Step = 0;
    while (Step < Limit)
    {
        if (!Copy.Step()) break;
        ++Step;
        if (Step % PredictionSampleEvery == 0 || Step == Limit) Emit(Step);
    }
    return Step;
}
