// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Define the quiet-contact floor, gain envelope and corner grouping.
#include "BoingAudioPolicy.h"
#include <algorithm>
#include <cmath>

namespace Boing
{
namespace
{
/** Finite values only, including at the supported endpoints. */
bool InRange(double Value, double Minimum, double Maximum)
{
    return Value >= Minimum && Value <= Maximum;
}

/** Select an override by stable ID without depending on contact orientation. */
const BallAudioOverride* FindOverride(const std::vector<BallAudioOverride>& Overrides, std::uint64_t Id)
{
    if (Id == 0) return nullptr;
    const auto Found = std::lower_bound(Overrides.begin(), Overrides.end(), Id,
        [](const BallAudioOverride& Entry, std::uint64_t Ball) { return Entry.Id < Ball; });
    return Found != Overrides.end() && Found->Id == Id ? &*Found : nullptr;
}

/** Derive deterministic centered pitch variation from the committed impact sequence. */
double ContactPitch(const AudioProfile& Profile, std::uint64_t Sequence)
{
    if (Profile.PitchVariation == 0) return Profile.Pitch;
    // The SplitMix64 finalizer distributes consecutive contact IDs over the interval.
    std::uint64_t Hash = Sequence + UINT64_C(0x9e3779b97f4a7c15);
    Hash = (Hash ^ (Hash >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
    Hash = (Hash ^ (Hash >> 27)) * UINT64_C(0x94d049bb133111eb);
    Hash ^= Hash >> 31;
    const double Unit = static_cast<double>(Hash >> 11) * (1.0 / 9007199254740992.0);
    return Profile.Pitch + Profile.PitchVariation * (2 * Unit - 1);
}

/** Select a timbre and acoustic response for one eligible analytical contact. */
AudioDecision Decide(const AudioContact& Contact, const AudioOptions& Global,
    const AudioProfile& Demo, const BallAudioOverride* Override, bool Preview)
{
    AudioDecision Result{Contact};
    if (!Global.IsValid() || !Global.Enabled || Global.Muted) return Result;
    const AudioProfile& Profile = Override ? Override->Profile : Demo;
    const AudioOptions* Local = Override ? &Override->Options : nullptr;
    const double Speed = Contact.Event.IncomingSpeed;
    if (Local && (!Local->IsValid() || !Local->Enabled || Local->Muted)) return Result;
    if (!Preview && Contact.Type == AudioImpact::Front && (!Global.Front || (Local && !Local->Front))) return Result;
    const auto Channel = static_cast<std::size_t>(Contact.Type);
    if (!std::isfinite(Speed) || Speed < Profile.Threshold || Channel >= Profile.Sounds.size()) return Result;
    Result.Bank = Profile.Sounds[Channel];
    if (Result.Bank == AudioBank::Silent) return Result;
    Result.Owner = Override ? Override->Id : 0;
    Result.Gain = Global.Master * Global.Bounce * std::sqrt(std::min(Speed / Profile.FullSpeed, 1.0));
    if (Local) Result.Gain *= Local->Master * Local->Bounce;
    Result.Pitch = Preview ? Profile.Pitch : ContactPitch(Profile, Contact.Event.Sequence);
    Result.Spatial = Global.Spatial && (!Local || Local->Spatial);
    Result.VoiceLimit = Profile.Voices;
    return Result;
}
}

bool AudioOptions::IsValid() const
{
    return Master >= 0 && Master <= 1 && Bounce >= 0 && Bounce <= 1;
}

bool AudioOptions::operator==(const AudioOptions& Other) const
{
    return Master == Other.Master && Bounce == Other.Bounce && Enabled == Other.Enabled
        && Muted == Other.Muted && Spatial == Other.Spatial && Front == Other.Front;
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

bool AudioProfile::IsValid() const
{
    return std::all_of(Sounds.begin(), Sounds.end(), [](AudioBank Bank)
    {
        return Bank >= AudioBank::Original && Bank < AudioBank::Count;
    }) && InRange(Pitch, 0.5, 2) && InRange(PitchVariation, 0, 0.5)
       && InRange(Pitch - PitchVariation, 0.5, 2) && InRange(Pitch + PitchVariation, 0.5, 2)
       && InRange(InnerRadius, 0, 50000) && InRange(Falloff, 1, 50000)
       && InRange(Threshold, 0, 20000) && InRange(FullSpeed, std::max(Threshold, 1.0), 50000)
       && Voices >= 1 && Voices <= MaxVoices;
}

bool AudioProfile::operator==(const AudioProfile& Other) const
{
    return Sounds == Other.Sounds && Pitch == Other.Pitch && PitchVariation == Other.PitchVariation
        && InnerRadius == Other.InnerRadius && Falloff == Other.Falloff && Threshold == Other.Threshold
        && FullSpeed == Other.FullSpeed && Voices == Other.Voices;
}

bool BallAudioOverride::operator==(const BallAudioOverride& Other) const
{
    return Id == Other.Id && Options == Other.Options && Profile == Other.Profile;
}

AudioImpact ClassifyAudioImpact(Boundary Face)
{
    switch (Face)
    {
        case Boundary::Floor: return AudioImpact::Floor;
        case Boundary::Ceiling: return AudioImpact::Ceiling;
        case Boundary::Front: return AudioImpact::Front;
        default: return AudioImpact::Wall;
    }
}

AudioDecision PreviewAudioImpact(AudioImpact Type, const AudioOptions& Options, const AudioProfile& Profile)
{
    AudioContact Contact;
    Contact.Type = Type;
    switch (Type)
    {
        case AudioImpact::Floor: Contact.Event.Face = Boundary::Floor; break;
        case AudioImpact::Ceiling: Contact.Event.Face = Boundary::Ceiling; break;
        case AudioImpact::Front: Contact.Event.Face = Boundary::Front; break;
        default: Contact.Event.Face = Boundary::PositiveX; break;
    }
    Contact.Event.IncomingSpeed = Profile.FullSpeed;
    return Profile.IsValid() ? Decide(Contact, Options, Profile, nullptr, true) : AudioDecision{Contact};
}

bool CanSubmitAudioVoice(int Active, int Owned, int GlobalLimit, int OwnerLimit)
{
    return Active >= 0 && Owned >= 0 && Active < GlobalLimit && Owned < OwnerLimit;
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

std::vector<AudioDecision> AudioSequence::SelectProfiled(const std::vector<AudioContact>& Batch,
    const AudioOptions& Settings, const AudioProfile& Profile, const std::vector<BallAudioOverride>& Overrides)
{
    std::vector<AudioDecision> Result;
    double GroupStart = 0;
    constexpr double Window = 1e-7;
    const bool Valid = Profile.IsValid();
    for (const auto& Hit : Batch)
    {
        if (Hit.Event.Sequence <= Last) continue;
        Last = Hit.Event.Sequence;
        if (!Valid) continue;
        // A lower stable ID with an explicit override wins a pair. A silent
        // override intentionally silences the contact, including the other ball.
        const auto First = FindOverride(Overrides, Hit.BallA);
        const auto Second = FindOverride(Overrides, Hit.BallB);
        const auto Chosen = First && (!Second || First->Id < Second->Id) ? First : Second;
        if (Chosen && !Chosen->Profile.IsValid()) continue;
        const auto Voice = Decide(Hit, Settings, Profile, Chosen, false);
        if (Voice.Gain <= 0) continue;
        if (Result.empty() || Hit.Event.Seconds - GroupStart > Window)
        {
            Result.push_back(Voice);
            GroupStart = Hit.Event.Seconds;
        }
        else if (Hit.Event.IncomingSpeed > Result.back().Contact.Event.IncomingSpeed
            || (Hit.Event.IncomingSpeed == Result.back().Contact.Event.IncomingSpeed && Hit.Type == AudioImpact::Floor))
        {
            Result.back() = Voice;
        }
    }
    return Result;
}
}
