#include "CoastTwentyOneOverlook.h"
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
#include "CoastMapRoom.h"
#include "CoastPlayRecording.h"
#include "CoastChapters.h"
#include "Components/StaticMeshComponent.h"

// Scripted public review of mission 21 through the same actions as the keys and buttons.
void ACoastTwentyOneOverlook::Review(float Dt)
{
    using A=FCoastTwentyOnePuzzle::EAction;
    struct FBeat {A Action;const TCHAR* Mark;};
    static const FBeat Beats[]={
        {A::Regroup,TEXT("twenty-one splits into Twenty and One: 20 + 1 = 21")},
        {A::TwentyToRibbon,TEXT("Twenty holds the old twenty-mark survey ribbon")},
        {A::Stretch,TEXT("five marks along the path")},
        {A::Stretch,TEXT("ten marks")},
        {A::Stretch,TEXT("fifteen marks")},
        {A::Stretch,TEXT("twenty marks: the ribbon ends where the old map ends")},
        {A::OneToEnd,TEXT("One walks to the ribbon's end")},
        {A::StepEast,TEXT("One tries east: the overlook rail")},
        {A::StepNorth,TEXT("One tries north: the hedge")},
        {A::StepSouth,TEXT("One steps south toward the inlet and marks the new end: twenty-one")},
        {A::TraceEast,TEXT("trace east on the chart: it does not match the ground")},
        {A::TraceSouth,TEXT("trace the bend south on the chart")},
        {A::Regroup,TEXT("twenty-one rejoins")},
        {A::Walk,TEXT("twenty-one walks the measured route: twenty marks and one more")}
    };
    ReviewTime+=Dt;
    auto Finish=[&](bool Pass,const TCHAR* Why)
    {
        UE_LOG(LogTemp,Display,TEXT("Twenty-One overlook review %s beats=%d marks=%d flagged=%d traced=%d walked=%d completeArt=%d %s"),
            Pass?TEXT("completed"):TEXT("failed"),ReviewStep,Puzzle.Marks(),int(Puzzle.Flagged),int(Puzzle.Traced),int(Puzzle.Walked),int(bArt),Why);
        bReview=false;
        // The combined public review continues from the map room to the next chapter in story order.
        if (Pass && CoastChapters::WantsNextReview(21) && MapRoom.IsValid())
        {
            Back();
            if (CoastChapters::EnterNext(21,*MapRoom.Get())) return;
            Pass=false;
        }
        LoreCoastPlayRecording::FinishPublicFilm(Pass);
    };
    if (ReviewTime>14.f) {Finish(false,TEXT("timed out"));return;}
    // Let the ribbon unroll, One come back and the walk finish before the next choice.
    if (ReviewTime<1.1f || Busy>0.f || WalkClock>=0.f) return;
    if (!bArt) {Finish(false,TEXT("art missing"));return;}
    TSet<FIntVector> Places;
    for (const auto& Unit:Units) if (Unit.IsValid()) Places.Add(FIntVector(Unit->GetRelativeLocation()));
    if (Places.Num()!=21) {Finish(false,TEXT("cells overlap or went missing"));return;}
    // The ground and the chart must show what the rules say.
    for (int J=0;J<4;++J)
        if (FMath::Abs(Lay[J]-(J<Puzzle.Stretched ? 1.f : 0.f))>.02f) {Finish(false,TEXT("the ribbon does not show its marks"));return;}
    if (Flag->IsVisible()!=Puzzle.Flagged || Bend->IsVisible()!=Puzzle.Traced) {Finish(false,TEXT("the flag or the chart is out of step"));return;}
    // One stands on the new stone once it is marked, 24 cm south of mark twenty.
    const FVector One=Units[20]->GetRelativeLocation();
    if (Puzzle.Split && Puzzle.Flagged && (FMath::Abs(One.Y+24.)>1. || FMath::Abs(One.X-(138.-14.5*19.))>1.)) {Finish(false,TEXT("One is not on the new end"));return;}
    if (ReviewStep==UE_ARRAY_COUNT(Beats))
    {
        FCoastTwentyOnePuzzle Disk;
        const bool Valid=Restore(Slot,Disk) && Disk.Encode()==Puzzle.Encode() && Disk.Complete() && Disk.Marks()==20 && !Disk.Split &&
            Disk.Tried==7u;
        if (!Valid || !MapRoom.IsValid()) {Finish(false,TEXT("saved survey differs"));return;}
        Back();
        const bool Reopened=Enter(*MapRoom.Get());
        const bool ReturnValid=Reopened && Puzzle.Encode()==Disk.Encode() && HasSavedSurvey() && Bend->IsVisible() && Flag->IsVisible();
        LoreCoastPlayRecording::ScriptedAction(TEXT("reopen the overlook with the bend on the chart and the flag at mark twenty-one"));
        ReviewStep=UE_ARRAY_COUNT(Beats);
        Finish(ReturnValid,ReturnValid?TEXT("reopened"):TEXT("reopen differs"));
        return;
    }
    const auto& Beat=Beats[ReviewStep];
    // The ribbon needs Twenty; One needs the whole ribbon; the chart needs the flag; the walk needs Twenty-One.
    if (ReviewStep==1 && Can(A::Stretch)) {Finish(false,TEXT("the ribbon unrolled without Twenty"));return;}
    if (ReviewStep==5 && Can(A::OneToEnd)) {Finish(false,TEXT("One walked a ribbon that was not laid"));return;}
    if (ReviewStep==9 && (Puzzle.Flagged || Can(A::TraceSouth))) {Finish(false,TEXT("the chart was traced before the new end was found"));return;}
    if (ReviewStep==11 && (Puzzle.Traced || !Puzzle.MissedTrace())) {Finish(false,TEXT("a wrong trace was accepted"));return;}
    if (ReviewStep==12 && Can(A::Walk)) {Finish(false,TEXT("the route was walked without Twenty-One"));return;}
    if (!Can(Beat.Action)) {Finish(false,Beat.Mark);return;}
    if (!LoreCoastPlayRecording::ScriptedAction(Beat.Mark)) {Finish(false,TEXT("recorder refused the action"));return;}
    Use(Beat.Action);
    ++ReviewStep;ReviewTime=0.f;
}
#endif
