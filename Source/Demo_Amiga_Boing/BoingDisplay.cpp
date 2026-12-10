// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Read native display capabilities, safely preview settings, and persist portable values.
#include "BoingDisplay.h"

#include "Dom/JsonObject.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "GenericPlatform/GenericApplication.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "Slate/SceneViewport.h"

#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

namespace
{
/** Persistent numeric bounds are independent of the current monitor topology. */
constexpr int32 MinimumWidth = 320;
constexpr int32 MinimumHeight = 240;
constexpr int32 MaximumSide = 16384;

/** Examining an explicit size never assumes that its platform mode is supported. */
bool ValidSize(FIntPoint Size)
{
    return Size.X >= MinimumWidth && Size.Y >= MinimumHeight && Size.X <= MaximumSide && Size.Y <= MaximumSide;
}

/** Windowed sizes must fit the usable work area, with space for nonclient chrome. */
FIntPoint WindowLimit(const FBoingMonitorModes& Monitor)
{
    const FIntPoint Area = ValidSize(Monitor.WorkArea) ? Monitor.WorkArea : Monitor.Desktop;
    return {FMath::Max(MinimumWidth, Area.X - 32), FMath::Max(MinimumHeight, Area.Y - 64)};
}

/** Compare sizes componentwise so very wide/short modes do not pass an area-only fit test. */
bool Within(FIntPoint Size, FIntPoint Limit)
{
    return Size.X <= Limit.X && Size.Y <= Limit.Y;
}

/** Screen configuration is capable of changing even when its final resolution stays the same. */
bool WindowChanged(const FBoingDisplayProfile& A, const FBoingDisplayProfile& B)
{
    return A.Mode != B.Mode || A.Resolution != B.Resolution || A.MonitorId != B.MonitorId;
}

/** Compose independent recovery notices for hardware and requested mode substitutions. */
void AppendNotice(FString& Message, const TCHAR* Detail)
{
    if (!Message.IsEmpty()) Message.AppendChar(TCHAR(' '));
    Message += Detail;
}

/** Map only the three native Unreal window states into portable Boing values. */
EBoingDisplayMode ModeFromEngine(EWindowMode::Type Mode)
{
    switch (Mode)
    {
    case EWindowMode::Fullscreen: return EBoingDisplayMode::Fullscreen;
    case EWindowMode::WindowedFullscreen: return EBoingDisplayMode::Borderless;
    default: return EBoingDisplayMode::Windowed;
    }
}

/** Convert a planned, concrete mode back to the Unreal windowing interface. */
EWindowMode::Type ModeToEngine(EBoingDisplayMode Mode)
{
    switch (Mode)
    {
    case EBoingDisplayMode::Fullscreen: return EWindowMode::Fullscreen;
    case EBoingDisplayMode::Borderless: return EWindowMode::WindowedFullscreen;
    default: return EWindowMode::Windowed;
    }
}

/** Capture launcher/engine defaults without assigning a new CVar priority. */
double ReadCVar(const TCHAR* Name, double Fallback)
{
    const auto* CVar = IConsoleManager::Get().FindConsoleVariable(Name);
    return CVar ? CVar->GetFloat() : Fallback;
}

/** Return only a real viewport belonging to this specific world. */
FViewport* Viewport(const UWorld& World)
{
    const auto* GameViewport = World.GetGameViewport();
    return GameViewport ? GameViewport->Viewport : nullptr;
}

/** Reject JsonValue coercion and non-integral enum or pixel fields. */
bool ReadNumber(const FJsonObject& Object, const TCHAR* Key, double& Out)
{
    const auto Field = Object.TryGetField(Key);
    return Field && Field->Type == EJson::Number && Field->TryGetNumber(Out) && FMath::IsFinite(Out);
}

/** A bounded token cannot contain controls or grow a portable JSON record without limit. */
bool ValidMonitorId(const FString& Id)
{
    if (Id.Len() > 256) return false;
    for (TCHAR Character : Id)
        if (Character < 32 || Character == 127) return false;
    return true;
}
}

