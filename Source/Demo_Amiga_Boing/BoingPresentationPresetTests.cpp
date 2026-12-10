// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Exercise expanded presentation profile transactions through the production library.
#include "BoingPresetLibrary.h"
#include "BoingAudioProfile.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Dom/JsonObject.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingPresentationPresetTest, "Boing.Controls.PresentationPresets",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Compare named inheritance, independent resolved values and the actual portable import path. */
bool FBoingPresentationPresetTest::RunTest(const FString&)
{
    const FString Base = FPaths::ProjectSavedDir() / TEXT("Automation") / FGuid::NewGuid().ToString();
    FBoingPresetLibrary Library;
    Library.Open(Base + TEXT("-source.json"), {});
    FBoingPresetValue Original, Christmas, Laboratory;
    if (!TestTrue(TEXT("Factory Modern Original resolves"), Library.Resolve(TEXT("factory:demonstration"), Original))
        || !TestTrue(TEXT("Factory Christmas resolves"), Library.Resolve(TEXT("factory:christmas-ornaments"), Christmas))
        || !TestTrue(TEXT("Factory laboratory resolves"), Library.Resolve(TEXT("factory:physics-laboratory"), Laboratory)))
        return false;
    TestTrue(TEXT("Modern Original keeps disabled overlays and unchanged acoustics"),
        !Original.Visualization.IsEnabled() && Original.AudioProfile == Boing::AudioProfile{});
    TestTrue(TEXT("Updated factory themes select their intended settings"),
        Christmas.AudioProfile.Sounds[0] == Boing::AudioBank::Bells && Laboratory.Visualization.bEnergy);
    TestFalse(TEXT("Protected tone cannot be edited"), Library.Update(TEXT("factory:audio-bells"), true));
    TestFalse(TEXT("Protected overlay cannot be removed"), Library.Remove(TEXT("factory:visualization-motion")));

    auto Working = Original;
    Working.AudioProfile = Boing::AudioProfiles::Factory(Boing::AudioBank::Soft);
    Working.AudioProfile.Pitch = 1.12;
    Working.Visualization = Boing::Visualization::Factory(TEXT("motion"));
    Working.Visualization.HistoryColor = FColor::Green;
    if (!TestTrue(TEXT("Apply custom profile values"), Library.SaveWorking(Working))) return false;
    const auto Sound = Library.Create(TEXT("audio"), TEXT("Warm isolated impacts"));
    const auto Visual = Library.Create(TEXT("visualization"), TEXT("Tracked motion"));
    if (!TestFalse(TEXT("Audio named"), Sound.IsEmpty()) || !TestFalse(TEXT("Visualization named"), Visual.IsEmpty())) return false;
    TestTrue(TEXT("Audio and visualization defaults are independent"),
        Library.SetDefault(TEXT("audio"), Sound) && Library.SetDefault(TEXT("visualization"), Visual));
    auto Links = FBoingPresetLibrary::FactoryLinks();
    Links[TEXT("audio")] = Sound;
    Links[TEXT("visualization")] = Visual;
    const auto Linked = Library.Create(TEXT("demonstration"), TEXT("Motion and warm impacts"), Links);
    FBoingPresetValue Resolved;
    if (!TestTrue(TEXT("Explicit linked profiles resolve"), Library.Resolve(Linked, Resolved))) return false;
    TestTrue(TEXT("Linked values preserve typed configuration"),
        Resolved.Visualization == Working.Visualization && Resolved.AudioProfile == Working.AudioProfile);
    TestFalse(TEXT("Referenced profile cannot be deleted"), Library.Remove(Sound));

    FBoingPresetValue Set;
    if (!TestTrue(TEXT("Production metallic set resolves"), Library.Resolve(TEXT("factory:metallic-set"), Set))) return false;
    Set.BallSet.Instances[0].AudioId = Sound;
    Set.BallSet.Instances[1].AudioId = TEXT("factory:audio-metallic");
    if (!TestTrue(TEXT("Apply acoustic-only ball overrides"), Library.SaveWorking(Set))) return false;
    const auto Collection = Library.Create(TEXT("ball-set"), TEXT("Mixed acoustic spheres"));
    const FString Bundle = Base + TEXT("-set.json");
    if (!TestTrue(TEXT("Export the set and its Audio dependency"), Library.Export(Collection, Bundle))) return false;
    FBoingPresetLibrary Target;
    Target.Open(Base + TEXT("-target.json"), {});
    FBoingImportPreview Preview;
    if (!TestTrue(TEXT("Plan independent import"), Target.PreviewImport(Bundle, EBoingImportMode::Bundle, Preview))
        || !TestTrue(TEXT("Apply independent import"), Target.ApplyImport(Preview, {}))
        || !TestTrue(TEXT("Resolve imported set"), Target.Resolve(Collection, Resolved))) return false;
    TestTrue(TEXT("Imported overrides stay distinct and absent inherits the scene"),
        Resolved.ResolvedBalls[0].Ball.AudioOverride.IsSet()
        && Resolved.ResolvedBalls[0].Ball.AudioOverride->Profile.Pitch == 1.12
        && Resolved.ResolvedBalls[1].Ball.AudioOverride.IsSet()
        && Resolved.ResolvedBalls[1].Ball.AudioOverride->Profile.Sounds[0] == Boing::AudioBank::Metallic
        && !Resolved.ResolvedBalls[2].Ball.AudioOverride.IsSet());
    const auto Snapshot = Library.Create(TEXT("demonstration"), TEXT("Mixed acoustic snapshot"));
    if (!TestTrue(TEXT("Resolve independent snapshot"), Library.Resolve(Snapshot, Resolved))) return false;
    TestTrue(TEXT("Snapshot embeds the resolved tone and retains no shared Audio IDs"),
        Resolved.BallSet.Instances[0].AudioId.IsEmpty()
        && Resolved.ResolvedBalls[0].Ball.AudioOverride.IsSet()
        && Resolved.ResolvedBalls[0].Ball.AudioOverride->Profile.Pitch == 1.12);
    return true;
}
#endif
