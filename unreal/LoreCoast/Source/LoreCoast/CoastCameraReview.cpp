#include "CoastCameraReview.h"

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT

#include "CoastExplorerComponent.h"
#include "CoastGameMode.h"
#include "CoastPlayRecording.h"
#include "CoastRoleSession.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif
#include "Containers/Ticker.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

DEFINE_LOG_CATEGORY_STATIC(LogCoastCameraReview, Log, All);

struct FCoastCameraReview
{
    enum class EShot { Prepare, Choose, Discover, Reply, Meet, Away, Across, Toward, Settle };
    TWeakObjectPtr<ACoastRoleSession> Session;
    ECoastSibling Lead;
    EShot Shot = EShot::Prepare;
    double Started = FPlatformTime::Seconds(), Next = 0., LastMove = 0.;
    FVector LegStart;
    float Across = 0.;
    bool bLoaded = false;

    bool Fail(const TCHAR* Why)
    {
        UE_LOG(LogCoastCameraReview, Error, TEXT("Private camera review failed: %s"), Why);
        LoreCoastPlayRecording::FinishCameraReview(false);
        if (Session.IsValid()) Session->bCameraReviewRunning = false;
        return false;
    }

    bool Prepare(ACoastRoleSession& Actor, double Now)
    {
        if (Now - Started > 300.) return Fail(TEXT("Timed out warming the two local roles"));
        if (!Actor.Driver.IsValid() || !Actor.Player.IsValid()) return true;
        if (!bLoaded)
        {
            if (!Actor.IsChoosing() || !Actor.StorySlot.Contains(TEXT("_CameraQA_")) ||
                UGameplayStatics::DoesSaveGameExist(Actor.StorySlot, 0))
                return Fail(TEXT("An unused isolated story save is required"));
            const auto Other = Lead == ECoastSibling::Explorer ? ECoastSibling::Navigator : ECoastSibling::Explorer;
            if (!Actor.Player->SetExplorerRole(Actor.RoleKey(Lead)) ||
                !Actor.Companion->LoadRole(Actor.RoleKey(Other))) return Fail(TEXT("Both local role rigs must load"));
            // The two returning portrait cameras have separate posed meshes. Warm both in
            // the isolated review before measuring their motion; the game still runs its
            // normal Choose, radio call and reunion after recording starts.
            for (const ECoastSibling Role : {Lead,Other})
            {
                Actor.BeginPortrait(Role,true,0.);
                if (!Actor.InPortrait()) return Fail(TEXT("Private portrait could not be prepared"));
                Actor.FinishPortrait();
            }
            Actor.Companion->SetVisibility(false);
            bLoaded = true;
            Next = Now + .8;
        }
#if WITH_EDITOR
        if (FAssetCompilingManager::Get().GetNumRemainingAssets() > 0) { Next = Now + .8; return true; }
#endif
        if (Now < Next) return true;
        if (!LoreCoastPlayRecording::StartCameraReview(*Actor.GetWorld())) return Fail(TEXT("Metal viewport unavailable"));
        Actor.bCameraReviewRunning = true;
        Shot = EShot::Choose;
        Next = Now + .45;
        return true;
    }

    void BeginLeg(EShot Direction, ACoastViewPawn& Pawn, double Now, double Duration, const TCHAR* Description)
    {
        Shot = Direction;
        Next = Now + Duration;
        LastMove = Now;
        LegStart = Pawn.GetActorLocation();
        LoreCoastPlayRecording::ScriptedAction(Description);
    }

    bool Walk(ACoastRoleSession& Actor, double Now)
    {
        auto& Pawn = *Actor.Player.Get();
        if (Actor.Driver->GetViewTarget() != &Pawn || !Actor.HasMetSibling())
            return Fail(TEXT("Walking camera or playable pair unavailable"));
        const float Delta = FMath::Clamp(FMath::Min(Next, Now) - LastMove, 0., .15);
        LastMove = Now;
        Pawn.Travel(Shot == EShot::Across ? Across * 112.f * Delta : 0.f,
            Shot == EShot::Away ? 90.f * Delta : Shot == EShot::Toward ? -110.f * Delta : 0.f);
        if (Now < Next) return true;
        if (FVector::Dist2D(LegStart, Pawn.GetActorLocation()) < 35.)
            return Fail(TEXT("A walking leg did not travel across the pier"));
        if (Shot == EShot::Away) BeginLeg(EShot::Across, Pawn, Now, 2.65, TEXT("walk across the camera"));
        else if (Shot == EShot::Across) BeginLeg(EShot::Toward, Pawn, Now, 3.35, TEXT("turn toward the camera"));
        else
        {
            Shot = EShot::Settle;
            Next = Now + .75;
            LoreCoastPlayRecording::ScriptedAction(TEXT("settle on the pier"));
        }
        return true;
    }

