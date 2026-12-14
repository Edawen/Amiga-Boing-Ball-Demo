// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Own screensaver scene transactions, temporary configuration and exact ordinary-game recovery.
#include "BoingWorldSubsystem.h"
#include "BoingAudioPlayback.h"
#include "BoingControls.h"

#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

DEFINE_LOG_CATEGORY_STATIC(LogBoingScreensaver, Log, All);

bool UBoingWorldSubsystem::StartScreensaver(bool bAutomatic)
{
    auto Options = Presets.GetScreensaver();
    TOptional<FBoingPlaylist> Playlist;
    if (!Options.PlaylistId.IsEmpty())
    {
        FBoingPresetRecord Record;
        if (!Presets.Find(Options.PlaylistId, Record) || Record.Category != TEXT("playlist"))
        {
            Presets.Message = TEXT("The selected playlist is unavailable.");
            return false;
        }
        Playlist = Record.Playlist;
    }
    return PrepareScreensaver(MoveTemp(Options), MoveTemp(Playlist), bAutomatic);
}

bool UBoingWorldSubsystem::PrepareScreensaver(FBoingScreensaverPreferences Options,
    TOptional<FBoingPlaylist> Playlist, bool bAutomatic)
{
    const bool bBlocked = !Ball.IsValid() || !Controls || Display.IsPending()
        || Benchmark.IsActive() || Screenshot.IsPending() || !Controls->CanStartScreensaver();
    if (!Screensaver.CanActivate(Options, FPlatformTime::Seconds(), bAutomatic, bBlocked))
    {
        Presets.Message = TEXT("Apply or discard editing drafts and finish active operations before starting the screensaver.");
        return false;
    }
    if (!Playlist && Options.DemonstrationId.IsEmpty()) Options.DemonstrationId = FBoingPresetLibrary::FactoryId(TEXT("demonstration"));
    auto ValidScene = [this](const FString& Id)
    {
        FBoingPresetValue Scene;
        FBoingPresetRecord Record;
        return Presets.Find(Id, Record) && Record.Category == TEXT("demonstration")
            && Presets.Resolve(Id, Scene) && Presets.PrepareWorking(Scene) && CanFrame(Scene);
    };
    if (Playlist ? !Playlist->IsValid() || Playlist->Entries.ContainsByPredicate(
            [&ValidScene](const FBoingPlaylistEntry& Entry) { return !ValidScene(Entry.DemonstrationId); })
        : !ValidScene(Options.DemonstrationId))
    {
        Presets.Message = TEXT("The screensaver selection contains an invalid demonstration or unresolved dependency.");
        return false;
    }

    OrdinaryDisplayBeforePreview = Display.Requested;
    auto Temporary = OrdinaryDisplayBeforePreview;
    if (!bAutomatic)
    {
        if (Options.Display.Mode != EBoingDisplayMode::Inherit) Temporary.Mode = Options.Display.Mode;
        if (Options.Display.Resolution != FIntPoint::ZeroValue) Temporary.Resolution = Options.Display.Resolution;
        if (!Options.Display.MonitorId.IsEmpty()) Temporary.MonitorId = Options.Display.MonitorId;
    }
    if (Options.Display.FrameLimit >= 0) Temporary.FrameLimit = Options.Display.FrameLimit;
    if (Options.Display.VSync >= 0) Temporary.VSync = Options.Display.VSync;
    if (Options.Display.RenderScale > 0) Temporary.RenderScale = Options.Display.RenderScale;
    if (Options.Display.Aspect != EBoingDisplayAspect::Inherit) Temporary.Aspect = Options.Display.Aspect;
    ScreensaverPresentation = MoveTemp(Options);
    PreviewPlaylist = MoveTemp(Playlist);
    if (!Display.Apply(*GetWorld(), Temporary, !bAutomatic))
    {
        PreviewPlaylist.Reset();
        Presets.Message = Display.Message;
        return false;
    }
    if (Display.IsPending())
    {
        // Disruptive changes use the ordinary timeout and visible confirmation controls.
        bScreensaverDisplayPreview = true;
        FitCamera();
        Presets.Message = TEXT("Keep the temporary screensaver display or revert to cancel activation.");
        return true;
    }
    return KeepScreensaverDisplay();
}

