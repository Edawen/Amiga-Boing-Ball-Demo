// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Editor automation coverage for the real settings codec, presets and key router.
#include "BoingControls.h"
#include "BoingApplicationIdentity.h"
#include "BoingDemoSettings.h"
#include "BoingRendering.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "HAL/FileManager.h"
#include "Dom/JsonObject.h"
#include "Misc/AutomationTest.h"
#include "GeneralProjectSettings.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingIdentityTest, "Boing.Controls.CompiledIdentity",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Verify the actual About formatter ignores changes in the loaded Game config object. */
bool FBoingIdentityTest::RunTest(const FString&)
{
    auto* Settings = GetMutableDefault<UGeneralProjectSettings>();
    TGuardValue<FString> Product(Settings->ProjectName, FString(TEXT("Override Product")));
    TGuardValue<FString> Version(Settings->ProjectVersion, FString(TEXT("99.88.77")));
    TGuardValue<FString> Organization(Settings->CompanyName, FString(TEXT("Override Publisher")));
    TGuardValue<FString> Copyright(Settings->CopyrightNotice, FString(TEXT("Override Copyright")));
    TestEqual(TEXT("About uses the compiled identity"), BoingApplicationIdentity::About().ToString(),
        FString(TEXT("Amiga Boing 1.1.0\nEdward Teach Computing\nCopyright \u00a9 2026 Edward Teach Computing. All rights reserved.")));
    return true;
}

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
    Changed.Audio = {0.35, 0.45, true, true, false, true};
    TestTrue(TEXT("Save supported settings"), Changed.Save(Path));
    TestEqual(TEXT("All settings round trip"),
        FBoingDemoSettings::Load(Path).Encode(), Changed.Encode());
    FString Unsupported = Changed.Encode();
    Unsupported.ReplaceInline(TEXT("\"version\": 3"), TEXT("\"version\": 83"));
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingAudioSettingsTest, "Boing.Controls.AudioSettings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Verify migration and audio-only recovery against the real settings parser. */
bool FBoingAudioSettingsTest::RunTest(const FString&)
{
    auto Custom = FBoingDemoSettings::Defaults();
    Custom.Keys[0] = EKeys::F4;
    Custom.Keys[5] = EKeys::F12;
    Custom.Keys[6] = EKeys::F3;
    Custom.Speed = 2;
    Custom.Physics.Gravity = 321;
    TSharedPtr<FJsonObject> Json;
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Custom.Encode()), Json))
    {
        AddError(TEXT("Fixture could not be serialized"));
        return false;
    }
    const auto Render = [&Json] {
        FString Text;
        FJsonSerializer::Serialize(Json.ToSharedRef(), TJsonWriterFactory<>::Create(&Text));
        return Text;
    };
    auto Bindings = Json->GetArrayField(TEXT("keys"));
    Bindings.Pop();
    auto OldBindings = Bindings;
    OldBindings.Pop();
    Json->SetNumberField(TEXT("version"), 1);
    Json->SetArrayField(TEXT("keys"), OldBindings);
    Json->RemoveField(TEXT("audio"));
    FBoingDemoSettings Result;
    TestTrue(TEXT("Decode a v0.5 snapshot"), FBoingDemoSettings::Decode(Render(), Result));
    TestEqual(TEXT("Preserve old physics"), Result.Physics.Gravity, 321.0);
    TestTrue(TEXT("Preserve F4 binding and add nonconflicting mute"), Result.Keys[0] == EKeys::F4
        && Result.Keys[5] == EKeys::F6);
    TestEqual(TEXT("Migration supplies factory master"), Result.Audio.Master, 0.8);
    Json->SetNumberField(TEXT("version"), 2);
    Json->SetArrayField(TEXT("keys"), Bindings);
    Json->SetStringField(TEXT("audio"), TEXT("malformed"));
    TestTrue(TEXT("Malformed audio does not discard valid playback"), FBoingDemoSettings::Decode(Render(), Result));
    TestTrue(TEXT("Preserve older F12 and assign a free capture key"), Result.Keys[5] == EKeys::F12
        && Result.Keys[6] == EKeys::F11);
    TestTrue(TEXT("Migrated Escape remains assigned only to Close"),
        Result.Keys[static_cast<int32>(EBoingAction::Close)] == EKeys::Escape
        && Result.FindAction(EKeys::Escape, true, false, false) == EBoingAction::Close);
    TestEqual(TEXT("Retain existing speed"), Result.Speed, 2.0);
    TestEqual(TEXT("Malformed audio falls back"), Result.Audio.Bounce, 0.75);
    Json->RemoveField(TEXT("audio"));
    TestTrue(TEXT("Missing audio falls back"), FBoingDemoSettings::Decode(Render(), Result));
    TestFalse(TEXT("Factory front sound is disabled"), Result.Audio.Front);
    Custom.Audio.Master = 1.2;
    TestFalse(TEXT("Out-of-range audio cannot be committed"), Custom.IsValid());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingPresentationTest, "Boing.Controls.PresentationPolicy",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Verify what the runtime uses to map keys and rendering presets. */
