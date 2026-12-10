// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Implements wall-clock policy while leaving scene and display transactions to the caller.

#include "BoingScreensaverPolicy.h"

void FBoingScreensaverPolicy::ObserveActivity(double Now)
{
    if (FMath::IsFinite(Now) && (!LastActivity.IsSet() || Now >= LastActivity.GetValue()))
    {
        LastActivity = Now;
    }
}

bool FBoingScreensaverPolicy::CanActivate(const FBoingScreensaverPreferences& Preferences,
    double Now, bool bAutomatic, bool bBlocked) const
{
    if (bActive || bBlocked || !FMath::IsFinite(Now) || !Preferences.IsValid())
    {
        return false;
    }
    return !bAutomatic || (Preferences.bAutomatic && LastActivity.IsSet()
        && Now - LastActivity.GetValue() >= Preferences.IdleSeconds);
}

bool FBoingScreensaverPolicy::Start(const FBoingScreensaverPreferences& Preferences,
    const FBoingPlaylist* Playlist, double Now, int32 RandomSeed, TOptional<FVector2D> Pointer)
{
    if (!CanActivate(Preferences, Now, false, false)
        || (Playlist ? !Playlist->IsValid() : Preferences.DemonstrationId.IsEmpty()))
    {
        return false;
    }

    ActivePreferences = Preferences;
    ActivePlaylist.Reset();
    MouseAnchor = Pointer;
    EnteredAt = Now;
    DueAt = Now;
    Cursor = 0;
    FailedEntries.Reset();
    Succeeded = 0;
    Failed = 0;
    bScheduleFinished = false;
    bActive = true;
    if (Playlist)
    {
        ActivePlaylist = *Playlist;
        Random.Initialize(RandomSeed);
        BuildOrder();
    }
    return true;
}

void FBoingScreensaverPolicy::BuildOrder(int32 PreviousEntry)
{
    const FBoingPlaylist& Playlist = ActivePlaylist.GetValue();
    Order.SetNum(Playlist.Entries.Num());
    for (int32 Index = 0; Index < Order.Num(); ++Index)
    {
        Order[Index] = Index;
    }
    if (Playlist.bShuffle)
    {
        for (int32 Index = Order.Num() - 1; Index > 0; --Index)
        {
            Order.Swap(Index, Random.RandRange(0, Index));
        }
        // Avoid repeating the same slot across shuffled cycles. Distinct slots may
        // deliberately name the same demonstration and retain their own durations.
        if (Order.Num() > 1 && Order[0] == PreviousEntry)
        {
            Order.Swap(0, Random.RandRange(1, Order.Num() - 1));
        }
    }
    Cursor = 0;
}

const FString* FBoingScreensaverPolicy::GetPendingDemonstration(double Now) const
{
    if (!bActive || bScheduleFinished || !FMath::IsFinite(Now) || Now < DueAt)
    {
        return nullptr;
    }
    return ActivePlaylist.IsSet() ? &ActivePlaylist.GetValue().Entries[Order[Cursor]].DemonstrationId
        : &ActivePreferences.DemonstrationId;
}

void FBoingScreensaverPolicy::ReportTransition(double Now, bool bSucceeded)
{
    if (!GetPendingDemonstration(Now))
    {
        return;
    }
    if (bSucceeded)
    {
        ++Succeeded;
    }
    else
    {
        ++Failed;
    }
    if (!ActivePlaylist.IsSet())
    {
        bScheduleFinished = true;
        return;
    }

    const FBoingPlaylist& Playlist = ActivePlaylist.GetValue();
    const int32 Entry = Order[Cursor];
    if (!bSucceeded)
    {
        FailedEntries.Add(Entry);
    }
    if (FailedEntries.Num() == Order.Num())
    {
        bScheduleFinished = true;
        return;
    }
    do
    {
        const int32 Previous = Order[Cursor++];
        if (Cursor == Order.Num())
        {
            if (!Playlist.bRepeat)
            {
                bScheduleFinished = true;
                return;
            }
            BuildOrder(Previous);
        }
    } while (FailedEntries.Contains(Order[Cursor]));

    // A failed transaction leaves the last valid scene in place. The caller can
    // try one new entry on its next tick. Long frames never trigger catch-up loads.
    DueAt = Now + (bSucceeded ? Playlist.Entries[Entry].DurationSeconds.Get(Playlist.IntervalSeconds) : 0.0);
}

bool FBoingScreensaverPolicy::ShouldDismiss(double Now, EBoingScreensaverInput Input, FVector2D Pointer)
{
    if (!bActive || !FMath::IsFinite(Now))
    {
        return false;
    }
    if (Input == EBoingScreensaverInput::Explicit)
    {
        return true;
    }
    if (Now - EnteredAt < InputGuardSeconds)
    {
        if (Input == EBoingScreensaverInput::MouseMove)
        {
            MouseAnchor = Pointer;
        }
        return false;
    }

    switch (Input)
    {
    case EBoingScreensaverInput::Escape:
        return true;
    case EBoingScreensaverInput::Keyboard:
        return ActivePreferences.bDismissKeyboard;
    case EBoingScreensaverInput::MouseButton:
        return ActivePreferences.bDismissMouseButtons;
    case EBoingScreensaverInput::MouseMove:
        if (!MouseAnchor.IsSet())
        {
            MouseAnchor = Pointer;
            return false;
        }
        return ActivePreferences.bDismissMouseMovement
            && FVector2D::DistSquared(MouseAnchor.GetValue(), Pointer) >= FMath::Square(MouseDismissDistance);
    default:
        return false;
    }
}

void FBoingScreensaverPolicy::Stop(double Now)
{
    bActive = false;
    bScheduleFinished = true;
    ActivePlaylist.Reset();
    Order.Reset();
    FailedEntries.Reset();
    MouseAnchor.Reset();
    ObserveActivity(Now);
}

Boing::AudioOptions FBoingScreensaverPolicy::ApplyAudioPolicy(Boing::AudioOptions Options,
    const FBoingScreensaverPreferences& Preferences)
{
    switch (Preferences.Audio)
    {
    case EBoingScreensaverAudio::Muted:
        Options.Muted = true;
        break;
    case EBoingScreensaverAudio::Reduced:
        Options.Master *= Preferences.ReducedVolume;
        break;
    case EBoingScreensaverAudio::Original:
        break;
    }
    return Options;
}
