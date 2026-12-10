// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Exercise the same fixed-step driver and option validation used by gameplay.
#include "BoingPlayback.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace
{
/** Exit immediately when a production behavior differs from its contract. */
void Require(bool Condition, const char* Name)
{
    if (!Condition)
    {
        std::cerr << Name << '\n';
        std::exit(EXIT_FAILURE);
    }
}
}

/** Verify default timing, pause boundaries, reset and validation. */
int main()
{
    using namespace Boing;
    Playback Player;
    Parameters Initial;
    Require(Player.Reset(Initial, {}), "default reset");
    Require(Player.Advance(1.0 / 240) && Player.GetState().Seconds == 0, "retain partial step");
    Player.SetPaused(true);
    Require(Player.Advance(30) && Player.GetState().Seconds == 0, "discard paused wall time");
    Require(Player.Step() && Player.GetState().Seconds == Playback::FixedStep, "single fixed step");
    Player.SetPaused(false);
    Require(Player.Advance(1.0 / 240) && Player.GetState().Seconds == 2 * Playback::FixedStep, "resume partial step");
    Require(!Player.Step(), "require pause for single stepping");
    for (double Speed : {0.25, 0.5, 1.0, 2.0})
    {
        Require(Player.Reset(Initial, {}) && Player.SetSpeed(Speed), "supported speed");
        for (int Frame = 0; Frame < 60; ++Frame)
        {
            Require(Player.Advance(1.0 / 60), "fixed-frame advance");
        }
        Require(std::abs(Player.GetState().Seconds - Speed) < 1e-10, "correct simulated speed");
    }
    PhysicsOptions Zero;
    Zero.Gravity = Zero.Restitution = 0;
    Zero.InitialVelocity = {0, 0, 0};
    Zero.Rotation = false;
    Require(Player.Reset(Initial, Zero) && Player.Advance(0.2), "zero parameters");
    const auto State = Player.GetState();
    Require(State.Position.Z == 400 && State.Rotation.W == 1 && State.Impacts[4] == 0, "stationary zero case");
    Zero.Gravity = Initial.Gravity;
    Require(Player.Reset(Initial, Zero) && Player.SetSpeed(1), "zero restitution with gravity");
    for (int Frame = 0; Frame < 120; ++Frame)
    {
        Require(Player.Advance(Playback::FixedStep), "zero restitution fall");
    }
    Require(Player.GetState().Position.Z == Initial.Radius && Player.GetState().Velocity.Z == 0
        && Player.GetState().Impacts[4] == 1, "zero restitution rests at the floor");
    const auto Settled = Player.GetState();
    Zero.Gravity = std::numeric_limits<double>::quiet_NaN();
    Require(!Player.Reset(Initial, Zero) && Player.GetState().Seconds == Settled.Seconds, "reject invalid reset atomically");
    Zero.Gravity = 0;
    Zero.AngularVelocity.X = std::numeric_limits<double>::infinity();
    Require(!Player.Reset(Initial, Zero), "reject non-finite disabled spin values");
    Zero.AngularVelocity.X = 0;
    Zero.Restitution = 1.01;
    Require(!Player.Reset(Initial, Zero), "reject energy-adding restitution");
    Zero.Restitution = 1;
    Zero.InitialVelocity.Z = 5001;
    Require(!Player.Reset(Initial, Zero), "reject unsupported velocity component");
    Require(!Player.SetSpeed(3) && !Player.SetSpeed(0), "reject unsupported speed");
    Require(Player.Reset(Initial, {}) && Player.GetState().Seconds == 0
        && Player.GetState().Position.Z == 400 && Player.GetState().Velocity.Z == 1200
        && Player.GetState().Rotation.W == 1 && Player.GetState().Impacts[4] == 0, "restore configured initial state");
    std::cout << "Boing playback behavioral tests passed\n";
}
