// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Exercise production playlist validation, persistence, transfer and migration.
#include "BoingPresetLibrary.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"

namespace
{
/** Each test owns its fixture folder and removes it on all result paths. */
struct FPlaylistFixture
{
    FString Folder = FPaths::ProjectSavedDir() / TEXT("Automation") / FGuid::NewGuid().ToString();
    ~FPlaylistFixture() { IFileManager::Get().DeleteDirectory(*Folder, false, true); }

    /** Separate primary, archive and destination files into one owned folder. */
    FString File(const TCHAR* Name) const { return Folder / Name; }
};

/** Return a canonical entry ID independently of the referred demonstration. */
FString EntryId()
{
    return FGuid::NewGuid().ToString(EGuidFormats::Digits).ToLower();
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingPlaylistPersistenceTest, "Boing.Controls.PlaylistPersistence",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Exercise named playlist mutations, v7 migration, local preferences and recovery. */
bool FBoingPlaylistPersistenceTest::RunTest(const FString&)
{
    FPlaylistFixture Fixture;
    const FString File = Fixture.File(TEXT("library.json"));
    FBoingPresetLibrary Library;
    Library.Open(File, {});
    const FString FactoryId = FBoingPresetLibrary::FactoryId(TEXT("playlist"));
    FBoingPresetRecord Factory, Named;
    if (!TestTrue(TEXT("Factory playlist is valid"), Library.Find(FactoryId, Factory)
        && Library.ValidatePlaylist(Factory.Playlist))) return false;
    TestEqual(TEXT("Factory playlist has five entries"), Factory.Playlist.Entries.Num(), 5);
    TestFalse(TEXT("Factory playlist cannot be deleted"), Library.Remove(FactoryId));
    TestFalse(TEXT("Factory playlist cannot be changed"), Library.UpdatePlaylist(FactoryId, Factory.Playlist));
    TestFalse(TEXT("Factory playlist cannot be renamed"), Library.Rename(FactoryId, TEXT("Rename")));

    auto Working = Library.Working;
    Working.Settings.Speed = 0.5;
    TestTrue(TEXT("Save ordinary preferences"), Library.SaveWorking(Working));
    const FString Demo = Library.Create(TEXT("demonstration"), TEXT("Old custom scene"));
    if (!TestFalse(TEXT("Custom scene saved"), Demo.IsEmpty())) return false;
    TestTrue(TEXT("Custom scene is default"), Library.SetDefault(TEXT("demonstration"), Demo));
    FString Text;
    TSharedPtr<FJsonObject> V7;
    const bool bRead = FFileHelper::LoadFileToString(Text, *File)
        && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), V7);
    if (!TestTrue(TEXT("Read equivalent v7 fixture source"), bRead && V7.IsValid())) return false;
    V7->RemoveField(TEXT("screensaver"));
    V7->SetNumberField(TEXT("version"), 7);
    Text.Reset();
    if (!TestTrue(TEXT("Write v7 fixture"),
        FJsonSerializer::Serialize(V7.ToSharedRef(), TJsonWriterFactory<>::Create(&Text))
        && FFileHelper::SaveStringToFile(Text, *File))) return false;
    Library.Open(File, {});
    TestTrue(TEXT("v7 preserves IDs and working values"),
        Library.DefaultId(TEXT("demonstration")) == Demo && Library.Working.Settings.Speed == 0.5);
    TestTrue(TEXT("v7 gets safe defaults"), Library.GetScreensaver() == FBoingScreensaverPreferences{});
    const FString Id = Library.Duplicate(FactoryId, TEXT("My showcase"));
    if (!TestFalse(TEXT("Duplicate protected playlist"), Id.IsEmpty())) return false;
    auto Edited = Factory.Playlist;
    Edited.Entries.Swap(0, 1);
    Edited.Entries[0].DemonstrationId = Demo;
    Edited.Entries[0].DurationSeconds = 42;
    Edited.Entries.Add({EntryId(), Demo, {}});
    Edited.bShuffle = true;
    Edited.bRepeat = false;
    TestTrue(TEXT("Save reordered and duplicated entries"), Library.UpdatePlaylist(Id, Edited));
    TestTrue(TEXT("Set named playlist as default"), Library.SetDefault(TEXT("playlist"), Id));
    auto Preferences = Library.GetScreensaver();
    Preferences.bAutomatic = true;
    Preferences.IdleSeconds = 90;
    Preferences.Audio = EBoingScreensaverAudio::Reduced;
    Preferences.PlaylistId = Id;
    Preferences.Display.FrameLimit = 45;
    TestTrue(TEXT("Persist preferences atomically with the library"), Library.SaveScreensaver(Preferences));
    auto InvalidPreferences = Preferences;
    InvalidPreferences.IdleSeconds = 0;
    TestFalse(TEXT("Idle timeout below the minimum is rejected"), Library.SaveScreensaver(InvalidPreferences));
    InvalidPreferences = Preferences;
    InvalidPreferences.DemonstrationId = Demo;
    TestFalse(TEXT("An ambiguous source is rejected"), Library.SaveScreensaver(InvalidPreferences));
    InvalidPreferences = Preferences;
    InvalidPreferences.PlaylistId = Demo;
    TestFalse(TEXT("Source must resolve to the specified category"), Library.SaveScreensaver(InvalidPreferences));
    TestFalse(TEXT("Cannot remove a demonstration referenced by a playlist"), Library.Remove(Demo));
    TestFalse(TEXT("Cannot remove the selected playlist before changing preferences"), Library.Remove(Id));
    auto Invalid = Edited;
    Invalid.Entries[0].DemonstrationId = FactoryId;
    TestFalse(TEXT("Wrong-category dependency fails"), Library.UpdatePlaylist(Id, Invalid));
    Invalid = Edited;
    Invalid.Entries[1].Id = Invalid.Entries[0].Id;
    TestFalse(TEXT("Repeated entry IDs fail atomically"), Library.UpdatePlaylist(Id, Invalid));
    Invalid = Edited;
    Invalid.Entries[0].DemonstrationId = EntryId();
    TestFalse(TEXT("Missing demonstration fails"), Library.UpdatePlaylist(Id, Invalid));
    Library.Open(File, {});
    TestTrue(TEXT("Round trip includes ordered entries, timings, flags and dependencies"),
        Library.Find(Id, Named) && Named.Playlist == Edited);
    TestTrue(TEXT("Round trip includes local policy and independent defaults"), Library.GetScreensaver() == Preferences
        && Library.DefaultId(TEXT("playlist")) == Id && Library.DefaultId(TEXT("demonstration")) == Demo);
    TestTrue(TEXT("Confirm next save leaves recoverable playlist and policy"), Library.SaveScreensaver(Preferences));
    FFileHelper::SaveStringToFile(TEXT("{"), *File);
    Library.Open(File, {});
    TestTrue(TEXT("Corrupted primary recovers the playlist, policy and default from backup"), Library.Find(Id, Named)
        && Named.Playlist == Edited && Library.GetScreensaver() == Preferences && Library.DefaultId(TEXT("playlist")) == Id);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingPlaylistTransferTest, "Boing.Controls.PlaylistTransfer",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Prove production closure traversal, conflict preview, remapping and whole-library restore. */
bool FBoingPlaylistTransferTest::RunTest(const FString&)
{
    FPlaylistFixture Fixture;
    FBoingPresetLibrary Source, Destination;
    Source.Open(Fixture.File(TEXT("source.json")), {});
    Destination.Open(Fixture.File(TEXT("destination.json")), {});
    const FString Camera = Source.Create(TEXT("camera"), TEXT("Referenced camera"));
    auto Links = FBoingPresetLibrary::FactoryLinks();
    Links[TEXT("camera")] = Camera;
    const FString Demo = Source.Create(TEXT("demonstration"), TEXT("An evening display"), Links);
    FBoingPlaylist Contents;
    Contents.Entries.Add({EntryId(), Demo, {}});
    const FString Playlist = Source.CreatePlaylist(TEXT("An evening playlist"), Contents);
    if (!TestFalse(TEXT("Named playlist with nested dependency created"), Playlist.IsEmpty())) return false;
    TestTrue(TEXT("Playlist default saved"), Source.SetDefault(TEXT("playlist"), Playlist));
    const FString Existing = Destination.Create(TEXT("demonstration"), TEXT("An evening display"));
    FBoingPlaylist Local = Contents;
    Local.Entries[0].DemonstrationId = Existing;
    const FString LocalPlaylist = Destination.CreatePlaylist(TEXT("Local evening playlist"), Local);
    if (!TestFalse(TEXT("Local dependent playlist created"), LocalPlaylist.IsEmpty())) return false;
    const FString Bundle = Fixture.File(TEXT("playlist.bundle.json"));
    const FString Whole = Fixture.File(TEXT("library.export.json"));
    if (!TestTrue(TEXT("Write portable playlist and whole library"), Source.Export(Playlist, Bundle)
        && Source.ExportLibrary(Whole))) return false;
    FBoingImportPreview Preview;
    if (!TestTrue(TEXT("Preview includes nested dependencies and affected playlists"),
        Destination.PreviewImport(Bundle, EBoingImportMode::Bundle, Preview)
        && Preview.IncomingCount == 3 && Preview.Conflicts.Num() == 1
        && Preview.Conflicts[0].Dependents.Contains(TEXT("Local evening playlist")))) return false;
    TestFalse(TEXT("Cancel leaves the library unchanged"),
        Destination.ApplyImport(Preview, {{Demo, EBoingConflictChoice::Cancel}}));
    TestEqual(TEXT("No imported records after cancel"), Destination.Records.Num(), 2);
    TestTrue(TEXT("Import demo under a fresh ID and remap incoming playlist entry"),
        Destination.ApplyImport(Preview, {{Demo, EBoingConflictChoice::ImportAsNew}}));
    FBoingPresetRecord Imported, Kept, Remapped;
    if (!TestTrue(TEXT("Incoming and local records resolve"), Destination.Find(Playlist, Imported)
        && Destination.Find(LocalPlaylist, Kept))) return false;
    TestTrue(TEXT("Only incoming demonstration references remap and entry ID remains stable"),
        Imported.Playlist.Entries[0].DemonstrationId != Existing
        && Imported.Playlist.Entries[0].DemonstrationId != Demo
        && Imported.Playlist.Entries[0].Id == Contents.Entries[0].Id
        && Kept.Playlist == Local
        && Destination.Find(Imported.Playlist.Entries[0].DemonstrationId, Remapped)
        && Remapped.Links.FindRef(TEXT("camera")) == Camera);

    FBoingPresetLibrary KeepDestination;
    KeepDestination.Open(Fixture.File(TEXT("keep.json")), {});
    const FString KeepId = KeepDestination.Create(TEXT("demonstration"), TEXT("An evening display"));
    TestTrue(TEXT("Keep Existing targets the chosen destination demonstration"),
        !KeepId.IsEmpty() && KeepDestination.PreviewImport(Bundle, EBoingImportMode::Bundle, Preview)
        && KeepDestination.ApplyImport(Preview, {{Demo, EBoingConflictChoice::KeepExisting}})
        && KeepDestination.Find(Playlist, Imported)
        && Imported.Playlist.Entries[0].DemonstrationId == KeepId);
    TestTrue(TEXT("Replace retains that destination ID and applies incoming component links"),
        KeepDestination.PreviewImport(Bundle, EBoingImportMode::Bundle, Preview)
        && KeepDestination.ApplyImport(Preview, {{Demo, EBoingConflictChoice::Replace},
            {Playlist, EBoingConflictChoice::KeepExisting}, {Camera, EBoingConflictChoice::KeepExisting}})
        && KeepDestination.Find(KeepId, Remapped) && Remapped.Links.FindRef(TEXT("camera")) == Camera
        && KeepDestination.Find(Playlist, Imported) && Imported.Playlist.Entries[0].DemonstrationId == KeepId);

    auto Preferences = Destination.GetScreensaver();
    Preferences.bAutomatic = true;
    Preferences.PlaylistId = LocalPlaylist;
    TestTrue(TEXT("Choose a local-only screensaver source"), Destination.SaveScreensaver(Preferences));
    TestTrue(TEXT("Whole-library restore preserves default and selects safe recovery for missing local source"),
        Destination.PreviewImport(Whole, EBoingImportMode::Restore, Preview)
        && Destination.ApplyImport(Preview, {})
        && Destination.DefaultId(TEXT("playlist")) == Playlist
        && Destination.Find(Playlist, Imported) && Imported.Playlist == Contents
        && !Destination.GetScreensaver().bAutomatic && Destination.GetScreensaver().PlaylistId.IsEmpty());
    return true;
}
#endif
