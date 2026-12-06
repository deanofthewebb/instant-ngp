#include "CoastCrewFilm.h"

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT

#include "CoastCrewDock.h"
#include "CoastCabCaseReview.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif
#include "CoastGameMode.h"
#include "CoastNumberEncounter.h"
#include "CoastPlayRecording.h"
#include "Components/StaticMeshComponent.h"
#include "Containers/Ticker.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

DEFINE_LOG_CATEGORY_STATIC(LogCoastCrewFilm, Log, All);

struct FCoastCrewFilm
{
    TWeakObjectPtr<ACoastCrewDock> Dock;
    int32 Step = 0;
    double Started = FPlatformTime::Seconds();
    double FilmStart = 0.;
    int32 LastPulse = -1;
    bool bSawWave = false;
    double SoundFinishedAt = 0.;

    bool Fail(const TCHAR* Reason)
    {
        UE_LOG(LogCoastCrewFilm, Error, TEXT("Crew film stopped at step %d: %s"), Step, Reason);
        if (FilmStart > 0.)
        {
            LoreCoastPlayRecording::ScriptedAction(Reason);
            LoreCoastPlayRecording::FinishPublicFilm(false);
        }
        return false;
    }

    // Solve the prerequisites with the same actor methods as the player's input bindings.
    // Nothing from the unrecorded lantern sequence is presented as part of the film.
    bool Prepare(ACoastCrewDock& Actor)
    {
        using Signal = ACoastNumberEncounter;
        struct FInput { bool (Signal::*Ready)() const; void (Signal::*Apply)(); };
        static constexpr FInput Inputs[] = {
            {&Signal::CanJoin, &Signal::Join}, {&Signal::CanJoin, &Signal::Join},
            {&Signal::CanReach, &Signal::Reach}, {&Signal::CanSplit, &Signal::Split},
            {&Signal::CanPlace, &Signal::Place}, {&Signal::CanSwitchGroup, &Signal::SwitchGroup},
            {&Signal::CanPlace, &Signal::Place}
        };
        auto* Pawn = Actor.Driver.IsValid() ? Cast<ACoastViewPawn>(Actor.Driver->GetPawn()) : nullptr;
        auto* Lantern = Actor.Signal.Get();
        if (!Lantern || !Pawn) return true;
        if (Step == 0)
        {
            if (Actor.bLoadedCrewSlot || Actor.Crew.HasShoreCrew() || Actor.IsQuayWorkshopOpen())
                return Fail(TEXT("Preflight requires a fresh isolated save"));
            if (!Actor.FiveCellMesh || !Actor.FiveGlove->GetStaticMesh())
                return Fail(TEXT("Prepare the articulated Five study before recording"));
            Pawn->ReturnToSignal();
            ++Step;
        }
        else if (Step <= int32(UE_ARRAY_COUNT(Inputs)))
        {
            const auto& Input = Inputs[Step - 1];
            if ((Lantern->*Input.Ready)()) { (Lantern->*Input.Apply)(); ++Step; }
        }
        else if (!Actor.InDock())
        {
            if (Actor.CanAct(ACoastCrewDock::EAction::Dock))
                Actor.Act(ACoastCrewDock::EAction::Dock);
        }
        else if (Actor.CanAct(ACoastCrewDock::EAction::BoardA))
        {
#if WITH_EDITOR
            if (FAssetCompilingManager::Get().GetNumRemainingAssets() > 0) return true;
#endif
            if (LoreCoastCabCaseReview::IsRequested())
            {
                LoreCoastCabCaseReview::StartFromDock(Actor);
                return false;
            }
            if (!LoreCoastPlayRecording::StartCrewFilm(*Actor.GetWorld()))
                return Fail(TEXT("Could not start standalone Metal viewport and audio recorder"));
            FilmStart = FPlatformTime::Seconds();
            Step = 0;
            LoreCoastPlayRecording::ScriptedAction(TEXT("dock ready with two and three"));
        }
        return true;
    }

