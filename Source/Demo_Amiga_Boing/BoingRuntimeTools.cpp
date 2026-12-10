// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Coordinate integrated tools with the playing world's settings and exact analytical state.
#include "BoingWorldSubsystem.h"
#include "BoingAudioPlayback.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"

bool UBoingWorldSubsystem::StartBenchmark(EBoingBenchmarkProfile Profile, double Seconds, bool bFixed,
    const FString& Name, FString& Error)
{
    const auto* GameViewport = GetWorld()->GetGameViewport();
    if (IsScreensaverActive() || !Ball.IsValid() || !GameViewport || !GameViewport->Viewport || Display.IsPending() || Screenshot.IsPending())
    {
        Error = TEXT("A valid viewport and a settled display are required to start a benchmark.");
        return false;
    }
    const int32 Trials = Profile == EBoingBenchmarkProfile::Graphics ? 4
        : Profile == EBoingBenchmarkProfile::MultiBall ? 3 : Profile == EBoingBenchmarkProfile::Audio ? 2 : 1;
    if (Profile == EBoingBenchmarkProfile::Audio && bFixed)
    {
        Error = TEXT("Audio comparison requires moving trials to generate impacts.");
        return false;
    }
    if (!Benchmark.Start(Profile, Seconds, 3, Trials, Error)) return false;
    BeforeBenchmark = MakeUnique<FBenchmarkCheckpoint>();
    auto& Checkpoint = *BeforeBenchmark;
    static_cast<FRuntimeCheckpoint&>(Checkpoint) = CaptureRuntime();
    Checkpoint.Profile = Profile;
    Checkpoint.Demonstration = Name;
    Checkpoint.bFixed = bFixed;
    return true;
}

void UBoingWorldSubsystem::PrepareBenchmarkTrial()
{
    auto& Checkpoint = *BeforeBenchmark;
    auto Candidate = Checkpoint.Working;
    const int32 TrialIndex = Benchmark.TrialIndex();
    FString Name = Checkpoint.Demonstration;
    FString Label = FBoingBenchmark::ProfileName(Checkpoint.Profile);
    if (Checkpoint.Profile == EBoingBenchmarkProfile::MultiBall)
    {
        // A fixed room, light arrangement and ball definition isolate the change in sphere count.
        static constexpr int32 Counts[]{1, 4, 8};
        Candidate = FBoingPresetValue{};
        Candidate.Display = Checkpoint.Working.Display;
        Candidate.BallSet.Placement = EBoingBallPlacement::Grid;
        for (int32 Index = 0; Index < Counts[TrialIndex]; ++Index)
        {
            FBoingBallInstance& BallInstance = Candidate.BallSet.Instances.AddDefaulted_GetRef();
            BallInstance.Id = Candidate.BallSet.NextId();
            BallInstance.Name = FString::Printf(TEXT("Benchmark ball %d"), Index + 1);
            BallInstance.Diameter = 100.0;
            BallInstance.Velocity = FVector(Index % 2 == 0 ? 400 : -400, 220, 700);
        }
        Name = TEXT("Benchmark grid");
        Label = FString::Printf(TEXT("%d spheres"), Counts[TrialIndex]);
    }
    else if (Checkpoint.Profile == EBoingBenchmarkProfile::Graphics)
    {
        Candidate.Settings.Quality = static_cast<EBoingQuality>(TrialIndex);
        Label = FBoingRenderProfile::Name(Candidate.Settings.Quality);
    }
    else if (Checkpoint.Profile == EBoingBenchmarkProfile::Audio)
    {
        Candidate.Settings.Audio.Enabled = TrialIndex == 0;
        Candidate.Settings.Audio.Muted = false;
        Label = TrialIndex == 0 ? TEXT("Audio enabled") : TEXT("Audio disabled");
    }

    // A current-demo trial starts from the selected configuration with reproducible initial motion.
    // The checkpoint restores the actual pre-benchmark pose and pending fixed-step time.
    if (!ApplyConfigurationInternal(Candidate, true, false, true, false))
    {
        Benchmark.Fail(Presets.Message);
        RestoreBenchmark();
        return;
    }
    if (Checkpoint.Profile != EBoingBenchmarkProfile::MultiBall)
    {
        LiveCamera = Checkpoint.Camera;
        FitCamera();
    }
    if (VisualizationProfile.IsEnabled() && !Visualization)
        SetVisualization(VisualizationProfile);
    Simulation.SetPaused(Checkpoint.bFixed);
    Multi.SetPaused(Checkpoint.bFixed);
    const auto* Viewport = GetWorld()->GetGameViewport()->Viewport;
    FBoingBenchmarkTrial Trial;
    Trial.Label = MoveTemp(Label);
    Trial.Demonstration = MoveTemp(Name);
    Trial.Quality = FBoingRenderProfile::Name(Preferences.Quality);
    Trial.SphereCount = GetActiveBallCount();
    Trial.Resolution = Viewport ? Viewport->GetSizeXY() : FIntPoint::ZeroValue;
    BenchmarkViewportSize = Trial.Resolution;
    const auto& CVars = IConsoleManager::Get();
    const auto* Screen = CVars.FindConsoleVariable(TEXT("r.ScreenPercentage"));
    const auto* VSync = CVars.FindConsoleVariable(TEXT("r.VSync"));
    const double ConfiguredScale = Screen ? Screen->GetFloat() : 0;
    // A nonpositive engine CVar selects automatic resolution policy rather than a zero-size render.
    Trial.ScreenPercentage = ConfiguredScale > 0 ? ConfiguredScale : -1;
    Trial.bVSync = VSync && VSync->GetInt() != 0;
    Trial.FrameRateLimit = GEngine ? GEngine->GetMaxFPS() : 0;
    Trial.bFixedPose = Checkpoint.bFixed;
    Trial.bAudioEnabled = Preferences.Audio.Enabled && !Preferences.Audio.Muted;
    if (!Benchmark.BeginTrial(MoveTemp(Trial), FPlatformTime::Seconds(), BenchmarkCounters()))
    {
        Benchmark.Fail(TEXT("The trial could not start. Verify the viewport and timing settings."));
        RestoreBenchmark();
    }
}

