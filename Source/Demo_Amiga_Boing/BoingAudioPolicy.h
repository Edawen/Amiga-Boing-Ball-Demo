// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Engine-independent gain and collision dispatch rules.
#pragma once
#include "BoingSimulation.h"

namespace Boing
{
/** Persistent sound preferences. Gain values are linear multipliers. */
struct AudioOptions
{
    double Master = 0.8;
    double Bounce = 0.75;
    bool Enabled = true;
    bool Muted = false;
    bool Spatial = true;
    bool Front = false;

    /** Check finite unit gains. */
    bool IsValid() const;
};

/** Map an impact's incoming speed to a bounded linear sound gain. */
double ImpactGain(double Incoming, const AudioOptions& Settings);

/** Consume each collision index once and select one voice per simultaneous group. */
class AudioSequence
{
public:
    /** Filter a chronological batch against the selected playback preferences. */
    std::vector<CollisionEvent> Select(const std::vector<CollisionEvent>& Batch, const AudioOptions& Settings);
    /** Start a new event sequence after simulation reset. */
    void Reset() { Last = 0; }

private:
    std::uint64_t Last = 0;
};
}
