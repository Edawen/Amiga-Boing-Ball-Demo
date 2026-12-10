// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Exercise portable composition and imports through the production file transactions.
#include "BoingPresetLibrary.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingPresetReviewTest, "Boing.Controls.PresetReview",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Exercise transfer plans, choice remapping, independent defaults and linked conversion. */
bool FBoingPresetReviewTest::RunTest(const FString&)
{
    const FString Folder = FPaths::ProjectSavedDir() / TEXT("Automation");
    const FString Stem = Folder / FGuid::NewGuid().ToString();
    const FString Source = Stem + TEXT("-source.json");
    const FString Target = Stem + TEXT("-target.json");
    const FString File = Stem + TEXT("-library.json");
    const FString WorkingFile = Stem + TEXT("-working.json");

    FBoingPresetLibrary A, B;
    A.Open(Source, FString());
    const FString Default = A.Create(TEXT("physics"), TEXT("Default physics"));
    auto Working = A.Working;
    Working.Settings.Physics.Gravity = 410;
    TestTrue(TEXT("Set interesting working values"), A.SaveWorking(Working));
    const FString Custom = A.Create(TEXT("physics"), TEXT("Studio physics"));
    TestTrue(TEXT("Assign a distinct user default"), A.SetDefault(TEXT("physics"), Default));
    auto Links = FBoingPresetLibrary::FactoryLinks();
    Links[TEXT("physics")] = Custom;
    const FString Linked = A.Create(TEXT("demonstration"), TEXT("Studio"), Links);
    TestFalse(TEXT("Explicit linked record created"), Linked.IsEmpty());
    FBoingPresetValue Value;
    TestTrue(TEXT("Resolve non-default physics"), A.Resolve(Linked, Value));
    TestEqual(TEXT("Linked physics differs from its category default"), Value.Settings.Physics.Gravity, 410.0);
    TestEqual(TEXT("Resolving a component does not change its default"), A.DefaultId(TEXT("physics")), Default);
    Working.Settings.Physics.Gravity = 515;
    Working.Settings.Speed = 2;
    TestTrue(TEXT("Apply different working values"), A.SaveWorking(Working));
    TestTrue(TEXT("Identify linked physics mismatch"), A.DifferentComponents(Links).Contains(TEXT("physics")));
    TestTrue(TEXT("Unacknowledged mismatch rejects creation"), A.Create(TEXT("demonstration"), TEXT("Rejected"), Links).IsEmpty());
    TestFalse(TEXT("Generic update cannot imply linked fields were saved"), A.Update(Linked, false));
    TestTrue(TEXT("Save linked demonstration-specific settings"), A.UpdateLinkedSettings(Linked));
    TestTrue(TEXT("Resolve local edit"), A.Resolve(Linked, Value));
    TestEqual(TEXT("Speed saved independently"), Value.Settings.Speed, 2.0);
    TestEqual(TEXT("Linked gravity retained"), Value.Settings.Physics.Gravity, 410.0);
    TestTrue(TEXT("Reassign linked component"), A.EditLinks(Linked, FBoingPresetLibrary::FactoryLinks()));
    TestTrue(TEXT("New links resolve"), A.Resolve(Linked, Value));
    TestEqual(TEXT("Reassigned gravity"), Value.Settings.Physics.Gravity, 980.0);
    TestTrue(TEXT("Restore custom link"), A.EditLinks(Linked, Links));
    const FString Independent = A.Duplicate(Linked, TEXT("Independent"));
    TestTrue(TEXT("Convert linked effective values into snapshot"), A.MakeIndependent(Independent));
    TestFalse(TEXT("Unconfirmed shared edit rejected"), A.Update(Custom, false));
    TestTrue(TEXT("Confirmed shared edit"), A.Update(Custom, true));
    TestTrue(TEXT("Resolve updated linked record"), A.Resolve(Linked, Value));
    TestEqual(TEXT("Shared edit reached linked record"), Value.Settings.Physics.Gravity, 515.0);
    TestTrue(TEXT("Resolve independent snapshot"), A.Resolve(Independent, Value));
    TestEqual(TEXT("Independent snapshot retained effective gravity"), Value.Settings.Physics.Gravity, 410.0);

    TestTrue(TEXT("Export complete library"), A.ExportLibrary(File));
    TestTrue(TEXT("Export working configuration independently"), A.ExportWorking(WorkingFile));
    B.Open(Target, FString());
    TestTrue(TEXT("Seed same-name conflict"), !B.Create(TEXT("physics"), TEXT("Studio physics")).IsEmpty());
    FBoingImportPreview Preview;
    TestTrue(TEXT("Open library merge preview"), B.PreviewImport(File, EBoingImportMode::Merge, Preview));
    if (!TestEqual(TEXT("One collision"), Preview.Conflicts.Num(), 1)) return false;
    const FString Existing = Preview.Conflicts[0].ExistingId;
    FString Before, After;
    TestTrue(TEXT("Read current library bytes"), FFileHelper::LoadFileToString(Before, *Target));
    TestFalse(TEXT("Cancel performs no commit"), B.ApplyImport(Preview, {{Custom, EBoingConflictChoice::Cancel}}));
    TestTrue(TEXT("Read unchanged library"), FFileHelper::LoadFileToString(After, *Target));
    TestEqual(TEXT("Cancellation left exact library bytes"), After, Before);
    TestTrue(TEXT("Keep Existing remaps links to the retained preset"), B.ApplyImport(Preview, {{Custom, EBoingConflictChoice::KeepExisting}}));
    TestTrue(TEXT("Linked import resolves against retained component"), B.Resolve(Linked, Value));
    TestEqual(TEXT("Retained existing gravity"), Value.Settings.Physics.Gravity, 980.0);
    TestTrue(TEXT("Plan replacement after merge"), B.PreviewImport(File, EBoingImportMode::Merge, Preview));
    auto Choices = TMap<FString, EBoingConflictChoice>();
    for (const auto& Conflict : Preview.Conflicts) Choices.Add(Conflict.IncomingId, EBoingConflictChoice::Replace);
    TestTrue(TEXT("Preview identifies the impacted linked demonstration"),
        Preview.Conflicts.ContainsByPredicate([&](const auto& Conflict) { return Conflict.ExistingId == Existing
            && Conflict.Dependents.Contains(TEXT("Studio")); }));
    TestTrue(TEXT("Replace keeps destination identity"), B.ApplyImport(Preview, Choices));
    TestTrue(TEXT("Replacement resolves"), B.Resolve(Linked, Value));
    TestEqual(TEXT("Replacement restores imported gravity"), Value.Settings.Physics.Gravity, 515.0);
    TestTrue(TEXT("Plan copies"), B.PreviewImport(File, EBoingImportMode::Merge, Preview));
    Choices.Reset();
    for (const auto& Conflict : Preview.Conflicts) Choices.Add(Conflict.IncomingId, EBoingConflictChoice::ImportAsNew);
    TestTrue(TEXT("Import New assigns fresh identities"), B.ApplyImport(Preview, Choices));
    const auto* Copied = B.Records.FindByPredicate([&](const auto& Item) { return Item.Id != Linked && !Item.Links.IsEmpty(); });
    if (!TestNotNull(TEXT("Copied linked record exists"), Copied)) return false;
    TestNotEqual(TEXT("Copied link is remapped"), Copied->Links.FindRef(TEXT("physics")), Existing);
    TestTrue(TEXT("Copied links resolve"), B.Resolve(Copied->Id, Value));
    TestEqual(TEXT("Copied graph restores intended values"), Value.Settings.Physics.Gravity, 515.0);
    TestNotEqual(TEXT("Merged user default also follows the copied ID"), B.DefaultId(TEXT("physics")), Default);
    TestTrue(TEXT("Preview before an intervening local change"), B.PreviewImport(File, EBoingImportMode::Restore, Preview));
    TestTrue(TEXT("Change local defaults after preview"), B.SetDefault(TEXT("physics"), Existing));
    TestFalse(TEXT("A stale preview cannot restore over intervening edits"), B.ApplyImport(Preview, {}));
    TestTrue(TEXT("Preview restore"), B.PreviewImport(File, EBoingImportMode::Restore, Preview));
    TestTrue(TEXT("Restore library only"), B.ApplyImport(Preview, {}));
    TestEqual(TEXT("Restore restores defaults"), B.DefaultId(TEXT("physics")), Default);
    TestEqual(TEXT("Restore leaves local working state alone"), B.Working.Settings.Physics.Gravity, 980.0);
    TestEqual(TEXT("Restore reproduces custom record count"), B.Records.Num(), A.Records.Num());
    TestTrue(TEXT("Working file is an independent preset bundle"), B.PreviewImport(WorkingFile, EBoingImportMode::Bundle, Preview));
    TestTrue(TEXT("Apply working snapshot bundle"), B.ApplyImport(Preview, {}));
    TestFalse(TEXT("Working file cannot restore a library"), B.PreviewImport(WorkingFile, EBoingImportMode::Restore, Preview));

    for (const FString& Path : {Source, Target, File, WorkingFile, Source + TEXT(".bak"), Target + TEXT(".bak")})
        IFileManager::Get().Delete(*Path, false, true, true);
    return true;
}
#endif
