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
    case EBoingQuality::Low: return {0.5f, 0.5f};
    case EBoingQuality::Medium: return {1.0f, 0.75f};
    case EBoingQuality::High: return {2.0f, 1.0f};
    default: return {4.0f, 2.0f};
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
            bOriginalGatherOverride = It->Settings.bOverride_LumenFinalGatherQuality;
            bOriginalReflectionOverride = It->Settings.bOverride_LumenReflectionQuality;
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
        const bool bAuthored = Preferences.Quality == EBoingQuality::Ultra;
        const auto Profile = FBoingRenderProfile::For(Preferences.Quality);
        Post->Settings.bOverride_LumenFinalGatherQuality = !bAuthored || bOriginalGatherOverride;
        Post->Settings.bOverride_LumenReflectionQuality = !bAuthored || bOriginalReflectionOverride;
        Post->Settings.LumenFinalGatherQuality = bAuthored ? OriginalGather : Profile.Gather;
        Post->Settings.LumenReflectionQuality = bAuthored ? OriginalReflections : Profile.Reflections;
    }
}
