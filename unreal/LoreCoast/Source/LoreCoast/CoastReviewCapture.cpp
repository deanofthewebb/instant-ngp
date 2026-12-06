#include "CoastReviewCapture.h"

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT

#include "CoastGameMode.h"
#include "CoastCrewDock.h"
#include "CoastCrewReview.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "CoastNumberEncounter.h"
#include "Components/StaticMeshComponent.h"
#include "Containers/Ticker.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "RenderingThread.h"
#include "UnrealClient.h"
#include "Layout/Children.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Misc/DateTime.h"
#include "Misc/EngineVersion.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "Widgets/SViewport.h"
#include "Widgets/SWindow.h"

DEFINE_LOG_CATEGORY_STATIC(LogCoastReview, Log, All);

namespace
{
enum class EBeat { Approach, Concourse, Ones, Two, Three, Reach, Split, Stations, OneAnswer, FerryAnswer, Return, Count };
const TCHAR* const Names[] = {
    TEXT("01-approach"), TEXT("02-concourse"), TEXT("03-three-ones"), TEXT("04-two-and-one"),
    TEXT("05-three"), TEXT("06-hand-on-lever"), TEXT("07-split"), TEXT("08-both-stations"),
    TEXT("09-one-hears-the-signal"), TEXT("10-ferry-answer"), TEXT("11-return-to-play")};
static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EBeat::Count));

bool HasVisibleHUD(const TSharedRef<SWidget>& Widget)
{
    if (!Widget->GetVisibility().IsVisible()) return false;
    if (Widget->GetType() == TEXT("SSafeZone") && Widget->GetCachedGeometry().GetLocalSize().X > 0)
        return true;
    FChildren* Children = Widget->GetChildren();
    for (int32 I = 0; Children && I < Children->Num(); ++I)
        if (HasVisibleHUD(Children->GetChildAt(I))) return true;
    return false;
}

struct FReview
{
    TWeakObjectPtr<UWorld> World;
    TWeakObjectPtr<ACoastNumberEncounter> Encounter;
    FString Directory;
    FString Notes;
    EBeat Beat = EBeat::Approach;
    double Deadline = 0.0;
    double ReadySince = 0.0;
    double WarmupStarted = 0.0;
    int32 ReadyFrames = 0;
    bool bIssued = false;
    bool bSecondPlacement = false;
    bool bHoldingContact = false;
    FVector SignalCamera = FVector::ZeroVector;
    FTransform SignalLens;
    float SignalFOV = 0.f;
    uint32 PreviousCRC = 0;
    uint32 PreviousSceneCRC = 0;
    bool bWaterMotion = false;
    int32 WaterFrames = 0;
    double WaterStart = 0., NextWaterFrame = 0.;
    FString WaterTimeline = TEXT("seconds,file\n");
    TArray<FColor> FerryReference;
    TSet<uint32> WaterSurfaces;

    bool bCrewRun = false;
    bool bInDockSequence = false;
    bool bAwaitingWorld = false;
    FCoastCrewReview Crew;

    const TCHAR* Name() const
    {
        if (bInDockSequence) return Crew.Name();
        if (bCrewRun && Beat == EBeat::Stations) return TEXT("01-shore-crew-unlocked");
        return Names[static_cast<int32>(Beat)];
    }

    bool Finish(bool bSuccess, const FString& Reason)
    {
        if (auto* Actor = Encounter.Get(); Actor && bHoldingContact)
        {
            Actor->CustomTimeDilation = 1.0f;
            Actor->SetActorTickEnabled(true);
        }
        Notes += Reason + LINE_TERMINATOR;
        const FString Result = Directory / (bSuccess ? TEXT("COMPLETE.txt") : TEXT("FAILED.txt"));
        if (!FFileHelper::SaveStringToFile(Notes, *Result)) bSuccess = false;
        if (bSuccess)
        {
            UE_LOG(LogCoastReview, Display, TEXT("%s | %s"), *Reason, *Directory);
        }
        else
        {
            UE_LOG(LogCoastReview, Error, TEXT("%s | %s"), *Reason, *Directory);
        }
        FPlatformMisc::RequestExitWithStatus(false, bSuccess ? 0 : 1, TEXT("LoreCoastReview"));
        return false;
    }