FBoingBenchmarkCounters UBoingWorldSubsystem::BenchmarkCounters() const
{
    FBoingBenchmarkCounters Counters;
    Counters.SimulationMilliseconds = LastPlaybackMicroseconds / 1000;
    Counters.AudioVoices = Audio ? Audio->CountPlayingVoices() : INDEX_NONE;
    if (MultiBalls.IsEmpty())
    {
        for (const auto Count : Simulation.GetState().Impacts) Counters.Collisions += Count;
        Counters.DroppedSeconds = Simulation.GetDroppedSeconds();
    }
    else
    {
        uint64 PairImpacts = 0;
        for (const auto& Sphere : Multi.GetState().Balls)
        {
            for (const auto Count : Sphere.BoundaryImpacts) Counters.Collisions += Count;
            PairImpacts += Sphere.PairImpacts;
        }
        Counters.Collisions += PairImpacts / 2;
    }
    return Counters;
}

void UBoingWorldSubsystem::UpdateBenchmark()
{
    const auto* GameViewport = GetWorld()->GetGameViewport();
    if (!GameViewport || !GameViewport->Viewport || GameViewport->Viewport->GetSizeXY() != BenchmarkViewportSize)
    {
        Benchmark.Fail(TEXT("The viewport changed during the trial. Restore the desired size before benchmarking."));
        RestoreBenchmark();
        return;
    }
    Benchmark.Tick(FPlatformTime::Seconds(), BenchmarkCounters());
    if (!Benchmark.IsActive()) RestoreBenchmark();
}

void UBoingWorldSubsystem::CancelBenchmark()
{
    if (!BeforeBenchmark) return;
    Benchmark.Cancel();
    RestoreBenchmark();
}

void UBoingWorldSubsystem::RestoreBenchmark()
{
    if (!BeforeBenchmark) return;
    auto Checkpoint = MoveTemp(BeforeBenchmark);
    if (!RestoreRuntime(*Checkpoint))
        Benchmark.Fail(TEXT("Could not restore the original scene. Reset or reload the original preset."));
}

