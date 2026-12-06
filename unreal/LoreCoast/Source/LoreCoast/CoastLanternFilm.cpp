#include "CoastLanternFilm.h"

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
#include "CoastGameMode.h"
#include "CoastNumberEncounter.h"
#include "CoastPlayRecording.h"
#include "CoastSaveSlot.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif
#include "Containers/Ticker.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

DEFINE_LOG_CATEGORY_STATIC(LogLanternFilm, Log, All);

namespace
{
struct FLanternFilm
{
    TWeakObjectPtr<UWorld> World;
    TWeakObjectPtr<ACoastNumberEncounter> Lantern;
    double Started = FPlatformTime::Seconds(), FilmStart = 0., ReadySince = 0.;
    int32 Step = 0;
    bool Alternate = false;
    bool StudyBerth = false;
    bool StudyFirstPair = false;
    double BerthStart = 0.;
    bool BerthReleased = false;

    bool Fail(const TCHAR* Why)
    {
        UE_LOG(LogLanternFilm, Error, TEXT("Lantern film failed at action %d: %s"), Step, Why);
        if (FilmStart > 0.) LoreCoastPlayRecording::FinishPublicFilm(false);
        return false;
    }

    bool ReviewFirstPair(double Age, ACoastNumberEncounter& Signal)
    {
        using S = ACoastNumberEncounter;
        struct FAction { double At; bool (S::*Can)() const; void (S::*Act)(); const TCHAR* Label; };
        const FAction Inputs[] = {
            {1.5, &S::CanJoin, &S::Join, TEXT("default outer One joins the center")},
            {4.0, &S::CanSplit, &S::Split, TEXT("Two splits directly back to the default side")},
            {6.6, &S::CanChooseSide, &S::ChooseOtherSide, TEXT("choose the other outer One")},
            {7.5, &S::CanJoin, &S::Join, TEXT("opposite outer One joins the center")},
            {10.0, &S::CanSplit, &S::Split, TEXT("Two splits directly back to the opposite side")},
        };
        if (Step < UE_ARRAY_COUNT(Inputs))
        {
            auto& Input = Inputs[Step];
            if (Age < Input.At) return true;
            const bool bTwo = Step == 1 || Step == 4;
            if (!(Signal.*Input.Can)() || !Signal.HasReviewedOnePose(bTwo ? 1 : 3) ||
                (bTwo && !Signal.HasStudyGroupPose(2)) || Signal.CanReach() || Signal.IsSignalSolved())
                return Fail(Input.Label);
            const FText Before = Signal.GetObjective();
            (Signal.*Input.Act)();
            if (Step == 2 && Before.EqualTo(Signal.GetObjective()))
                return Fail(TEXT("Pair choice did not switch sides"));
            LoreCoastPlayRecording::ScriptedAction(Input.Label);
            ++Step;
        }
        else if (Age >= 15.5)
        {
            if (!Signal.HasReviewedOnePose(3) || Signal.CanSplit() || Signal.CanReach() || Signal.IsSignalSolved())
                return Fail(TEXT("Three separate Ones expected after both direct splits"));
            LoreCoastPlayRecording::ScriptedAction(TEXT("verified three loose Ones after the second split"));
            LoreCoastPlayRecording::FinishPublicFilm(true);
            return false;
        }
        return true;
    }

