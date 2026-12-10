// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Coordinate a single native viewport PNG request for the local demonstration.
#pragma once

#include "Async/Future.h"
#include "CoreMinimal.h"
#include "Templates/Atomic.h"

class UGameViewportClient;

/** Preferences used by either the shortcut or the screenshot panel. */
struct FBoingScreenshotOptions
{
    FString OutputDirectory;
    bool bIncludeInterface = false;
    bool bIncludeDemonstrationName = true;
    bool bWriteMetadata = false;
};

namespace Boing::Screenshot
{
    /** Generate a portable filename stem from UTC time, an optional display name and a unique identifier. */
    FString MakeStem(FDateTime Utc, const FString& DemonstrationName, FGuid UniqueId);

    /** Encode and verify a native-sized PNG before publishing it and its optional JSON metadata. */
    bool Write(const FString& ImagePath, FIntPoint Size, const TArray<FColor>& Pixels,
        const TOptional<FString>& Metadata, FString& Error);
}

/** Owns an engine screenshot request and unregisters its callbacks when finished or abandoned. */
class FBoingScreenshot
{
public:
    FBoingScreenshot() = default;
    ~FBoingScreenshot();
    FBoingScreenshot(const FBoingScreenshot&) = delete;
    FBoingScreenshot& operator=(const FBoingScreenshot&) = delete;

    /** Start an SDR capture and optionally suppress transient world diagnostics until readback. */
    bool Request(UGameViewportClient& Viewport, const FBoingScreenshotOptions& Options,
        const FString& DemonstrationName, double SimulationSeconds, FString& Error,
        TFunction<void(bool)> SuppressWorldDiagnostics = {});

    /** True while a requested render or verified output transaction is outstanding. */
    bool IsPending() const { return EndFrameHandle.IsValid(); }

    /** Latest confirmed output path, pending state or failure suitable for local UI. */
    const FString& GetStatus() const { return Status; }

    /** Display completion and error feedback briefly, outside any capture window. */
    bool HasRecentFeedback() const;

    /** Report a caller precondition failure that prevented requesting a screenshot. */
    void SetExternalFailure(const FString& Message);

    /** Abandon an outstanding request and release only its own callbacks and engine request. */
    void Cancel();

private:
    /** Receive engine-owned pixels only when its active request still belongs to this object. */
    void CapturePixels(int32 Width, int32 Height, const TArray<FColor>& Colors);

    /** Publish completed capture or handle a failed, replaced or timed-out request. */
    void EndFrame();

    /** Release callbacks, buffers and any matching queued engine request. */
    void Release();

    /** Disconnect the native render callbacks without abandoning the output job. */
    void ReleaseCapture();

    /** Store a completed result and begin its short UI feedback interval. */
    void Feedback(FString Message);

    /** Serialize portable capture metadata with no private filesystem information. */
    TOptional<FString> MakeMetadata() const;

    FBoingScreenshotOptions Options;
    FDelegateHandle PixelHandle, EndFrameHandle;
    TWeakObjectPtr<UGameViewportClient> SourceViewport;
    FString Status, RequestFilename, ImageFilename, Demonstration;
    FDateTime CaptureUtc;
    mutable double FeedbackUntil = 0.0;
    double RequestedAt = 0.0;
    double CapturedSimulationSeconds = 0.0;
    bool bRestoreScreenMessages = false;
    FIntPoint Size = FIntPoint::ZeroValue;
    TArray<FColor> Pixels;
    TFunction<void(bool)> SuppressWorldDiagnostics;
    TSharedPtr<TAtomic<bool>, ESPMode::ThreadSafe> WriteCancelled;
    TFuture<FString> WriteResult;
};
