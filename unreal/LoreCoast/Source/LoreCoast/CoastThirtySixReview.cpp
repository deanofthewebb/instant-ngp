#include "CoastThirtySixFloor.h"
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
#include "CoastMapRoom.h"
#include "CoastPlayRecording.h"
#include "CoastChapters.h"
#include "Components/StaticMeshComponent.h"

// Scripted public review of mission 36 through the same actions as the keys and buttons.
void ACoastThirtySixFloor::Review(float Dt)
{
    using A=FCoastThirtySixPuzzle::EAction;
    using EPiece=FCoastThirtySixPuzzle::EPiece;
    struct FBeat {A Action;const TCHAR* Mark;};
    static const FBeat Beats[]={
        {A::Regroup,TEXT("thirty-six splits into two Eighteens: 18 + 18 = 36")},
        {A::LeftLatch,TEXT("an Eighteen stands on the left floor latch: one bolt draws back, and the plan stays put")},
        {A::RightLatch,TEXT("the other Eighteen stands on the right latch: both held at once, and the plan comes free")},
        {A::Regroup,TEXT("thirty-six rejoins, six by six, on the clear planning mat")},
        {A::Turn,TEXT("a quarter turn: the listening bench lands in the doorway")},
        {A::Turn,TEXT("another quarter turn: the screen stands across the door")},
        {A::Turn,TEXT("a third quarter turn: the screen faces the steps, the aisle meets the door, the bench is clear")},
        {A::TurnBack,TEXT("turn it back to compare: the screen blocks the door again")},
        {A::Turn,TEXT("and forward once more to the plan that fits")},
        {A::Walk,TEXT("walk the route: in at the door, along the aisle, up to the listening bench")},
        {A::Lock,TEXT("lock the plan for the evening show")}
    };
    ReviewTime+=Dt;
    auto Finish=[&](bool Pass,const TCHAR* Why)
    {
        UE_LOG(LogTemp,Display,TEXT("Thirty-Six floor review %s beats=%d freed=%d turn=%d walked=%d locked=%d completeArt=%d %s"),
            Pass?TEXT("completed"):TEXT("failed"),ReviewStep,int(Puzzle.Freed),Puzzle.Turn,int(Puzzle.Walked),int(Puzzle.Locked),int(bArt),Why);
        bReview=false;
        // The combined public review continues from the map room to the next chapter in story order.
        if (Pass && CoastChapters::WantsNextReview(36) && MapRoom.IsValid())
        {
            Back();
            if (CoastChapters::EnterNext(36,*MapRoom.Get())) return;
            Pass=false;
        }
        LoreCoastPlayRecording::FinishPublicFilm(Pass);
    };
    if (ReviewTime>9.f) {Finish(false,TEXT("timed out"));return;}
    // Let the Eighteens arrive, the plan settle and the walker reach the bench before the next choice.
    if (ReviewTime<1.1f || Busy>0.f || Trip<1.f) return;
    if (!bArt) {Finish(false,TEXT("art missing"));return;}
    TSet<FIntVector> Places;
    for (const auto& Unit:Units) if (Unit.IsValid()) Places.Add(FIntVector(Unit->GetRelativeLocation()));
    if (Places.Num()!=36) {Finish(false,TEXT("cells overlap or went missing"));return;}
    // The plan must lie at the turn the rules say, each bolt where its latch says, the walker where
    // the route says, and the show screen lit only for a locked plan.
    if (FMath::Abs(FRotator::NormalizeAxis(PlanTile->GetRelativeRotation().Yaw-90.*Puzzle.Turn))>1.)
        {Finish(false,TEXT("the plan does not show its turn"));return;}
    for (int B=0;B<2;++B)
    {
        const bool Drawn=!Puzzle.Locked && (Puzzle.Freed || (Puzzle.Split && Puzzle.Hold[B]));
        if (!FMath::IsNearlyEqual(Pull[B],Drawn ? 1.f : 0.f,.02f)) {Finish(false,TEXT("a bolt does not show its latch"));return;}
    }
    // The walker waits on the ramp left of the door, or stands on the aisle's bench end: one plan position is 15 cm.
    const auto BenchEnd=FCoastThirtySixPuzzle::Turned(FCoastThirtySixPuzzle::Aisle[6],Puzzle.Turn);
    const FVector2D Want=Puzzle.Walked ? FVector2D((2.5-BenchEnd.X)*15.,(BenchEnd.Y-2.5)*15.) : FVector2D(52.5,-22.5);
    if (FVector2D::Distance(FVector2D(Stroller->GetRelativeLocation()),Want)>1.) {Finish(false,TEXT("the walker is not where the route says"));return;}
    if (ShowPicture->IsVisible()!=Puzzle.Locked) {Finish(false,TEXT("the show screen is out of step"));return;}
    if (ReviewStep==UE_ARRAY_COUNT(Beats))
    {
        FCoastThirtySixPuzzle Disk;
        const bool Valid=Restore(Slot,Disk) && Disk.Encode()==Puzzle.Encode() && Disk.Complete() && Disk.Fits() && Disk.Walked &&
            Disk.Turn==3 && !Disk.Split;
        if (!Valid || !MapRoom.IsValid()) {Finish(false,TEXT("saved plan differs"));return;}
        Back();
        const bool Reopened=Enter(*MapRoom.Get());
        const bool ReturnValid=Reopened && Puzzle.Encode()==Disk.Encode() && HasSavedPlan() && ShowPicture->IsVisible() &&
            FMath::Abs(FRotator::NormalizeAxis(PlanTile->GetRelativeRotation().Yaw-270.))<1.;
        LoreCoastPlayRecording::ScriptedAction(TEXT("reopen the pavilion with the plan locked and the show screen lit"));
        ReviewStep=UE_ARRAY_COUNT(Beats);
        Finish(ReturnValid,ReturnValid?TEXT("reopened"):TEXT("reopen differs"));
        return;
    }
    const auto& Beat=Beats[ReviewStep];
    // The plan turns only for Thirty-Six, and only once both latches have been held together.
    if (ReviewStep==0 && (Can(A::Turn) || Can(A::LeftLatch))) {Finish(false,TEXT("the plan or a latch moved before Thirty-Six split"));return;}
    if (ReviewStep==2 && (Puzzle.Freed || Can(A::Turn))) {Finish(false,TEXT("one latch freed the plan"));return;}
    if (ReviewStep==3 && (!Puzzle.Freed || Can(A::Turn))) {Finish(false,TEXT("the plan turned without Thirty-Six"));return;}
    // Each turn that does not fit names its own piece, and cannot be walked.
    static const EPiece Named[]={EPiece::Aisle,EPiece::Bench,EPiece::Screen};
    if (ReviewStep>=4 && ReviewStep<=6 && (Puzzle.Wrong()!=Named[ReviewStep-4] || Can(A::Walk)))
        {Finish(false,TEXT("a plan that does not fit was accepted"));return;}
    // Only a walked route can be locked.
    if (ReviewStep==9 && (!Puzzle.Fits() || Can(A::Lock))) {Finish(false,TEXT("the plan could be locked before its route was walked"));return;}
    if (!Can(Beat.Action)) {Finish(false,Beat.Mark);return;}
    if (!LoreCoastPlayRecording::ScriptedAction(Beat.Mark)) {Finish(false,TEXT("recorder refused the action"));return;}
    Use(Beat.Action);
    ++ReviewStep;ReviewTime=0.f;
}
#endif
