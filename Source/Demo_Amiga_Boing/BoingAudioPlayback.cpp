// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Spawn or stop Unreal voices after the engine-independent solver commits a batch.
#include "BoingAudioPlayback.h"

#include "Components/AudioComponent.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"

DEFINE_LOG_CATEGORY_STATIC(LogBoingAudio, Log, All);

namespace
{
TAutoConsoleVariable<int32> TraceAudio(TEXT("boing.AudioTrace"), 0,
    TEXT("Log analytical impact timestamps and submitted audio sources for local verification."));
constexpr int32 MaximumVoices = 6;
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
    Attenuation.Reset(NewObject<USoundAttenuation>(GetTransientPackage()));
    auto& Shape = Attenuation->Attenuation;
    Shape.bSpatialize = true;
    Shape.bAttenuate = true;
    Shape.AttenuationShapeExtents = FVector(1350.0, 0, 0);
    Shape.FalloffDistance = 2600;
    Shape.DistanceAlgorithm = EAttenuationDistanceModel::Linear;
}

FBoingAudioPlayback::~FBoingAudioPlayback()
{
    Stop();
}

void FBoingAudioPlayback::Present(UWorld& World, const std::vector<Boing::CollisionEvent>& Events,
    const Boing::AudioOptions& Options)
{
    if (Events.empty()) return;
    if (TraceAudio.GetValueOnGameThread())
    {
        for (const auto& Event : Events)
        {
            UE_LOG(LogBoingAudio, Display,
                TEXT("impact id=%llu sim=%.9f face=%d incoming=%.4f contact=(%.3f,%.3f,%.3f)"),
                static_cast<unsigned long long>(Event.Sequence), Event.Seconds, static_cast<int32>(Event.Face),
                Event.IncomingSpeed, Event.Contact.X, Event.Contact.Y, Event.Contact.Z);
        }
    }
    for (const auto& Event : Sequence.Select(Events, Options)) Play(World, Event, Options, false);
}

bool FBoingAudioPlayback::Preview(UWorld& World, const Boing::AudioOptions& Options)
{
    return Play(World, {0, Boing::Boundary::Floor, {}, {}, 1300, 0, 0}, Options, true);
}

bool FBoingAudioPlayback::Play(UWorld& World, const Boing::CollisionEvent& Event,
    const Boing::AudioOptions& Options, bool bPreview)
{
    const float Gain = static_cast<float>(Boing::ImpactGain(Event.IncomingSpeed, Options));
    USoundWave* Sound = Event.Face == Boing::Boundary::Floor ? Floor.Get()
        : Event.Face == Boing::Boundary::Ceiling ? Ceiling.Get() : Wall.Get();
    if (!Sound || Gain <= 0) return false;
    Voices.RemoveAll([](const auto& Voice) { return !Voice.IsValid() || !Voice->IsPlaying(); });
    if (Voices.Num() >= MaximumVoices) return false;
    const FVector Point(Event.Contact.X, Event.Contact.Y, Event.Contact.Z);
    UAudioComponent* Voice = Options.Spatial
        ? UGameplayStatics::SpawnSoundAtLocation(&World, Sound, Point, FRotator::ZeroRotator, Gain, 1, 0, Attenuation.Get())
        : UGameplayStatics::SpawnSound2D(&World, Sound, Gain);
    if (!Voice) return false;
    Voices.Add(Voice);
    UE_CLOG(TraceAudio.GetValueOnGameThread(), LogBoingAudio, Display,
        TEXT("voice id=%llu sim=%.9f face=%d gain=%.6f spatial=%d preview=%d active=%d"),
        static_cast<unsigned long long>(Event.Sequence), Event.Seconds, static_cast<int32>(Event.Face),
        Gain, Options.Spatial, bPreview, Voices.Num());
    return true;
}

void FBoingAudioPlayback::Stop()
{
    for (const auto& Voice : Voices)
    {
        if (Voice.IsValid()) Voice->Stop();
    }
    Voices.Reset();
}

void FBoingAudioPlayback::Reset()
{
    Stop();
    Sequence.Reset();
}
