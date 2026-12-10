// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Engine-independent gain and collision dispatch rules.
#pragma once
#include "BoingSimulation.h"
#include <cstddef>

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
    /** Compare saved preferences as values. */
    bool operator==(const AudioOptions& Other) const;
};

/** Map an impact's incoming speed to a bounded linear sound gain. */
double ImpactGain(double Incoming, const AudioOptions& Settings);

/** Distinct analytical contact categories, in the serialized channel order. */
enum class AudioImpact { Floor, Wall, Ceiling, Pair, Front, Count };

/** Supported original sound banks. Silent can mute any individual channel. */
enum class AudioBank { Original, Retro, Soft, Metallic, Bells, Silent, Count };

/** Per-channel timbres and validated acoustic response in centimeters and seconds. */
struct AudioProfile
{
    static constexpr int MaxVoices = 12;
    std::array<AudioBank, static_cast<std::size_t>(AudioImpact::Count)> Sounds{};
    double Pitch = 1;
    double PitchVariation = 0;
    double InnerRadius = 1350;
    double Falloff = 2600;
    double Threshold = 25;
    double FullSpeed = 1300;
    int Voices = 6;

    /** Verify supported banks, acoustics and the entire possible pitch interval. */
    bool IsValid() const;
    /** Compare a full profile before replacing live acoustic resources. */
    bool operator==(const AudioProfile& Other) const;
};

/** Resolved audio choices for one stable ball instance. An absent row inherits. */
struct BallAudioOverride
{
    std::uint64_t Id = 0;
    AudioOptions Options;
    AudioProfile Profile;

    /** Compare stable identity, levels and response as values. */
    bool operator==(const BallAudioOverride& Other) const;
};

/** Solver contact plus the type and stable participant IDs needed for sound. */
struct AudioContact
{
    CollisionEvent Event{};
    AudioImpact Type = AudioImpact::Wall;
    std::uint64_t BallA = 0;
    std::uint64_t BallB = 0;
};

/** One mixer-ready decision. Owner zero uses the demonstration profile. */
struct AudioDecision
{
    AudioContact Contact;
    AudioBank Bank = AudioBank::Silent;
    std::uint64_t Owner = 0;
    double Gain = 0;
    double Pitch = 1;
    bool Spatial = false;
    int VoiceLimit = 6;
};

/** Map an analytical room contact to its acoustic channel. */
AudioImpact ClassifyAudioImpact(Boundary Face);

/** Resolve one preview without consuming or changing an impact sequence. */
AudioDecision PreviewAudioImpact(AudioImpact Type, const AudioOptions& Options, const AudioProfile& Profile);

/** Bound the mixer independently at scene and override-owner level. */
bool CanSubmitAudioVoice(int Active, int Owned, int GlobalLimit, int OwnerLimit);

/** Consume each collision index once and select one voice per simultaneous group. */
class AudioSequence
{
public:
    /** Filter a chronological batch against the selected playback preferences. */
    std::vector<CollisionEvent> Select(const std::vector<CollisionEvent>& Batch, const AudioOptions& Settings);
    /** Select actual contacts using validated profiles and overrides sorted by stable ID. */
    std::vector<AudioDecision> SelectProfiled(const std::vector<AudioContact>& Batch,
        const AudioOptions& Settings, const AudioProfile& Profile, const std::vector<BallAudioOverride>& Overrides);
    /** Start a new event sequence after simulation reset. */
    void Reset() { Last = 0; }

private:
    std::uint64_t Last = 0;
};
}