    UStaticMeshComponent* Part(FName PartName) const
    {
        return Cast<UStaticMeshComponent>(Encounter->GetDefaultSubobjectByName(PartName));
    }

    bool InContact()
    {
        auto* Hand = Part(TEXT("ReachHand"));
        auto* Grip = Part(TEXT("LeverGrip"));
        if (!Hand || !Grip || !Grip->GetAttachParent() || !Hand->IsVisible()) return false;
        const bool bPulled = Grip->GetAttachParent()->GetRelativeRotation().Pitch > 4.0f;
        return bPulled && Hand->GetComponentLocation().Equals(Grip->GetComponentLocation(), 0.5f);
    }

    bool BothOnStations() const
    {
        const auto* Double = Part(TEXT("DoubleContact"));
        const auto* Single = Part(TEXT("SingleContact"));
        if (!Double || !Single) return false;
        int32 DoubleBase = 0, DoubleTop = 0, SingleBase = 0;
        const double OnFloor = FCoastNumberPuzzle::ContactHeight + FCoastNumberPuzzle::CellSize / 2;
        for (int32 Id = 0; Id < FCoastNumberPuzzle::UnitCount; ++Id)
        {
            const auto* Unit = Part(*FString::Printf(TEXT("Unit%d"), Id + 1));
            if (!Unit) return false;
            const FVector Position = Unit->GetRelativeLocation();
            if (FVector::DistSquared2D(Position, Double->GetRelativeLocation()) < 1.)
            {
                DoubleBase += FMath::IsNearlyEqual(Position.Z, OnFloor, 1.);
                DoubleTop += FMath::IsNearlyEqual(Position.Z, OnFloor + FCoastNumberPuzzle::CellSize, 1.);
            }
            else if (FVector::DistSquared2D(Position, Single->GetRelativeLocation()) < 1.)
                SingleBase += FMath::IsNearlyEqual(Position.Z, OnFloor, 1.);
        }
        return DoubleBase == 1 && DoubleTop == 1 && SingleBase == 1;
    }