bool FBoingPresentationTest::RunTest(const FString&)
{
    auto Settings = FBoingDemoSettings::Defaults();
    TestTrue(TEXT("F1 opens the panel"), Settings.FindAction(EKeys::F1, false, false, false) == EBoingAction::Panel);
    TestTrue(TEXT("F12 captures the game viewport"),
        Settings.FindAction(EKeys::F12, false, false, false) == EBoingAction::Screenshot);
    TestTrue(TEXT("Text editing consumes gameplay shortcut"),
        Settings.FindAction(EKeys::R, true, false, false) == EBoingAction::Count);
    TestTrue(TEXT("Modified and repeated events preserve editor shortcuts"),
        Settings.FindAction(EKeys::SpaceBar, false, true, false) == EBoingAction::Count
        && Settings.FindAction(EKeys::F2, false, false, true) == EBoingAction::Count);
    Settings.Keys[0] = EKeys::F3;
    TestTrue(TEXT("Remap changes actual key lookup"),
        Settings.FindAction(EKeys::F3, false, false, false) == EBoingAction::Panel);
    TestTrue(TEXT("Escape can close the controls with a focused field"),
        Settings.FindAction(EKeys::Escape, true, false, false) == EBoingAction::Close);
    TestTrue(TEXT("A held Escape does not close another layer"),
        Settings.FindAction(EKeys::Escape, false, false, true) == EBoingAction::Count);
    Settings.Keys[static_cast<int32>(EBoingAction::Close)] = EKeys::F8;
    Settings.Keys[static_cast<int32>(EBoingAction::Pause)] = EKeys::Escape;
    TestTrue(TEXT("Escape assignment remains remappable and unique"), Settings.IsValid()
        && Settings.FindAction(EKeys::Escape, false, false, false) == EBoingAction::Pause
        && Settings.FindAction(EKeys::F8, false, false, false) == EBoingAction::Close
        && Settings.FindAction(EKeys::F8, true, false, false) == EBoingAction::Count);
    using Boing::ECloseAction;
    using Boing::ResolveCloseAction;
    TestTrue(TEXT("Display preview wins when several controls are active"),
        ResolveCloseAction(true, true, true, false) == ECloseAction::RevertDisplay);
    TestTrue(TEXT("Benchmark cancels before dismissing panel"),
        ResolveCloseAction(false, true, true, false) == ECloseAction::CancelBenchmark);
    TestTrue(TEXT("Panel dismisses before standalone exit"),
        ResolveCloseAction(false, false, true, false) == ECloseAction::ClosePanel);
    TestTrue(TEXT("Standalone gameplay requests exit"), ResolveCloseAction(false, false, false, false) == ECloseAction::ExitGame);
    TestTrue(TEXT("Ordinary PIE Escape stays with the editor"), ResolveCloseAction(false, false, false, true) == ECloseAction::Unhandled);
    TestEqual(TEXT("Low gather"), FBoingRenderProfile::For(EBoingQuality::Low).Gather, 0.5f);
    TestEqual(TEXT("Medium gather"), FBoingRenderProfile::For(EBoingQuality::Medium).Gather, 1.0f);
    TestEqual(TEXT("High reflection"), FBoingRenderProfile::For(EBoingQuality::High).Reflections, 1.0f);
    TestEqual(TEXT("Ultra authored ground truth"), FBoingRenderProfile::For(EBoingQuality::Ultra).Gather, 4.0f);
    return true;
}
#endif