bool FBoingDisplayProfile::IsValid() const
{
    return (Resolution == FIntPoint::ZeroValue || ValidSize(Resolution))
        && Mode <= EBoingDisplayMode::Fullscreen && Aspect <= EBoingDisplayAspect::ClassicFourThree
        && ValidMonitorId(MonitorId) && VSync >= -1 && VSync <= 1
        && FMath::IsFinite(FrameLimit) && (FrameLimit == -1 || FrameLimit == 0 || (FrameLimit >= 15 && FrameLimit <= 1000))
        && FMath::IsFinite(RenderScale) && (RenderScale == 0 || (RenderScale >= 50 && RenderScale <= 100));
}

TArray<FBoingMonitorModes> Boing::Display::Discover()
{
    TArray<FBoingMonitorModes> Modes;
    FDisplayMetrics Metrics;
    FDisplayMetrics::RebuildDisplayMetrics(Metrics);
    for (int32 Index = 0; Index < Metrics.MonitorInfo.Num(); ++Index)
    {
        const auto& Display = Metrics.MonitorInfo[Index];
        FBoingMonitorModes Monitor;
        Monitor.Id = Display.ID;
        Monitor.Name = Display.FriendlyName.IsEmpty() ? Display.Name : Display.FriendlyName;
        Monitor.Index = Index;
        Monitor.bPrimary = Display.bIsPrimary;
        Monitor.Desktop = {Display.DisplayRect.Right - Display.DisplayRect.Left, Display.DisplayRect.Bottom - Display.DisplayRect.Top};
        Monitor.WorkArea = {Display.WorkArea.Right - Display.WorkArea.Left, Display.WorkArea.Bottom - Display.WorkArea.Top};
        if (!ValidSize(Monitor.Desktop)) continue;
#if PLATFORM_WINDOWS
        MONITORINFOEXW Info = {};
        Info.cbSize = sizeof(Info);
        if (Display.NativeHandle
            && GetMonitorInfoW(static_cast<HMONITOR>(Display.NativeHandle), reinterpret_cast<LPMONITORINFO>(&Info)))
        {
            // The Windows device token identifies this monitor's settings list.
            // Display metrics alone contain its current desktop dimensions only.
            for (DWORD ModeIndex = 0; ModeIndex < 4096; ++ModeIndex)
            {
                DEVMODEW Mode = {};
                Mode.dmSize = sizeof(Mode);
                if (!EnumDisplaySettingsW(Info.szDevice, ModeIndex, &Mode)) break;
                const FIntPoint Size(static_cast<int32>(Mode.dmPelsWidth), static_cast<int32>(Mode.dmPelsHeight));
                if (Mode.dmBitsPerPel >= 24 && ValidSize(Size)) Monitor.Fullscreen.AddUnique(Size);
            }
        }
#endif
        Monitor.Fullscreen.Sort([](FIntPoint A, FIntPoint B) { return A.X != B.X ? A.X < B.X : A.Y < B.Y; });
        Modes.Add(MoveTemp(Monitor));
    }
    return Modes;
}