    // All movements use the player pawn and encounter's normal gameplay functions.
    bool Stage(ACoastViewPawn& Pawn)
    {
        auto& Actor = *Encounter.Get();
        if (!bIssued)
        {
            switch (Beat)
            {
            case EBeat::Approach: break;
            case EBeat::Concourse: Pawn.Travel(0, 1080); break;
            case EBeat::Ones:
                Pawn.ReturnToSignal();
                SignalCamera = Pawn.GetActorLocation();
                SignalLens = Pawn.ViewTransform();
                SignalFOV = Pawn.ViewFOV();
                break;
            case EBeat::Two: case EBeat::Three:
                if (!Actor.CanJoin()) return false;
                Actor.Join();
                break;
            case EBeat::Reach:
                if (!Actor.CanReach()) return false;
                Actor.CustomTimeDilation = 0.25f;
                Actor.Reach();
                break;
            case EBeat::Split:
                if (!Actor.CanSplit()) return false;
                Actor.Split();
                break;
            case EBeat::OneAnswer: Pawn.LimitFerryReviewTo(1.62f); break;
            case EBeat::FerryAnswer: Pawn.LimitFerryReviewTo(2.98f); break;
            case EBeat::Return: Pawn.LimitFerryReviewTo(FCoastFerryAnswer::End); break;
            case EBeat::Stations:
                if (!Actor.CanPlace()) return false;
                // Hold real gameplay poses across Slate presents, including the
                // landed wide shot before the first camera cut.
                Pawn.LimitFerryReviewTo(.26f);
                Actor.Place();
                break;
            default: return false;
            }
            bIssued = true;
        }

        switch (Beat)
        {
        case EBeat::Approach: case EBeat::Concourse: return !Pawn.IsAtSignal();
        case EBeat::Ones: return Pawn.IsAtSignal() && Actor.CanJoin() && !Actor.CanSplit();
        case EBeat::Two: return Actor.CanJoin() && Actor.CanSplit();
        case EBeat::Three: return Actor.CanReach();
        case EBeat::Reach:
            if (!bHoldingContact && InContact())
            {
                // Hold the actual animated contact while Slate presents the frame.
                Actor.SetActorTickEnabled(false);
                bHoldingContact = true;
            }
            return bHoldingContact;
        case EBeat::Split: return Actor.CanPlace() && Actor.CanSwitchGroup();
        case EBeat::Stations:
            if (!bSecondPlacement && Actor.CanSwitchGroup() && !Actor.CanPlace())
            {
                Actor.SwitchGroup();
                if (!Actor.CanPlace()) return false;
                Actor.Place();
                bSecondPlacement = true;
            }
            return bSecondPlacement && !Actor.IsActorTickEnabled() && BothOnStations() &&
                (bCrewRun ? Actor.IsSignalSolved() : Pawn.FerryAnswer().Active && Pawn.FerryAnswer().Seconds >= .26f);
        case EBeat::OneAnswer:
            return Pawn.FerryAnswer().Shot() == FCoastFerryAnswer::EShot::One &&
                Pawn.FerryAnswer().Seconds >= 1.62f && Pawn.FerryAnswer().Turn() >= .999f;
        case EBeat::FerryAnswer:
            return Pawn.FerryAnswer().Shot() == FCoastFerryAnswer::EShot::Ferry &&
                Pawn.FerryAnswer().Seconds >= 2.98f && Pawn.FerryAnswer().Lamp() >= .999f && Pawn.IssuedFerryHorn();
        case EBeat::Return:
            return !Pawn.FerryAnswer().Active && Pawn.FerryAnswer().Played && Actor.CanJoin() && Actor.CanSplit() &&
                Pawn.ViewTransform().Equals(SignalLens, .001) && FMath::IsNearlyEqual(Pawn.ViewFOV(), SignalFOV);
        default: return false;
        }
    }

    bool ReadSettledFrame(const TSharedRef<SViewport>& Viewport,TArray<FColor>& Pixels,FIntVector& Size)
    {
        // The UI can update ahead of Metal's buffered scene after a camera cut or level reopen.
        // Present the settled world before Slate reads the viewport and HUD together.
        auto* Client = World.IsValid() ? World->GetGameViewport() : nullptr;
        if (!Client || !Client->Viewport) return false;
        for (int32 Present = 0; Present < 3; ++Present)
        {
            Client->Viewport->Draw();
            FlushRenderingCommands();
        }
        return FSlateApplication::Get().TakeScreenshot(Viewport, Pixels, Size) && Size.X >= 320 &&
            Size.Y >= 240 && int64(Size.X)*Size.Y == Pixels.Num();
    }