    bool Tick()
    {
        const double Now = FPlatformTime::Seconds();
        if (!World.IsValid()) return Fail(TEXT("World closed"));
        auto* PC = World->GetFirstPlayerController();
        auto* Pawn = PC ? Cast<ACoastViewPawn>(PC->GetPawn()) : nullptr;
        if (!FilmStart && Now - Started > 180.) return Fail(TEXT("Timed out preparing the signal camera"));
        if (!Pawn) return true;
        if (!Lantern.IsValid())
        {
            TActorIterator<ACoastNumberEncounter> It(World.Get());
            if (!It) return true;
            Lantern = *It;
            if (UGameplayStatics::DoesSaveGameExist(CoastSaveSlot(TEXT("LoreCoastLantern")), 0) ||
                !Lantern->HasReviewedOnePose(3)) return Fail(TEXT("A fresh three-One encounter is required"));
            Pawn->ReturnToSignal();
        }
        auto& Signal = *Lantern.Get();
        if (!FilmStart)
        {
#if WITH_EDITOR
            if (FAssetCompilingManager::Get().GetNumRemainingAssets() > 0) { ReadySince = 0.; return true; }
#endif
            if (!ReadySince) ReadySince = Now;
            if (Now - ReadySince < 1.5 || !Pawn->IsAtSignal() || PC->GetViewTarget() != Pawn) return true;
            if (!LoreCoastPlayRecording::StartLanternFilm(*World)) return Fail(TEXT("Metal viewport or game mixer unavailable"));
            if (StudyBerth) Pawn->LimitFerryReviewTo(2.98f);
            FilmStart = FPlatformTime::Seconds();
            LoreCoastPlayRecording::ScriptedAction(Alternate ? TEXT("alternate side ready") : TEXT("default side ready"));
            return true;
        }
        const double Age = Now - FilmStart;
        if (Age >= (StudyBerth ? 29. : 23.)) return Fail(TEXT("Signal or ferry failed to finish"));
        if (Signal.IsChangingShape()) return true;
        if (StudyFirstPair) return ReviewFirstPair(Age, Signal);
        using S = ACoastNumberEncounter;
        struct FInput { double At; bool (S::*Ready)() const; void (S::*Do)(); const TCHAR* Name; };
        // The two takes make opposite initial pairs, send the loose One to opposite
        // sides, and fill the same signal's two stations in opposite orders.
        const FInput Inputs[] = {
            {.55, &S::CanChooseSide, &S::ChooseOtherSide, TEXT("choose other initial pair")},
            {1.45, &S::CanJoin, &S::Join, TEXT("join one and one")},
            {3.85, &S::CanJoin, &S::Join, TEXT("join two and one")},
            {6.15, &S::CanReach, &S::Reach, TEXT("reach for the signal")},
            {8.25, &S::CanChooseSide, &S::ChooseOtherSide, TEXT("choose other split side")},
            {9.10, &S::CanSplit, &S::Split, TEXT("split three")},
            {11.05, &S::CanSwitchGroup, &S::SwitchGroup, TEXT("select one first")},
            {12.0, &S::CanPlace, &S::Place, TEXT("place first group")},
            {13.7, &S::CanSwitchGroup, &S::SwitchGroup, TEXT("select remaining group")},
            {14.45, &S::CanPlace, &S::Place, TEXT("place remaining group")}
        };
        if (Step < UE_ARRAY_COUNT(Inputs))
        {
            if (!Alternate && (Step == 0 || Step == 6)) { ++Step; return true; }
            // Joining from opposite sides already reverses the default split side.
            // Flip it in both takes to exercise the player's explicit split control.
            const auto& Input = Inputs[Step];
            if (Age < Input.At) return true;
            if (!(Signal.*Input.Ready)()) return Fail(Input.Name);
            (Signal.*Input.Do)();
            LoreCoastPlayRecording::ScriptedAction(Input.Name);
            ++Step;
        }
        else if (StudyBerth && !BerthReleased)
        {
            // Hold the reply camera after the horn. World time and the water
            // material keep running; only the cut's return to the pier waits.
            if (Pawn->FerryAnswer().Seconds < 2.98f || !Pawn->IssuedFerryHorn()) return true;
            if (!BerthStart)
            {
                BerthStart = Now;
                LoreCoastPlayRecording::ScriptedAction(TEXT("held berth camera begins"));
            }
            else if (Now - BerthStart >= 6.)
            {
                Pawn->LimitFerryReviewTo(FCoastFerryAnswer::End);
                BerthReleased = true;
                LoreCoastPlayRecording::ScriptedAction(TEXT("release berth camera"));
            }
        }
        else if (Age >= 20.5 && !Pawn->IsFerryAnswerPlaying())
        {
            if (!Signal.IsSignalSolved() || !Signal.HasReviewedOnePose(1) ||
                !Signal.HasStudyGroupPose(2) || !Pawn->IssuedFerryHorn()) return Fail(TEXT("Missing solved pair, One or ferry horn"));
            LoreCoastPlayRecording::ScriptedAction(TEXT("horn finished and player camera returned"));
            LoreCoastPlayRecording::FinishPublicFilm(true);
            return false;
        }
        return true;
    }
};
}

bool LoreCoastLanternFilm::IsRequested()
{
    return FParse::Param(FCommandLine::Get(), TEXT("LoreCoastLanternFilm"));
}

void LoreCoastLanternFilm::StartIfRequested(UWorld& World)
{
    if (!IsRequested() || World.WorldType != EWorldType::Game) return;
    auto Run = MakeShared<FLanternFilm>();
    Run->World = &World;
    Run->Alternate = FParse::Param(FCommandLine::Get(), TEXT("LoreCoastOtherBank"));
    Run->StudyFirstPair = FParse::Param(FCommandLine::Get(), TEXT("LoreCoastPairSplitStudy"));
    Run->StudyBerth = FParse::Param(FCommandLine::Get(), TEXT("LoreCoastBerthStudy"));
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Run](float) { return Run->Tick(); }));
}
#endif
