#include "CoastPlayRecording.h"

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT

#include "Async/Async.h"
#include "AudioMixerBlueprintLibrary.h"
#include "CoastGameMode.h"
#include "Containers/Ticker.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "FrameGrabber.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "Widgets/SViewport.h"

DEFINE_LOG_CATEGORY_STATIC(LogCoastPlayRecording, Log, All);

namespace
{
constexpr double RecordingSeconds = 24.0;
constexpr double SamplePeriod = 1.0 / 18.0;
constexpr int32 SurfaceCount = 5;

struct FPlaySample : IFramePayload
{
    int32 Id = 0;
    double Seconds = 0;
};

FString SampleName(int32 Id)
{
    return FString::Printf(TEXT("frame-%05d.jpg"), Id);
}

struct FPlayRecording
{
    TWeakObjectPtr<UWorld> World;
    TUniquePtr<FFrameGrabber> Grabber;
    FDelegateHandle Teardown;
    FString Directory;
    double StartTime = 0, AudioStart = -1, NextSample = 0, StopTime = 0, HoldThrough = 0;
    int32 Requested = 0, Received = 0;
    bool bFailed = false;
    TArray<TFuture<bool>> Writers;
    TArray<TPair<int32, double>> Samples;

    void GetFrames()
    {
        for (FCapturedFrameData& Frame : Grabber->GetCapturedFrames())
        {
            ++Received;
            const FPlaySample* Sample = Frame.GetPayload<FPlaySample>();
            const FIntPoint Size = Frame.BufferSize;
            if (!Sample || Size.X <= 0 || Size.Y <= 0 || int64(Size.X) * Size.Y != Frame.ColorBuffer.Num())
            {
                bFailed = true;
                continue;
            }
            Samples.Emplace(Sample->Id, Sample->Seconds);
            FString File = Directory / SampleName(Sample->Id);
            Writers.Emplace(Async(EAsyncExecution::ThreadPool,
                [Pixels = MoveTemp(Frame.ColorBuffer), Size, File = MoveTemp(File)]()
                {
                    TArray64<uint8> Encoded;
                    return FImageUtils::CompressImage(Encoded, TEXT("jpg"),
                               FImageView(Pixels.GetData(), Size.X, Size.Y), 86) &&
                           FFileHelper::SaveArrayToFile(Encoded, *File);
                }));
        }
    }

    void Stop(double Now)
    {
        if (StopTime != 0) return;
        StopTime = Now;
        Grabber->StopCapturingFrames();
        if (AudioStart >= 0 && World.IsValid())
        {
            UAudioMixerBlueprintLibrary::StopRecordingOutput(World.Get(),
                EAudioRecordingExportType::WavFile, TEXT("game-audio"), Directory);
        }
    }

    void ReleaseGrabber()
    {
        if (!Grabber) return;
        Grabber->Shutdown();
        GetFrames();
        Grabber.Reset();
    }

