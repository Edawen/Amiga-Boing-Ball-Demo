// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Capture pixels through Unreal's viewport screenshot path and publish verified SDR PNG files.
#include "BoingScreenshot.h"

#include "Async/Async.h"
#include "Dom/JsonObject.h"
#include "Engine/GameViewportClient.h"
#include "GeneralProjectSettings.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformProperties.h"
#include "HAL/PlatformTime.h"
#include "ImageUtils.h"
#include "Misc/CoreDelegates.h"
#include "Misc/EngineVersion.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "Modules/ModuleManager.h"
#include "Serialization/JsonSerializer.h"
#include "Slate/SceneViewport.h"

namespace
{
constexpr double CaptureTimeoutSeconds = 10.0;
constexpr double FeedbackSeconds = 6.0;
constexpr int32 MaximumAxis = 8192;
constexpr int64 MaximumPixels = 36'000'000;
constexpr uint8 PngSignature[] = {137, 80, 78, 71, 13, 10, 26, 10};

/** Bound allocations and reject invalid shapes before passing pixels to the image encoder. */
bool IsSupportedSize(FIntPoint Size)
{
    return Size.X > 0 && Size.Y > 0 && Size.X <= MaximumAxis && Size.Y <= MaximumAxis
        && static_cast<int64>(Size.X) * Size.Y <= MaximumPixels;
}

/** Resolve default and relative paths under the per-user writable output directory. */
FString ResolveDirectory(const FString& Requested)
{
    const FString Base = FPlatformProperties::RequiresCookedData()
        ? FPaths::Combine(FPlatformProcess::UserSettingsDir(), TEXT("Demo_Amiga_Boing/Saved/Screenshots"))
        : FPaths::ProjectSavedDir() / TEXT("Screenshots");
    const FString Trimmed = Requested.TrimStartAndEnd();
    FString Directory = Trimmed.IsEmpty() ? FPaths::ConvertRelativePathToFull(Base)
        : FPaths::ConvertRelativePathToFull(FPaths::ConvertRelativePathToFull(Base), Trimmed);
    FPaths::NormalizeDirectoryName(Directory);
    return Directory;
}

/** Read the staged bytes and decode them before making the file visible under its final name. */
bool VerifyPng(const FString& File, FIntPoint Expected)
{
    TArray64<uint8> Bytes;
    if (!FFileHelper::LoadFileToArray(Bytes, *File, FILEREAD_Silent)
        || Bytes.Num() <= UE_ARRAY_COUNT(PngSignature)
        || FMemory::Memcmp(Bytes.GetData(), PngSignature, sizeof(PngSignature)) != 0)
    {
        return false;
    }
    FImage Decoded;
    return FImageUtils::DecompressImage(Bytes.GetData(), Bytes.Num(), Decoded)
        && Decoded.SizeX == Expected.X && Decoded.SizeY == Expected.Y;
}
}

FString Boing::Screenshot::MakeStem(FDateTime Utc, const FString& DemonstrationName, FGuid UniqueId)
{
    FString Token;
    bool bSpace = false;
    for (TCHAR Character : DemonstrationName)
    {
        const bool bAsciiAlphanumeric = (Character >= 'A' && Character <= 'Z')
            || (Character >= 'a' && Character <= 'z') || (Character >= '0' && Character <= '9');
        if (bAsciiAlphanumeric)
        {
            if (bSpace) Token.AppendChar('-');
            Token.AppendChar(Character);
            if (Token.Len() >= 48) break;
        }
        bSpace = !bAsciiAlphanumeric && !Token.IsEmpty();
    }

    FString Stem = TEXT("Boing-") + Utc.ToString(TEXT("%Y%m%dT%H%M%S%sZ"));
    if (!Token.IsEmpty()) Stem += TEXT("-") + Token;
    return Stem + TEXT("-") + UniqueId.ToString(EGuidFormats::Digits);
}

