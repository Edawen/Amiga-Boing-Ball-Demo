// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Define the quiet-contact floor, gain envelope and corner grouping.
#include "BoingAudioPolicy.h"
#include <algorithm>
#include <cmath>

namespace Boing
{
bool AudioOptions::IsValid() const
{
    return Master >= 0 && Master <= 1 && Bounce >= 0 && Bounce <= 1;
}

double ImpactGain(double Incoming, const AudioOptions& Settings)
{
    if (!Settings.IsValid() || !Settings.Enabled || Settings.Muted
        || !std::isfinite(Incoming) || Incoming < 25)
    {
        return 0;
    }
    return Settings.Master * Settings.Bounce * std::sqrt(std::min(Incoming / 1300, 1.0));
}

std::vector<CollisionEvent> AudioSequence::Select(
    const std::vector<CollisionEvent>& Batch, const AudioOptions& Settings)
{
    std::vector<CollisionEvent> Result;
    double GroupStart = 0;
    constexpr double Window = 1e-7;
    for (const auto& Hit : Batch)
    {
        if (Hit.Sequence <= Last) continue;
        Last = Hit.Sequence;
        if ((Hit.Face == Boundary::Front && !Settings.Front) || ImpactGain(Hit.IncomingSpeed, Settings) == 0)
        {
            continue;
        }
        if (Result.empty() || Hit.Seconds - GroupStart > Window)
        {
            Result.push_back(Hit);
            GroupStart = Hit.Seconds;
        }
        else if (Hit.IncomingSpeed > Result.back().IncomingSpeed
            || (Hit.IncomingSpeed == Result.back().IncomingSpeed && Hit.Face == Boundary::Floor))
        {
            Result.back() = Hit;
        }
    }
    return Result;
}
}
