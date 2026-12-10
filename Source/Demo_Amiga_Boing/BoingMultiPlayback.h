// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Fixed-step clock for transactions in the independent multi-ball solver.
#pragma once

#include "BoingMultiSimulation.h"

namespace Boing
{
/** Advances at most 30 steps per frame and carries unprocessed time forward. */
class MultiPlayback
{
public:
    /** Validate and replace the complete solver state, retaining the pause preference. */
    bool Reset(const MultiParameters& Parameters);

    /** Queue scaled time and advance a bounded number of fixed steps. */
    bool Advance(double FrameSeconds);

    /** Advance exactly one step on explicit input while paused. */
    bool Step();

    /** Set a playback rate supported by the original controls. */
    void SetSpeed(double Value) { Speed = Value; }

    /** Pause advancement without accruing wall time. */
    void SetPaused(bool Value) { bPaused = Value; }

    /** Read the current pause state. */
    bool IsPaused() const { return bPaused; }

    /** Read the latest committed positions, rotations and impact counters. */
    const MultiState& GetState() const { return Solver.GetState(); }

    /** Return each contact from the most recent successful steps. */
    const std::vector<MultiContact>& GetContacts() const { return Contacts; }

    /** Return pair scans attempted by completed fixed steps, including repeated contact searches. */
    std::uint64_t GetPairTests() const { return PairTests; }

    /** Return the wall-clock backlog expressed in simulated seconds. */
    double GetPendingSeconds() const { return Pending; }

    /** Return explicit failures where the fixed-step solver refused to commit. */
    std::uint64_t GetRejectedSteps() const { return RejectedSteps; }

    /** Return explicit time rejections caused by invalid input or overflowing the backlog. */
    std::uint64_t GetRejectedFrames() const { return RejectedFrames; }

private:
    /** Commit a single solver step and append its unique observations. */
    bool AdvanceStep();

    MultiSimulation Solver;
    std::vector<MultiContact> Contacts, StepContacts;
    double Pending = 0;
    double Speed = 1;
    std::uint64_t PairTests = 0, RejectedSteps = 0, RejectedFrames = 0;
    bool bPaused = false;
};
}
