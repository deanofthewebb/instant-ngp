#include "CoastPlayRecording.h"

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT

#include "Async/Async.h"
#include "AudioMixerBlueprintLibrary.h"
#include "AudioDevice.h"
#include "CoastGameMode.h"
#include "CoastCrewFilm.h"
#include "CoastLanternFilm.h"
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
#include "Sound/SoundSubmix.h"
#include "Widgets/SViewport.h"

DEFINE_LOG_CATEGORY_STATIC(LogCoastPlayRecording, Log, All);

namespace
{
constexpr double RecordingSeconds = 24.0;
constexpr double CameraReviewLimit = 45.0;
// The scripted coastal journey grows with every chapter; from the dock through Twenty's garden it runs about 305 s.
constexpr double CabReviewLimit = 480.0;
enum class ERecording { Manual, PrivateStory, CrewFilm, PrivateCamera, LanternFilm, CabFilm };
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
    double HornCue = -1;
    TWeakObjectPtr<USoundSubmix> RecordedMix;
    bool bRestoreAutoDisable = false;
    int32 Requested = 0, Received = 0;
    bool bFailed = false;
    bool bPrivateStory = false, bCrewFilm = false, bCameraReview = false, bLanternFilm = false, bCabFilm = false, bScriptFinished = false;
    FString Actions = TEXT("seconds,action\n");
    struct FPacingSample
    {
        double Seconds;
        int32 Readbacks, Writes;
        bool Due;
    };
    TArray<FPacingSample> LanternPacing;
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
                EAudioRecordingExportType::WavFile, TEXT("game-audio"), Directory, RecordedMix.Get());
            if (bRestoreAutoDisable && RecordedMix.IsValid())
                if (FAudioDevice* Device = World->GetAudioDeviceRaw())
                    Device->SetSubmixAutoDisable(RecordedMix.Get(), true);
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
        if (bLanternFilm)
        {
            FString Pacing(TEXT("seconds,pending_readbacks,pending_writes,sample_due\n"));
            for (const FPacingSample& S : LanternPacing)
                Pacing += FString::Printf(TEXT("%.6f,%d,%d,%d\n"), S.Seconds, S.Readbacks, S.Writes, int32(S.Due));
            if (!FFileHelper::SaveStringToFile(Pacing, *(Directory / TEXT("pacing.csv")),
                FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) bFailed = true;
        }

        if (bPrivateStory && StopTime - StartTime < RecordingSeconds) bFailed = true;
        if (bCrewFilm || bCameraReview || bLanternFilm || bCabFilm)
        {
            if (!FFileHelper::SaveStringToFile(Actions, *(Directory / TEXT("actions.csv")),
                FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) bFailed = true;
            if (!bScriptFinished || ((bCrewFilm || bLanternFilm || bCabFilm) && (AudioStart < 0 || StopTime - StartTime < 15.))) bFailed = true;
        }
        const TCHAR* Input = bCabFilm ? TEXT("scripted public coastal cab journey") : bCameraReview ? TEXT("scripted private sibling camera review") :
            bCrewFilm ? TEXT("scripted public Five and quay gameplay") :
            bLanternFilm ? TEXT("scripted public lantern puzzle") : TEXT("manual");
        FString Result = FString::Printf(TEXT("source=standalone Metal game viewport and Slate HUD\n")
            TEXT("private_story=%d\ninput=%s\n")
            TEXT("clock=wall seconds sampled at gameplay frame request\naudio_start_s=%.6f\n")
            TEXT("audio_stop_s=%.6f\nhorn_cue_s=%.6f\naudio=%s\nrequested_frames=%d\nsaved_frames=%d\n"),
            int(bPrivateStory), Input, AudioStart, StopTime - StartTime, HornCue,
            AudioStart >= 0 ? TEXT("continuous game master output; see game-audio.wav") : TEXT("silent"),
            Requested, Samples.Num());
        if (bCameraReview && FParse::Param(FCommandLine::Get(), TEXT("LoreCoastProfileArc")))
        {
            Result += TEXT("portrait_camera=staged profile orbit\n");
            if (FParse::Param(FCommandLine::Get(), TEXT("LoreCoastOtherProfile")))
                Result += TEXT("portrait_side=opposite\n");
        }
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
            if (!bPrivateStory && !bCrewFilm && Pawn && Pawn->IsFerryAnswerPlaying()) HoldThrough = Now + 0.4;
            const double Age = Now - StartTime;
            if (bLanternFilm)
                LanternPacing.Add({Age, Requested - Received, Writers.Num(), Now >= NextSample});
            if (!bCrewFilm && Pawn && HornCue < 0 && Pawn->IssuedFerryHorn()) HornCue = Age;
            const double Limit = bCabFilm ? CabReviewLimit : bCameraReview ? CameraReviewLimit : RecordingSeconds + 6.;
            if (bFailed || !World.IsValid() || Age >= Limit ||
                (!bCabFilm && Age >= RecordingSeconds && Now >= HoldThrough && (!bCameraReview || bScriptFinished)))
                Stop(Now);
            // Skip missed sample slots. Never pause the world or ask Slate to redraw a past frame.
            else if (Now >= NextSample && Requested - Received + Writers.Num() < SurfaceCount)
            {
                auto Sample = MakeShared<FPlaySample, ESPMode::ThreadSafe>();
                Sample->Id = ++Requested;
                Sample->Seconds = Age;
                Grabber->CaptureThisFrame(Sample);
                // Keep the acting and number-puzzle studies on a 30 Hz clock. Scheduling from the late
                // frame itself would discard every second frame on a 20–25 Hz viewport.
                NextSample = bCabFilm ? StartTime + (FMath::FloorToDouble(Age * 15.) + 1.) / 15. :
                    (bCameraReview || bLanternFilm) ? StartTime + (FMath::FloorToDouble(Age * 30.) + 1.) / 30. : Now + SamplePeriod;
            }
        }
        if (StopTime != 0 && Grabber && (!Grabber->HasOutstandingFrames() || Now - StopTime > 2.0))
            ReleaseGrabber();
        return Grabber || !Writers.IsEmpty() || Finalize();
    }
};