bool UBoingWorldSubsystem::KeepScreensaverDisplay()
{
    if (bScreensaverDisplayPreview)
    {
        bScreensaverDisplayPreview = false;
        if (!Display.Keep(*GetWorld()))
        {
            PreviewPlaylist.Reset();
            FitCamera();
            Presets.Message = Display.Message;
            return false;
        }
    }
    const double Now = FPlatformTime::Seconds();
    const auto Pointer = FSlateApplication::IsInitialized()
        ? TOptional<FVector2D>(FSlateApplication::Get().GetCursorPos()) : TOptional<FVector2D>();
    if (!Screensaver.Start(ScreensaverPresentation, PreviewPlaylist.GetPtrOrNull(), Now,
        static_cast<int32>(FPlatformTime::Cycles()), Pointer))
    {
        PreviewPlaylist.Reset();
        Display.Apply(*GetWorld(), OrdinaryDisplayBeforePreview, false);
        FitCamera();
        return false;
    }
    PreviewPlaylist.Reset();
    BeforeScreensaver.Emplace();
    BeforeScreensaver->Runtime = CaptureRuntime();
    BeforeScreensaver->Display = OrdinaryDisplayBeforePreview;
    Controls->CaptureScreensaverPresentation(BeforeScreensaver->bPanel, BeforeScreensaver->bCursor);
    Controls->SetScreensaverPresentation(false, false);
    Audio->Stop();
    ScreenEvidence = {};
    ScreenEvidence.Started = Now;
    ScreenEvidence.Next = Now + 30;
    ReportScreensaverEvidence(TEXT("begin"));
    Presets.Message = TEXT("Screensaver running. Escape restores the ordinary demonstration.");
    return true;
}

bool UBoingWorldSubsystem::LoadScreensaverDemonstration(const FString& Id)
{
    FBoingPresetValue Candidate;
    if (!Presets.Resolve(Id, Candidate)) return false;
    Candidate.Display = Display.Requested;
    Candidate.Settings.Audio = FBoingScreensaverPolicy::ApplyAudioPolicy(Candidate.Settings.Audio, ScreensaverPresentation);
    if (ScreensaverPresentation.bHideDiagnostics) Candidate.Settings.bDiagnostics = false;
    if (!ApplyConfigurationInternal(Candidate, true, true, true, false)) return false;

    // Temporary trials may enter from a paused ordinary scene. Only their copies resume.
    if (MultiBalls.IsEmpty()) OverlapSamples = 0;
    Simulation.SetPaused(false);
    Multi.SetPaused(false);
    // The initial scene may use the same visualization profile as the saved game.
    // CaptureRuntime moved that presentation to the checkpoint, so rebuild if necessary.
    if (!Visualization && Candidate.Visualization.IsEnabled()) SetVisualization(Candidate.Visualization);
    return true;
}

bool UBoingWorldSubsystem::StopScreensaver()
{
    if (!BeforeScreensaver || !IsScreensaverActive()) return false;
    ReportScreensaverEvidence(TEXT("end"));
    Audio->Stop();
    const auto TemporaryDisplay = Display.Requested;
    Display.Apply(*GetWorld(), BeforeScreensaver->Display, false);
    if (!RestoreRuntime(BeforeScreensaver->Runtime))
    {
        Display.Apply(*GetWorld(), TemporaryDisplay, false);
        FitCamera();
        bScreensaverRecovery = true;
        UE_LOG(LogBoingScreensaver, Error, TEXT("Ordinary scene restore failed. The checkpoint is retained; Escape retries."));
        return false;
    }
    Controls->SetScreensaverPresentation(BeforeScreensaver->bPanel, BeforeScreensaver->bCursor);
    BeforeScreensaver.Reset();
    Screensaver.Stop(FPlatformTime::Seconds());
    bScreensaverRecovery = false;
    Presets.Message = TEXT("Ordinary demonstration restored.");
    return true;
}

bool UBoingWorldSubsystem::HandleScreensaverInput(EBoingScreensaverInput Input, FVector2D Pointer)
{
    if (!IsScreensaverActive())
    {
        if (Presets.GetScreensaver().bAutomatic) Screensaver.ObserveActivity(FPlatformTime::Seconds());
        return false;
    }
    if (Screensaver.ShouldDismiss(FPlatformTime::Seconds(), Input, Pointer)) StopScreensaver();
    return true;
}