    FString WriteFrame(const TSharedRef<SViewport>& Viewport)
    {
        TArray<FColor> Pixels;
        FIntVector Size(0,0,0);
        if (!ReadSettledFrame(Viewport,Pixels,Size)) return TEXT("Slate could not read a full game viewport.");
        if (bWaterMotion && Beat == EBeat::FerryAnswer)
            for (int Y=Size.Y/12;Y<Size.Y*5/12;Y+=32) for (int X=Size.X/8;X<Size.X*7/8;X+=32)
                FerryReference.Add(Pixels[Y*Size.X+X]);

        // Check the play area above the HUD so a black renderer with live UI fails.
        int32 Minimum = 765, Maximum = 0;
        TArray<FColor> SceneSamples;
        for (int32 Y = Size.Y / 6; Y < Size.Y * 2 / 3; Y += 8)
        {
            for (int32 X = Size.X / 6; X < Size.X * 5 / 6; X += 8)
            {
                const FColor P = Pixels[Y * Size.X + X];
                SceneSamples.Add(P);
                const int32 RGB = int32(P.R) + P.G + P.B;
                Minimum = FMath::Min(Minimum, RGB);
                Maximum = FMath::Max(Maximum, RGB);
            }
        }
        if (Maximum - Minimum < 24) return TEXT("The viewport readback was blank or nearly uniform.");

        const uint32 SceneCRC = FCrc::MemCrc32(SceneSamples.GetData(), SceneSamples.Num() * sizeof(FColor));
        if (!bInDockSequence && Beat >= EBeat::OneAnswer && PreviousSceneCRC == SceneCRC)
            return TEXT("The rendered play area repeated across a camera cut.");
        PreviousSceneCRC = SceneCRC;
        for (FColor& P : Pixels) P.A = 255;
        const uint32 CRC = FCrc::MemCrc32(Pixels.GetData(), Pixels.Num() * sizeof(FColor));
        if (Beat != EBeat::Approach && PreviousCRC == CRC) return TEXT("Readback repeated the previous frame.");
        PreviousCRC = CRC;

        TArray64<uint8> PNG;
        FImageUtils::PNGCompressImageArray(Size.X, Size.Y, TArrayView64<const FColor>(Pixels.GetData(), Pixels.Num()), PNG);
        const FString Path = Directory / (FString(Name()) + TEXT(".png"));
        if (PNG.Num() < 33 || !FFileHelper::SaveArrayToFile(PNG, *Path, &IFileManager::Get(), FILEWRITE_NoReplaceExisting) ||
            IFileManager::Get().FileSize(*Path) != PNG.Num()) return TEXT("Could not write a fresh PNG.");
        Notes += FString::Printf(TEXT("%s.png | %d x %d | RGB CRC %08x\n"), Name(), Size.X, Size.Y, CRC);
        UE_LOG(LogCoastReview, Display, TEXT("Captured %s (%d x %d)"), *Path, Size.X, Size.Y);
        return {};
    }

    bool HasPresented(UGameViewportClient& Client, double Now, double Settle)
    {
#if WITH_EDITOR
        // A level reopen can present its real HUD while the meshes still use checker materials.
        if (FAssetCompilingManager::Get().GetNumRemainingAssets() > 0)
        {
            ReadyFrames = 0;
            return false;
        }
#endif
        if (ReadyFrames++ == 0) ReadySince = Now;
        return ReadyFrames >= 4 && Now - ReadySince >= Settle &&
            HasVisibleHUD(Client.GetWindow().ToSharedRef());
    }

