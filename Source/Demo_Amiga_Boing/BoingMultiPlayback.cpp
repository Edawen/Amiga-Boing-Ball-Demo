// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Convert real-time updates into 120 Hz multi-ball transactions.
#include "BoingMultiPlayback.h"

#include <algorithm>
#include <cmath>

namespace Boing
{
bool MultiPlayback::Reset(const MultiParameters& Parameters)
{
    if (!Solver.Reset(Parameters)) return false;
    Contacts.clear();
    StepContacts.clear();
    Pending = 0;
    PairTests = RejectedSteps = RejectedFrames = 0;
    return true;
}

bool MultiPlayback::Advance(double FrameSeconds)
{
    Contacts.clear();
    if (bPaused) return true;

    // A delayed frame can catch up over later frames. A two-second maximum
    // backlog makes overload explicit and requires a reset or operator action.
    const double Next = Pending + FrameSeconds * Speed;
    if (!std::isfinite(Next) || FrameSeconds < 0 || Next > 2)
    {
        ++RejectedFrames;
        bPaused = true;
        return false;
    }
    Pending = Next;
    for (int Count = 0; Count < 30 && Pending + 1e-12 >= MultiSimulation::StepSeconds; ++Count)
    {
        if (!AdvanceStep())
        {
            bPaused = true;
            return false;
        }
        Pending = std::max(0.0, Pending - MultiSimulation::StepSeconds);
    }
    return true;
}

bool MultiPlayback::Step()
{
    Contacts.clear();
    return bPaused && AdvanceStep();
}

bool MultiPlayback::AdvanceStep()
{
    StepContacts.clear();
    if (!Solver.AdvanceStep(&StepContacts))
    {
        ++RejectedSteps;
        return false;
    }
    PairTests += Solver.GetLastMetrics().PairTests;
    Contacts.insert(Contacts.end(), StepContacts.begin(), StepContacts.end());
    return true;
}
}