namespace
{
/** Stage, verify and publish capture output without accessing world or UI objects. */
bool WriteOutput(const FString& ImagePath, FIntPoint Size, const TArray<FColor>& Pixels,
    const TOptional<FString>& Metadata, FString& Error, const TAtomic<bool>* Cancelled)
{
    const auto Fail = [&Error](const TCHAR* Message) { Error = Message; return false; };
    const auto IsCancelled = [Cancelled] { return Cancelled && Cancelled->Load(); };
    Error.Reset();
    if (IsCancelled()) return Fail(TEXT("Screenshot cancelled."));
    if (!IsSupportedSize(Size) || Pixels.Num() != static_cast<int64>(Size.X) * Size.Y)
        return Fail(TEXT("Viewport capture returned an invalid pixel buffer."));
    if (!FPaths::ValidatePath(ImagePath) || FPaths::GetExtension(ImagePath) != TEXT("png"))
        return Fail(TEXT("The screenshot filename is invalid."));

    IFileManager& Files = IFileManager::Get();
    const FString Directory = FPaths::GetPath(ImagePath);
    const FString Sidecar = FPaths::ChangeExtension(ImagePath, TEXT("json"));
    if (!Files.DirectoryExists(*Directory) && !Files.MakeDirectory(*Directory, true))
        return Fail(TEXT("Could not create the screenshot output directory."));
    if (Files.FileExists(*ImagePath) || (Metadata.IsSet() && Files.FileExists(*Sidecar)))
        return Fail(TEXT("Screenshot output already exists. Existing files were kept."));

    // Stage the pair in the destination directory so publication never crosses volumes.
    const FString Stage = ImagePath + TEXT(".tmp-") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
    const FString StageMetadata = Stage + TEXT(".json");
    ON_SCOPE_EXIT
    {
        Files.Delete(*Stage, false, false, true);
        Files.Delete(*StageMetadata, false, false, true);
    };

    TArray64<uint8> Compressed;
    FImageUtils::PNGCompressImageArray(Size.X, Size.Y, TArrayView64<const FColor>(Pixels.GetData(), Pixels.Num()),
        Compressed);
    constexpr uint32 WriteFlags = FILEWRITE_NoReplaceExisting | FILEWRITE_Silent;
    if (Compressed.IsEmpty() || !FFileHelper::SaveArrayToFile(Compressed, *Stage, &Files, WriteFlags))
        return Fail(TEXT("Could not write the PNG. Check directory permissions and free storage."));
    Compressed.Empty();
    if (!VerifyPng(Stage, Size))
        return Fail(TEXT("The written PNG did not pass integrity and dimension checks."));

    if (IsCancelled()) return Fail(TEXT("Screenshot cancelled."));
    if (Metadata.IsSet() && (!FFileHelper::SaveStringToFile(Metadata.GetValue(), *StageMetadata,
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &Files, WriteFlags)
        || !Files.Move(*Sidecar, *StageMetadata, false, false, false, true)))
        return Fail(TEXT("Could not publish the screenshot metadata. Check directory permissions and free storage."));

    if (!Files.Move(*ImagePath, *Stage, false, false, false, true))
    {
        if (Metadata.IsSet()) Files.Delete(*Sidecar, false, false, true);
        return Fail(TEXT("Could not publish the verified PNG."));
    }
    return true;
}
}

bool Boing::Screenshot::Write(const FString& ImagePath, FIntPoint Size, const TArray<FColor>& Pixels,
    const TOptional<FString>& Metadata, FString& Error)
{
    return WriteOutput(ImagePath, Size, Pixels, Metadata, Error, nullptr);
}

FBoingScreenshot::~FBoingScreenshot()
{
    Release();
}

