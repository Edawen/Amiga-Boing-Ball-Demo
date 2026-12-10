// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Exercise the same preset transactions used by the F1 panel.
#include "BoingPresetLibrary.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingPresetTest, "Boing.Controls.PresetLibrary",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Verify identities, references, portable transactions and file recovery in an isolated directory. */
bool FBoingPresetTest::RunTest(const FString&)
{
    const FString Path = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Automation"),
        FGuid::NewGuid().ToString() + TEXT(".json"));
    const FString Legacy = Path + TEXT(".legacy");
    const FString Bundle = Path + TEXT(".export.json");
    const FString Other = Path + TEXT(".import");
    FBoingDemoSettings Options;
    Options.Physics.Gravity = 455;
    TestTrue(TEXT("Write legacy settings"), Options.Save(Legacy));
    FBoingPresetLibrary Library;
    Library.Open(Path, Legacy);
    TestEqual(TEXT("Migrated settings"), Library.Working.Settings.Physics.Gravity, 455.0);
    const FString Factory = FBoingPresetLibrary::FactoryId(TEXT("demonstration"));
    FBoingPresetValue Resolved;
    TestTrue(TEXT("Resolve Modern Original"), Library.Resolve(Factory, Resolved));
    TestEqual(TEXT("Factory gravity unaffected"), Resolved.Settings.Physics.Gravity, 980.0);
    TestFalse(TEXT("Factory cannot be renamed"), Library.Rename(Factory, TEXT("Changed")));
    TestFalse(TEXT("Factory cannot be removed"), Library.Remove(Factory));
    TestFalse(TEXT("Factory cannot be updated"), Library.Update(Factory, true));
    const FString FactoryCopy = Library.Duplicate(Factory, TEXT("Original copy"));
    TestFalse(TEXT("Factory can be duplicated"), FactoryCopy.IsEmpty());
    TestTrue(TEXT("Working default can be assigned"), Library.SetDefault(TEXT("demonstration"), FactoryCopy));
    TestTrue(TEXT("Unreferenced copy can be removed"), Library.Remove(FactoryCopy));
    TestEqual(TEXT("Deleting an unused default restores factory fallback"), Library.DefaultId(TEXT("demonstration")), Factory);
    const FString Physics = Library.Create(TEXT("physics"), TEXT("Lower gravity"));
    if (!TestFalse(TEXT("Create returns stable ID"), Physics.IsEmpty())) return false;
    FGuid LibraryId;
    TestTrue(TEXT("Stable GUID created"), FGuid::ParseExact(Physics, EGuidFormats::Digits, LibraryId));
    TestTrue(TEXT("Select custom physics default"), Library.SetDefault(TEXT("physics"), Physics));
    TestTrue(TEXT("Case-insensitive duplicate rejected"), Library.Create(TEXT("physics"), TEXT("LOWER GRAVITY")).IsEmpty());
    auto Links = FBoingPresetLibrary::FactoryLinks();
    Links.Add(TEXT("physics"), Physics);
    const FString Linked = Library.Create(TEXT("demonstration"), TEXT("Linked"), Links);
    const FString Snapshot = Library.Create(TEXT("demonstration"), TEXT("Snapshot"));
    TestFalse(TEXT("Referenced preset cannot be removed"), Library.Remove(Physics));
    TestFalse(TEXT("Referenced update without confirmation"), Library.Update(Physics, false));
    TestFalse(TEXT("Referenced rename requires confirmation"), Library.Rename(Physics, TEXT("Soft gravity")));
    TestTrue(TEXT("Rename leaves original ID valid"), Library.Rename(Physics, TEXT("Soft gravity"), true));
    auto Value = Library.Working;
    Value.Settings.Physics.Gravity = 711;
    Value.Settings.Audio.Master = 0.25;
    TestTrue(TEXT("Working state committed"), Library.SaveWorking(Value));
    TestTrue(TEXT("Physics component resolves on its own"), Library.Resolve(Physics, Resolved));
    TestEqual(TEXT("Loading physics preserves unrelated working audio"), Resolved.Settings.Audio.Master, 0.25);
    TestTrue(TEXT("Confirmed shared edit updates the reference"), Library.Update(Physics, true));
    TestTrue(TEXT("Linked demonstration resolves"), Library.Resolve(Linked, Resolved));
    TestEqual(TEXT("Linked uses new physics"), Resolved.Settings.Physics.Gravity, 711.0);
    TestTrue(TEXT("Snapshot resolves"), Library.Resolve(Snapshot, Resolved));
    TestEqual(TEXT("Snapshot retains old physics"), Resolved.Settings.Physics.Gravity, 455.0);
    TestTrue(TEXT("Export portable dependencies"), Library.Export(Linked, Bundle));
    TestFalse(TEXT("Existing export protected"), Library.Export(Linked, Bundle));
    FBoingPresetLibrary Import;
    Import.Open(Other, TEXT(""));
    TestTrue(TEXT("A missing library starts empty"), Import.Records.IsEmpty());
    FBoingImportPreview Plan;
    TestTrue(TEXT("Preview linked bundle"), Import.PreviewImport(Bundle, EBoingImportMode::Bundle, Plan));
    TestTrue(TEXT("Import linked bundle"), Import.ApplyImport(Plan, {}));
    TestTrue(TEXT("Imported closure resolves"), Import.Resolve(Linked, Resolved));
    const int32 Count = Import.Records.Num();
    TestTrue(TEXT("Preview conflicting bundle"), Import.PreviewImport(Bundle, EBoingImportMode::Bundle, Plan));
    TestFalse(TEXT("Reject conflict transaction"), Import.ApplyImport(Plan, {}));
    TestEqual(TEXT("No partial record added"), Import.Records.Num(), Count);
    TMap<FString, EBoingConflictChoice> Choices;
    for (const auto& Conflict : Plan.Conflicts) Choices.Add(Conflict.IncomingId, EBoingConflictChoice::ImportAsNew);
    TestTrue(TEXT("Copy import resolves conflicts"), Import.ApplyImport(Plan, Choices));
    TestEqual(TEXT("Both copied records added"), Import.Records.Num(), Count + 2);
    const auto* CopiedDemo = Import.Records.FindByPredicate([&](const auto& Item) {
        return Item.Category == TEXT("demonstration") && Item.Id != Linked;
    });
    if (!TestNotNull(TEXT("Copied demonstration exists"), CopiedDemo)) return false;
    TestNotEqual(TEXT("Copied demonstration links to the copied physics ID"), CopiedDemo->Links.FindRef(TEXT("physics")), Physics);
    TestTrue(TEXT("Copied link resolves"), Import.Resolve(CopiedDemo->Id, Resolved));
    FString Broken;
    TestTrue(TEXT("Read portable bundle"), FFileHelper::LoadFileToString(Broken, *Bundle));
    Broken.ReplaceInline(*Physics, TEXT("factory:room"));
    TestTrue(TEXT("Write invalid dependency bundle"), FFileHelper::SaveStringToFile(Broken, *Bundle));
    TestFalse(TEXT("Invalid dependency rejected transactionally"), Import.PreviewImport(Bundle, EBoingImportMode::Bundle, Plan));
    TestEqual(TEXT("Invalid bundle leaves records unchanged"), Import.Records.Num(), Count + 2);
    FBoingPresetLibrary Reloaded;
    Reloaded.Open(Path, TEXT(""));
    TestEqual(TEXT("JSON working round trip"), Reloaded.Working.Settings.Encode(), Library.Working.Settings.Encode());
    TestEqual(TEXT("Default round trip"), Reloaded.DefaultId(TEXT("physics")), Physics);
    TestTrue(TEXT("Another writer commits"), Library.Rename(Physics, TEXT("Another name"), true));
    TestFalse(TEXT("Stale writer is rejected"), Reloaded.Rename(Physics, TEXT("Lost update"), true));
    TestTrue(TEXT("Corrupt primary fixture"), FFileHelper::SaveStringToFile(TEXT("{broken"), *Path));
    Reloaded.Open(Path, TEXT(""));
    TestEqual(TEXT("Valid backup recovered"), Reloaded.Working.Settings.Physics.Gravity, 711.0);
    TestTrue(TEXT("Recovered library repairs the primary"), Reloaded.SaveWorking(Reloaded.Working));
    TestTrue(TEXT("Write unrecoverable primary fixture"), FFileHelper::SaveStringToFile(TEXT("{broken"), *Path));
    TestTrue(TEXT("Write unrecoverable backup fixture"), FFileHelper::SaveStringToFile(TEXT("{broken"), *(Path + TEXT(".bak"))));
    Reloaded.Open(Path, Legacy);
    TestFalse(TEXT("Unrecoverable existing files are protected"), Reloaded.SaveWorking({Options, false}));
    TestTrue(TEXT("No implicit overwrite of dirty edits"), FBoingPresetLibrary::NeedsConfirmation(true, false, false));
    TestFalse(TEXT("Explicit confirmation permits load"), FBoingPresetLibrary::NeedsConfirmation(true, true, true));
    for (const FString& File : {Path, Legacy, Bundle, Other, Path + TEXT(".bak"), Other + TEXT(".bak")})
        IFileManager::Get().Delete(*File, false, true, true);
    return true;
}
#endif
