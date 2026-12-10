// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Native value types and transaction boundary for the Boing preset library.
#pragma once

#include "BoingDemoSettings.h"
#include "BoingDisplay.h"
#include "BoingBallSet.h"
#include "BoingCameraProfile.h"
#include "BoingSceneDefinition.h"
#include "BoingScreensaverTypes.h"
#include "BoingVisualization.h"

class FJsonObject;

/** The editable demonstration values and self-contained rows the runtime can apply. */
struct FBoingPresetValue
{
    FBoingDemoSettings Settings;
    bool bWide = false; // Compatibility with schemas 1?4 and historical callers.
    FBoingCameraProfile Camera;
    FBoingVisualizationProfile Visualization;
    Boing::AudioProfile AudioProfile;
    FBoingDisplayProfile Display;

    /** Map legacy wide-only callers to the authored Wide profile. */
    FBoingCameraProfile EffectiveCamera() const
    {
        auto Result = Camera;
        if (bWide && Result.Mode == EBoingCameraMode::Original)
            Result.Mode = EBoingCameraMode::Wide;
        return Result;
    }
    /** Compose the display aspect for projection without modifying the selected camera preset. */
    FBoingCameraProfile EffectivePresentationCamera() const
    {
        auto Result = EffectiveCamera();
        if (Display.Aspect != EBoingDisplayAspect::Inherit)
            Result.bFourThree = Display.Aspect == EBoingDisplayAspect::ClassicFourThree;
        return Result;
    }
    FBoingBallDefinition Ball;
    FBoingBallMaterial Material;
    FBoingBallSet BallSet;
    TArray<FBoingResolvedBall> ResolvedBalls;
    FBoingRoomDefinition Room;
    FBoingRoomMaterial RoomMaterial;
    TArray<FBoingRoomMaterial> Surfaces {FBoingRoomMaterial{}, FBoingRoomMaterial{}, FBoingRoomMaterial{}, FBoingRoomMaterial{}, FBoingRoomMaterial{}};
    FBoingLighting Lighting;
};

/** An independently identified component or complete demonstration. */
struct FBoingPresetRecord
{
    FString Id;
    FString Category;
    FString Name;
    FBoingPresetValue Value;
    TMap<FString, FString> Links;
    FBoingPlaylist Playlist = {}; // Used exclusively by playlist records.
};

/** Bundle imports one closure. Merge and Restore consume a complete library. */
enum class EBoingImportMode { Bundle, Merge, Restore };

/** A choice belongs to one incoming ID. Cancel aborts the entire transaction. */
enum class EBoingConflictChoice { KeepExisting, Replace, ImportAsNew, Cancel };

/** Identity collision and the local demonstrations that can observe a replacement. */
struct FBoingImportConflict
{
    FString IncomingId, ExistingId, IncomingName, ExistingName, Category;
    TArray<FString> Dependents;
    bool bCanUseExisting = false;
};

/** An inspected, immutable source document bound to the local library at preview time. */
struct FBoingImportPreview
{
    EBoingImportMode Mode = EBoingImportMode::Bundle;
    int32 IncomingCount = 0;
    int32 ExistingCount = 0;
    TArray<FBoingImportConflict> Conflicts;

private:
    friend class FBoingPresetLibrary;
    EBoingImportMode InspectedMode = EBoingImportMode::Bundle;
    FString Source, Local, Destination;
};

/** Per-world library. Public mutations commit a fully validated replacement or leave state intact. */
class FBoingPresetLibrary
{
public:
    /** Current applied values, separate from every saved preset. */
    FBoingPresetValue Working;
    /** User records only. Factory records are synthesized by Find. */
    TArray<FBoingPresetRecord> Records;
    /** Reason the last operation was rejected or recovery notice from Open. */
    FString Message;

    /** Reserve stable factory IDs outside the user GUID namespace. */
    static FString FactoryId(const FString& Category);
    /** List protected records for this category, in display order. */
    static TArray<FString> FactoryIds(const FString& Category);
    /** Categories in the document schema, including reserved future values. */
    static const TArray<FString>& Categories();
    /** Categories the current demonstration can apply. */
    static const TArray<FString>& RuntimeCategories();
    /** Resolve a library path beside the existing settings. */
    static FString UserPath();
    /** Require confirmation when load would discard typed or applied changes. */
    static bool NeedsConfirmation(bool bDraft, bool bChanged, bool bConfirmed);