    bool Tick()
    {
        auto* Actor = Session.Get();
        if (!Actor) return Fail(TEXT("Story session closed"));
        const double Now = FPlatformTime::Seconds();
        if (Shot == EShot::Prepare) return Prepare(*Actor, Now);
        if (Shot == EShot::Away || Shot == EShot::Across || Shot == EShot::Toward) return Walk(*Actor, Now);
        if (Now < Next || Actor->InPortrait()) return true;
        switch (Shot)
        {
        case EShot::Choose:
            Actor->Choose(Lead);
            if (!Actor->InPortrait() || Actor->ActiveRole() != Lead) return Fail(TEXT("Opening portrait unavailable"));
            LoreCoastPlayRecording::ScriptedAction(Lead == ECoastSibling::Explorer
                ? TEXT("explorer opening dolly") : TEXT("navigator opening dolly"));
            Shot = EShot::Discover;
            Next = Now + 3.65;
            break;
        case EShot::Discover:
            Actor->Advance();
            LoreCoastPlayRecording::ScriptedAction(TEXT("inspect opening clue"));
            if (Actor->Story.Chapter == FCoastRoleProgress::EChapter::Meet) Shot = EShot::Reply;
            Next = Now + 1.05;
            break;
        case EShot::Reply:
            Actor->Ask();
            if (!Actor->InPortrait() || Actor->PortraitRole != Actor->Story.Partner())
                return Fail(TEXT("Partner reply portrait unavailable"));
            LoreCoastPlayRecording::ScriptedAction(TEXT("partner reply dolly"));
            Shot = EShot::Meet;
            Next = Now + 3.75;
            break;
        case EShot::Meet:
            Actor->Advance();
            if (!Actor->HasMetSibling() || !Actor->Companion->HasRole() || !Actor->Companion->IsVisible())
                return Fail(TEXT("Companion did not join the walking camera"));
            Across = Actor->Player->GetActorLocation().X < 0. ? -1.f : 1.f;
            BeginLeg(EShot::Away, *Actor->Player.Get(), Now, 2.2, TEXT("meet and walk away from camera"));
            break;
        case EShot::Settle:
            if (Actor->bSaveFailed || Actor->bUnreadable) return Fail(TEXT("Isolated role save failed"));
            LoreCoastPlayRecording::ScriptedAction(TEXT("walking camera review complete"));
            LoreCoastPlayRecording::FinishCameraReview(true);
            Actor->bCameraReviewRunning = false;
            return false;
        default: break;
        }
        return true;
    }
};

void LoreCoastCameraReview::StartIfRequested(ACoastRoleSession& Session)
{
    FString Lead;
    const TCHAR* Cmd = FCommandLine::Get();
    if (Session.GetWorld()->WorldType != EWorldType::Game || !FParse::Value(Cmd, TEXT("LoreCoastCameraLead="), Lead)) return;
    if ((!Lead.Equals(TEXT("Explorer"), ESearchCase::IgnoreCase) && !Lead.Equals(TEXT("Navigator"), ESearchCase::IgnoreCase)) ||
        !UCoastExplorerComponent::IsRequested() || FParse::Param(Cmd, TEXT("LoreCoastStoryRecord")) ||
        FParse::Param(Cmd, TEXT("LoreCoastPortraitReview")) || FParse::Param(Cmd, TEXT("LoreCoastRecord")))
    {
        UE_LOG(LogCoastCameraReview, Error, TEXT("Use one private camera lead with local roles enabled and no other capture mode."));
        return;
    }
    auto Review = MakeShared<FCoastCameraReview>();
    Review->Session = &Session;
    Review->Lead = Lead.Equals(TEXT("Explorer"), ESearchCase::IgnoreCase) ? ECoastSibling::Explorer : ECoastSibling::Navigator;
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Review](float) { return Review->Tick(); }));
}
#endif
