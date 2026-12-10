// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Versioned persistent user preferences and their supported values.
#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "BoingPlayback.h"
#include "BoingAudioPolicy.h"

/** Local actions in the order used by the settings file and interface. */
enum class EBoingAction : uint8 { Panel, Pause, Reset, Diagnostics, Close, Mute, Screenshot, Count };

/** Rendering presets ordered from lowest workload to the approved baseline. */
enum class EBoingQuality : uint8 { Low, Medium, High, Ultra };

/** Preferences only. Current pose, counters, pause and camera selection belong to the running world. */
struct FBoingDemoSettings
{
    Boing::PhysicsOptions Physics;
    Boing::AudioOptions Audio;
    double Speed = 1;
    EBoingQuality Quality = EBoingQuality::Ultra;
    bool bShadows = true;
    bool bReflection = true;
    bool bDiagnostics = false;
    double Scale = 1;
    double Opacity = 0.96;
    TArray<FKey> Keys{EKeys::F1, EKeys::SpaceBar, EKeys::R, EKeys::F2, EKeys::Escape, EKeys::F4, EKeys::F12};

    /** Construct the approved factory preferences. */
    static FBoingDemoSettings Defaults() { return {}; }
    /** Validate the complete snapshot before applying it. */
    bool IsValid() const;
    /** Serialize a valid snapshot using format version 3. */
    FString Encode() const;
    /** Parse and validate a complete snapshot, leaving the output intact on failure. */
    static bool Decode(const FString& Text, FBoingDemoSettings& Out);
    /** Return a validated snapshot, falling back to factory defaults. */
    static FBoingDemoSettings Load(const FString& Path);
    /** Save a validated snapshot through a temporary sibling file. */
    bool Save(const FString& Path) const;
    /** Resolve the preferences path under the project's Saved directory. */
    static FString UserPath();
    /** Resolve an eligible, unmodified key press to a configured demonstration action. */
    EBoingAction FindAction(const FKey& Key, bool bEditing, bool bModified, bool bRepeat) const;
};
