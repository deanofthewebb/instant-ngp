#include "CoastMapRoom.h"

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
#include "CoastPlayRecording.h"
#include "CoastEightCourtyard.h"
#include "Engine/World.h"

void ACoastMapRoom::AdvanceReview(float Dt)
{
    using A=EAction;
    using Stage=FCoastShadowPuzzle::EStage;
    struct FBeat { float Hold; A Action; const TCHAR* Mark; };
    static const FBeat Beats[]={
        {1.4f,A::Read,TEXT("reader tries the shell socket")},
        {.9f,A::DialRight,TEXT("reader slides to the ferry engraving")},
        {.8f,A::Read,TEXT("ferry socket opens the shutter puzzle")},
        {1.6f,A::Split,TEXT("Three splits into Two and One")},
        {.83f,A::TwoCatch,TEXT("Two tests the paired catch")},
        {.8f,A::TwoCatch,TEXT("Two steps back from the catch")},
        {.65f,A::Split,TEXT("the same three cells regroup")},
        {.8f,A::Split,TEXT("Three offers the two floor catches")},
        {.75f,A::OneCatch,TEXT("One takes the single catch first")},
        {.9f,A::TwoCatch,TEXT("Two takes the pair and the shutter rises")},
        {1.3f,A::Lift,TEXT("the paper ferry enters the beam")},
        {.38f,A::Skip,TEXT("skip restores the player's sailing camera")},
        {.85f,A::Replay,TEXT("the optical reveal plays through")},
    };
    ReviewAge+=Dt;
    auto Finish=[this](bool Success)
    {
        bRunningReview=false;
        UE_LOG(LogTemp,Display,TEXT("Map room review %s stage=%d beacons=%u"),
            Success?TEXT("completed"):TEXT("failed"),int(Progress.Stage),Progress.Beacons);
        LoreCoastPlayRecording::FinishPublicFilm(Success);
    };
    if (ReviewStep<int(UE_ARRAY_COUNT(Beats)))
    {
        const auto& Beat=Beats[ReviewStep];
        if (ReviewAge<Beat.Hold) return;
        if (!Available(Beat.Action) || !LoreCoastPlayRecording::ScriptedAction(Beat.Mark)) { Finish(false); return; }
        Use(Beat.Action); ++ReviewStep; ReviewAge=0.f; return;
    }
    const int Beacon=ReviewStep-int(UE_ARRAY_COUNT(Beats));
    if (Beacon<2)
    {
        if (ReviewAge>12.f || Progress.Stage!=Stage::Sailing) { Finish(false); return; }
        if (InsertTime>=0.f || ReviewAge<.65f) return;
        const auto ScreenPoint=GetActorTransform().InverseTransformPosition(Projection.CenterOnScreen());
        const FVector Target=Beacon==0 ? FVector(55,0,149) : FVector(-54,0,169);
        if (Progress.Beacons & (1u<<Beacon))
        {
            if (!LoreCoastPlayRecording::ScriptedAction(Beacon==0?TEXT("west light reached by steering the visible shadow"):
                TEXT("east light reached by steering the visible shadow"))) { Finish(false); return; }
            ++ReviewStep; ReviewAge=0.f; return;
        }
        // Navigate using the on-screen projection and the normal input delta.
        // No direct beacon, pose or progression writes take part in this review.
        const auto D=Target-ScreenPoint;
        Steer(FMath::Clamp(-D.X*.035,-1.,1.)*Dt,FMath::Clamp(D.Z*.048,-1.,1.)*Dt);
    }
    else AdvanceSevenReview();
}