FBoingDisplayPlan Boing::Display::Plan(const FBoingDisplayProfile& Requested,
    const TArray<FBoingMonitorModes>& Monitors, const FBoingDisplayProfile& Baseline, bool bAllowWindowChanges)
{
    FBoingDisplayPlan Result;
    Result.Effective = Requested;
    auto& Effective = Result.Effective;
    if (Requested.VSync == -1) Effective.VSync = Baseline.VSync;
    if (Requested.FrameLimit == -1) Effective.FrameLimit = Baseline.FrameLimit;
    if (Requested.RenderScale == 0) Effective.RenderScale = Baseline.RenderScale;
    const auto* BaselineMonitor = Monitors.FindByPredicate([&](const auto& M) { return M.Id == Baseline.MonitorId; });
    const bool bLostBaseline = !Baseline.MonitorId.IsEmpty() && !BaselineMonitor;
    const bool bRequestWindow = Requested.Mode != EBoingDisplayMode::Inherit
        || !Requested.MonitorId.IsEmpty() || Requested.Resolution != FIntPoint::ZeroValue;
    if (!bAllowWindowChanges || (!bRequestWindow && !bLostBaseline) || Monitors.IsEmpty())
    {
        Effective.Mode = Baseline.Mode;
        Effective.Resolution = Baseline.Resolution;
        Effective.MonitorId = Baseline.MonitorId;
        if (bRequestWindow)
            Result.Notice = !bAllowWindowChanges
                ? TEXT("The editor or host owns the physical game window. Aspect and live tuning are still available.")
                : TEXT("No display modes were discovered. Keeping the current game window.");
        if (BaselineMonitor) Result.MonitorIndex = BaselineMonitor->Index;
        return Result;
    }
    const auto* Monitor = Monitors.FindByPredicate([&](const auto& M) { return M.Id == Requested.MonitorId; });
    const bool bMissing = (!Requested.MonitorId.IsEmpty() && !Monitor)
        || (Requested.MonitorId.IsEmpty() && bLostBaseline);
    if (bMissing) Result.Notice = TEXT("Requested monitor is unavailable. Using a safe window on the primary display.");
    if (!Monitor && !bMissing)
        Monitor = BaselineMonitor;
    if (!Monitor) Monitor = Monitors.FindByPredicate([](const auto& M) { return M.bPrimary; });
    if (!Monitor) Monitor = &Monitors[0];
    Effective.MonitorId = Monitor->Id;
    Result.MonitorIndex = Monitor->Index;
    if (Effective.Mode == EBoingDisplayMode::Inherit) Effective.Mode = Baseline.Mode;

    const FIntPoint Limit = WindowLimit(*Monitor);
    const FIntPoint CourtesySize = ValidSize(Baseline.Resolution) && Within(Baseline.Resolution, Limit)
        ? Baseline.Resolution : FIntPoint(FMath::Min(Limit.X, 1280), FMath::Min(Limit.Y, 720));
    if (Effective.Resolution == FIntPoint::ZeroValue)
        Effective.Resolution = Effective.Mode == EBoingDisplayMode::Windowed ? CourtesySize : Monitor->Desktop;
    if (Effective.Mode == EBoingDisplayMode::Borderless && Effective.Resolution != Monitor->Desktop)
    {
        Effective.Resolution = Monitor->Desktop;
        AppendNotice(Result.Notice, TEXT("Borderless uses the current desktop pixel dimensions."));
    }
    const bool bUnsupported = (Effective.Mode == EBoingDisplayMode::Fullscreen && !Monitor->Fullscreen.Contains(Effective.Resolution))
        || (Effective.Mode == EBoingDisplayMode::Windowed && !Within(Effective.Resolution, Limit));
    if (bMissing || bUnsupported)
    {
        Effective.Mode = EBoingDisplayMode::Windowed;
        Effective.Resolution = CourtesySize;
        if (bUnsupported)
            AppendNotice(Result.Notice, TEXT("Requested resolution is unavailable in this mode. A safe windowed size was selected."));
    }
    return Result;
}

bool Boing::Display::CanChangeWindow(const UWorld& World)
{
#if PLATFORM_WINDOWS
    return !GIsEditor && FApp::IsGame() && FApp::CanEverRender() && Viewport(World) != nullptr;
#else
    return false;
#endif
}

TSharedRef<FJsonObject> Boing::Display::Encode(const FBoingDisplayProfile& Profile)
{
    auto Result = MakeShared<FJsonObject>();
    Result->SetNumberField(TEXT("width"), Profile.Resolution.X);
    Result->SetNumberField(TEXT("height"), Profile.Resolution.Y);
    Result->SetNumberField(TEXT("mode"), static_cast<uint8>(Profile.Mode));
    Result->SetStringField(TEXT("monitor"), Profile.MonitorId);
    Result->SetNumberField(TEXT("vsync"), Profile.VSync);
    Result->SetNumberField(TEXT("frame_limit"), Profile.FrameLimit);
    Result->SetNumberField(TEXT("render_scale"), Profile.RenderScale);
    Result->SetNumberField(TEXT("aspect"), static_cast<uint8>(Profile.Aspect));
    return Result;
}

