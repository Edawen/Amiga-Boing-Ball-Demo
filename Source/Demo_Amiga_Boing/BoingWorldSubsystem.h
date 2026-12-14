// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Runtime bridge from the analytical simulation to the existing Boing level.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "BoingDemoSettings.h"
#include "BoingPresetLibrary.h"
#include "BoingRendering.h"
#include "BoingMultiPlayback.h"
#include "BoingCustomScene.h"
#include "BoingVisualization.h"
#include "BoingBenchmark.h"
#include "BoingDisplay.h"
#include "BoingScreenshot.h"
#include "BoingScreensaverPolicy.h"
#include "BoingWorldSubsystem.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMeshComponent;
class ACameraActor;
class AStaticMeshActor;
class FBoingControls;
class FBoingAudioPlayback;

/** Owns one simulation per playing Boing world and presents its pose on the authored mesh. */
UCLASS(Config=Game)
class UBoingWorldSubsystem final : public UTickableWorldSubsystem
{
    GENERATED_BODY()

public:
    /** Bind live actors and write the initial pose at the start of play. */
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;

    /** Log the final session sample and release the live mesh reference. */
    virtual void OnWorldEndPlay(UWorld& InWorld) override;

    /** Advance the simulation once for each rendered world frame. */
    virtual void Tick(float DeltaTime) override;

    /** Tick only while a live Boing mesh is bound. */
    virtual bool IsTickable() const override;

    /** Name the bridge's update in Unreal profiling. */
    virtual TStatId GetStatId() const override;

