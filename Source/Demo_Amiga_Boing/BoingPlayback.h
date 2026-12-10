// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Fixed-step playback policy for the qualified analytical solver.
#pragma once

#include "BoingSimulation.h"

namespace Boing
{
/** User-editable physics values applied together on reset. */
struct PhysicsOptions
{
    double Gravity = Parameters{}.Gravity;
    double Restitution = Parameters{}.Restitution;
    Vector InitialVelocity = Parameters{}.StartVelocity;
    Vector AngularVelocity = Parameters{}.AngularVelocity;
    bool Rotation = true;

    /** Check finite values and the supported demonstration limits. */
    bool IsValid() const;
};

/** Clock and playback state for one independent demonstration. */
class Playback
{
public:
    static constexpr double FixedStep = 1.0 / 120.0;

    /** Restart the solver and discard the old fixed-step remainder. */
    bool Reset(const Parameters& Scene, const PhysicsOptions& Options);
    /** Advance the fixed-step clock using elapsed unpaused wall time. */
    bool Advance(double FrameSeconds);
    /** Advance exactly one solver step while paused. */
    bool Step();
    /** Accept the four documented playback rates. */
    bool SetSpeed(double Rate);
    /** Validate a speed independently of a live simulation. */
    static bool IsSpeed(double Rate);
    /** Set pause without adding elapsed time to the clock. */
    void SetPaused(bool Value) { bPaused = Value; }
    /** Return the current playback pause state. */
    bool IsPaused() const { return bPaused; }
    /** Read the qualified solver's current state. */
    const State& GetState() const { return Solver.GetState(); }
    /** Read the original collision center envelope. */
    const CenterBounds& GetBounds() const { return Solver.GetBounds(); }
    /** Read the real-time scheduler's discarded simulated seconds. */
    double GetDroppedSeconds() const { return DroppedSeconds; }
    /** Read the batch published by the most recent Advance or Step. */
    const std::vector<CollisionEvent>& GetImpacts() const { return Impacts; }

private:
    /** Append newly solved events from one fixed step. */
    bool AdvanceStep();
    Simulation Solver;
    std::vector<CollisionEvent> Impacts;
    std::vector<CollisionEvent> StepImpacts;
    double Remainder = 0;
    double Speed = 1;
    double DroppedSeconds = 0;
    bool bPaused = false;
};
}