TWeakPtr<FPlayRecording> ActiveScriptedRecording;

bool StartRecording(UWorld& World, ERecording Kind)
{
    const bool bCameraReview = Kind == ERecording::PrivateCamera;
    const bool bPrivateStory = Kind == ERecording::PrivateStory || bCameraReview;
    const bool bLanternFilm = Kind == ERecording::LanternFilm;
    const bool bCrewFilm = Kind == ERecording::CrewFilm;
    const bool bCabFilm = Kind == ERecording::CabFilm;
    static bool bStarted = false;
    const TCHAR* Cmd = FCommandLine::Get();
    FString CameraRole;
    if (!bPrivateStory && (FParse::Param(Cmd, TEXT("LoreCoastExplorer")) ||
        FParse::Param(Cmd, TEXT("LoreCoastStoryRecord")) || FParse::Value(Cmd, TEXT("LoreCoastCameraLead="), CameraRole)))
        return false;
    if (bStarted || (FParse::Param(Cmd,TEXT("LoreCoastCabReview")) != bCabFilm) || (LoreCoastLanternFilm::IsRequested() != bLanternFilm) || (LoreCoastCrewFilm::IsRequested() != bCrewFilm) || World.WorldType != EWorldType::Game ||
        FParse::Param(FCommandLine::Get(), TEXT("LoreCoastReview")) ||
        FParse::Param(FCommandLine::Get(), TEXT("LoreCoastCrewReview"))) return false;

    auto* Client = World.GetGameViewport();
    const auto Widget = Client ? Client->GetGameViewportWidget() : nullptr;
    const auto Interface = Widget ? Widget->GetViewportInterface().Pin() : nullptr;
    auto* Scene = Client ? Client->GetGameViewport() : nullptr;
    if (!Scene || !Interface || static_cast<ISlateViewport*>(Scene) != Interface.Get() ||
        !FApp::CanEverRender() || !FApp::GetGraphicsRHI().Contains(TEXT("Metal")))
    {
        UE_LOG(LogCoastPlayRecording, Warning, TEXT("Recording requires the standalone Metal game viewport."));
        return false;
    }
    const FIntPoint Native = Scene->GetSizeXY();
    if (Native.X < 2 || Native.Y < 2) return false;
    if (!FModuleManager::Get().LoadModule(TEXT("ImageWrapper"))) return false;

    if ((bCrewFilm || bLanternFilm || bCabFilm) && (!World.GetAudioDeviceRaw() || FParse::Param(FCommandLine::Get(), TEXT("nosound"))))
    {
        UE_LOG(LogCoastPlayRecording, Error, TEXT("A public gameplay film requires an active game mixer."));
        return false;
    }
    auto Run = MakeShared<FPlayRecording>();
    Run->bCrewFilm = bCrewFilm;
    Run->bCabFilm = bCabFilm;
    Run->bLanternFilm = bLanternFilm;
    Run->bCameraReview = bCameraReview;
    Run->bPrivateStory = bPrivateStory;
    const TCHAR* Folder = bCabFilm ? TEXT("LoreCoastCabFilms") : bLanternFilm ? TEXT("LoreCoastLanternFilms") : bCrewFilm ? TEXT("LoreCoastCrewFilms") :
        bPrivateStory ? TEXT("PrivateStoryRecordings") : TEXT("LoreCoastRecordings");
    Run->Directory = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / Folder /
        (FDateTime::UtcNow().ToString(TEXT("%Y%m%d-%H%M%S")) + TEXT("-") + FGuid::NewGuid().ToString()));
    if (!IFileManager::Get().MakeDirectory(*Run->Directory, true)) return false;
    bStarted = true;
    Run->World = &World;
    // Slate crops the viewport in back-buffer coordinates. Scaling its RHI
    // readback surface here leaves clear-color margins on Retina Macs.
    Run->Grabber = MakeUnique<FFrameGrabber>(StaticCastSharedRef<FSceneViewport>(Interface.ToSharedRef()),
        Native, PF_B8G8R8A8, SurfaceCount);
    Run->Grabber->StartCapturingFrames();
    Run->StartTime = FPlatformTime::Seconds();
    if (FAudioDevice* Device = World.GetAudioDeviceRaw();
        Device && !FParse::Param(FCommandLine::Get(), TEXT("nosound")))
    {
        USoundSubmix& Master = Device->GetMainSubmixObject();
        Run->RecordedMix = &Master;
        Run->bRestoreAutoDisable = Master.bAutoDisable;
        // The default mixer suspends during silence. A WAV made from only the active
        // callbacks loses the entire time between Join and the wheelhouse response.
        if (Master.bAutoDisable) Device->SetSubmixAutoDisable(&Master, false);
        Run->AudioStart = FPlatformTime::Seconds() - Run->StartTime;
        UAudioMixerBlueprintLibrary::StartRecordingOutput(&World,
            bCabFilm ? CabReviewLimit : bCameraReview ? CameraReviewLimit : RecordingSeconds + 6.0, &Master);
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
    if (bCrewFilm || bCameraReview || bLanternFilm || bCabFilm) ActiveScriptedRecording = Run;
    Run->Tick();
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Run](float) { return Run->Tick(); }));
    UE_LOG(LogCoastPlayRecording, Display, TEXT("Recording %s to %s"),
        bCabFilm ? TEXT("scripted public coastal cab journey") : bCameraReview ? TEXT("scripted private camera review") : bCrewFilm ? TEXT("scripted crew film") :
        bLanternFilm ? TEXT("scripted lantern film") : TEXT("manual play"), *Run->Directory);
    return true;
}
}