    /** Return current persistent preferences for the interface. */
    const FBoingDemoSettings& GetPreferences() const { return Preferences; }
    /** Commit valid preferences, optionally resetting the physics run. */
    bool ApplyPreferences(const FBoingDemoSettings& Value, bool bReset, TOptional<bool> Wide = {});
    /** Validate a complete preset before saving or changing the running world. */
    bool ApplyConfiguration(const FBoingPresetValue& Value, bool bReset, bool bReapplyCamera = false);
    /** Preview the appearance without saving a draft or touching the simulation. */
    bool PreviewAppearance(const FBoingBallMaterial& Value);
    /** Preview room surfaces and lighting only; structure remains at its applied dimensions. */
    bool PreviewScene(FBoingPresetValue Value);
    /** Revert the world to the applied room surfaces and lighting. */
    void DiscardScenePreview();
    /** Resolve and apply a named preset for runtime verification. */
    UFUNCTION(BlueprintCallable, Category="Boing")
    bool ApplyScenePreset(const FString& PresetId);
    /** Export current effective values using the same portable snapshot operation as the controls. */
    UFUNCTION(BlueprintCallable, Category="Boing")
    bool ExportWorkingDemonstration(const FString& Path);
    /** Access the world-owned preset document from the local controls. */
    FBoingPresetLibrary& GetPresets() { return Presets; }
    /** Toggle playback without pausing Unreal's viewport or Slate. */
    UFUNCTION(BlueprintCallable, Category="Boing")
    void TogglePlayback();
    /** Return true when demonstration playback is paused. */
    UFUNCTION(BlueprintPure, Category="Boing")
    bool IsPlaybackPaused() const;
    /** Restart the run using saved physics settings. */
    UFUNCTION(BlueprintCallable, Category="Boing")
    bool ResetPlayback();
    /** Present exactly one fixed step while paused. */
    UFUNCTION(BlueprintCallable, Category="Boing")
    bool StepPlayback();
    /** Play the floor sample through current audio preferences without advancing physics. */
    UFUNCTION(BlueprintCallable, Category="Boing")
    bool TestAudio();
    /** Preview one of the five supported analytical impact channels. */
    bool TestImpactAudio(Boing::AudioImpact Impact);
    /** Select the authored framing or a wider version of the same view. */
    UFUNCTION(BlueprintCallable, Category="Boing")
    bool SetWideView(bool bEnabled);
    /** Report whether the current camera has the additional retreat. */
    bool IsWideView() const { return bWideView; }
    /** Return the current view, including unsaved mouse gestures. */
    const FBoingCameraProfile& GetLiveCamera() const { return LiveCamera; }
    /** Route a captured viewport pointer delta to the current advanced camera. */
    bool MoveCamera(EBoingCameraGesture Gesture, double X, double Y);
    /** Read the active camera transform for live verification. */
    UFUNCTION(BlueprintPure, Category="Boing")
    FTransform GetDemonstrationView() const;
    /** Read a low-frequency local diagnostic summary. */
    FText GetDiagnostics() const;
    /** Return the currently applied presentation-only profile. */
    const FBoingVisualizationProfile& GetVisualization() const { return VisualizationProfile; }
    /** Apply a validated profile after the owning preset transaction succeeds. */
    void SetVisualization(const FBoingVisualizationProfile& Value);
    /** List current stable selection IDs and their display names. */
    TArray<TPair<FString, FString>> GetVisualizationBalls() const;
    /** Read the cached educational summary without sampling the simulator. */
    UFUNCTION(BlueprintPure, Category="Boing|Visualization")
    FText GetPhysicsTelemetry() const;
    /** Clear only educational history, not physics or audio. */
    UFUNCTION(BlueprintCallable, Category="Boing|Visualization")
    void ClearVisualizationHistory();
    /** Measure the number of currently recorded positions for qualification. */
    UFUNCTION(BlueprintPure, Category="Boing|Visualization")
    int32 GetVisualizationHistorySamples() const;
    /** Report actual reserved sample and marker storage bytes for qualification. */
    UFUNCTION(BlueprintPure, Category="Boing|Visualization")
    int64 GetVisualizationHistoryBytes() const;
    /** Report the retained analytical collision count for qualification. */
    UFUNCTION(BlueprintPure, Category="Boing|Visualization")
    int32 GetVisualizationContactCount() const;
    /** Return simulation time for live verification. */
    UFUNCTION(BlueprintPure, Category="Boing")
    double GetSimulationSeconds() const;
    /** Report the most recent scheduled simulation update time for qualification. */
    UFUNCTION(BlueprintPure, Category="Boing")
    double GetLastPlaybackMicroseconds() const { return LastPlaybackMicroseconds; }
    /** Resolve and apply a named Ball Set after the caller has confirmed any pending edits. */
    UFUNCTION(BlueprintCallable, Category="Boing")
    bool ApplyBallSetPreset(const FString& PresetId);
    /** Count visible presentation spheres for runtime diagnostics. */
    UFUNCTION(BlueprintPure, Category="Boing")
    int32 GetActiveBallCount() const { return MultiBalls.IsEmpty() ? (Ball.IsValid() ? 1 : 0) : MultiBalls.Num(); }
    /** Start a controlled benchmark after the interface has checked its drafts. */
    bool StartBenchmark(EBoingBenchmarkProfile Profile, double Seconds, bool bFixed, const FString& Name, FString& Error);
    /** Cancel sampling and restore the complete pre-trial state. */
    void CancelBenchmark();
    /** Read completed results and cached progress. */
    const FBoingBenchmark& GetBenchmark() const { return Benchmark; }
    /** Request an ordinary game viewport PNG independent of editor automation. */
    bool CaptureScreenshot(const FBoingScreenshotOptions& Options, const FString& Name, FString& Error);
    /** Expose request completion and error status to the local controls. */
    const FBoingScreenshot& GetScreenshot() const { return Screenshot; }
    /** Start a display-only edit through the complete scene transaction. */
    bool ApplyDisplay(const FBoingDisplayProfile& Profile);
    /** Accept the preview and commit the staged configuration. */
    bool KeepDisplay();
    /** Restore the previous display request without persisting draft settings. */
    void RevertDisplay();
    /** Read confirmation deadline and machine-specific mode feedback. */
    const FBoingDisplaySession& GetDisplay() const { return Display; }

