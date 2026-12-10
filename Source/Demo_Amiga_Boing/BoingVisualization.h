// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Educational annotations built from the world-owned analytical playback.
#pragma once

#include "BoingMultiPlayback.h"
#include "BoingPlayback.h"
#include "CoreMinimal.h"

class FJsonObject;
class FBoingVisualizationView;
class UWorld;
struct FBoingPresetValue;

/** A serializable presentation-only configuration. Empty BallId selects all active spheres. */
struct FBoingVisualizationProfile
{
    FString BallId;
    bool bHistory = false;
    bool bPrediction = false;
    bool bVelocity = false;
    bool bSpin = false;
    bool bGravity = false;
    bool bNormals = false;
    bool bImpulse = false;
    bool bContacts = false;
    bool bEnergy = false;
    bool bCounters = false;
    double HistorySeconds = 4.0;
    double SampleHertz = 24.0;
    double PredictionSeconds = 1.0;
    double VectorScale = 1.0;
    double LineWidth = 3.0;
    double MarkerSeconds = 0.75;
    FColor HistoryColor{255, 168, 42};
    FColor PredictionColor{123, 237, 255};
    FColor VelocityColor{78, 255, 147};
    FColor SpinColor{255, 132, 234};
    FColor GravityColor{247, 224, 78};
    FColor NormalColor{116, 207, 255};
    FColor ImpulseColor{255, 108, 68};
    FColor ContactColor{255, 255, 255};

    /** Reject malformed identity, out-of-range finite parameters and nonopaque colors. */
    bool IsValid() const;
    /** True when at least one feature needs numerical or presentation work. */
    bool IsEnabled() const;
    /** Compare every persistent field. */
    bool operator==(const FBoingVisualizationProfile&) const = default;
};

namespace Boing::Visualization
{
/** SI values using world Z=0 as the gravitational reference. */
struct FEnergyMomentum
{
    double Kinetic = 0;
    double Potential = 0;
    double Rotational = 0;
    FVector Momentum = FVector::ZeroVector;

    /** The translational mechanical total excludes independent spin. */
    double Mechanical() const { return Kinetic + Potential; }
};

/** Convert production centimeter-based state and mass in kg into SI. */
FEnergyMomentum Measure(double MassKg, double RadiusCm, const FVector& CenterCm,
    const FVector& VelocityCm, const FVector& SpinRadians, double GravityCm);
/** Express downward acceleration in m/s^2. */
FVector GravityVector(double GravityCm);
/** Reconstruct a single-ball normal impulse from its measured pre/post collision speed. */
double SingleImpulse(double MassKg, double IncomingCm, double OutgoingCm);
/** True within the marker's age window on the current simulation clock. */
bool IsMarkerRecent(double ContactSeconds, double CurrentSeconds, double LifetimeSeconds);

/** A solver event with exact identity and world geometry, plus display quantities in SI. */
struct FContactObservation
{
    uint64 Sequence = 0;
    double Seconds = 0;
    uint64 First = 0;
    uint64 Second = 0;
    Boing::Boundary Face = Boing::Boundary::NegativeX;
    FVector Position = FVector::ZeroVector;
    FVector Normal = FVector::ZeroVector;
    double Incoming = 0;
    double Outgoing = 0;
    double Impulse = 0;
};

/** Convert the original single-ball boundary event, with its applied mass. */
FContactObservation ObserveContact(const CollisionEvent& Event, double MassKg);
/** Convert an exact multi-ball pair or boundary event. */
FContactObservation ObserveContact(const MultiContact& Event);

/** Fixed-capacity chronological contact history with independent sequence deduplication. */
class FContactHistory
{
public:
    static constexpr int32 Capacity = 128;

