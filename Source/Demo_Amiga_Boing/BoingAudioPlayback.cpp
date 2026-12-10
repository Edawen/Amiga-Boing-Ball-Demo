// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Spawn or stop Unreal voices after the engine-independent solver commits a batch.
#include "BoingAudioPlayback.h"
#include "BoingAudioProfile.h"

#include "Components/AudioComponent.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"
#include <algorithm>

DEFINE_LOG_CATEGORY_STATIC(LogBoingAudio, Log, All);

namespace
{
TAutoConsoleVariable<int32> TraceAudio(TEXT("boing.AudioTrace"), 0,
    TEXT("Log analytical impact timestamps and submitted audio sources for local verification."));

/** Build a configured linear spherical attenuation curve outside the collision path. */
TStrongObjectPtr<USoundAttenuation> CreateAttenuation(const Boing::AudioProfile& Profile)
{
    TStrongObjectPtr<USoundAttenuation> Object(NewObject<USoundAttenuation>(GetTransientPackage()));
    auto& Shape = Object->Attenuation;
    Shape.bSpatialize = true;
    Shape.bAttenuate = true;
    Shape.AttenuationShapeExtents = FVector(Profile.InnerRadius, 0, 0);
    Shape.FalloffDistance = Profile.Falloff;
    Shape.DistanceAlgorithm = EAttenuationDistanceModel::Linear;
    return Object;
}

/** Keep the original columns for accepted loopback tools. */
void TraceImpact(const Boing::CollisionEvent& Event)
{
    UE_LOG(LogBoingAudio, Display,
        TEXT("impact id=%llu sim=%.9f face=%d incoming=%.4f contact=(%.3f,%.3f,%.3f)"),
        static_cast<unsigned long long>(Event.Sequence), Event.Seconds, static_cast<int32>(Event.Face),
        Event.IncomingSpeed, Event.Contact.X, Event.Contact.Y, Event.Contact.Z);
}

/** Map one portable bank/category combination to an owned Unreal SoundWave name. */
FString WaveStem(Boing::AudioBank Bank, Boing::AudioImpact Type)
{
    static constexpr const TCHAR* Banks[] = {TEXT(""), TEXT("Retro"), TEXT("Soft"), TEXT("Metallic"), TEXT("Bells")};
    static constexpr const TCHAR* Channels[] = {TEXT("Floor"), TEXT("Wall"), TEXT("Ceiling"), TEXT("Pair"), TEXT("Front")};
    return FString::Printf(TEXT("SW_Boing%s%s"), Banks[static_cast<int32>(Bank)], Channels[static_cast<int32>(Type)]);
}
}

FBoingAudioPlayback::FBoingAudioPlayback()
{
    Floor.Reset(LoadObject<USoundWave>(nullptr, TEXT("/Game/Boing/Audio/SW_BoingFloor.SW_BoingFloor")));
    Wall.Reset(LoadObject<USoundWave>(nullptr, TEXT("/Game/Boing/Audio/SW_BoingWall.SW_BoingWall")));
    Ceiling.Reset(LoadObject<USoundWave>(nullptr, TEXT("/Game/Boing/Audio/SW_BoingCeiling.SW_BoingCeiling")));
    if (!Floor || !Wall || !Ceiling)
    {
        UE_LOG(LogBoingAudio, Warning, TEXT("One or more original Boing sound waves could not be loaded"));
    }
    Attenuation = CreateAttenuation(Profile);
}

FBoingAudioPlayback::~FBoingAudioPlayback()
{
    Stop();
}

void FBoingAudioPlayback::Present(UWorld& World, const std::vector<Boing::CollisionEvent>& Events,
    const Boing::AudioOptions& Options)
{
    if (Events.empty()) return;
    if (!bLegacy)
    {
        std::vector<Boing::AudioContact> Profiled;
        Profiled.reserve(Events.size());
        // One-ball demonstrations use the reserved stable single-ball identity.
        for (const auto& Event : Events) Profiled.push_back({Event, Boing::ClassifyAudioImpact(Event.Face), 1, 0});
        PresentProfiled(World, Profiled, Options);
        return;
    }
    TRACE_CPUPROFILER_EVENT_SCOPE(BoingAudioImpactBatch);
    if (TraceAudio.GetValueOnGameThread())
    {
        for (const auto& Event : Events) TraceImpact(Event);
    }
    // End the policy timing before handing eligible events to Unreal audio.
    const auto Selected = [&]
    {
        TRACE_CPUPROFILER_EVENT_SCOPE(BoingAudioSelect);
        return Sequence.Select(Events, Options);
    }();
    for (const auto& Event : Selected) Play(World, Event, Options, false);
}

