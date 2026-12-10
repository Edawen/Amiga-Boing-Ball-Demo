// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Implement renderer presets as local post-process adjustments.
#include "BoingRendering.h"

#include "Components/LightComponent.h"
#include "Engine/Light.h"
#include "Engine/PostProcessVolume.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

FBoingRenderProfile FBoingRenderProfile::For(EBoingQuality Quality)
{
    switch (Quality)
    {
    case EBoingQuality::Low: return {0.5f, 0.5f, 0.5f, 0.2f, true, false};
    case EBoingQuality::Medium: return {1.0f, 0.75f, 0.75f, 0.3f, false, false};
    case EBoingQuality::High: return {2.0f, 1.0f, 1.0f, 0.45f, false, false};
    default: return {4.0f, 2.0f, 1.0f, 0.4f, false, true};
    }
}

const TCHAR* FBoingRenderProfile::Name(EBoingQuality Quality)
{
    switch (Quality)
    {
    case EBoingQuality::Low: return TEXT("Low");
    case EBoingQuality::Medium: return TEXT("Medium");
    case EBoingQuality::High: return TEXT("High");
    default: return TEXT("Ultra");
    }
}

FText FBoingRenderProfile::Describe(EBoingQuality Quality)
{
    const auto Profile = For(Quality);
    if (Profile.bUseAuthored)
        return NSLOCTEXT("Boing", "AuthoredQuality", "Restore the map's authored post-process values and override flags. Output resolution, internal scale, shadows and anti-aliasing are unchanged.");
    return FText::FromString(FString::Printf(
        TEXT("Lumen Final Gather %.2f, Lumen Scene Detail %.2f. %s Output resolution, internal scale, shadows and anti-aliasing are unchanged."),
        Profile.Gather, Profile.SceneDetail, Profile.bScreenSpace
            ? TEXT("Screen-space reflections can omit objects outside the camera image.")
            : *FString::Printf(TEXT("Lumen Reflections %.2f, maximum traced roughness %.2f."),
                Profile.Reflections, Profile.TraceRoughness)));
}

void FBoingRendering::Bind(UWorld& World, UMaterialInstanceDynamic* Floor)
{
    for (TActorIterator<ALight> Light(&World); Light; ++Light)
    {
        auto* Component = Light->GetLightComponent();
        if (Light->GetLevel() == World.PersistentLevel && Component && Component->CastShadows)
        {
            ShadowLights.Add(Component);
        }
    }
    for (TActorIterator<APostProcessVolume> It(&World); It; ++It)
    {
        if (It->GetLevel() == World.PersistentLevel && It->bUnbound)
        {
            Volume = *It;
            OriginalGather = It->Settings.LumenFinalGatherQuality;
            OriginalReflections = It->Settings.LumenReflectionQuality;
            OriginalSceneDetail = It->Settings.LumenSceneDetail;
            OriginalTraceRoughness = It->Settings.LumenMaxRoughnessToTraceReflections;
            OriginalReflectionMethod = It->Settings.ReflectionMethod.GetValue();
            bOriginalGatherOverride = It->Settings.bOverride_LumenFinalGatherQuality;
            bOriginalReflectionOverride = It->Settings.bOverride_LumenReflectionQuality;
            bOriginalDetailOverride = It->Settings.bOverride_LumenSceneDetail;
            bOriginalRoughnessOverride = It->Settings.bOverride_LumenMaxRoughnessToTraceReflections;
            bOriginalMethodOverride = It->Settings.bOverride_ReflectionMethod;
            bOriginalRayLightingOverride = It->Settings.bOverride_LumenRayLightingMode;
            OriginalRayLighting = It->Settings.LumenRayLightingMode;
            break;
        }
    }
    FloorMaterial = Floor;
    if (Floor)
    {
        Floor->GetScalarParameterValue(FMaterialParameterInfo(TEXT("ReflectionRadiance")), OriginalRadiance);
    }
}

void FBoingRendering::Apply(const FBoingDemoSettings& Preferences, bool bPolishedMetal)
{
    for (const auto& Light : ShadowLights)
    {
        if (Light.IsValid() && Light->CastShadows != Preferences.bShadows)
        {
            Light->SetCastShadows(Preferences.bShadows);
        }
    }
    if (auto* Floor = FloorMaterial.Get())
    {
        Floor->SetScalarParameterValue(TEXT("ReflectionRadiance"), Preferences.bReflection ? OriginalRadiance : 0);
    }
    if (auto* Post = Volume.Get())
    {
        // Reflections on a polished sphere benefit from full material evaluation at the room hit.
        // Leave the authored GI path and all original-material settings intact.
        Post->Settings.bOverride_LumenRayLightingMode = bPolishedMetal || bOriginalRayLightingOverride;
        Post->Settings.LumenRayLightingMode = bPolishedMetal
            ? ELumenRayLightingModeOverride::HitLightingForReflections : OriginalRayLighting;
        const auto Profile = FBoingRenderProfile::For(Preferences.Quality);
        const bool bAuthored = Profile.bUseAuthored;
        Post->Settings.bOverride_ReflectionMethod = !bAuthored || bOriginalMethodOverride;
        Post->Settings.ReflectionMethod = bAuthored ? static_cast<EReflectionMethod::Type>(OriginalReflectionMethod)
            : (Profile.bScreenSpace ? EReflectionMethod::ScreenSpace : EReflectionMethod::Lumen);
        Post->Settings.bOverride_LumenSceneDetail = !bAuthored || bOriginalDetailOverride;
        Post->Settings.LumenSceneDetail = bAuthored ? OriginalSceneDetail : Profile.SceneDetail;
        Post->Settings.bOverride_LumenMaxRoughnessToTraceReflections = !bAuthored || bOriginalRoughnessOverride;
        Post->Settings.LumenMaxRoughnessToTraceReflections = bAuthored ? OriginalTraceRoughness : Profile.TraceRoughness;
        Post->Settings.bOverride_LumenFinalGatherQuality = !bAuthored || bOriginalGatherOverride;
        Post->Settings.bOverride_LumenReflectionQuality = !bAuthored || bOriginalReflectionOverride;
        Post->Settings.LumenFinalGatherQuality = bAuthored ? OriginalGather : Profile.Gather;
        Post->Settings.LumenReflectionQuality = bAuthored ? OriginalReflections : Profile.Reflections;
    }
}