    /** Reset and enable storage only when a profile consumes contact events. */
    void Configure(bool bEnabled);
    /** Retain a newly committed sequence once. */
    void Add(const FContactObservation& Observation);
    /** Retire contacts older than the requested simulated-time lifetime. */
    void Expire(double Seconds, double Lifetime);
    /** Return the oldest-first contact at the supplied index. */
    const FContactObservation& At(int32 Index) const;
    /** Return the current retained record count. */
    int32 Num() const { return Count; }
    /** Return the actual reserved memory for the fixed contact array. */
    SIZE_T GetAllocatedSize() const { return Samples.GetAllocatedSize(); }

private:
    TArray<FContactObservation> Samples;
    uint64 LastSequence = 0;
    int32 WriteIndex = 0;
    int32 Count = 0;
};

/** A fixed-capacity ring of recorded positions in chronological order. */
class FTrajectoryHistory
{
public:
    /** Allocate the fixed storage size when applying the profile or resetting the scene. */
    void Configure(int32 Capacity);
    /** Overwrite the oldest sample when the ring is full. */
    void Add(const FVector& Position, double Seconds);
    /** Enforce a time window even if low render rates provide fewer samples than requested. */
    void DiscardBefore(double Cutoff);
    /** Keep allocation but forget the prior run. */
    void Reset();
    /** Read the number of observed values currently retained. */
    int32 Num() const { return Count; }
    /** Return actual reserved memory for the fixed sample array. */
    SIZE_T GetAllocatedSize() const { return Samples.GetAllocatedSize(); }
    /** Return a sample addressed oldest first. */
    const FVector& At(int32 Index) const;

private:
    /** One actual observed center and the simulation time when it was read. */
    struct FSample { FVector Position; double Seconds; };
    TArray<FSample> Samples;
    int32 WriteIndex = 0;
    int32 Count = 0;
};

/** Maximum scheduled fixed steps for the requested time and active body count. */
int32 PredictionSteps(double Horizon, int32 Balls);
/** Emit decimated single-ball prediction points from an independent playback copy. */
int32 Predict(const Playback& Live, double Horizon, TFunctionRef<void(uint64, int32, FVector)> Point);
/** Emit decimated multi-ball points using the same solver, backlog-free fixed steps and a pair budget. */
int32 Predict(const MultiPlayback& Live, double Horizon, TFunctionRef<void(uint64, int32, FVector)> Point);

/** Construct a protected factory value by suffix or exact protected stable ID. */
FBoingVisualizationProfile Factory(const FString& Id);
/** Serialize all values including exact textual identity and opaque sRGB colors. */
TSharedRef<FJsonObject> Write(const FBoingVisualizationProfile& Value);
/** Parse a complete representation transactionally. */
bool Read(const FJsonObject& Node, FBoingVisualizationProfile& Out);
}

/** Owns the optional world-only presentation and releases it on disable or world teardown. */
class FBoingVisualization
{
public:
    /** Initialize bounded buffers from the applied profile and resolved ball metadata. */
    FBoingVisualization(UWorld& World, const FBoingVisualizationProfile& Profile, const FBoingPresetValue& Value);
    /** Unregister the line batch and the noninteractive viewport summary. */
    ~FBoingVisualization();
    /** Clear histories and rebind the currently committed ball-set metadata. */
    void Reset(const FBoingPresetValue& Value);
    /** Publish selected single-ball observation data without mutating playback. */
    void Observe(const Boing::Playback& Live, const FBoingPresetValue& Value, bool bNewContacts);
    /** Publish selected multi-ball observation data without mutating playback. */
    void Observe(const Boing::MultiPlayback& Live, const FBoingPresetValue& Value, bool bNewContacts);
    /** Temporarily hide diagnostics without changing observations or viewport preferences. */
    void SetCaptureSuppressed(bool bSuppressed);
    /** Read the current educational summary between presentation refreshes. */
    const FText& GetSummary() const;
    /** Report the count of stored samples, useful for soak qualification. */
    int32 GetHistorySamples() const;
    /** Report reserved position and event buffer bytes for memory measurements. */
    SIZE_T GetHistoryBytes() const;
    /** Report the current retained contact count, bounded even during high event rates. */
    int32 GetContactCount() const;

private:
    TUniquePtr<FBoingVisualizationView> View;
};