void FBoingAudioPlayback::PresentMulti(UWorld& World, const std::vector<Boing::MultiContact>& Events,
    const Boing::AudioOptions& Options)
{
    if (Events.empty()) return;
    std::vector<Boing::CollisionEvent> AudioEvents;
    std::vector<Boing::AudioContact> Profiled;
    if (bLegacy) AudioEvents.reserve(Events.size());
    else Profiled.reserve(Events.size());
    for (const auto& Event : Events)
    {
        // The legacy trace reports a pair under the accepted wall-face number.
        const auto Face = Event.BallB ? Boing::Boundary::PositiveX : Event.Face;
        const Boing::CollisionEvent Impact{Event.Seconds, Face, Event.CenterA, Event.Contact,
            Event.IncomingSpeed, Event.OutgoingSpeed, Event.Sequence};
        if (bLegacy) AudioEvents.push_back(Impact);
        else Profiled.push_back({Impact, Event.BallB ? Boing::AudioImpact::Pair : Boing::ClassifyAudioImpact(Face),
            Event.BallA, Event.BallB});
        UE_CLOG(TraceAudio.GetValueOnGameThread(), LogBoingAudio, Display,
            TEXT("multi_impact id=%llu sim=%.9f ball_a=%llu ball_b=%llu face=%d contact=(%.3f,%.3f,%.3f)"),
            Event.Sequence, Event.Seconds, Event.BallA, Event.BallB, static_cast<int32>(Face),
            Event.Contact.X, Event.Contact.Y, Event.Contact.Z);
    }
    if (bLegacy) Present(World, AudioEvents, Options);
    else PresentProfiled(World, Profiled, Options);
}

void FBoingAudioPlayback::Configure(const Boing::AudioProfile& NewProfile,
    const std::vector<Boing::BallAudioOverride>& NewOverrides)
{
    if (!NewProfile.IsValid() || NewOverrides.size() > Boing::MultiSimulation::MaxBalls) return;
    if (NewProfile == Profile && NewOverrides == Overrides) return;
    auto Candidate = NewOverrides;
    std::sort(Candidate.begin(), Candidate.end(), [](const auto& A, const auto& B) { return A.Id < B.Id; });
    uint64 Last = 0;
    for (const auto& Override : Candidate)
    {
        if (Override.Id == Last || !Override.Options.IsValid() || !Override.Profile.IsValid()) return;
        Last = Override.Id;
    }
    if (NewProfile == Profile && Candidate == Overrides) return;
    Stop(); // Retain the consumed collision sequence during an acoustic-only edit.
    if (NewProfile.InnerRadius != Profile.InnerRadius || NewProfile.Falloff != Profile.Falloff)
        Attenuation = CreateAttenuation(NewProfile);
    Profile = NewProfile;
    Overrides = std::move(Candidate);
    bLegacy = Profile == Boing::AudioProfile{} && Overrides.empty();
    Preload(Profile);
    OverrideAttenuation.Reset();
    for (const auto& Override : Overrides)
    {
        Preload(Override.Profile);
        if (Override.Profile.InnerRadius != Profile.InnerRadius || Override.Profile.Falloff != Profile.Falloff)
            OverrideAttenuation.Add(Override.Id, CreateAttenuation(Override.Profile));
    }
}

void FBoingAudioPlayback::Preload(const Boing::AudioProfile& Value)
{
    for (std::size_t Index = 0; Index < Value.Sounds.size(); ++Index)
    {
        const auto Bank = Value.Sounds[Index];
        if (Bank == Boing::AudioBank::Original || Bank == Boing::AudioBank::Silent) continue;
        auto& Slot = ExtraWaves[static_cast<std::size_t>(Bank)][Index];
        if (Slot.bTriedLoad) continue;
        Slot.bTriedLoad = true;
        const auto Name = WaveStem(Bank, static_cast<Boing::AudioImpact>(Index));
        const auto Path = FString::Printf(TEXT("/Game/Boing/Audio/%s.%s"), *Name, *Name);
        Slot.Wave.Reset(LoadObject<USoundWave>(nullptr, *Path));
        UE_CLOG(!Slot.Wave, LogBoingAudio, Warning, TEXT("Configured Boing sound could not load: %s"), *Path);
    }
}

void FBoingAudioPlayback::PresentProfiled(UWorld& World, const std::vector<Boing::AudioContact>& Events,
    const Boing::AudioOptions& Options)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(BoingAudioImpactBatch);
    if (TraceAudio.GetValueOnGameThread())
        for (const auto& Contact : Events) TraceImpact(Contact.Event);
    const auto Selected = [&]
    {
        TRACE_CPUPROFILER_EVENT_SCOPE(BoingAudioSelect);
        return Sequence.SelectProfiled(Events, Options, Profile, Overrides);
    }();
    for (const auto& Decision : Selected) PlayProfiled(World, Decision, false);
}