    /** Enter a temporary demonstration mode after validating its playlist and current UI state. */
    bool StartScreensaver(bool bAutomatic = false);
    /** Dismiss the mode and restore the ordinary game, including the exact previous simulation. */
    UFUNCTION(BlueprintCallable, Category="Boing|Screensaver")
    bool StopScreensaver();
    /** Read the active temporary presentation mode. */
    UFUNCTION(BlueprintPure, Category="Boing|Screensaver")
    bool IsScreensaverActive() const { return Screensaver.IsActive(); }
    /** Route viewport-local input before the normal shortcut and camera handlers. */
    bool WantsScreensaverInput() const { return IsScreensaverActive() || Presets.GetScreensaver().bAutomatic; }
    bool HandleScreensaverInput(EBoingScreensaverInput Input, FVector2D Pointer = {});
    /** Start bounded live qualification without saving playlist edits. */
    UFUNCTION(BlueprintCallable, Category="Boing|Screensaver")
    bool StartScreensaverForVerification(const FString& PlaylistId, double IntervalSeconds);

protected:
    /** Restrict creation to gameplay worlds, including PIE. */
    virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;

private:
    /** Mutable configuration is saved only by the normal (non-benchmark) path. */
    bool ApplyConfigurationInternal(const FBoingPresetValue& Value, bool bReset, bool bReapplyCamera,
        bool bTemporary, bool bConfirmedDisplay);
    /** Prepare the next trial without writing user settings or creating capture files. */
    void PrepareBenchmarkTrial();
    /** Sample only while an integrated benchmark is active. */
    void UpdateBenchmark();
    /** Read counters and the most recent playback update timing. */
    FBoingBenchmarkCounters BenchmarkCounters() const;
    /** Restore analytical pose, camera, settings, and educational observations from the checkpoint. */
    void RestoreBenchmark();

    /** The checkpoint owns simulation copies for exact restoration, including backlog and pause. */
    struct FRuntimeCheckpoint
    {
        FBoingPresetValue Working;
        Boing::Playback Single;
        Boing::MultiPlayback Multiple;
        FBoingCameraProfile Camera;
        TUniquePtr<FBoingVisualization> History;
        FText Diagnostics;
        double SampleDeadline = 0;
        double PresentationError = 0;
        uint64 Samples = 0;
        uint64 Outside = 0;
        uint64 Overlaps = 0;
    };
    /** Save ordinary runtime state for a temporary tool. */
    FRuntimeCheckpoint CaptureRuntime();
    /** Reinstall the validated ordinary scene and exact saved analytical state. */
    bool RestoreRuntime(FRuntimeCheckpoint& Checkpoint);
    struct FBenchmarkCheckpoint : FRuntimeCheckpoint
    {
        EBoingBenchmarkProfile Profile = EBoingBenchmarkProfile::Quick;
        FString Demonstration;
        bool bFixed = false;
    };
    TUniquePtr<FBenchmarkCheckpoint> BeforeBenchmark;

    /** Preserve runtime and physical display ownership across playlist scenes. */
    struct FScreensaverCheckpoint
    {
        FRuntimeCheckpoint Runtime;
        FBoingDisplayProfile Display;
        bool bPanel = false;
        bool bCursor = false;
    };
    FBoingScreensaverPolicy Screensaver;
    TOptional<FScreensaverCheckpoint> BeforeScreensaver;
    FBoingScreensaverPreferences ScreensaverPresentation;
    FBoingDisplayProfile OrdinaryDisplayBeforePreview;
    bool bScreensaverDisplayPreview = false;
    bool bScreensaverRecovery = false;
    bool bBootScreensaverQualification = false;
    bool bScreenQualification = false;
    double NextIdleCheck = 0;
    double NextQualificationActivation = 0;