    // The ferry camera is held at its real gameplay cut. The world and its material clock keep ticking.
    bool SampleWater(const TSharedRef<SViewport>& Viewport, double Now, FString& Error)
    {
        if (Now < NextWaterFrame) return false;
        const FString Folder = Directory / TEXT("water-motion");
        if (WaterFrames == 0)
        {
            if (!IFileManager::Get().MakeDirectory(*Folder, true))
            {
                Error = TEXT("Could not create the water motion review folder.");
                return false;
            }
            WaterStart = Now;
        }
        TArray<FColor> Pixels;
        FIntVector Size(0, 0, 0);
        const FString File = FString::Printf(TEXT("water-%04d.jpg"), WaterFrames);
        if (!ReadSettledFrame(Viewport,Pixels,Size))
        {
            Error = TEXT("Could not record the moving water from the Metal viewport.");
            return false;
        }
        int Reference=0,Difference=0;
        for (int Y=Size.Y/12;Y<Size.Y*5/12;Y+=32) for (int X=Size.X/8;X<Size.X*7/8;X+=32)
        {
            if (!FerryReference.IsValidIndex(Reference)) { Error=TEXT("Ferry motion viewport changed size."); return false; }
            const FColor P=Pixels[Y*Size.X+X], Q=FerryReference[Reference++];
            Difference+=FMath::Abs(int(P.R)-Q.R)+FMath::Abs(int(P.G)-Q.G)+FMath::Abs(int(P.B)-Q.B);
        }
        if (!Reference || Difference>Reference*3*12) { Error=TEXT("Ferry or sky changed camera during the water take."); return false; }
        TArray<FColor> Surface;
        for (int Y=Size.Y*7/10;Y<Size.Y*9/10;Y+=16) for (int X=Size.X/8;X<Size.X*7/8;X+=16)
            Surface.Add(Pixels[Y*Size.X+X]);
        WaterSurfaces.Add(FCrc::MemCrc32(Surface.GetData(),Surface.Num()*sizeof(FColor)));
        if (!FImageUtils::SaveImageByExtension(*(Folder/File),FImageView(Pixels.GetData(),Size.X,Size.Y),92))
        { Error=TEXT("Could not save the water motion frame."); return false; }
        ++WaterFrames;
        NextWaterFrame = Now + 1. / 24.;
        const double Elapsed = Now - WaterStart;
        WaterTimeline += FString::Printf(TEXT("%.6f,%s\n"), Elapsed, *File);
        if (Elapsed < 5.) return false;
        if (WaterFrames < 12 || WaterSurfaces.Num()<8 || !FFileHelper::SaveStringToFile(WaterTimeline, *(Folder / TEXT("frames.csv"))))
            Error = TEXT("Water motion capture had too few frames or could not save their times.");
        else Notes += FString::Printf(TEXT("Water motion: %d consecutive samples in %.3f real seconds at the ferry camera.\n"),
            WaterFrames, Elapsed);
        return true;
    }

    bool DockTick(UGameViewportClient& Client, double Now)
    {
        if (Crew.NeedsNewWorld())
        {
            // Normal non-seamless travel destroys the old dock, game mode and HUD.
            bAwaitingWorld = true;
            const FName Map(*World->GetOutermost()->GetName());
            const FString OldDock = GetNameSafe(Crew.Dock.Get());
            Notes += FString::Printf(TEXT("Reopening %s to replace %s and reload slot %s.\n"), *Map.ToString(), *OldDock, *Crew.Slot);
            UGameplayStatics::OpenLevel(World.Get(), Map);
            return true;
        }
        TActorIterator<ACoastCrewDock> Actor(World.Get());
        if (!Actor) return true;
        FString Error;
        if (!Crew.Stage(**Actor, Error)) return Error.IsEmpty() ? true : Finish(false, Error);
        if (!HasPresented(Client, Now, .5) || !Crew.VisibleControls(Client.GetWindow().ToSharedRef())) return true;
        Error = WriteFrame(Client.GetGameViewportWidget().ToSharedRef());
        if (!Error.IsEmpty()) return Finish(false, FString(Name()) + TEXT(" — ") + Error);
        Notes += Crew.Evidence();
        Crew.Next();
        if (Crew.Step == FCoastCrewReview::EStep::Done)
            return Finish(true, Crew.bIncludeWorkshop ?
                TEXT("Both kept takes played through their normal controls. The same five cells changed order and a fresh game world restored both keepsakes and the edited draft.") :
                TEXT("Fresh game worlds restored the partial boarding and the welcomed Five from the isolated slot."));
        ReadyFrames = 0;
        Deadline = Now + 45.;
        return true;
    }

