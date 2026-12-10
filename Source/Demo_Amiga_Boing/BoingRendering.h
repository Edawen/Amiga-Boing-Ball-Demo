// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// World-local rendering controls for authored Boing lights and floor material.
#pragma once

#include "BoingDemoSettings.h"

enum class ELumenRayLightingModeOverride : uint8;
class APostProcessVolume;
class ULightComponent;
class UMaterialInstanceDynamic;

/** Local post-process policy. Ultra reinstalls the saved authored settings and override bits. */
struct FBoingRenderProfile
{
    float Gather;
    float Reflections;
    float SceneDetail;
    float TraceRoughness;
    bool bScreenSpace;
    bool bUseAuthored;

    /** Map available presets to explicit settings. Ultra uses the authored values. */
    static FBoingRenderProfile For(EBoingQuality Quality);
    /** Return the label displayed by the interface and diagnostics. */
    static const TCHAR* Name(EBoingQuality Quality);
    /** Describe reflections, GI and scope of the change for the controls. */
    static FText Describe(EBoingQuality Quality);
};

/** Cache per-world authored state and apply local options without process-wide CVars. */
class FBoingRendering
{
public:
    /** Capture the map's shadow flags, post-process settings and reflection strength. */
    void Bind(UWorld& World, UMaterialInstanceDynamic* Floor);
    /** Apply validated options to the live playing world. */
    void Apply(const FBoingDemoSettings& Settings, bool bPolishedMetal = false);

private:
    TArray<TWeakObjectPtr<ULightComponent>> ShadowLights;
    TWeakObjectPtr<APostProcessVolume> Volume;
    TWeakObjectPtr<UMaterialInstanceDynamic> FloorMaterial;
    float OriginalRadiance = 0;
    float OriginalGather = 0;
    float OriginalReflections = 0;
    float OriginalSceneDetail = 0;
    float OriginalTraceRoughness = 0;
    uint8 OriginalReflectionMethod = 0;
    bool bOriginalGatherOverride = false;
    bool bOriginalReflectionOverride = false;
    bool bOriginalDetailOverride = false;
    bool bOriginalRoughnessOverride = false;
    bool bOriginalMethodOverride = false;
    bool bOriginalRayLightingOverride = false;
    ELumenRayLightingModeOverride OriginalRayLighting{};
};