    bool Tick()
    {
        auto* Actor = Dock.Get();
        if (!Actor) return Fail(TEXT("Dock unloaded"));
        const double Now = FPlatformTime::Seconds();
        if (FilmStart == 0.)
        {
            if (Now - Started > 90.) return Fail(TEXT("Timed out earning shore crew or opening dock"));
            return Prepare(*Actor);
        }

        const double Age = Now - FilmStart;
        if (Age >= 23.9) return Fail(TEXT("Timed out before both kept performances finished"));
        if (!Actor->InDock()) return Fail(TEXT("Dock lost view target"));
        if (!bSawWave && Actor->FiveGreetingAge > .2f &&
            !Actor->FiveGlove->GetRelativeRotation().IsNearlyZero(.5f))
        {
            bSawWave = true;
            LoreCoastPlayRecording::ScriptedAction(TEXT("glove moved at cuff"));
        }
        if (Actor->PulseIndex != LastPulse)
        {
            const bool IsSound = Actor->Quay.Maker == FCoastQuayScore::EMaker::Sound;
            const TCHAR* Maker = IsSound ? TEXT("sound") : TEXT("paper");
            const FString Event = Actor->PulseIndex >= 0
                ? FString::Printf(TEXT("%s pulse %d"), Maker, Actor->PulseIndex + 1)
                : FString::Printf(TEXT("%s playback finished"), Maker);
            LoreCoastPlayRecording::ScriptedAction(*Event);
            if (IsSound && Actor->PulseIndex < 0) SoundFinishedAt = Age;
            LastPulse = Actor->PulseIndex;
        }

        using DockAction = ACoastCrewDock::EAction;
        using QuayAction = ACoastCrewDock::EQuayAction;
        auto DockInput = [&](double Earliest, DockAction Action, const TCHAR* Description)
        {
            if (Age < Earliest || !Actor->CanAct(Action)) return;
            Actor->Act(Action);
            LoreCoastPlayRecording::ScriptedAction(Description);
            ++Step;
        };
        auto QuayInput = [&](double Earliest, QuayAction Action, const TCHAR* Description)
        {
            if (Age < Earliest || !Actor->CanUseQuay(Action)) return;
            Actor->UseQuay(Action);
            LoreCoastPlayRecording::ScriptedAction(Description);
            ++Step;
        };
        switch (Step)
        {
        case 0: DockInput(.50, DockAction::BoardA, TEXT("board two")); break;
        case 1: DockInput(1.65, DockAction::BoardB, TEXT("board three")); break;
        case 2: DockInput(3.00, DockAction::Welcome, TEXT("welcome five")); break;
        case 3:
            if (bSawWave && Actor->FiveGreetingAge < 0.f)
                DockInput(6.0, DockAction::Workshop, TEXT("open workshop"));
            break;
        case 4: QuayInput(7.8, QuayAction::Seam2, TEXT("split five into 2 and 3")); break;
        case 5: QuayInput(9.3, QuayAction::Keep, TEXT("keep paper 2|3")); break;
        case 6: QuayInput(10.2, QuayAction::Replay, TEXT("play kept paper 2|3")); break;
        case 7: QuayInput(13.2, QuayAction::Sound, TEXT("choose sound postcard")); break;
        case 8: QuayInput(14.3, QuayAction::Seam4, TEXT("split last three into 2 and 1")); break;
        case 9: QuayInput(16.0, QuayAction::Keep, TEXT("keep sound 2|2|1")); break;
        case 10: QuayInput(17.0, QuayAction::Replay, TEXT("play kept sound 2|2|1")); break;
        default:
            if (Age < 21.7 || SoundFinishedAt == 0. || Age - SoundFinishedAt < 1.55) break;
            const auto& Quay = Actor->Quay;
            if (!Actor->HasFive() || !Quay.BothMade() || !Quay.Kept[0].Valid() || !Quay.Kept[1].Valid() ||
                Quay.Kept[0].Cuts != 2 || Quay.Kept[1].Cuts != 10 ||
                Quay.Kept[0].Ids != Quay.Kept[1].Ids || Actor->bWriteFailed || Actor->bQuayWriteFailed)
                return Fail(TEXT("Saved phrase groupings or five-cell conservation failed"));
            LoreCoastPlayRecording::ScriptedAction(TEXT("two kept performances complete"));
            LoreCoastPlayRecording::FinishPublicFilm(true);
            return false;
        }
        return true;
    }
};

bool LoreCoastCrewFilm::IsRequested()
{
    return FParse::Param(FCommandLine::Get(), TEXT("LoreCoastCrewFilm"));
}

void LoreCoastCrewFilm::StartIfRequested(ACoastCrewDock& Dock)
{
    if ((!IsRequested() && !LoreCoastCabCaseReview::IsRequested()) || Dock.GetWorld()->WorldType != EWorldType::Game) return;
    if (FParse::Param(FCommandLine::Get(), TEXT("LoreCoastCrewReview")))
    {
        UE_LOG(LogCoastCrewFilm, Error, TEXT("Run the public film separately from the stills pass."));
        return;
    }
    auto Film = MakeShared<FCoastCrewFilm>();
    Film->Dock = &Dock;
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Film](float) { return Film->Tick(); }));
}
#endif
