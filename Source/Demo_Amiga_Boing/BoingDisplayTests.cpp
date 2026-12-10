// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Behavioral tests for local display recovery and portable preset definitions.
#include "BoingDisplay.h"
#include "BoingPresetLibrary.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Dom/JsonObject.h"
#include "HAL/IConsoleManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingDisplayEngineOverrideTest, "Boing.Controls.DisplayEngineOverrides",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Verify actual Unreal CVar priority behavior using a temporary game-owned variable. */
bool FBoingDisplayEngineOverrideTest::RunTest(const FString&)
{
    const FString Name = TEXT("boing.TestDisplay.") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
    auto& Manager = IConsoleManager::Get();
    auto* CVar = Manager.RegisterConsoleVariable(*Name, 0.f, TEXT("Test-owned display override"), ECVF_Default);
    if (!TestNotNull(TEXT("Temporary engine setting"), CVar)) return false;
    FBoingDisplaySession::FGameOverride Override;
    const auto Apply = [&Name, &Override](bool bOverride, float Value) {
        return FBoingDisplaySession::ApplyCVar(*Name, bOverride, Override, Value);
    };
    TestTrue(TEXT("Set scale over a constructor default"), Apply(true, 75.f));
    TestEqual(TEXT("Renderer sees the selected scale"), CVar->GetFloat(), 75.f);
    TestTrue(TEXT("Release the owned value"), Apply(false, 0.f));
    TestEqual(TEXT("Restore automatic scale"), CVar->GetFloat(), 0.f);
    TestTrue(TEXT("Restore constructor priority"), (CVar->GetFlags() & ECVF_SetByMask) == ECVF_SetByConstructor);
    CVar->Set(95.f, ECVF_SetByGameOverride);
    TestTrue(TEXT("Apply alongside a previous game preference"), Apply(true, 80.f));
    TestTrue(TEXT("Release restores the previous game preference"), Apply(false, 0.f));
    TestEqual(TEXT("Previous override survived"), CVar->GetFloat(), 95.f);
    CVar->Set(85.f, ECVF_SetByConsole);
    TestFalse(TEXT("Higher host priority is reported"), Apply(true, 75.f));
    TestEqual(TEXT("Higher host priority stays unchanged"), CVar->GetFloat(), 85.f);
    Manager.UnregisterConsoleObject(CVar, false);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingDisplayPlanTest, "Boing.Controls.DisplayPlan",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Exercise host substitutions without requiring a particular desktop. */
bool FBoingDisplayPlanTest::RunTest(const FString&)
{
    const TArray<FBoingMonitorModes> Monitors {
        {TEXT("primary"), TEXT("Main"), {1920,1080}, {1920,1040}, {{1920,1080}, {1280,720}}, 0, true},
        {TEXT("secondary"), TEXT("Side"), {3840,2160}, {3840,2100}, {{3840,2160}}, 1, false}
    };
    FBoingDisplayProfile Baseline;
    Baseline.Mode = EBoingDisplayMode::Windowed;
    Baseline.Resolution = {1280, 720};
    FBoingDisplayProfile Wanted;
    Wanted.Mode = EBoingDisplayMode::Fullscreen;
    Wanted.MonitorId = TEXT("secondary");
    Wanted.Resolution = {3840, 2160};
    Wanted.FrameLimit = 144;
    Wanted.RenderScale = 70;
    auto Plan = Boing::Display::Plan(Wanted, Monitors, Baseline, true);
    TestTrue(TEXT("Supported fullscreen mode uses selected monitor"), Plan.MonitorIndex == 1
        && Plan.Effective == Wanted && Plan.Notice.IsEmpty());
    Wanted.Resolution = {2560, 1440};
    Plan = Boing::Display::Plan(Wanted, Monitors, Baseline, true);
    TestTrue(TEXT("Unlisted fullscreen falls back to safe windowed output"),
        Plan.Effective.Mode == EBoingDisplayMode::Windowed && Plan.Effective.Resolution == Baseline.Resolution
        && Wanted.Resolution == FIntPoint(2560,1440) && !Plan.Notice.IsEmpty());
    Wanted.MonitorId = TEXT("disconnected");
    Plan = Boing::Display::Plan(Wanted, Monitors, Baseline, true);
    TestTrue(TEXT("Disconnected monitor recovers on the primary"), Plan.MonitorIndex == 0
        && Plan.Effective.MonitorId == TEXT("primary") && !Plan.Notice.IsEmpty());
    Plan = Boing::Display::Plan(Wanted, Monitors, Baseline, false);
    TestTrue(TEXT("PIE preserves the host window but retains live tuning"),
        Plan.Effective.Resolution == Baseline.Resolution && Plan.Effective.Mode == Baseline.Mode
        && Plan.Effective.RenderScale == 70 && Plan.Effective.FrameLimit == 144);
    FBoingDisplayProfile Decoded;
    auto Encoded = Boing::Display::Encode(Wanted);
    TestTrue(TEXT("Portable JSON retains the requested host mode"),
        Boing::Display::Decode(*Encoded, Decoded) && Decoded == Wanted);
    Encoded->SetNumberField(TEXT("height"), 0);
    TestFalse(TEXT("Partial resolution is invalid"), Boing::Display::Decode(*Encoded, Decoded));
    Encoded->SetStringField(TEXT("height"), TEXT("1440"));
    TestFalse(TEXT("Numeric string coercion is rejected"), Boing::Display::Decode(*Encoded, Decoded));
    TestTrue(TEXT("Rejection leaves destination intact"), Decoded == Wanted);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingDisplayConfirmationTest, "Boing.Controls.DisplayConfirmation",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Drive the production recovery state through its exact deadline without sleeping. */
bool FBoingDisplayConfirmationTest::RunTest(const FString&)
{
    FBoingDisplayConfirmation Confirmation;
    FBoingDisplayProfile LastValid;
    LastValid.VSync = 1;
    TestTrue(TEXT("Begin previews only once"), Confirmation.Begin(LastValid, 100));
    TestFalse(TEXT("Concurrent preview rejected"), Confirmation.Begin({}, 101));
    TestEqual(TEXT("Monotonic countdown"), Confirmation.Remaining(107), 8.0);
    TestFalse(TEXT("No early rollback"), Confirmation.Expire(114.99).IsSet());
    const auto TimedOut = Confirmation.Expire(115);
    TestTrue(TEXT("Expiry returns exact prior settings"), TimedOut.IsSet() && *TimedOut == LastValid);
    TestTrue(TEXT("Explicit Revert returns identical checkpoint"), Confirmation.Begin(LastValid, 200)
        && Confirmation.Revert() == TimedOut);
    TestTrue(TEXT("Keep clears checkpoint and prevents timeout"), Confirmation.Begin(LastValid, 300)
        && Confirmation.Keep() && !Confirmation.Expire(316).IsSet());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingDisplayPresetTest, "Boing.Controls.DisplayPresets",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Exercise the actual display record, dependency and migration transaction paths. */
bool FBoingDisplayPresetTest::RunTest(const FString&)
{
    const FString Stem = FPaths::ProjectSavedDir() / TEXT("Automation") / FGuid::NewGuid().ToString();
    const FString Primary = Stem + TEXT("-source.json");
    FBoingPresetLibrary Library;
    Library.Open(Primary, {});
    const FString Factory = FBoingPresetLibrary::FactoryId(TEXT("display"));
    FBoingPresetValue Working;
    if (!TestTrue(TEXT("Resolve protected factory Display"), Library.Resolve(Factory, Working))) return false;
    TestTrue(TEXT("Factory leaves inherited engine rendering"), Working.Display == FBoingDisplayProfile{});
    TestFalse(TEXT("Factory Display cannot be removed"), Library.Remove(Factory));
    Working.Display.RenderScale = 87;
    Working.Display.Aspect = EBoingDisplayAspect::ClassicFourThree;
    if (!TestTrue(TEXT("Persist typed working display"), Library.SaveWorking(Working))) return false;
    TestTrue(TEXT("Camera preset and effective presentation aspect stay independent"),
        !Library.Working.EffectiveCamera().bFourThree && Library.Working.EffectivePresentationCamera().bFourThree);
    const FString Display = Library.Create(TEXT("display"), TEXT("Presentation"));
    auto Links = FBoingPresetLibrary::FactoryLinks();
    Links[TEXT("display")] = Display;
    const FString Linked = Library.Create(TEXT("demonstration"), TEXT("Linked display"), Links);
    const FString Snapshot = Library.Create(TEXT("demonstration"), TEXT("Snapshot display"));
    TestTrue(TEXT("Independent display default"), Library.SetDefault(TEXT("display"), Factory));
    TestFalse(TEXT("A linked display dependency cannot be removed"), Library.Remove(Display));
    Working.Display.RenderScale = 92;
    const FString Bundle = Stem + TEXT("-bundle.json");
    if (!TestTrue(TEXT("Update live display and its shared component explicitly"), Library.SaveWorking(Working)
        && Library.Update(Display, true) && Library.Export(Linked, Bundle))) return false;
    FBoingPresetLibrary Target;
    Target.Open(Stem + TEXT("-target.json"), {});
    FBoingImportPreview Preview;
    FBoingPresetValue Result;
    TestTrue(TEXT("Portable linked export preserves the latest named display"),
        Target.PreviewImport(Bundle, EBoingImportMode::Bundle, Preview) && Target.ApplyImport(Preview, {})
        && Target.Resolve(Linked, Result) && Result.Display.RenderScale == 92);
    TestTrue(TEXT("Snapshot preserves an independent earlier display"),
        Library.Resolve(Snapshot, Result) && Result.Display.RenderScale == 87);

    // Reconstruct the alpha.6 shape using the actual serialized rows. Confirm migration
    // only adds an inherited link and leaves IDs, other links and defaults unchanged.
    FString Source;
    TSharedPtr<FJsonObject> Doc;
    if (!TestTrue(TEXT("Read primary for legacy-shape fixture"), FFileHelper::LoadFileToString(Source, *Primary)
        && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Source), Doc))) return false;
    Doc->SetNumberField(TEXT("version"), 6);
    Doc->RemoveField(TEXT("screensaver"));
    const auto RemoveNewFields = [](FJsonObject& Value)
    {
        Value.RemoveField(TEXT("display"));
        const auto& Settings = Value.GetObjectField(TEXT("settings"));
        Settings->SetNumberField(TEXT("version"), 2);
        auto Keys = Settings->GetArrayField(TEXT("keys"));
        if (Keys.Num() == 7)
        {
            Keys.Pop();
            Settings->SetArrayField(TEXT("keys"), Keys);
        }
    };
    RemoveNewFields(*Doc->GetObjectField(TEXT("working")));
    TArray<TSharedPtr<FJsonValue>> LegacyRecords;
    for (const auto& Node : Doc->GetArrayField(TEXT("records")))
    {
        const auto& Record = Node->AsObject();
        if (Record->GetStringField(TEXT("category")) == TEXT("display")) continue;
        RemoveNewFields(*Record->GetObjectField(TEXT("value")));
        Record->GetObjectField(TEXT("links"))->RemoveField(TEXT("display"));
        LegacyRecords.Add(Node);
    }
    Doc->SetArrayField(TEXT("records"), LegacyRecords);
    Doc->GetObjectField(TEXT("defaults"))->RemoveField(TEXT("display"));
    FString LegacyJson;
    const FString Legacy = Stem + TEXT("-legacy.json");
    if (!TestTrue(TEXT("Serialize distinct alpha.6-shaped library"),
        FJsonSerializer::Serialize(Doc.ToSharedRef(), TJsonWriterFactory<>::Create(&LegacyJson))
        && FFileHelper::SaveStringToFile(LegacyJson, *Legacy))) return false;
    Target.Open(Legacy, {});
    FBoingPresetRecord Record;
    TestTrue(TEXT("Migration keeps linked record ID and fills only display link"),
        Target.Find(Linked, Record) && Record.Links.FindRef(TEXT("display")) == Factory
        && Target.Resolve(Linked, Result) && Result.Display == FBoingDisplayProfile{});
    return true;
}
#endif