bool LoreCoastPlayRecording::StartCabFilm(UWorld& World)
{
    return StartRecording(World,ERecording::CabFilm);
}

bool LoreCoastPlayRecording::StartCrewFilm(UWorld& World)
{
    return StartRecording(World, ERecording::CrewFilm);
}

bool LoreCoastPlayRecording::StartLanternFilm(UWorld& World)
{
    return StartRecording(World, ERecording::LanternFilm);
}

bool LoreCoastPlayRecording::ScriptedAction(const TCHAR* Action)
{
    const auto Run = ActiveScriptedRecording.Pin();
    if (!Run || Run->StopTime != 0.) return false;
    Run->Actions += FString::Printf(TEXT("%.6f,%s\n"), FPlatformTime::Seconds() - Run->StartTime, Action);
    return true;
}

void LoreCoastPlayRecording::FinishPublicFilm(bool Success)
{
    if (const auto Run = ActiveScriptedRecording.Pin(); Run && (Run->bCrewFilm || Run->bLanternFilm || Run->bCabFilm) && Run->StopTime == 0.)
    {
        Run->bScriptFinished = Success;
        Run->bFailed |= !Success;
        Run->Stop(FPlatformTime::Seconds());
    }
}

bool LoreCoastPlayRecording::StartCameraReview(UWorld& World)
{
    return StartRecording(World, ERecording::PrivateCamera);
}

void LoreCoastPlayRecording::FinishCameraReview(bool Success)
{
    if (const auto Run = ActiveScriptedRecording.Pin(); Run && Run->bCameraReview && Run->StopTime == 0.)
    {
        Run->bScriptFinished = Success;
        if (!Success)
        {
            Run->bFailed = true;
            Run->Stop(FPlatformTime::Seconds());
        }
    }
}

void LoreCoastPlayRecording::OnManualJoin(UWorld& World)
{
    if (FParse::Param(FCommandLine::Get(), TEXT("LoreCoastRecord")))
        StartRecording(World, ERecording::Manual);
}

void LoreCoastPlayRecording::OnManualStoryChoice(UWorld& World, bool bLocalRolesReady)
{
    const TCHAR* Cmd = FCommandLine::Get();
    if (!FParse::Param(Cmd, TEXT("LoreCoastStoryRecord")) ||
        FApp::IsUnattended() || World.IsPlayingReplay() || FParse::Param(Cmd, TEXT("LoreCoastPortraitReview"))) return;
    if (!bLocalRolesReady)
    {
        UE_LOG(LogCoastPlayRecording, Warning, TEXT("Story recording needs both local roles loaded at the first lead choice."));
        return;
    }
    StartRecording(World, ERecording::PrivateStory);
}

#endif
