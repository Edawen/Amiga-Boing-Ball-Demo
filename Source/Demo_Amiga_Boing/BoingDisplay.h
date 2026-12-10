// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Portable display values, machine-specific mode planning, and confirmation lifecycle.
#pragma once

#include "CoreMinimal.h"

class FJsonObject;
class UWorld;

/** Inherit leaves the current engine window configuration under its existing owner. */
enum class EBoingDisplayMode : uint8 { Inherit, Windowed, Borderless, Fullscreen };

/** Preserve the camera profile's framing or explicitly select a presentation aspect. */
enum class EBoingDisplayAspect : uint8 { Inherit, Native, ClassicFourThree };

/** Portable requested values. Mode availability is resolved separately on each machine. */
struct FBoingDisplayProfile
{
    FIntPoint Resolution = FIntPoint::ZeroValue;
    EBoingDisplayMode Mode = EBoingDisplayMode::Inherit;
    FString MonitorId;
    int32 VSync = -1;
    double FrameLimit = -1;
    double RenderScale = 0;
    EBoingDisplayAspect Aspect = EBoingDisplayAspect::Inherit;

    /** Reject unsupported enum values, incomplete resolution pairs, and invalid numeric values. */
    bool IsValid() const;
    bool operator==(const FBoingDisplayProfile&) const = default;
};

/** One connected display and its current desktop, windowed bounds and fullscreen modes. */
struct FBoingMonitorModes
{
    FString Id, Name;
    FIntPoint Desktop = FIntPoint::ZeroValue;
    FIntPoint WorkArea = FIntPoint::ZeroValue;
    TArray<FIntPoint> Fullscreen;
    int32 Index = INDEX_NONE;
    bool bPrimary = false;
};

/** The target selected by the planner and an explanation for any local substitution. */
struct FBoingDisplayPlan
{
    FBoingDisplayProfile Effective;
    int32 MonitorIndex = INDEX_NONE;
    FString Notice;
};

namespace Boing::Display
{
/** Read the current desktop topology and actual output modes. */
TArray<FBoingMonitorModes> Discover();

/** Plan a host-safe mode without mutating a window or the requested profile. */
FBoingDisplayPlan Plan(const FBoingDisplayProfile& Requested, const TArray<FBoingMonitorModes>& Monitors,
    const FBoingDisplayProfile& Baseline, bool bAllowWindowChanges);

/** Report whether a tested viewport can change physical resolution and window mode. */
bool CanChangeWindow(const UWorld& World);

/** Serialize a validated portable Display profile, without host fallback data. */
TSharedRef<FJsonObject> Encode(const FBoingDisplayProfile& Profile);
/** Decode a complete Display profile, leaving the output unchanged on failure. */
bool Decode(const FJsonObject& Object, FBoingDisplayProfile& Out);
}

/** Monotonic rollback transaction. No OS or engine calls are needed to test the deadline. */
struct FBoingDisplayConfirmation
{
    static constexpr double Duration = 15.0;

    /** Capture the previous request once. A second preview must be reverted or kept first. */
    bool Begin(const FBoingDisplayProfile& Previous, double Now);
    /** Accept the preview and drop its checkpoint. */
    bool Keep();
    /** Cancel the preview and return the exact previous request. */
    TOptional<FBoingDisplayProfile> Revert();
    /** Cancel an expired preview and return the exact previous request. */
    TOptional<FBoingDisplayProfile> Expire(double Now);
    /** Return the nonnegative remaining interval in wall-clock seconds. */
    double Remaining(double Now) const;
    /** Whether there is an outstanding checkpoint. */
    bool IsPending() const { return Previous.IsSet(); }

private:
    TOptional<FBoingDisplayProfile> Previous;
    double Deadline = 0;
};

/** One world's display owner. Changes are kept in the preset library only by the caller. */
class FBoingDisplaySession
{
public:
    /** Read the engine startup defaults without changing any values. */
    void Initialize(UWorld& World);
    /** Apply supported preview values and optionally arm a physical-mode checkpoint. */
    bool Apply(UWorld& World, const FBoingDisplayProfile& Profile, bool bConfirm);
    /** Check whether this request should be previewed before saving a complete configuration. */
    bool RequiresConfirmation(UWorld& World, const FBoingDisplayProfile& Profile);
    /** Confirm promptly. The owner persists this request through the preset transaction. */
    bool Keep(UWorld& World);
    /** Reinstate the previous request, including restored engine values. */
    bool Revert(UWorld& World);
    /** Check the deadline only while a preview is pending. True means rollback occurred. */
    bool Tick(UWorld& World);
    /** Release application-owned changes on exit or PIE termination. */
    void Restore(UWorld& World);
    /** Whether a physical-mode change needs a confirmation decision. */
    bool IsPending() const { return Confirmation.IsPending(); }
    /** Wall-clock time before an unconfirmed edit reverts. */
    double SecondsRemaining() const;

    FBoingDisplayProfile Requested; // Persist this request through the ordinary preset transaction.
    FBoingDisplayProfile Effective; // Resolved before a native driver receives the window change.
    FString Message;                // Local substitution or confirmation feedback.

private:
    friend class FBoingDisplayEngineOverrideTest;
    /** Track whether a live console setting had a pre-existing game-override value. */
    struct FGameOverride
    {
        bool bOwned = false;
        bool bAdded = false;
        float Previous = 0;
    };
    /** Use the engine's game override priority and release only values this session owns. */
    static bool ApplyCVar(const TCHAR* Name, bool bOverride, FGameOverride& Owner, double Effective);
    /** Refresh the inherited physical baseline after the native viewport has finished starting or resizing. */
    void RefreshInheritedWindow(UWorld& World);
    /** Apply the planned values through Unreal without writing engine preferences. */
    void ApplyPlan(UWorld& World, const FBoingDisplayPlan& Plan);
    /** Apply a prior profile after revalidating it against the current display topology. */
    void Rollback(UWorld& World, const FBoingDisplayProfile& Profile, const TCHAR* Feedback);

    FBoingDisplayConfirmation Confirmation;
    FBoingDisplayProfile Baseline;
    bool bInitialized = false;
    bool bOwnWindow = false;
    FGameOverride VSyncOverride, FrameLimitOverride, RenderScaleOverride;
};
