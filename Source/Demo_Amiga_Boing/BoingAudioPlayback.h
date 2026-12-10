// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Unreal-only presentation of analytical collision sounds in a local world.
#pragma once

#include "BoingAudioPolicy.h"
#include "BoingMultiSimulation.h"
#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"

class UAudioComponent;
class USoundAttenuation;
class USoundWave;
class UWorld;

/** Owns audio assets, event consumption and a bounded set of short-lived voices. */
class FBoingAudioPlayback
{
public:
    /** Load the three original assets once outside the collision path. */
    FBoingAudioPlayback();
    /** Release audio voices before world teardown. */
    ~FBoingAudioPlayback();
    /** Dispatch only new events from a successful playback interval. */
    void Present(UWorld& World, const std::vector<Boing::CollisionEvent>& Events, const Boing::AudioOptions& Options);
    /** Route unique sphere and boundary contacts through the same bounded voice policy. */
    void PresentMulti(UWorld& World, const std::vector<Boing::MultiContact>& Events, const Boing::AudioOptions& Options);
    /** Preview the floor timbre using the current gains and spatial choice. */
    bool Preview(UWorld& World, const Boing::AudioOptions& Options);
    /** Stop currently playing voices without rearming previously consumed events. */
    void Stop();
    /** Stop all voices and start a new collision sequence. */
    void Reset();

private:
    /** Spawn a bounded transient source and emit optional release evidence. */
    bool Play(UWorld& World, const Boing::CollisionEvent& Event, const Boing::AudioOptions& Options,
        bool bPreview);

    TStrongObjectPtr<USoundWave> Floor, Wall, Ceiling;
    TStrongObjectPtr<USoundAttenuation> Attenuation;
    TArray<TWeakObjectPtr<UAudioComponent>> Voices;
    Boing::AudioSequence Sequence;
};