    /** Validate, then stage or begin an activation with temporary policy. */
    bool PrepareScreensaver(FBoingScreensaverPreferences Preferences, TOptional<FBoingPlaylist> Playlist, bool bAutomatic);
    /** Apply the complete scene only after resolving and validating its dependencies. */
    bool LoadScreensaverDemonstration(const FString& Id);
    /** Schedule idle checks and active playlist transitions. */
    void UpdateScreensaver();
    /** Finish a temporary native-display preview without saving it as an ordinary preset. */
    bool KeepScreensaverDisplay();
    TOptional<FBoingPlaylist> PreviewPlaylist;
    /** Accumulate counters from the scene being replaced for opt-in runtime qualification. */
    void AccumulateScreensaverEvidence();
    /** Emit explicitly requested development samples outside the normal workload. */
    void ReportScreensaverEvidence(const TCHAR* Phase) const;
    struct FScreensaverEvidence
    {
        double Started = 0, Next = 0, Seconds = 0, Dropped = 0;
        uint64 Completed = 0, Failed = 0, Outside = 0, Overlap = 0, Limits = 0;
#if !UE_BUILD_SHIPPING
        // Each pair increments both participating balls' counters.
        uint64 PairParticipants = 0, RejectedSteps = 0, RejectedFrames = 0;
#endif
        std::array<uint64, 6> Impacts{};
        FString Demo;
    } ScreenEvidence;

    FBoingBenchmark Benchmark;
    FIntPoint BenchmarkViewportSize = FIntPoint::ZeroValue;
    FBoingScreenshot Screenshot;
    FBoingDisplaySession Display;
    TOptional<FBoingPresetValue> PendingDisplay;
    bool bPendingDisplayReset = false;
    bool bPendingDisplayCamera = false;

    /** Transient sphere and its per-ball authored orientation and physical radius. */
    struct FPresentedBall
    {
        uint64 Id;
        TWeakObjectPtr<AStaticMeshActor> Actor;
        FQuat Orientation;
        double Radius;
    };

    /** Build a scratch solver and hidden presentations before the preset can commit. */
    bool StageMulti(const FBoingPresetValue& Value, Boing::MultiPlayback& Playback, TArray<FPresentedBall>& Staging);
    /** Destroy only the transient actors owned by the supplied world-local set. */
    static void DestroyBalls(TArray<FPresentedBall>& Balls);
    /** Install the prepared set and hide or restore the original presentation. */
    void ActivateMulti(Boing::MultiPlayback&& Playback, TArray<FPresentedBall>&& Staging);
    /** Present the current committed multi-ball transaction. */
    void ApplyMultiPose();
    /** Apply the renderer flags appropriate to the current set. */
    void ApplyMultiRendering();
    /** Report independently measured bounds, overlaps, impacts and recovery counters. */
    void ReportMultiSample(const TCHAR* Phase) const;
    /** Draw from the current solver, optionally ingesting a batch of newly committed events. */
    void ObserveVisualization(bool bNewContacts);
    /** Record actual bounded overlay state at existing qualification sample intervals. */
    void ReportVisualization() const;

    /** Present position and rotation without a second collision solver. */
    void ApplyPose(UStaticMeshComponent& Mesh);

    /** Send the rendered transform to the floor without advancing the solver. */
    void UpdateFloorReflection(const UStaticMeshComponent& Mesh) const;

    /** Record elapsed time, accumulated contacts and the current pose in the Unreal log. */
    void ReportSample(const TCHAR* Phase) const;

    UPROPERTY(Config)
    FVector RoomSize = FVector(1219.2, 1219.2, 1219.2);

    UPROPERTY(Config)
    double BallRadius = 121.92;

    UPROPERTY(Config)
    double Gravity = 980.0;

    UPROPERTY(Config)
    FVector InitialPosition = FVector(0, 0, 400);

    UPROPERTY(Config)
    FVector InitialVelocity = FVector(400, 220, 1200);

    UPROPERTY(Config)
    double Restitution = 1.0;

