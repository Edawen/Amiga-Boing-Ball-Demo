// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Advance the unmodified solver in fixed-size increments.
#include "BoingPlayback.h"

#include <algorithm>
#include <cmath>

namespace Boing
{
namespace
{
/** Apply symmetric component limits and implicitly reject NaN/infinity. */
bool Within(Vector Value, double Limit)
{
    return std::abs(Value.X) <= Limit && std::abs(Value.Y) <= Limit && std::abs(Value.Z) <= Limit;
}
}

bool PhysicsOptions::IsValid() const
{
    return Gravity >= 0 && Gravity <= 5000 && Restitution >= 0 && Restitution <= 1
        && Within(InitialVelocity, 5000) && Within(AngularVelocity, 20);
}

bool Playback::Reset(const Parameters& Scene, const PhysicsOptions& Options)
{
    if (!Options.IsValid())
    {
        return false;
    }
    Parameters Effective = Scene;
    Effective.Gravity = Options.Gravity;
    Effective.Restitution = Options.Restitution;
    Effective.StartVelocity = Options.InitialVelocity;
    Effective.AngularVelocity = Options.Rotation ? Options.AngularVelocity : Vector{};
    if (!Solver.Reset(Effective))
    {
        return false;
    }
    Remainder = DroppedSeconds = 0;
    Impacts.clear();
    return true;
}

bool Playback::Advance(double FrameSeconds)
{
    Impacts.clear();
    if (!std::isfinite(FrameSeconds) || FrameSeconds < 0)
    {
        return false;
    }
    if (bPaused)
    {
        return true;
    }
    // Bound catch-up work while preserving the full supported 2x speed at ordinary frame rates.
    const double Consumed = std::min(FrameSeconds, 0.25);
    const double Scaled = Consumed * Speed;
    const double Omitted = FrameSeconds - Consumed;
    if (!std::isfinite(DroppedSeconds + Omitted * Speed))
    {
        return false;
    }
    DroppedSeconds += Omitted * Speed;
    Remainder += Scaled;
    while (Remainder + 1e-12 >= FixedStep)
    {
        if (!AdvanceStep())
        {
            Impacts.clear();
            return false;
        }
        Remainder = std::max(0.0, Remainder - FixedStep);
    }
    return true;
}

bool Playback::Step()
{
    Impacts.clear();
    return bPaused && AdvanceStep();
}

bool Playback::AdvanceStep()
{
    if (!Solver.AdvanceFrame(FixedStep, &StepImpacts)) return false;
    Impacts.insert(Impacts.end(), StepImpacts.begin(), StepImpacts.end());
    return true;
}

bool Playback::SetSpeed(double Rate)
{
    if (!IsSpeed(Rate))
    {
        return false;
    }
    Speed = Rate;
    return true;
}

bool Playback::IsSpeed(double Rate)
{
    return Rate == 0.25 || Rate == 0.5 || Rate == 1 || Rate == 2;
}
}