bool Boing::Display::Decode(const FJsonObject& Object, FBoingDisplayProfile& Out)
{
    FBoingDisplayProfile Candidate;
    double Width, Height, Mode, Aspect, VSync;
    const auto Monitor = Object.TryGetField(TEXT("monitor"));
    if (Object.Values.Num() != 8 || !Monitor || Monitor->Type != EJson::String || !Monitor->TryGetString(Candidate.MonitorId)
        || !ReadNumber(Object, TEXT("width"), Width) || !ReadNumber(Object, TEXT("height"), Height)
        || !ReadNumber(Object, TEXT("mode"), Mode) || !ReadNumber(Object, TEXT("aspect"), Aspect)
        || !ReadNumber(Object, TEXT("vsync"), VSync)
        || !ReadNumber(Object, TEXT("frame_limit"), Candidate.FrameLimit)
        || !ReadNumber(Object, TEXT("render_scale"), Candidate.RenderScale)
        || Width < 0 || Width > MaximumSide || Height < 0 || Height > MaximumSide
        || Mode < 0 || Mode > static_cast<uint8>(EBoingDisplayMode::Fullscreen)
        || Aspect < 0 || Aspect > static_cast<uint8>(EBoingDisplayAspect::ClassicFourThree)
        || VSync < -1 || VSync > 1
        || Width != FMath::FloorToDouble(Width) || Height != FMath::FloorToDouble(Height)
        || Mode != FMath::FloorToDouble(Mode) || Aspect != FMath::FloorToDouble(Aspect) || VSync != FMath::FloorToDouble(VSync))
        return false;
    Candidate.Resolution = {static_cast<int32>(Width), static_cast<int32>(Height)};
    Candidate.Mode = static_cast<EBoingDisplayMode>(static_cast<uint8>(Mode));
    Candidate.Aspect = static_cast<EBoingDisplayAspect>(static_cast<uint8>(Aspect));
    Candidate.VSync = static_cast<int32>(VSync);
    if (!Candidate.IsValid()) return false;
    Out = MoveTemp(Candidate);
    return true;
}

bool FBoingDisplayConfirmation::Begin(const FBoingDisplayProfile& Value, double Now)
{
    if (IsPending() || !Value.IsValid() || !FMath::IsFinite(Now)) return false;
    Previous = Value;
    Deadline = Now + Duration;
    return true;
}

bool FBoingDisplayConfirmation::Keep() { return Revert().IsSet(); }

TOptional<FBoingDisplayProfile> FBoingDisplayConfirmation::Revert()
{
    TOptional<FBoingDisplayProfile> Result = MoveTemp(Previous);
    Previous.Reset();
    Deadline = 0;
    return Result;
}

TOptional<FBoingDisplayProfile> FBoingDisplayConfirmation::Expire(double Now)
{
    return IsPending() && Now >= Deadline ? Revert() : TOptional<FBoingDisplayProfile>{};
}

double FBoingDisplayConfirmation::Remaining(double Now) const
{
    return IsPending() ? FMath::Max(Deadline - Now, 0.0) : 0.0;
}