    UPROPERTY(Config)
    FVector AngularVelocity = FVector(0.9, 1.7, 0.45);

    /** Derive analytical initial conditions from the same diameter used by the mesh. */
    Boing::Parameters GetSceneParameters(const FBoingBallDefinition& Definition, const FVector& Size) const;
    /** Check framing at the exact dimensions before changing the world. */
    bool CanFrame(const FBoingPresetValue& Value) const;
    /** Stage a complete visible room and light arrangement without changing the active scene. */
    bool StageScene(const FBoingPresetValue& Value);
    /** Record committed dimensions and transient resources for live qualification. */
    void ReportRoomState() const;
    FBoingCustomScene CustomScene;
    /** Apply structural presentation using the original mesh as a scale reference. */
    void PresentStructure(const FBoingBallDefinition& Definition);
    /** Capture immutable authored lens and transform before any preset is staged. */
    void BindCamera();
    /** Read the actual viewport aspect when one is available. */
    double CameraAspect() const;
    /** Resolve the selected solver instance without relying on presentation list order. */
    TOptional<FVector> FollowPosition() const;
    /** Plan and install an advanced camera without changing the applied configuration. */
    bool PresentCamera(const FBoingCameraProfile& Profile, double Aspect, TOptional<FVector> Follow);
    /** Apply the current display aspect to a camera copy without editing the camera preset. */
    FBoingCameraProfile DisplayCamera(const FBoingCameraProfile& Profile) const;
    /** Update the optical view after radius changes without accumulating camera retreat. */
    void FitCamera();
    /** Lazily create a world-local instance of the cooked custom material. */
    bool EnsureCustomMaterial();
    Boing::Playback Simulation;
    Boing::MultiPlayback Multi;
    TArray<FPresentedBall> MultiBalls;
    uint64 OverlapSamples = 0;
    double LastPlaybackMicroseconds = 0;
    FBoingDemoSettings Preferences;
    FBoingPresetLibrary Presets;
    FBoingRendering Rendering;
    TSharedPtr<FBoingControls> Controls;
    /** Install only resolved Audio profiles for the current working configuration. */
    void ConfigureAudio();
    TSharedPtr<FBoingAudioPlayback> Audio;
    TWeakObjectPtr<ACameraActor> DemonstrationCamera;
    FVector FittedLocation = FVector::ZeroVector;
    bool bWideView = false;
    FText DiagnosticText;
    double DiagnosticsStart = 0;
    int32 DiagnosticFrames = 0;
    TWeakObjectPtr<UStaticMeshComponent> Ball;
    FBoingVisualizationProfile VisualizationProfile;
    TUniquePtr<FBoingVisualization> Visualization;

    /** Materials in separate PIE worlds must never share a mutable pose. */
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> FloorReflection;
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInterface> AuthoredMaterial;
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> CustomMaterial;
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInterface> CustomMaterialBase;
    FVector AuthoredScale = FVector::OneVector;
    FQuat AuthoredOrientation = FQuat::Identity;
    FQuat InitialOrientation = FQuat::Identity;
    FVector AuthoredCameraLocation = FVector::ZeroVector;
    FMinimalViewInfo AuthoredCameraView;
    float AuthoredCropAspect = 0;
    float AuthoredFocalLength = 0;
    FBoingCameraProfile LiveCamera;
    double LastCameraAspect = 0;
    TOptional<FVector> LastFollowPosition;
    TStaticArray<bool, 5> Cutaway {InPlace, false};
    double MinimumCameraRadius = 121.92;
    double MaximumCameraRadius = 121.92;
    bool bAdvancedCamera = false;
    bool bCameraViewValid = false;
    double LastCameraUpdateMicroseconds = 0;
    bool bCameraBound = false;
    double NextSample = 30;
    uint64 PresentedSamples = 0;
    uint64 OutOfBoundsSamples = 0;
    double MaxPresentationError = 0;
};