void ACoastMapRoom::AdvanceSevenReview()
{
    using R=FCoastSevenPuzzle::EAction;
    struct FRailBeat { R Action; int LookAt; const TCHAR* Caption; };
    static const FRailBeat Beats[]={
        {R::Begin,-1,TEXT("both harbor lights invite Seven to the screen")},
        {R::Regroup,-1,TEXT("the same Seven splits into Five and Two")},
        {R::BraceFeet,-1,TEXT("Two steadies the two feet")},
        {R::BraceFeet,-1,TEXT("Two steps away and the rail will not travel")},
        {R::HoldRail,-1,TEXT("Five takes the high rail grip")},
        {R::BraceFeet,-1,TEXT("Two takes both feet again; let the center shadow settle")},
        {R::TowardLamp,2,TEXT("slide from the middle stop toward the lamp")},
        {R::TowardLamp,1,TEXT("slide to the widest shadow")},
        {R::TowardScreen,0,TEXT("observe the widest boat and return toward the screen")},
        {R::TowardScreen,1,TEXT("pass back through the middle")},
        {R::TowardScreen,2,TEXT("move to the fourth stop")},
        {R::TowardScreen,3,TEXT("move nearest to the screen")},
        {R::TowardLamp,4,TEXT("compare the smallest outline and return one stop")},
        {R::KeepOutline,3,TEXT("keep the fourth outline for the paper theatre")},
        {R::Regroup,-1,TEXT("the seven original cells reassemble and reset the rig")},
        {R::Regroup,-1,TEXT("split the crew to revisit the chosen shadow")},
        {R::BraceFeet,-1,TEXT("Two braces the feet first")},
        {R::HoldRail,-1,TEXT("Five holds the rail again")},
        {R::Recall,2,TEXT("recall the saved fourth outline")},
        {R::Back,3,TEXT("return to the original two lit harbor beacons")},
    };
    auto End=[this](bool Passed)
    {
        bRunningReview=false;
        UE_LOG(LogTemp,Display,TEXT("Map room review %s stage=%d beacons=%u SevenFavorite=%d checkedRailBeats=%d"),
            Passed?TEXT("completed"):TEXT("failed"),int(Progress.Stage),Progress.Beacons,SevenProgress.Favorite+1,SevenReviewStep);
        LoreCoastPlayRecording::FinishPublicFilm(Passed);
    };
    if (SevenReviewStep==UE_ARRAY_COUNT(Beats))
    {
        if (ReviewAge<.48f) return;
        const bool Passed=!SevenProgress.Active && OriginalChart==Progress.Encode() && VerifySavedTheatre();
        if (Passed) LoreCoastPlayRecording::ScriptedAction(TEXT("fresh saved rail preserves the fourth outline and original shutter outcome"));
        if (Passed && FParse::Param(FCommandLine::Get(),TEXT("LoreCoastEightReview")))
        {
            bRunningReview=false;
            if (ACoastEightCourtyard::Enter(*this)) return;
            End(false);return;
        }
        End(Passed); return;
    }
    const auto& Beat=Beats[SevenReviewStep];
    if (ReviewAge>7.f)
    {
        UE_LOG(LogTemp,Error,TEXT("Seven review timed out at beat %d, stop=%d measured=%.2f expected=%.2f"),
            SevenReviewStep,SevenProgress.Stop,SevenStage.LastWidthCm(),FCoastSevenPuzzle::ShadowWidth(SevenProgress.Stop));
        End(false);return;
    }
    if (ReviewAge<.76f) return;
    if (Beat.LookAt>=0 && (!SevenProgress.AtStop() || SevenProgress.Stop!=Beat.LookAt)) return;
    if (!CanSeven(Beat.Action) || !LoreCoastPlayRecording::ScriptedAction(Beat.Caption)) {End(false);return;}
    if (SevenReviewStep==0) OriginalChart=Progress.Encode();
    UseSeven(Beat.Action);
    if (SevenReviewStep==3 && CanSeven(R::TowardLamp)) {End(false);return;}
    if (SevenReviewStep==13 && (SevenProgress.Favorite!=3 || SevenProgress.Seen!=FCoastSevenPuzzle::AllStops)) {End(false);return;}
    if (SevenReviewStep==14 && (SevenProgress.Split || SevenProgress.Seen || SevenProgress.Stop!=2 || SevenProgress.Favorite!=3))
        {End(false);return;}
    ++SevenReviewStep;
    ReviewAge=0.f;
}
#endif