bool FBoingScreenshot::Request(UGameViewportClient& Viewport, const FBoingScreenshotOptions& InOptions,
    const FString& DemonstrationName, double SimulationSeconds, FString& Error,
    TFunction<void(bool)> InSuppressWorldDiagnostics)
{
    const auto Fail = [this, &Error](const TCHAR* Message)
    {
        Error = Message;
        SetExternalFailure(Error);
        return false;
    };
    Error.Reset();
    if (IsPending() || FScreenshotRequest::IsScreenshotRequested() || GIsHighResScreenshot || GIsDumpingMovie != 0)
        return Fail(TEXT("A screenshot is already in progress."));

    const FSceneViewport* Native = Viewport.GetGameViewport();
    if (!Native || !IsSupportedSize(Native->GetSizeXY()) || !FMath::IsFinite(SimulationSeconds))
        return Fail(TEXT("A supported live game viewport is required."));
    if (Native->GetSceneHDREnabled())
        return Fail(TEXT("PNG screenshots require an SDR viewport. Disable HDR to capture."));
    if (InOptions.bIncludeInterface && (!Viewport.GetWindow().IsValid() || !Viewport.GetGameViewportWidget().IsValid()))
        return Fail(TEXT("The game window is not available for an interface-inclusive capture."));
    const IConsoleVariable* CaptureDelegate = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenshotDelegate"));
    if (!CaptureDelegate || !CaptureDelegate->GetBool())
        return Fail(TEXT("Unreal's native screenshot callback is unavailable."));

    const FString Directory = ResolveDirectory(InOptions.OutputDirectory);
    if (!FPaths::ValidatePath(Directory))
        return Fail(TEXT("The screenshot output directory is invalid."));
    IFileManager& Files = IFileManager::Get();
    if (!Files.DirectoryExists(*Directory) && !Files.MakeDirectory(*Directory, true))
        return Fail(TEXT("Could not create the screenshot output directory."));
    // Engine image utilities can use a loaded codec on worker threads. Loading itself belongs to the game thread.
    if (!FModuleManager::Get().LoadModule(FName(TEXT("ImageWrapper"))))
        return Fail(TEXT("The PNG codec is unavailable."));

    Options = InOptions;
    SourceViewport = &Viewport;
    CaptureUtc = FDateTime::UtcNow();
    RequestedAt = FPlatformTime::Seconds();
    CapturedSimulationSeconds = SimulationSeconds;
    Demonstration = DemonstrationName;
    ImageFilename = Directory / (Boing::Screenshot::MakeStem(CaptureUtc,
        Options.bIncludeDemonstrationName ? Demonstration : FString(), FGuid::NewGuid()) + TEXT(".png"));
    // The engine receives an isolated temporary name. With our delegate active it gives us pixels rather than writing.
    const FString TemporaryRequest = ImageFilename + TEXT(".request.png");
    if (!FPaths::ValidatePath(TemporaryRequest))
        return Fail(TEXT("The screenshot output path is too long or invalid."));
    bRestoreScreenMessages = GAreScreenMessagesEnabled;
    FScreenshotRequest::RequestScreenshot(TemporaryRequest, Options.bIncludeInterface, false, false, FIntRect(), true);
    RequestFilename = FScreenshotRequest::GetFilename();
    // UGameViewportClient::ProcessScreenShots broadcasts the gameplay pixel callback.
    // The request type also exposes a capture delegate used by other engine paths.
    PixelHandle = UGameViewportClient::OnScreenshotCaptured().AddRaw(this, &FBoingScreenshot::CapturePixels);
    EndFrameHandle = FCoreDelegates::OnEndFrame.AddRaw(this, &FBoingScreenshot::EndFrame);
    if (!Options.bIncludeInterface && InSuppressWorldDiagnostics)
    {
        SuppressWorldDiagnostics = MoveTemp(InSuppressWorldDiagnostics);
        SuppressWorldDiagnostics(true);
    }
    Status = TEXT("Capturing the next rendered frame…");
    return true;
}

void FBoingScreenshot::CapturePixels(int32 Width, int32 Height, const TArray<FColor>& Colors)
{
    if (FScreenshotRequest::GetFilename() != RequestFilename || !Pixels.IsEmpty()) return;
    const FIntPoint CapturedSize(Width, Height);
    if (!IsSupportedSize(CapturedSize) || Colors.Num() != static_cast<int64>(Width) * Height) return;
    Size = CapturedSize;
    Pixels = Colors;
}

