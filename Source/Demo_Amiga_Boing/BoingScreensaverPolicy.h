// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Wall-clock activation, playlist scheduling and dismissal independent of scene ownership.
#pragma once

#include "BoingAudioPolicy.h"
#include "BoingScreensaverTypes.h"
#include "Math/RandomStream.h"

/** Input classes recognised while the ordinary gameplay shortcuts are suspended. */
enum class EBoingScreensaverInput : uint8
{
    Escape,
    Keyboard,
    MouseButton,
    MouseMove,
    Explicit
};

/**
 * Runtime policy for one application window. The caller supplies a monotonic clock,
 * decides whether scene transactions are safe, and reports whether scene changes commit.
 */
class FBoingScreensaverPolicy
{
public:
    static constexpr double InputGuardSeconds = 0.35;
    static constexpr double MouseDismissDistance = 16;

    /** Restart the local idle timer after application input or window activation. */
    void ObserveActivity(double Now);

    /** Check shared transaction guards and the idle threshold when activation is automatic. */
    bool CanActivate(const FBoingScreensaverPreferences& Preferences, double Now,
        bool bAutomatic, bool bBlocked) const;

    /** Copy validated scheduling and input preferences before requesting the first scene. */
    bool Start(const FBoingScreensaverPreferences& Preferences, const FBoingPlaylist* Playlist,
        double Now, int32 RandomSeed, TOptional<FVector2D> Pointer = {});

    /** Return a due demonstration ID until the caller reports its transaction outcome. */
    const FString* GetPendingDemonstration(double Now) const;

    /** Record one actual scene-load result and update the next scheduled transition. */
    void ReportTransition(double Now, bool bSucceeded);

    /** Detect eligible dismissal, tracking absolute pointer displacement from an anchor. */
    bool ShouldDismiss(double Now, EBoingScreensaverInput Input, FVector2D Pointer = {});

    /** Release playlist data and restart the idle timer without changing ordinary preferences. */
    void Stop(double Now);

    /** Determine whether ordinary runtime input should still be intercepted. */
    bool IsActive() const { return bActive; }

    /** Distinguish a completed schedule from an active interval awaiting another scene. */
    bool IsScheduleFinished() const { return bScheduleFinished; }

    /** Return successfully committed scenes, including the initial one. */
    int32 SuccessfulTransitions() const { return Succeeded; }

    /** Return failed scene-load transactions for diagnostic reporting. */
    int32 FailedTransitions() const { return Failed; }

    /** Apply mute or attenuation to a copy of demonstration or per-ball audio options. */
    static Boing::AudioOptions ApplyAudioPolicy(Boing::AudioOptions Options,
        const FBoingScreensaverPreferences& Preferences);

private:
    /** Create the next cycle using entry indices, preserving intentionally duplicated scenes. */
    void BuildOrder(int32 PreviousEntry = INDEX_NONE);

    FBoingScreensaverPreferences ActivePreferences;
    TOptional<FBoingPlaylist> ActivePlaylist;
    TOptional<double> LastActivity;
    TOptional<FVector2D> MouseAnchor;
    TArray<int32> Order;
    TSet<int32> FailedEntries;
    FRandomStream Random;
    double EnteredAt = 0;
    double DueAt = 0;
    int32 Cursor = 0;
    int32 Succeeded = 0;
    int32 Failed = 0;
    bool bActive = false;
    bool bScheduleFinished = false;
};