UBoingWorldSubsystem::FRuntimeCheckpoint UBoingWorldSubsystem::CaptureRuntime()
{
    FRuntimeCheckpoint Checkpoint;
    Checkpoint.Working = Presets.Working;
    Checkpoint.Single = Simulation;
    Checkpoint.Multiple = Multi;
    Checkpoint.Camera = LiveCamera;
    Checkpoint.Diagnostics = DiagnosticText;
    Checkpoint.History = MoveTemp(Visualization);
    if (Checkpoint.History) Checkpoint.History->SetCaptureSuppressed(true);
    Checkpoint.SampleDeadline = NextSample;
    Checkpoint.PresentationError = MaxPresentationError;
    Checkpoint.Samples = PresentedSamples;
    Checkpoint.Outside = OutOfBoundsSamples;
    Checkpoint.Overlaps = OverlapSamples;
    return Checkpoint;
}

bool UBoingWorldSubsystem::RestoreRuntime(FRuntimeCheckpoint& Checkpoint)
{
    if (!ApplyConfigurationInternal(Checkpoint.Working, true, true, true, false)) return false;
    Simulation = MoveTemp(Checkpoint.Single);
    Multi = MoveTemp(Checkpoint.Multiple);
    Visualization = MoveTemp(Checkpoint.History);
    if (Visualization) Visualization->SetCaptureSuppressed(false);
    LiveCamera = Checkpoint.Camera;
    DiagnosticText = Checkpoint.Diagnostics;
    DiagnosticFrames = 0;
    DiagnosticsStart = 0;
    FitCamera();
    NextSample = Checkpoint.SampleDeadline;
    MaxPresentationError = Checkpoint.PresentationError;
    PresentedSamples = Checkpoint.Samples;
    OutOfBoundsSamples = Checkpoint.Outside;
    OverlapSamples = Checkpoint.Overlaps;
    if (MultiBalls.IsEmpty()) ApplyPose(*Ball.Get());
    else ApplyMultiPose();
    return true;
}

bool UBoingWorldSubsystem::CaptureScreenshot(const FBoingScreenshotOptions& Options, const FString& Name,
    FString& Error)
{
    auto* Viewport = GetWorld()->GetGameViewport();
    if (!Viewport || IsScreensaverActive() || Benchmark.IsActive() || Display.IsPending())
    {
        Error = TEXT("Wait for the display or benchmark operation to complete before capturing.");
        if (!Screenshot.IsPending()) Screenshot.SetExternalFailure(Error);
        return false;
    }
    return Screenshot.Request(*Viewport, Options, Name, GetSimulationSeconds(), Error,
        [WeakOwner = TWeakObjectPtr<UBoingWorldSubsystem>(this)](bool bSuppress) {
            if (auto* Owner = WeakOwner.Get(); Owner && Owner->Visualization)
                Owner->Visualization->SetCaptureSuppressed(bSuppress);
        });
}

bool UBoingWorldSubsystem::ApplyDisplay(const FBoingDisplayProfile& Profile)
{
    auto Candidate = Presets.Working;
    Candidate.Display = Profile;
    return ApplyConfiguration(Candidate, false);
}

bool UBoingWorldSubsystem::KeepDisplay()
{
    if (bScreensaverDisplayPreview) return KeepScreensaverDisplay();
    if (!PendingDisplay) return false;
    if (!Display.Keep(*GetWorld()))
    {
        if (!Display.IsPending())
        {
            PendingDisplay.Reset();
            FitCamera();
            Presets.Message = Display.Message;
        }
        return false;
    }
    auto Candidate = MoveTemp(PendingDisplay.GetValue());
    PendingDisplay.Reset();
    if (ApplyConfigurationInternal(Candidate, bPendingDisplayReset, bPendingDisplayCamera, false, true))
        return true;
    Display.Apply(*GetWorld(), Presets.Working.Display, false);
    FitCamera();
    return false;
}

void UBoingWorldSubsystem::RevertDisplay()
{
    if (Display.Revert(*GetWorld()))
    {
        PendingDisplay.Reset();
        PreviewPlaylist.Reset();
        bScreensaverDisplayPreview = false;
        FitCamera();
    }
}