    bool Finalize()
    {
        FWorldDelegates::OnWorldBeginTearDown.Remove(Teardown);
        Samples.Sort([](const auto& A, const auto& B) { return A.Key < B.Key; });
        FString CSV(TEXT("seconds,file\n"));
        for (const auto& Sample : Samples)
            CSV += FString::Printf(TEXT("%.6f,%s\n"), Sample.Value, *SampleName(Sample.Key));
        if (Samples.Num() < 2 || !FFileHelper::SaveStringToFile(CSV, *(Directory / TEXT("frames.csv")),
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) bFailed = true;

        const FString Result = FString::Printf(TEXT("source=standalone Metal game viewport and Slate HUD\n")
            TEXT("clock=wall seconds sampled at gameplay frame request\naudio_start_s=%.6f\n")
            TEXT("audio=%s\nrequested_frames=%d\nsaved_frames=%d\n"),
            AudioStart, AudioStart >= 0 ? TEXT("game master output; see game-audio.wav") : TEXT("silent"),
            Requested, Samples.Num());
        const FString Marker = Directory / (bFailed ? TEXT("FAILED.txt") : TEXT("COMPLETE.txt"));
        if (FFileHelper::SaveStringToFile(Result, *Marker, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
        {
            UE_LOG(LogCoastPlayRecording, Display, TEXT("Live recording result: %s"), *Marker);
        }
        else
        {
            UE_LOG(LogCoastPlayRecording, Error, TEXT("Could not finish recording in %s"), *Directory);
        }
        return false;
    }

    bool Tick()
    {
        const double Now = FPlatformTime::Seconds();
        for (int32 I = Writers.Num() - 1; I >= 0; --I)
        {
            if (Writers[I].IsReady())
            {
                if (!Writers[I].Get()) bFailed = true;
                Writers.RemoveAtSwap(I);
            }
        }
        if (Grabber) GetFrames();
        if (StopTime == 0)
        {
            auto* PC = World.IsValid() ? World->GetFirstPlayerController() : nullptr;
            const auto* Pawn = PC ? Cast<ACoastViewPawn>(PC->GetPawn()) : nullptr;
            if (Pawn && Pawn->IsFerryAnswerPlaying()) HoldThrough = Now + 0.4;
            const double Age = Now - StartTime;
            if (bFailed || !World.IsValid() || Age >= RecordingSeconds + 6.0 ||
                (Age >= RecordingSeconds && Now >= HoldThrough))
                Stop(Now);
            // Skip missed sample slots. Never pause the world or ask Slate to redraw a past frame.
            else if (Now >= NextSample && Requested - Received + Writers.Num() < SurfaceCount)
            {
                auto Sample = MakeShared<FPlaySample, ESPMode::ThreadSafe>();
                Sample->Id = ++Requested;
                Sample->Seconds = Age;
                Grabber->CaptureThisFrame(Sample);
                NextSample = Now + SamplePeriod;
            }
        }
        if (StopTime != 0 && Grabber && (!Grabber->HasOutstandingFrames() || Now - StopTime > 2.0))
            ReleaseGrabber();
        return Grabber || !Writers.IsEmpty() || Finalize();
    }
};
}

void LoreCoastPlayRecording::OnManualJoin(UWorld& World)
{
    static bool bStarted = false;
    if (bStarted || World.WorldType != EWorldType::Game ||
        !FParse::Param(FCommandLine::Get(), TEXT("LoreCoastRecord")) ||
        FParse::Param(FCommandLine::Get(), TEXT("LoreCoastReview")) ||
        FParse::Param(FCommandLine::Get(), TEXT("LoreCoastCrewReview"))) return;

    auto* Client = World.GetGameViewport();
    const auto Widget = Client ? Client->GetGameViewportWidget() : nullptr;
    const auto Interface = Widget ? Widget->GetViewportInterface().Pin() : nullptr;
    auto* Scene = Client ? Client->GetGameViewport() : nullptr;
    if (!Scene || !Interface || static_cast<ISlateViewport*>(Scene) != Interface.Get() ||
        !FApp::CanEverRender() || !FApp::GetGraphicsRHI().Contains(TEXT("Metal")))
    {
        UE_LOG(LogCoastPlayRecording, Warning, TEXT("Recording requires the standalone Metal game viewport."));
        return;
    }
    const FIntPoint Native = Scene->GetSizeXY();
    if (Native.X < 2 || Native.Y < 2) return;
    if (!FModuleManager::Get().LoadModule(TEXT("ImageWrapper"))) return;

    auto Run = MakeShared<FPlayRecording>();
    Run->Directory = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("LoreCoastRecordings") /
        (FDateTime::UtcNow().ToString(TEXT("%Y%m%d-%H%M%S")) + TEXT("-") + FGuid::NewGuid().ToString()));
    if (!IFileManager::Get().MakeDirectory(*Run->Directory, true)) return;
    bStarted = true;
    Run->World = &World;
    const double Scale = FMath::Min(1.0, 960.0 / FMath::Max(Native.X, Native.Y));
    const FIntPoint Size(FMath::Max(2, FMath::FloorToInt(Native.X * Scale) & ~1),
                         FMath::Max(2, FMath::FloorToInt(Native.Y * Scale) & ~1));
    Run->Grabber = MakeUnique<FFrameGrabber>(StaticCastSharedRef<FSceneViewport>(Interface.ToSharedRef()),
        Size, PF_B8G8R8A8, SurfaceCount);
    Run->Grabber->StartCapturingFrames();
    Run->StartTime = FPlatformTime::Seconds();
    if (World.GetAudioDeviceRaw() && !FParse::Param(FCommandLine::Get(), TEXT("nosound")))
    {
        Run->AudioStart = FPlatformTime::Seconds() - Run->StartTime;
        UAudioMixerBlueprintLibrary::StartRecordingOutput(&World, RecordingSeconds + 6.0f);
    }
    Run->Teardown = FWorldDelegates::OnWorldBeginTearDown.AddLambda(
        [Weak = Run.ToWeakPtr()](UWorld* Closing)
        {
            if (const auto Active = Weak.Pin(); Active && Active->World.Get() == Closing)
            {
                Active->Stop(FPlatformTime::Seconds());
                Active->ReleaseGrabber();
            }
        });
    Run->Tick();
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Run](float) { return Run->Tick(); }));
    UE_LOG(LogCoastPlayRecording, Display, TEXT("Recording manual play to %s"), *Run->Directory);
}

#endif
