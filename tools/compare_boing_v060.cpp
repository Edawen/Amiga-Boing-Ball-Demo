// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Compare the live solver implementation with the independently accepted source.
#include "BoingSimulation.h"
#include "AcceptedSimulation.h"

#include <iostream>

/** Compare every presented state and analytical contact in a ten-minute fixed-step run. */
int main()
{
    Boing::Simulation Current;
    BoingV060::Simulation Accepted;
    if (!Current.Reset({}) || !Accepted.Reset({}))
    {
        return 1;
    }

    std::vector<Boing::CollisionEvent> CurrentEvents;
    std::vector<BoingV060::CollisionEvent> AcceptedEvents;
    std::uint64_t Count = 0;
    for (int Step = 0; Step < 72000; ++Step)
    {
        if (!Current.AdvanceFrame(1.0 / 120, &CurrentEvents)
            || !Accepted.AdvanceFrame(1.0 / 120, &AcceptedEvents))
        {
            return 2;
        }
        const auto& A = Accepted.GetState();
        const auto& B = Current.GetState();
        for (int Axis = 0; Axis < 3; ++Axis)
        {
            if (A.Position[Axis] != B.Position[Axis] || A.Velocity[Axis] != B.Velocity[Axis])
            {
                return 3;
            }
        }
        if (A.Rotation.X != B.Rotation.X || A.Rotation.Y != B.Rotation.Y
            || A.Rotation.Z != B.Rotation.Z || A.Rotation.W != B.Rotation.W
            || A.Seconds != B.Seconds || A.DroppedSeconds != B.DroppedSeconds || A.Impacts != B.Impacts)
        {
            return 4;
        }
        if (CurrentEvents.size() != AcceptedEvents.size())
        {
            return 5;
        }
        for (std::size_t Index = 0; Index < CurrentEvents.size(); ++Index)
        {
            const auto& Hit = CurrentEvents[Index];
            const auto& Expected = AcceptedEvents[Index];
            if (Hit.Sequence != ++Count || Hit.Sequence != Expected.Sequence
                || Hit.Seconds != Expected.Seconds || static_cast<int>(Hit.Face) != static_cast<int>(Expected.Face)
                || Hit.IncomingSpeed != Expected.IncomingSpeed || Hit.OutgoingSpeed != Expected.OutgoingSpeed)
            {
                return 6;
            }
            for (int Axis = 0; Axis < 3; ++Axis)
            {
                if (Hit.Center[Axis] != Expected.Center[Axis] || Hit.Contact[Axis] != Expected.Contact[Axis])
                {
                    return 7;
                }
            }
        }
    }
    std::cout << "72000 accepted v0.6.0 states matched exactly with collision tracing enabled. Events "
        << Count << '\n';
}