bool UBoingWorldSubsystem::StartScreensaverForVerification(const FString& PlaylistId, double IntervalSeconds)
{
#if UE_BUILD_SHIPPING
    return false;
#else
    if (!FParse::Param(FCommandLine::Get(), TEXT("BoingScreensaverQualification"))) return false;
    FBoingPresetRecord Record;
    if (!Presets.Find(PlaylistId, Record) || Record.Category != TEXT("playlist")) return false;
    auto Playlist = Record.Playlist;
    Playlist.IntervalSeconds = IntervalSeconds;
    for (auto& Entry : Playlist.Entries) Entry.DurationSeconds.Reset();
    FBoingScreensaverPreferences Options;
    Options.DemonstrationId.Reset();
    Options.PlaylistId = PlaylistId;
    Options.Audio = EBoingScreensaverAudio::Reduced;
    bScreenQualification = true;
    return PrepareScreensaver(MoveTemp(Options), MoveTemp(Playlist), false);
#endif
}

void UBoingWorldSubsystem::UpdateScreensaver()
{
    if (!IsScreensaverActive())
    {
        if (!Controls) return;
#if !UE_BUILD_SHIPPING
        if (!bBootScreensaverQualification)
        {
            // The owning development game can begin ticking before its window
            // takes focus. Check availability again without starting a second session.
            const double Now = FPlatformTime::Seconds();
            if (Now >= NextQualificationActivation)
            {
                NextQualificationActivation = Now + 1;
                bBootScreensaverQualification = !FParse::Param(FCommandLine::Get(), TEXT("BoingScreensaverQualification"))
                    || StartScreensaverForVerification(FBoingPresetLibrary::FactoryId(TEXT("playlist")), 20);
            }
        }
#endif
        if (!IsScreensaverActive())
        {
            const auto& Options = Presets.GetScreensaver();
            if (Options.bAutomatic)
            {
                const double Now = FPlatformTime::Seconds();
                if (Now >= NextIdleCheck)
                {
                    if (NextIdleCheck == 0) Screensaver.ObserveActivity(Now);
                    NextIdleCheck = Now + 1;
                    if (Screensaver.CanActivate(Options, Now, true, false)) StartScreensaver(true);
                }
            }
            else if (NextIdleCheck != 0) NextIdleCheck = 0;
            return;
        }
    }
    if (bScreensaverRecovery) return;
    const double Now = FPlatformTime::Seconds();
    if (const FString* Due = Screensaver.GetPendingDemonstration(Now))
    {
        const FString Id = *Due;
        const auto PreviousEvidence = ScreenEvidence;
        if (bScreenQualification && ScreenEvidence.Completed > 0) AccumulateScreensaverEvidence();
        const bool bCommitted = LoadScreensaverDemonstration(Id);
        if (!bCommitted)
        {
            ScreenEvidence = PreviousEvidence;
            ++ScreenEvidence.Failed;
            UE_LOG(LogBoingScreensaver, Warning, TEXT("Skipped a screensaver transition that could not be applied"));
        }
        else
        {
            ++ScreenEvidence.Completed;
            ScreenEvidence.Demo = Id;
        }
        Screensaver.ReportTransition(FPlatformTime::Seconds(), bCommitted);
        ReportScreensaverEvidence(bCommitted ? TEXT("transition") : TEXT("transition_failed"));
    }
    if (Screensaver.IsScheduleFinished() && Screensaver.SuccessfulTransitions() == 0)
    {
        StopScreensaver();
        Presets.Message = TEXT("No screensaver demonstration could be loaded. Ordinary gameplay was restored.");
    }
    else if (bScreenQualification && Now >= ScreenEvidence.Next)
    {
        ScreenEvidence.Next = Now + 30;
        ReportScreensaverEvidence(TEXT("interval"));
    }
}

