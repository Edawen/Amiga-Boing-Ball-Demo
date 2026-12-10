// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Native behavioral checks for solver observations and the sound selection policy.
#include "BoingAudioPolicy.h"
#include "BoingPlayback.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace
{
/** Report the failed behavioral assertion and stop. */
void Require(bool Condition, const char* Why)
{
    if (!Condition) { std::cerr << Why << '\n'; std::exit(1); }
}
/** Compare contact quantities to analytical expectations. */
bool Near(double A, double B) { return std::abs(A - B) < 1e-8; }
}

/** Exercise event production, classification, scheduling and sound decisions. */
int main()
{
    using namespace Boing;
    Parameters Room;
    Room.RoomSize = {10, 10, 10};
    Room.Radius = 1;
    Room.Gravity = 0;
    Room.StartPosition = {0, 0, 5};
    Room.StartVelocity = {64, -64, -64};
    Simulation With, Without;
    Require(With.Reset(Room) && Without.Reset(Room), "configure collision fixture");
    std::vector<CollisionEvent> Hits;
    Require(With.AdvanceFrame(0.25, &Hits) && Without.AdvanceFrame(0.25), "solve observed and baseline");
    Require(Hits.size() == 6, "two crossings per axis");
    Require(Hits[0].Sequence == 1 && Hits[5].Sequence == 6, "monotonic unique sequence");
    Require(Hits[0].Face == Boundary::PositiveX && Hits[1].Face == Boundary::Front
        && Hits[2].Face == Boundary::Floor && Hits[5].Face == Boundary::Ceiling, "all collision boundaries");
    Require(Near(Hits[0].Seconds, 0.0625) && Near(Hits[5].Seconds, 0.1875), "exact timestamps");
    Require(Near(Hits[2].Center.X, 4) && Near(Hits[2].Center.Y, -4)
        && Near(Hits[2].Center.Z, 1) && Near(Hits[2].Contact.Z, 0)
        && Near(Hits[0].Contact.X, 5) && Near(Hits[1].Contact.Y, -5), "sphere center and surface points");
    Require(Near(Hits[2].IncomingSpeed, 64) && Near(Hits[2].OutgoingSpeed, 64), "normal speeds");
    Require(With.GetState().Impacts == Without.GetState().Impacts
        && With.GetState().Position.X == Without.GetState().Position.X
        && With.GetState().Velocity.Z == Without.GetState().Velocity.Z, "observation preserves solve");
    Require(!With.AdvanceFrame(-1, &Hits) && Hits.empty(), "failed solve exposes no events");

    AudioOptions Audio;
    AudioSequence Sequence;
    Require(With.Reset(Room) && With.AdvanceFrame(0.25, &Hits), "new run");
    Require(Sequence.Select(Hits, Audio).size() == 2, "one sound per simultaneous corner");
    Require(Sequence.Select(Hits, Audio).empty(), "do not re-dispatch consumed events");
    Sequence.Reset();
    Require(Sequence.Select({Hits[1]}, Audio).empty(), "front silent by default");
    Audio.Front = true;
    Sequence.Reset();
    Require(Sequence.Select({Hits[1]}, Audio).size() == 1, "opt-in front");
    Audio.Master = 0.5;
    Require(Near(ImpactGain(10000, Audio), Audio.Bounce * 0.5), "gain saturates at volume product");
    Require(ImpactGain(300, Audio) < ImpactGain(1000, Audio), "impact-dependent gain");
    Audio.Master = std::numeric_limits<double>::quiet_NaN();
    Require(!Audio.IsValid() && ImpactGain(400, Audio) == 0, "reject non-finite settings");

    AudioProfile Profile;
    Profile.Sounds[static_cast<std::size_t>(AudioImpact::Pair)] = AudioBank::Bells;
    Profile.Threshold = 80;
    Require(Profile.IsValid(), "validate complete sound profile");
    auto Invalid = Profile;
    Invalid.PitchVariation = 1;
    Require(!Invalid.IsValid(), "reject pitch excursions outside the supported interval");
    Invalid = Profile;
    Invalid.FullSpeed = 40;
    Require(!Invalid.IsValid(), "reject a full-gain speed below the audible threshold");
    Invalid = Profile;
    Invalid.Falloff = std::numeric_limits<double>::infinity();
    Require(!Invalid.IsValid(), "reject nonfinite attenuation");
    Invalid = Profile;
    Invalid.Voices = 0;
    Require(!Invalid.IsValid(), "reject out-of-range voice cap");

    auto Strong = Hits[2];
    Strong.IncomingSpeed = 320;
    const AudioContact Pair{Strong, AudioImpact::Pair, 12, 4};
    Audio = {};
    Sequence.Reset();
    auto Choices = Sequence.SelectProfiled({Pair}, Audio, Profile, {});
    Require(Choices.size() == 1 && Choices.front().Bank == AudioBank::Bells
        && Choices.front().Owner == 0, "pair uses its own sound from demonstration profile");
    Require(Sequence.SelectProfiled({Pair}, Audio, Profile, {}).empty(), "advanced routing consumes each event once");
    Sequence.Reset();
    Require(Sequence.SelectProfiled({{Hits[2], AudioImpact::Floor, 4, 0}}, Audio, Profile, {}).empty(),
        "minimum impact threshold applies to measured incoming speed");

    BallAudioOverride Lower{4, {}, Profile}, Higher{12, {}, Profile};
    Lower.Options.Master = 0.5;
    Lower.Options.Bounce = 1;
    Lower.Options.Spatial = false;
    Lower.Profile.Sounds[static_cast<std::size_t>(AudioImpact::Pair)] = AudioBank::Soft;
    Lower.Profile.Pitch = 1.3;
    Lower.Profile.PitchVariation = 0.1;
    Lower.Profile.Voices = 2;
    Higher.Profile.Sounds[static_cast<std::size_t>(AudioImpact::Pair)] = AudioBank::Metallic;
    Sequence.Reset();
    Choices = Sequence.SelectProfiled({Pair}, Audio, Profile, {Lower, Higher});
    Require(Choices.size() == 1 && Choices.front().Owner == 4 && Choices.front().Bank == AudioBank::Soft
        && !Choices.front().Spatial && Choices.front().VoiceLimit == 2, "lower stable override wins an unordered pair once");
    const auto Pick = Choices.front();
    Require(Near(Pick.Gain, ImpactGain(Strong.IncomingSpeed, Audio) * 0.5)
        && Pick.Pitch >= 1.2 && Pick.Pitch <= 1.4, "global volume combines with local volume and bounded pitch");
    const AudioContact Swapped{Strong, AudioImpact::Pair, 4, 12};
    Sequence.Reset();
    Choices = Sequence.SelectProfiled({Swapped}, Audio, Profile, {Lower, Higher});
    Require(Choices.size() == 1 && Choices.front().Owner == 4 && Choices.front().Pitch == Pick.Pitch,
        "pair orientation preserves timbre ownership and deterministic pitch");
    Sequence.Reset();
    Choices = Sequence.SelectProfiled({Pair}, Audio, Profile, {Higher});
    Require(Choices.size() == 1 && Choices.front().Bank == AudioBank::Metallic,
        "one explicit participant override beats the demonstration default");
    auto SilentOwner = Lower;
    SilentOwner.Profile.Sounds[static_cast<std::size_t>(AudioImpact::Pair)] = AudioBank::Silent;
    Sequence.Reset();
    Require(Sequence.SelectProfiled({Pair}, Audio, Profile, {SilentOwner, Higher}).empty(),
        "a selected silent owner does not fall back to the other participant");
    auto Front = Pair;
    Front.Type = AudioImpact::Front;
    Front.Event.Face = Boundary::Front;
    Front.BallB = 0;
    Sequence.Reset();
    Require(Sequence.SelectProfiled({Front}, Audio, Profile, {}).empty(), "front requires the global switch");
    Audio.Front = true;
    Sequence.Reset();
    Require(Sequence.SelectProfiled({Front}, Audio, Profile, {Higher}).empty(), "a local override may disable front impact playback");
    Higher.Options.Front = true;
    Sequence.Reset();
    Require(Sequence.SelectProfiled({Front}, Audio, Profile, {Higher}).size() == 1, "front requires both applicable switches");
    Sequence.Reset();
    Audio.Muted = true;
    Require(Sequence.SelectProfiled({Pair}, Audio, Profile, {Lower}).empty(), "global mute overrides local audio");
    Audio.Muted = false;
    Require(Sequence.SelectProfiled({Pair}, Audio, Profile, {Lower}).empty(), "mute consumes obsolete events");
    Require(CanSubmitAudioVoice(5, 1, 6, 2) && !CanSubmitAudioVoice(6, 1, 6, 2)
        && !CanSubmitAudioVoice(5, 2, 6, 2), "independent global and per-owner caps");
    Audio.Front = false;
    const auto Preview = PreviewAudioImpact(AudioImpact::Front, Audio, Profile);
    Require(Preview.Contact.Event.Face == Boundary::Front && Preview.Bank == AudioBank::Original
        && Near(Preview.Gain, Audio.Master * Audio.Bounce), "isolated preview uses actual selected sound and configured peak gain");
    Require(Preview.Contact.Event.Sequence == 0 && Preview.Contact.Event.Seconds == 0
        && Preview.Contact.Event.OutgoingSpeed == 0, "preview is explicitly marked outside the committed collision sequence");

    // An impact lies within the first playback step, independent of the chosen rate.
    Room.StartPosition = {3.9, 0, 5};
    PhysicsOptions Physics;
    Physics.Gravity = 0;
    Physics.InitialVelocity = {64, 0, 0};
    Playback Clock;
    for (double Rate : {0.25, 0.5, 1.0, 2.0})
    {
        Require(Clock.Reset(Room, Physics) && Clock.SetSpeed(Rate), "reset playback rate");
        Clock.SetPaused(false);
        Require(Clock.Advance(Playback::FixedStep / Rate) && Clock.GetImpacts().size() == 1
            && Near(Clock.GetImpacts()[0].Seconds, 0.1 / 64), "rate preserves analytical event");
    }
    Clock.SetPaused(true);
    Require(Clock.Advance(0.25) && Clock.GetImpacts().empty(), "pause produces no deferred events");
    Require(Clock.Reset(Room, Physics) && Clock.GetImpacts().empty(), "reset clears events");
    Require(Clock.Step() && Clock.GetImpacts().size() == 1, "single step with collision");
    Require(Clock.Step() && Clock.GetImpacts().empty(), "single step with no collision");
    std::cout << "Boing collision audio behavioral tests passed\n";
}
