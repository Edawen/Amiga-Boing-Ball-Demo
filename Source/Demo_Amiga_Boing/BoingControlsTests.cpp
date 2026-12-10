// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Editor automation coverage for the real settings codec, presets and key router.
#include "BoingDemoSettings.h"
#include "BoingRendering.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingPreferencesTest, "Boing.Controls.Preferences",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Exercise real disk I/O, validation, version rejection and restoration. */
bool FBoingPreferencesTest::RunTest(const FString&)
{
    const FString Path = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Automation"),
        FGuid::NewGuid().ToString() + TEXT(".json"));
    auto Default = FBoingDemoSettings::Defaults();
    TestTrue(TEXT("Factory snapshot valid"), Default.IsValid());
    TestEqual(TEXT("Missing file returns defaults"), FBoingDemoSettings::Load(Path).Speed, 1.0);
    auto Changed = Default;
    Changed.Physics.Gravity = 300;
    Changed.Physics.Rotation = false;
    Changed.Speed = 2;
    Changed.Scale = 1.3;
    Changed.Opacity = 0.75;
    Changed.bDiagnostics = true;
    Changed.bReflection = false;
    Changed.bShadows = false;
    Changed.Quality = EBoingQuality::Medium;
    Changed.Keys[0] = EKeys::F3;
    TestTrue(TEXT("Save supported settings"), Changed.Save(Path));
    TestEqual(TEXT("All settings round trip"),
        FBoingDemoSettings::Load(Path).Encode(), Changed.Encode());
    FString Unsupported = Changed.Encode();
    Unsupported.ReplaceInline(TEXT("\"version\": 1"), TEXT("\"version\": 83"));
    TestNotEqual(TEXT("Version was changed"), Unsupported, Changed.Encode());
    FBoingDemoSettings Parsed = Changed;
    TestFalse(TEXT("Unsupported version"), FBoingDemoSettings::Decode(Unsupported, Parsed));
    TestEqual(TEXT("Rejected configuration preserves prior state"), Parsed.Encode(), Changed.Encode());
    TestTrue(TEXT("Malformed fixture written"), FFileHelper::SaveStringToFile(TEXT("{broken"), *Path));
    TestEqual(TEXT("Malformed file returns defaults"), FBoingDemoSettings::Load(Path).Encode(), Default.Encode());
    Changed.Keys[1] = Changed.Keys[0];
    TestFalse(TEXT("Duplicated shortcuts rejected"), Changed.IsValid());
    TestFalse(TEXT("Invalid snapshot never written"), Changed.Save(Path));
    TestTrue(TEXT("Restore Defaults persists"), Default.Save(Path));
    TestEqual(TEXT("Factory snapshot reloaded"), FBoingDemoSettings::Load(Path).Encode(), Default.Encode());
    IFileManager::Get().Delete(*Path);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingPresentationTest, "Boing.Controls.PresentationPolicy",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Verify what the runtime uses to map keys and rendering presets. */
bool FBoingPresentationTest::RunTest(const FString&)
{
    auto Settings = FBoingDemoSettings::Defaults();
    TestTrue(TEXT("F1 opens the panel"), Settings.FindAction(EKeys::F1, false, false, false) == EBoingAction::Panel);
    TestTrue(TEXT("Text editing consumes gameplay shortcut"),
        Settings.FindAction(EKeys::R, true, false, false) == EBoingAction::Count);
    TestTrue(TEXT("Modified and repeated events preserve editor shortcuts"),
        Settings.FindAction(EKeys::SpaceBar, false, true, false) == EBoingAction::Count
        && Settings.FindAction(EKeys::F2, false, false, true) == EBoingAction::Count);
    Settings.Keys[0] = EKeys::F3;
    TestTrue(TEXT("Remap changes actual key lookup"),
        Settings.FindAction(EKeys::F3, false, false, false) == EBoingAction::Panel);
    TestEqual(TEXT("Low gather"), FBoingRenderProfile::For(EBoingQuality::Low).Gather, 0.5f);
    TestEqual(TEXT("Medium gather"), FBoingRenderProfile::For(EBoingQuality::Medium).Gather, 1.0f);
    TestEqual(TEXT("High reflection"), FBoingRenderProfile::For(EBoingQuality::High).Reflections, 1.0f);
    TestEqual(TEXT("Ultra authored ground truth"), FBoingRenderProfile::For(EBoingQuality::Ultra).Gather, 4.0f);
    return true;
}
#endif