void UBoingWorldSubsystem::AccumulateScreensaverEvidence()
{
    ScreenEvidence.Seconds += GetSimulationSeconds();
    ScreenEvidence.Outside += OutOfBoundsSamples;
    ScreenEvidence.Overlap += OverlapSamples;
    if (MultiBalls.IsEmpty())
    {
        ScreenEvidence.Dropped += Simulation.GetDroppedSeconds();
        for (size_t Index = 0; Index < ScreenEvidence.Impacts.size(); ++Index)
            ScreenEvidence.Impacts[Index] += Simulation.GetState().Impacts[Index];
    }
    else
    {
        ScreenEvidence.Limits += Multi.GetRejectedSteps() + Multi.GetRejectedFrames();
#if !UE_BUILD_SHIPPING
        ScreenEvidence.RejectedSteps += Multi.GetRejectedSteps();
        ScreenEvidence.RejectedFrames += Multi.GetRejectedFrames();
        for (const auto& State : Multi.GetState().Balls) ScreenEvidence.PairParticipants += State.PairImpacts;
#endif
        for (const auto& State : Multi.GetState().Balls)
            for (size_t Index = 0; Index < ScreenEvidence.Impacts.size(); ++Index)
                ScreenEvidence.Impacts[Index] += State.BoundaryImpacts[Index];
    }
}

void UBoingWorldSubsystem::ReportScreensaverEvidence(const TCHAR* Phase) const
{
#if !UE_BUILD_SHIPPING
    if (!bScreenQualification) return;
    auto Current = ScreenEvidence;
    if (Current.Completed > 0)
    {
        Current.Seconds += GetSimulationSeconds();
        Current.Outside += OutOfBoundsSamples;
        Current.Overlap += OverlapSamples;
        if (MultiBalls.IsEmpty())
        {
            Current.Dropped += Simulation.GetDroppedSeconds();
            for (size_t Index = 0; Index < Current.Impacts.size(); ++Index)
                Current.Impacts[Index] += Simulation.GetState().Impacts[Index];
        }
        else
        {
            Current.Limits += Multi.GetRejectedSteps() + Multi.GetRejectedFrames();
            Current.RejectedSteps += Multi.GetRejectedSteps();
            Current.RejectedFrames += Multi.GetRejectedFrames();
            for (const auto& State : Multi.GetState().Balls)
            {
                Current.PairParticipants += State.PairImpacts;
                for (size_t Index = 0; Index < Current.Impacts.size(); ++Index)
                    Current.Impacts[Index] += State.BoundaryImpacts[Index];
            }
        }
    }
    const auto Memory = FPlatformMemory::GetStats();
    const auto Resources = CustomScene.VisibleResourceCounts();
    UE_LOG(LogBoingScreensaver, Display, TEXT("BoingScreensaverQualification {\"phase\":\"%s\",\"demo_id\":\"%s\","
        "\"completed_transitions\":%llu,\"failed_transitions\":%llu,\"wall_seconds\":%.6f,\"simulated_seconds\":%.6f,"
        "\"bounds_violations\":%llu,\"unresolved_overlaps\":%llu,\"dropped_seconds\":%.6f,\"collision_limits\":%llu,"
        "\"balls\":%d,\"surfaces\":%d,\"lights\":%d,\"voices\":%d,\"working_set_bytes\":%llu,\"private_bytes\":%llu,"
        "\"pair_impacts\":%llu,\"rejected_steps\":%llu,\"rejected_frames\":%llu,"
        "\"trajectory_points\":%d,\"history_bytes\":%lld,\"contact_markers\":%d,"
        "\"impacts\":{\"-X\":%llu,\"+X\":%llu,\"-Y\":%llu,\"+Y\":%llu,\"floor\":%llu,\"ceiling\":%llu}}"),
        Phase, *Current.Demo, Current.Completed, Current.Failed, FPlatformTime::Seconds() - Current.Started,
        Current.Seconds, Current.Outside, Current.Overlap, Current.Dropped, Current.Limits,
        GetActiveBallCount(), Resources.X, Resources.Y, Audio ? Audio->CountPlayingVoices() : 0,
        Memory.UsedPhysical, Memory.UsedVirtual, Current.PairParticipants / 2, Current.RejectedSteps, Current.RejectedFrames,
        GetVisualizationHistorySamples(), GetVisualizationHistoryBytes(), GetVisualizationContactCount(),
        Current.Impacts[0], Current.Impacts[1], Current.Impacts[2],
        Current.Impacts[3], Current.Impacts[4], Current.Impacts[5]);
#endif
}