void FBoingDisplaySession::Initialize(UWorld& World)
{
    if (bInitialized) return;
    if (const FViewport* Game = Viewport(World))
    {
        const auto Monitors = Boing::Display::Discover();
        const int32 CurrentMonitorIndex = Game->GetCurrentMonitorIndex();
        if (const auto* Monitor = Monitors.FindByPredicate([&](const auto& M) { return M.Index == CurrentMonitorIndex; }))
            Baseline.MonitorId = Monitor->Id;
        Baseline.Resolution = Game->GetSizeXY();
        Baseline.Mode = ModeFromEngine(Game->GetWindowMode());
    }
    else Baseline.Mode = EBoingDisplayMode::Windowed;
    Baseline.VSync = ReadCVar(TEXT("r.VSync"), 0) > 0 ? 1 : 0;
    Baseline.FrameLimit = ReadCVar(TEXT("t.MaxFPS"), 0);
    Baseline.RenderScale = ReadCVar(TEXT("r.ScreenPercentage"), 0);
    Effective = Baseline;
    bInitialized = true;
}

bool FBoingDisplaySession::RequiresConfirmation(UWorld& World, const FBoingDisplayProfile& Profile)
{
    if (!Profile.IsValid() || Profile == Requested || !Boing::Display::CanChangeWindow(World)) return false;
    Initialize(World);
    RefreshInheritedWindow(World);
    const auto Plan = Boing::Display::Plan(Profile, Boing::Display::Discover(), Baseline, true);
    return WindowChanged(Plan.Effective, Effective);
}

void FBoingDisplaySession::RefreshInheritedWindow(UWorld& World)
{
    if (bOwnWindow || IsPending() || Requested.Mode != EBoingDisplayMode::Inherit
        || Requested.Resolution != FIntPoint::ZeroValue || !Requested.MonitorId.IsEmpty()) return;
    const auto* Game = World.GetGameViewport() ? World.GetGameViewport()->GetGameViewport() : nullptr;
    if (!Game || !ValidSize(Game->GetSizeXY())) return;
    // BeginPlay may observe the splash/default size before Unreal applies its real startup viewport.
    // An inherited window is owned by the host, so the next transaction uses its current native state.
    const auto Monitors = Boing::Display::Discover();
    const auto* Monitor = Monitors.FindByPredicate([Game](const auto& Item) {
        return Item.Index == Game->GetCurrentMonitorIndex();
    });
    Baseline.Mode = Effective.Mode = ModeFromEngine(Game->GetWindowMode());
    Baseline.Resolution = Effective.Resolution = Game->GetSizeXY();
    if (Monitor) Baseline.MonitorId = Effective.MonitorId = Monitor->Id;
}

bool FBoingDisplaySession::Apply(UWorld& World, const FBoingDisplayProfile& Profile, bool bConfirm)
{
    if (IsPending() || !Profile.IsValid())
    {
        Message = IsPending() ? TEXT("Keep or revert the pending display changes first.") : TEXT("Invalid display values.");
        return false;
    }
    if (Profile == Requested) return true;
    Initialize(World);
    if (bConfirm && Boing::Display::CanChangeWindow(World)) RefreshInheritedWindow(World);
    const auto Plan = Boing::Display::Plan(Profile, Boing::Display::Discover(), Baseline, Boing::Display::CanChangeWindow(World));
    if (bConfirm && WindowChanged(Plan.Effective, Effective) && !Confirmation.Begin(Requested, FPlatformTime::Seconds())) return false;
    Requested = Profile;
    ApplyPlan(World, Plan);
    return true;
}

bool FBoingDisplaySession::ApplyCVar(const TCHAR* Name, bool bOverride, FGameOverride& Owner, double Effective)
{
    if (!bOverride && !Owner.bOwned) return true;
    auto* CVar = IConsoleManager::Get().FindConsoleVariable(Name);
    if (!CVar) return false;
    const auto Priority = static_cast<EConsoleVariableFlags>(CVar->GetFlags() & ECVF_SetByMask);
    if (!bOverride)
    {
        if (Owner.bAdded)
            CVar->Unset(ECVF_SetByGameOverride);
        else
            CVar->Set(Owner.Previous, ECVF_SetByGameOverride);
        Owner = {};
        return true;
    }
    const float Value = static_cast<float>(Effective);
    if (CVar->GetFloat() == Value) return true;
    // Constructor defaults cannot be edited in place. Adding a game-owned priority leaves
    // their history intact, and also lets an explicit higher-priority host setting take precedence.
    if (Priority > ECVF_SetByGameOverride) return false;
    if (!Owner.bOwned)
        Owner = {true, Priority < ECVF_SetByGameOverride, CVar->GetFloat()};
    CVar->Set(Value, ECVF_SetByGameOverride);
    return CVar->GetFloat() == Value;
}