void FBoingScreenshot::EndFrame()
{
    if (WriteResult.IsValid())
    {
        if (!WriteResult.IsReady()) return;
        FString Error = WriteResult.Get();
        Feedback(Error.IsEmpty() ? TEXT("Saved verified PNG to ") + ImageFilename : MoveTemp(Error));
    }
    else if (!Pixels.IsEmpty())
    {
        const FIntPoint CapturedSize = Size;
        WriteCancelled = MakeShared<TAtomic<bool>, ESPMode::ThreadSafe>(false);
        WriteResult = Async(EAsyncExecution::ThreadPool, [Path = ImageFilename, CapturedSize,
            CapturedPixels = MoveTemp(Pixels), Metadata = MakeMetadata(), Cancellation = WriteCancelled]
        {
            FString Error;
            WriteOutput(Path, CapturedSize, CapturedPixels, Metadata, Error, Cancellation.Get());
            return Error;
        });
        ReleaseCapture();
        Status = TEXT("Verifying and saving PNG…");
        return;
    }
    else if (!SourceViewport.IsValid() || !FScreenshotRequest::IsScreenshotRequested()
        || FScreenshotRequest::GetFilename() != RequestFilename)
    {
        Feedback(TEXT("The viewport did not return a screenshot."));
    }
    else if (FPlatformTime::Seconds() - RequestedAt >= CaptureTimeoutSeconds)
    {
        Feedback(TEXT("The viewport did not render a screenshot in time."));
    }
    else
    {
        return;
    }
    Release();
}

void FBoingScreenshot::Cancel()
{
    if (!IsPending()) return;
    Feedback(TEXT("Screenshot cancelled."));
    Release();
}

bool FBoingScreenshot::HasRecentFeedback() const
{
    if (IsPending() || FeedbackUntil == 0.0) return false;
    if (FPlatformTime::Seconds() < FeedbackUntil) return true;
    FeedbackUntil = 0.0;
    return false;
}

void FBoingScreenshot::SetExternalFailure(const FString& Message)
{
    if (!IsPending()) Feedback(Message);
}

void FBoingScreenshot::Feedback(FString Message)
{
    Status = MoveTemp(Message);
    FeedbackUntil = FPlatformTime::Seconds() + FeedbackSeconds;
}

void FBoingScreenshot::Release()
{
    if (WriteCancelled.IsValid()) WriteCancelled->Store(true);
    WriteCancelled.Reset();
    WriteResult.Reset();
    if (EndFrameHandle.IsValid()) FCoreDelegates::OnEndFrame.Remove(EndFrameHandle);
    EndFrameHandle.Reset();
    ReleaseCapture();
    Pixels.Empty();
}

void FBoingScreenshot::ReleaseCapture()
{
    if (PixelHandle.IsValid()) UGameViewportClient::OnScreenshotCaptured().Remove(PixelHandle);
    if (!RequestFilename.IsEmpty())
    {
        if (FScreenshotRequest::IsScreenshotRequested() && FScreenshotRequest::GetFilename() == RequestFilename)
        {
            FScreenshotRequest::Reset();
            GAreScreenMessagesEnabled = bRestoreScreenMessages;
        }
        IFileManager::Get().Delete(*RequestFilename, false, false, true);
    }
    PixelHandle.Reset();
    SourceViewport.Reset();
    RequestFilename.Reset();
    if (SuppressWorldDiagnostics)
    {
        auto Restore = MoveTemp(SuppressWorldDiagnostics);
        Restore(false);
    }
}

TOptional<FString> FBoingScreenshot::MakeMetadata() const
{
    if (!Options.bWriteMetadata) return {};
    const auto Json = MakeShared<FJsonObject>();
    Json->SetNumberField(TEXT("schema"), 1);
    Json->SetStringField(TEXT("requested_utc"), CaptureUtc.ToIso8601());
    Json->SetStringField(TEXT("application_version"), GetDefault<UGeneralProjectSettings>()->ProjectVersion);
    Json->SetStringField(TEXT("engine_version"), FEngineVersion::Current().ToString());
    Json->SetStringField(TEXT("demonstration"), Demonstration);
    Json->SetNumberField(TEXT("requested_simulation_seconds"), CapturedSimulationSeconds);
    Json->SetNumberField(TEXT("width"), Size.X);
    Json->SetNumberField(TEXT("height"), Size.Y);
    Json->SetBoolField(TEXT("include_interface"), Options.bIncludeInterface);
    FString Output;
    FJsonSerializer::Serialize(Json, TJsonWriterFactory<>::Create(&Output));
    return Output;
}
