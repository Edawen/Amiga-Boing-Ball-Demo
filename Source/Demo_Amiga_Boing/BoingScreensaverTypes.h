// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Persistent value types for application screensaver policy and reusable playlists.
#pragma once

#include "BoingDisplay.h"

/** A temporary gain policy applied on top of the selected demonstration's audio. */
enum class EBoingScreensaverAudio : uint8 { Muted, Reduced, Original };

/** Local screensaver preferences. Neither launch mode nor elapsed time is persisted. */
struct FBoingScreensaverPreferences
{
    bool bAutomatic = false;
    bool bHideDiagnostics = true;
    bool bDismissKeyboard = true;
    bool bDismissMouseMovement = true;
    bool bDismissMouseButtons = true;
    double IdleSeconds = 300;
    double ReducedVolume = 0.25;
    FBoingDisplayProfile Display;
    EBoingScreensaverAudio Audio = EBoingScreensaverAudio::Muted;
    FString DemonstrationId;
    FString PlaylistId;

    /** Validate values independent of the preset graph. */
    bool IsValid() const;
    bool operator==(const FBoingScreensaverPreferences&) const = default;
};

/** An ordered entry has identity separate from its reusable demonstration reference. */
struct FBoingPlaylistEntry
{
    FString Id;
    FString DemonstrationId;
    TOptional<double> DurationSeconds;
    bool operator==(const FBoingPlaylistEntry&) const = default;
};

/** A bounded playlist whose scheduler does not need access to persistence. */
struct FBoingPlaylist
{
    static constexpr int32 MaxEntries = 128;
    static constexpr double MinSeconds = 5;
    static constexpr double MaxSeconds = 86400;

    TArray<FBoingPlaylistEntry> Entries;
    double IntervalSeconds = 300;
    bool bRepeat = true;
    bool bShuffle = false;

    /** Validate entry IDs, duration bounds and uniqueness. Verify references through the library. */
    bool IsValid() const;
    bool operator==(const FBoingPlaylist&) const = default;
};

namespace Boing::ScreensaverValues
{
/** Serialize local preferences without transient runtime state. */
TSharedRef<FJsonObject> Encode(const FBoingScreensaverPreferences& Value);
/** Serialize only playlist settings and ordered stable references. */
TSharedRef<FJsonObject> Encode(const FBoingPlaylist& Value);
/** Decode a complete preferences object without touching the output on error. */
bool Decode(const FJsonObject& Object, FBoingScreensaverPreferences& Out);
/** Decode a complete playlist object without touching the output on error. */
bool Decode(const FJsonObject& Object, FBoingPlaylist& Out);
}