    /** Open the current library, recover its backup, or import legacy settings once. */
    void Open(const FString& File, const FString& Legacy);
    /** Persist a new working value without changing any named preset. */
    bool SaveWorking(const FBoingPresetValue& Value);
    /** Read local preferences, outside the active demonstration and portable bundles. */
    const FBoingScreensaverPreferences& GetScreensaver() const { return Screensaver; }
    /** Persist validated local screensaver preferences through the library transaction. */
    bool SaveScreensaver(const FBoingScreensaverPreferences& Value);
    /** Create a reusable playlist and validate all referenced demonstrations. */
    FString CreatePlaylist(const FString& Name, const FBoingPlaylist& Value);
    /** Replace a named custom playlist without altering its stable record ID. */
    bool UpdatePlaylist(const FString& Id, const FBoingPlaylist& Value);
    /** Validate both playlist content and references into the current library. */
    bool ValidatePlaylist(const FBoingPlaylist& Value) const;
    /** Validate and prepare the complete applied value without changing the library. */
    bool PrepareWorking(FBoingPresetValue& Value) const;
    /** Resolve named and embedded instances. An empty set selects the single-ball path. */
    /** Resolve a Ball-level audio reference into an effective snapshot for playback. */
    bool ResolveBallAudio(FBoingBallDefinition& Ball) const;
    bool ResolveBallSet(const FBoingBallSet& Set, TArray<FBoingResolvedBall>& Out,
        const FVector& RoomSize = FVector(1219.2)) const;
    /** Resolve named surface materials without mutating the candidate on failure. */
    bool ResolveRoom(FBoingPresetValue& Value) const;
    /** Find a custom or protected factory record by stable ID. */
    bool Find(const FString& Id, FBoingPresetRecord& Out) const;
    /** Read the selected default with factory fallback. */
    FString DefaultId(const FString& Category) const;
    /** Assign a validated default of the same category. */
    bool SetDefault(const FString& Category, const FString& Id);
    /** Compose values into the current working state without committing them. */
    bool Resolve(const FString& Id, FBoingPresetValue& Out) const;
    /** Count Ball records and linked demonstrations dependent on this preset. */
    int32 References(const FString& Id) const;
    /** Report named dependents across the complete typed dependency graph. */
    TArray<FString> Dependents(const FString& Id) const;
    /** Build explicit starting selections using protected factories, independent of user defaults. */
    static TMap<FString, FString> FactoryLinks();
    /** Identify explicitly selected components whose effective values differ from working. */
    TArray<FString> DifferentComponents(const TMap<FString, FString>& Links) const;
    /** Save working values or compose a demonstration with explicitly selected component IDs. */
    FString Create(const FString& Category, const FString& Name, const TMap<FString, FString>& Links = {});
    /** Reassign a linked demonstration without editing its components or local settings. */
    bool EditLinks(const FString& Id, const TMap<FString, FString>& Links);
    /** Save only the settings owned locally by a linked demonstration. */
    bool UpdateLinkedSettings(const FString& Id);
    /** Freeze the effective values of the selected linked record and sever its links. */
    bool MakeIndependent(const FString& Id);
    /** Copy an existing record under a fresh ID and name. */
    FString Duplicate(const FString& Id, const FString& Name);
    /** Replace a custom record's value from the working configuration. */
    bool Update(const FString& Id, bool bConfirmShared);
    /** Change only a custom record's display name. */
    bool Rename(const FString& Id, const FString& Name, bool bConfirmShared = false);
    /** Remove an unreferenced custom record and fall back from a deleted default. */
    bool Remove(const FString& Id);
    /** Export a record plus its custom dependency closure to a new path. */
    bool Export(const FString& Id, const FString& File);
    /** Export custom records and defaults without including the local working state. */
    bool ExportLibrary(const FString& File);
    /** Export the local working state as one independent portable demonstration. */
    bool ExportWorking(const FString& File);
    /** Inspect the document and describe every conflict, without writing the library. */
    bool PreviewImport(const FString& File, EBoingImportMode Mode, FBoingImportPreview& Out);
    /** Apply all decisions as one validated transaction against the inspected revision. */
    bool ApplyImport(const FBoingImportPreview& Preview, const TMap<FString, EBoingConflictChoice>& Choices);

private:
    /** Decode known library or bundle schema and validate the complete graph. */
    bool Decode(const FString& Text, bool bBundle, bool bPortableLibrary = false);
    /** Persist current candidate state against the observed previous primary. */
    bool Commit(FBoingPresetLibrary&& Candidate);
    /** Validate structure and references after a complete candidate is assembled. */
    bool Validate() const;
    /** Capture feedback and let callers propagate a failed transaction. */
    bool Fail(const TCHAR* Reason);
    /** Add a custom record only if the entire proposed library remains valid. */
    FString Add(FBoingPresetRecord Record, const FString& Name);
    /** Encode the complete document or one export closure. */
    FString Encode(const FString& Selected = FString(), bool bPortableLibrary = false) const;
    /** Publish an export to an unused path with the existing atomic file policy. */
    bool PublishExport(const FString& File, const FString& Document);
    /** Compose complete linked values using the category's existing projection function. */
    bool Compose(const TMap<FString, FString>& Links, FBoingPresetValue& Value) const;
    /** Compute the preview and candidate destination identity from the same rules used on commit. */
    FBoingImportConflict ConflictFor(const FBoingPresetRecord& Incoming) const;
    /** Select just one category's fields without replacing unrelated settings. */
    void ApplyComponent(const FBoingPresetRecord& Record, FBoingPresetValue& Value) const;
    /** Expand a record to its entire portable dependency closure. */
    TSet<FString> ClosureFor(const FString& Id) const;

    /** Reject named balls that would silently substitute a stored appearance for an edited one. */
    bool WorkingMaterialIsNamed() const;

    /** Verify a nullable preference reference names a record of the expected category. */
    bool HasSelection(const FString& Id, const TCHAR* Category) const;

    FBoingScreensaverPreferences Screensaver;
    TMap<FString, FString> Defaults;
    FString Path;
    FString Observed;
    bool bPresent = false;
    bool bReadable = false;
    bool bProtected = false;
};