void FBoingDisplaySession::ApplyPlan(UWorld& World, const FBoingDisplayPlan& Plan)
{
    const auto& Target = Plan.Effective;
    if (Boing::Display::CanChangeWindow(World) && ValidSize(Target.Resolution) && WindowChanged(Target, Effective))
    {
        UGameUserSettings::RequestResolutionChange(Target.Resolution.X, Target.Resolution.Y, ModeToEngine(Target.Mode),
            false, Plan.MonitorIndex);
        bOwnWindow = WindowChanged(Target, Baseline);
    }
    Effective = Target;
    Message = Plan.Notice;
    if (!ApplyCVar(TEXT("r.VSync"), Requested.VSync != -1, VSyncOverride, Target.VSync))
    {
        Effective.VSync = ReadCVar(TEXT("r.VSync"), 0) > 0 ? 1 : 0;
        AppendNotice(Message, TEXT("The host controls VSync."));
    }
    if (!ApplyCVar(TEXT("t.MaxFPS"), Requested.FrameLimit != -1, FrameLimitOverride, Target.FrameLimit))
    {
        Effective.FrameLimit = ReadCVar(TEXT("t.MaxFPS"), 0);
        AppendNotice(Message, TEXT("The host controls the FPS limit."));
    }
    if (!ApplyCVar(TEXT("r.ScreenPercentage"), Requested.RenderScale != 0, RenderScaleOverride, Target.RenderScale))
    {
        Effective.RenderScale = ReadCVar(TEXT("r.ScreenPercentage"), 0);
        AppendNotice(Message, TEXT("The host controls internal rendering scale."));
    }
}

void FBoingDisplaySession::Rollback(UWorld& World, const FBoingDisplayProfile& Profile, const TCHAR* Feedback)
{
    Requested = Profile;
    ApplyPlan(World, Boing::Display::Plan(Profile, Boing::Display::Discover(), Baseline, Boing::Display::CanChangeWindow(World)));
    AppendNotice(Message, Feedback);
}

bool FBoingDisplaySession::Keep(UWorld& World)
{
    return !Tick(World) && Confirmation.Keep();
}

bool FBoingDisplaySession::Revert(UWorld& World)
{
    const auto Previous = Confirmation.Revert();
    if (!Previous.IsSet()) return false;
    Rollback(World, *Previous, TEXT("Previous display settings restored."));
    return true;
}

bool FBoingDisplaySession::Tick(UWorld& World)
{
    if (!IsPending()) return false;
    const auto Previous = Confirmation.Expire(FPlatformTime::Seconds());
    if (!Previous.IsSet()) return false;
    Rollback(World, *Previous, TEXT("Confirmation expired. Previous display settings restored."));
    return true;
}

double FBoingDisplaySession::SecondsRemaining() const
{
    return Confirmation.Remaining(FPlatformTime::Seconds());
}

void FBoingDisplaySession::Restore(UWorld& World)
{
    if (!bInitialized) return;
    Confirmation.Revert();
    Requested = {};
    // Clean up only values this session owned. A physical rollback on exit is
    // necessary for an unconfirmed native preview and harmless for confirmed modes.
    if (bOwnWindow || VSyncOverride.bOwned || FrameLimitOverride.bOwned || RenderScaleOverride.bOwned)
        ApplyPlan(World, Boing::Display::Plan(Requested, Boing::Display::Discover(), Baseline,
            Boing::Display::CanChangeWindow(World)));
    Effective = {};
    bInitialized = false;
}