    bool Tick()
    {
        const double Now = FPlatformTime::Seconds();
#if WITH_EDITOR
        const int32 Remaining = FAssetCompilingManager::Get().GetNumRemainingAssets();
        if (Remaining > 0)
        {
            if (WarmupStarted == 0.0)
            {
                WarmupStarted = Now;
                UE_LOG(LogCoastReview, Display, TEXT("Waiting for %d assets before %s"), Remaining, Name());
            }
            ReadyFrames = 0;
            if (Now - WarmupStarted > 1200.0)
                return Finish(false, FString::Printf(TEXT("%d assets still compiling before %s."), Remaining, Name()));
            return true;
        }
        if (WarmupStarted > 0.0)
        {
            Deadline += Now - WarmupStarted;
            WarmupStarted = 0.0;
        }
#endif
        if (Now > Deadline) return Finish(false, FString::Printf(TEXT("Timed out waiting for %s."), Name()));
        if (bAwaitingWorld) return true;
        if (!World.IsValid()) return Finish(false, TEXT("Review world was closed."));

        UGameViewportClient* Client = World->GetGameViewport();
        auto* PC = World->GetFirstPlayerController();
        auto* Pawn = PC ? Cast<ACoastViewPawn>(PC->GetPawn()) : nullptr;
        if (!Pawn || !Client || !Client->GetWindow().IsValid() || !Client->GetGameViewportWidget().IsValid())
            return true;
        if (bInDockSequence) return DockTick(*Client, Now);
        if (bCrewRun && Crew.Slot.IsEmpty())
        {
            TActorIterator<ACoastCrewDock> Dock(World.Get());
            if (!Dock) return true;
            FString FreshError;
            if (!Crew.CheckFresh(**Dock, FreshError)) return FreshError.IsEmpty() ? true : Finish(false, FreshError);
            Notes += FString::Printf(TEXT("Locked start verified. Isolated QA slot %s.\n"), *Crew.Slot);
        }
        if (!Encounter.IsValid())
        {
            TActorIterator<ACoastNumberEncounter> Actor(World.Get());
            if (!Actor) return true;
            Encounter = *Actor;
        }
        if (!Stage(*Pawn)) return true;
        if (Beat >= EBeat::Ones)
        {
            const int32 Count = Beat == EBeat::Ones ? 3 :
                (Beat == EBeat::Two || Beat >= EBeat::Split ? 1 : 0);
            if (!Encounter->HasReviewedOnePose(Count))
                return Finish(false, TEXT("The visible gameplay units did not match the grounded Face 03 art and group count."));
        }
        if (Beat >= EBeat::Two && Beat <= EBeat::Stations)
        {
            const int32 Expected = Beat == EBeat::Three || Beat == EBeat::Reach ? 3 : 2;
            if (!Encounter->HasStudyGroupPose(Expected))
                return Finish(false, TEXT("The grounded study mesh, unit count or authored reach palm did not match this beat."));
        }
        if (bCrewRun && Beat == EBeat::Stations)
        {
            FString UnlockError;
            if (!Crew.CheckUnlock(UnlockError)) return UnlockError.IsEmpty() ? true : Finish(false, UnlockError);
            Pawn->SkipFerryAnswer();
        }
        if (Beat >= EBeat::Ones && !Pawn->GetActorLocation().Equals(SignalCamera, 0.01))
            return Finish(false, TEXT("Gameplay camera moved during the fixed-angle sequence."));
        if (Beat >= EBeat::Stations)
        {
            const APlayerCameraManager* Camera = PC->PlayerCameraManager;
            const FTransform Intended = Pawn->ViewTransform();
            if (!Camera || !Camera->GetCameraLocation().Equals(Intended.GetLocation(), 0.5) ||
                !Camera->GetCameraRotation().Equals(Intended.Rotator(), 0.1) ||
                !FMath::IsNearlyEqual(Camera->GetFOVAngle(), Pawn->ViewFOV(), 0.1f))
                return true;
        }
        if (!bCrewRun || Beat == EBeat::Stations)
        {
            if (!HasPresented(*Client, Now, Beat == EBeat::Approach ? 3.0 : .5)) return true;
            const bool bTakingWater = bWaterMotion && Beat == EBeat::FerryAnswer;
            const auto Viewport = Client->GetGameViewportWidget().ToSharedRef();
            FString Error;
            if (!bTakingWater || WaterFrames == 0) Error = WriteFrame(Viewport);
            if (!Error.IsEmpty()) return Finish(false, FString(Name()) + TEXT(" — ") + Error);
            if (bTakingWater)
            {
                const bool bDone = SampleWater(Viewport, FPlatformTime::Seconds(), Error);
                if (!Error.IsEmpty()) return Finish(false, Error);
                if (!bDone) return true;
            }
        }
        if (bHoldingContact)
        {
            Encounter->CustomTimeDilation = 1.0f;
            Encounter->SetActorTickEnabled(true);
            bHoldingContact = false;
        }
        if (bCrewRun && Beat == EBeat::Stations) bInDockSequence = true;
        else Beat = static_cast<EBeat>(static_cast<int32>(Beat) + 1);
        if (Beat == EBeat::Count) return Finish(true, TEXT("All eleven live frames saved, including the shore reaction, ferry reply and restored player camera."));
        bIssued = false;
        ReadyFrames = 0;
        Deadline = Now + 45.0;
        return true;
    }
};
}