bool FBoingAudioPlayback::Preview(UWorld& World, const Boing::AudioOptions& Options, Boing::AudioImpact Type)
{
    return PlayProfiled(World, Boing::PreviewAudioImpact(Type, Options, Profile), true);
}

bool FBoingAudioPlayback::Play(UWorld& World, const Boing::CollisionEvent& Event,
    const Boing::AudioOptions& Options, bool bPreview)
{
    const auto Type = Boing::ClassifyAudioImpact(Event.Face);
    // Original uses the accepted wall timbre for pair and optional front contacts.
    return PlayProfiled(World, {{Event, Type}, Boing::AudioBank::Original, 0,
        Boing::ImpactGain(Event.IncomingSpeed, Options), 1, Options.Spatial, Profile.Voices}, bPreview);
}

bool FBoingAudioPlayback::PlayProfiled(UWorld& World, const Boing::AudioDecision& Decision, bool bPreview)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(BoingAudioPlay);
    if (Decision.Gain <= 0 || Decision.Bank == Boing::AudioBank::Silent) return false;
    USoundWave* Wave = nullptr;
    if (Decision.Bank == Boing::AudioBank::Original)
    {
        Wave = Decision.Contact.Type == Boing::AudioImpact::Floor ? Floor.Get()
            : Decision.Contact.Type == Boing::AudioImpact::Ceiling ? Ceiling.Get() : Wall.Get();
    }
    else
    {
        Wave = ExtraWaves[static_cast<std::size_t>(Decision.Bank)][static_cast<std::size_t>(Decision.Contact.Type)].Wave.Get();
    }
    const auto* Shape = Decision.Owner ? OverrideAttenuation.Find(Decision.Owner) : nullptr;
    return Submit(World, Wave, Shape ? Shape->Get() : Attenuation.Get(), Decision, bPreview);
}

bool FBoingAudioPlayback::Submit(UWorld& World, USoundWave* Sound, USoundAttenuation* Shape,
    const Boing::AudioDecision& Decision, bool bPreview)
{
    if (!Sound) return false;
    Voices.RemoveAll([](const FVoice& Voice) { return !Voice.Component.IsValid() || !Voice.Component->IsPlaying(); });
    int32 Owned = 0;
    if (Decision.Owner)
        for (const auto& Voice : Voices)
            Owned += Voice.Owner == Decision.Owner;
    if (!Boing::CanSubmitAudioVoice(Voices.Num(), Owned, Profile.Voices, Decision.VoiceLimit)) return false;
    const auto& Event = Decision.Contact.Event;
    const FVector Point(Event.Contact.X, Event.Contact.Y, Event.Contact.Z);
    const float Gain = static_cast<float>(Decision.Gain);
    const float Pitch = static_cast<float>(Decision.Pitch);
    UAudioComponent* Voice;
    {
        TRACE_CPUPROFILER_EVENT_SCOPE(BoingAudioSubmit);
        Voice = Decision.Spatial
            ? UGameplayStatics::SpawnSoundAtLocation(&World, Sound, Point, FRotator::ZeroRotator, Gain, Pitch, 0, Shape)
            : UGameplayStatics::SpawnSound2D(&World, Sound, Gain, Pitch);
    }
    if (!Voice) return false;
    Voices.Add(FVoice{TWeakObjectPtr<UAudioComponent>(Voice), Decision.Owner});
    UE_CLOG(TraceAudio.GetValueOnGameThread(), LogBoingAudio, Display,
        TEXT("voice id=%llu sim=%.9f face=%d gain=%.6f spatial=%d preview=%d active=%d bank=%s kind=%d owner=%llu pitch=%.6f sample=%s"),
        static_cast<unsigned long long>(Event.Sequence), Event.Seconds, static_cast<int32>(Event.Face),
        Gain, Decision.Spatial, bPreview, Voices.Num(), Boing::AudioProfiles::BankName(Decision.Bank),
        static_cast<int32>(Decision.Contact.Type), static_cast<unsigned long long>(Decision.Owner), Pitch, *Sound->GetName());
    return true;
}

int32 FBoingAudioPlayback::CountPlayingVoices() const
{
    int32 Count = 0;
    for (const FVoice& Voice : Voices)
        if (const auto* Component = Voice.Component.Get(); Component && Component->IsPlaying())
            ++Count;
    return Count;
}

void FBoingAudioPlayback::Stop()
{
    for (const auto& Voice : Voices)
    {
        if (Voice.Component.IsValid()) Voice.Component->Stop();
    }
    Voices.Reset();
}

void FBoingAudioPlayback::Reset()
{
    Stop();
    Sequence.Reset();
}
