// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Production fixed-step multi-ball clock and explicit overload policy checks.
#include "BoingMultiPlayback.h"
#include <cmath>
#include <iostream>
#include <limits>

namespace
{
/** Fail a portable test with an ordinary process status. */
void Require(bool Value, const char* Reason)
{
    if (!Value)
    {
        std::cerr << Reason << '\n';
        std::exit(1);
    }
}
}

int main()
{
    Boing::MultiParameters Setup;
    Setup.Gravity = 0;
    Setup.Balls = {{1, 20, 1, 1, {-100, 0, 200}, {120, 0, 0}, {}},
        {2, 20, 1, 1, {100, 0, 200}, {-120, 0, 0}, {}}};
    Boing::MultiPlayback Clock;
    Require(Clock.Reset(Setup), "reset");
    Require(Clock.Advance(0.5), "large frame accepted");
    Require(std::abs(Clock.GetState().Seconds - 0.25) < 1e-12, "bounded first frame");
    Require(std::abs(Clock.GetPendingSeconds() - 0.25) < 1e-12, "delay carried forward");
    Require(Clock.Advance(0), "later frame drains previous time");
    Require(std::abs(Clock.GetState().Seconds - 0.5) < 1e-12, "time preserved");
    Clock.SetPaused(true);
    Require(Clock.Advance(1) && std::abs(Clock.GetState().Seconds - 0.5) < 1e-12, "pause accumulates no time");
    Require(Clock.Step(), "single step while paused");
    Require(std::abs(Clock.GetState().Seconds - 0.5 - 1.0 / 120) < 1e-12, "single step exact duration");
    Clock.SetPaused(false);
    Require(!Clock.Advance(std::numeric_limits<double>::infinity()) && Clock.IsPaused(), "nonfinite frame explicit pause");
    Require(Clock.GetRejectedFrames() == 1 && Clock.GetContacts().empty(), "rejected frame counter");
    Require(Clock.Reset(Setup) && Clock.GetState().Seconds == 0 && Clock.GetRejectedFrames() == 0, "reset counters");
    Clock.SetPaused(false);
    Require(!Clock.Advance(3) && Clock.GetState().Seconds == 0 && Clock.IsPaused(), "explicit backlog policy");
    Clock.SetPaused(false);
    Clock.SetSpeed(2);
    Require(Clock.Advance(1.0 / 120) && std::abs(Clock.GetState().Seconds - 2.0 / 120) < 1e-12, "playback rate");
    std::cout << "Multi-ball playback passed\n";
}
