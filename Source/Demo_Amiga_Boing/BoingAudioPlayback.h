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
    /** Replace validated acoustic routing and stop voices from an obsolete configuration. */
    void Configure(const Boing::AudioProfile& NewProfile, const std::vector<Boing::BallAudioOverride>& NewOverrides = {});
    /** Preview one analytical channel without advancing or consuming playback. */
    bool Preview(UWorld& World, const Boing::AudioOptions& Options, Boing::AudioImpact Type = Boing::AudioImpact::Floor);
    /** Stop currently playing voices without rearming previously consumed events. */
    void Stop();
    /** Stop all voices and start a new collision sequence. */
    void Reset();
    /** Count live submitted components for an on-demand benchmark sample. */
    int32 CountPlayingVoices() const;

private:
    /** Preserve the accepted Original mixer submission parameters and event policy. */
    bool Play(UWorld& World, const Boing::CollisionEvent& Event, const Boing::AudioOptions& Options,
        bool bPreview);
    /** Translate eligible profiled contacts into bounded mixer voices. */
    void PresentProfiled(UWorld& World, const std::vector<Boing::AudioContact>& Events,
        const Boing::AudioOptions& Options);
    /** Select a preloaded wave and attenuation for one mixer-ready decision. */
    bool PlayProfiled(UWorld& World, const Boing::AudioDecision& Voice, bool bPreview);
    /** Submit one transient source under the configured limits and log its provenance. */
    bool Submit(UWorld& World, USoundWave* Wave, USoundAttenuation* Shape,
        const Boing::AudioDecision& Decision, bool bPreview);
    /** Load eligible custom waves at configuration time, outside collision processing. */
    void Preload(const Boing::AudioProfile& Value);

    /** World-lifetime cache for one optional bank and analytical category. */
    struct FWaveSlot
    {
        TStrongObjectPtr<USoundWave> Wave;
        bool bTriedLoad = false;
    };
    /** Track an emitted voice and its optional stable override owner. */
    struct FVoice
    {
        TWeakObjectPtr<UAudioComponent> Component;
        uint64 Owner = 0;
    };

    TStrongObjectPtr<USoundWave> Floor, Wall, Ceiling;
    TStrongObjectPtr<USoundAttenuation> Attenuation;
    std::array<std::array<FWaveSlot, static_cast<std::size_t>(Boing::AudioImpact::Count)>,
        static_cast<std::size_t>(Boing::AudioBank::Count)> ExtraWaves;
    TMap<uint64, TStrongObjectPtr<USoundAttenuation>> OverrideAttenuation;
    TArray<FVoice> Voices;
    Boing::AudioProfile Profile;
    std::vector<Boing::BallAudioOverride> Overrides;
    Boing::AudioSequence Sequence;
    bool bLegacy = true;
};