void LoreCoastReview::StartIfRequested(UWorld& World)
{
    const bool Lantern = FParse::Param(FCommandLine::Get(), TEXT("LoreCoastReview"));
    const bool ReviewCrew = FParse::Param(FCommandLine::Get(), TEXT("LoreCoastCrewReview"));
    if ((!Lantern && !ReviewCrew) || World.WorldType != EWorldType::Game) return;
    static TWeakPtr<FReview> CurrentCrew;
    if (ReviewCrew)
    {
        if (auto Existing = CurrentCrew.Pin())
        {
            if (!Existing->bAwaitingWorld || Existing->World.Get() == &World)
            {
                Existing->Finish(false, TEXT("Unexpected duplicate or unchanged review world."));
                return;
            }
            Existing->World = &World;
            Existing->Encounter.Reset();
            Existing->Crew.Dock.Reset();
            Existing->Crew.bReopened = true;
            Existing->bAwaitingWorld = false;
            Existing->PreviousCRC = 0;
            Existing->PreviousSceneCRC = 0;
            Existing->ReadyFrames = 0;
            return;
        }
    }
    auto Run = MakeShared<FReview>();
    Run->World = &World;
    Run->bCrewRun = ReviewCrew;
    Run->bWaterMotion = Lantern && FParse::Param(FCommandLine::Get(), TEXT("LoreCoastWaterMotion"));
    Run->Crew.bIncludeWorkshop = ReviewCrew && FParse::Param(FCommandLine::Get(), TEXT("LoreCoastQuayReview"));
    if (ReviewCrew) { CurrentCrew = Run; Run->Beat = EBeat::Ones; }
    const FString Group = Run->Crew.bIncludeWorkshop ? TEXT("LoreCoastQuayReviews") :
        ReviewCrew ? TEXT("LoreCoastCrewReviews") : TEXT("LoreCoastReviews");
    Run->Directory = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / Group /
        (FDateTime::UtcNow().ToString(TEXT("%Y%m%d-%H%M%S")) + TEXT("-") + FGuid::NewGuid().ToString()));
    if (!IFileManager::Get().MakeDirectory(*Run->Directory, true))
    {
        Run->Finish(false, TEXT("Could not create a new review directory."));
        return;
    }
    if (Lantern && ReviewCrew)
    {
        Run->Finish(false, TEXT("Launch each review mode separately."));
        return;
    }
    const FString Renderer = FApp::GetGraphicsRHI();
    FString Revision;
    if (!FParse::Value(FCommandLine::Get(), TEXT("LoreCoastRevision="), Revision)) Revision = TEXT("unspecified");
    Run->Notes = FString::Printf(TEXT("Scripted Mac standalone game capture, live Slate HUD\nEngine %s | RHI %s | revision %s\n"),
        *FEngineVersion::Current().ToString(), *Renderer, *Revision);
    UE_LOG(LogCoastReview, Display, TEXT("Writing gameplay review to %s"), *Run->Directory);
    if (!FApp::CanEverRender() || !Renderer.Contains(TEXT("Metal")) || !FSlateApplication::IsInitialized())
    {
        Run->Finish(false, TEXT("A running Metal game viewport with Slate is required."));
        return;
    }
    Run->Deadline = FPlatformTime::Seconds() + 180.0;
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Run](float) { return Run->Tick(); }));
}

#endif
