#include "CoastThirtyCanopy.h"
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
#include "CoastMapRoom.h"
#include "CoastPlayRecording.h"
#include "CoastChapters.h"
#include "Components/StaticMeshComponent.h"

// Scripted public review of mission 30 through the same actions as the keys and buttons.
void ACoastThirtyCanopy::Review(float Dt)
{
    using A=FCoastThirtyPuzzle::EAction;
    using ESpot=FCoastThirtyPuzzle::ESpot;
    using ERefusal=FCoastThirtyPuzzle::ERefusal;
    struct FBeat {A Action;const TCHAR* Mark;};
    static const FBeat Beats[]={
        {A::Regroup,TEXT("thirty splits into two Fifteens: 15 + 15 = 30")},
        {A::LeftWheel,TEXT("a Fifteen holds the left handwheel")},
        {A::RaiseLeft,TEXT("one turn: the left half stands at five marks")},
        {A::RaiseLeft,TEXT("ten marks on the left")},
        {A::RaiseLeft,TEXT("fifteen marks on the left: three fives make fifteen")},
        {A::RightWheel,TEXT("the other Fifteen holds the right handwheel")},
        {A::RaiseRight,TEXT("the right half stands at five marks")},
        {A::RaiseRight,TEXT("ten marks on the right")},
        {A::Latch,TEXT("try the ridge latch: fifteen against ten is uneven, and it stays open")},
        {A::RaiseRight,TEXT("fifteen marks on the right: the roofline is level")},
        {A::Latch,TEXT("latch the ridge: 15 + 15 = 30, and the roofline is joined")},
        {A::Regroup,TEXT("thirty rejoins beneath the big top")},
        {A::Rehearse,TEXT("thirty rehearses: five, ten, fifteen, and again")},
        {A::ScreenCentre,TEXT("try the paper screen at the centre: it hides the stage from the inlet")},
        {A::ScreenLeft,TEXT("the paper screen stands at the front left")},
        {A::TrayRight,TEXT("the sound tray stands at the front right: the pavilion is open")}
    };
    ReviewTime+=Dt;
    auto Finish=[&](bool Pass,const TCHAR* Why)
    {
        UE_LOG(LogTemp,Display,TEXT("Thirty canopy review %s beats=%d marks=%d joined=%d rehearsed=%d screen=%d tray=%d completeArt=%d %s"),
            Pass?TEXT("completed"):TEXT("failed"),ReviewStep,Puzzle.MarksUp(),int(Puzzle.Joined),int(Puzzle.Rehearsed),int(Puzzle.Screen),
            int(Puzzle.Tray),int(bArt),Why);
        bReview=false;
        // The combined public review continues from the map room to the next chapter in story order.
        if (Pass && CoastChapters::WantsNextReview(30) && MapRoom.IsValid())
        {
            Back();
            if (CoastChapters::EnterNext(30,*MapRoom.Get())) return;
            Pass=false;
        }
        LoreCoastPlayRecording::FinishPublicFilm(Pass);
    };
    if (ReviewTime>9.f) {Finish(false,TEXT("timed out"));return;}
    // Let a half finish rising, a prop finish its way and the rehearsal end before the next choice.
    if (ReviewTime<1.1f || Busy>0.f || RehearseClock>=0.f) return;
    if (!bArt) {Finish(false,TEXT("art missing"));return;}
    TSet<FIntVector> Places;
    for (const auto& Unit:Units) if (Unit.IsValid()) Places.Add(FIntVector(Unit->GetRelativeLocation()));
    if (Places.Num()!=30) {Finish(false,TEXT("cells overlap or went missing"));return;}
    // The big top must show what the rules say: each half at its marks, the roofline level only when the
    // halves are even, and the latch down only on a joined ridge.
    for (int B=0;B<2;++B)
        if (FMath::Abs(Lift[B]-float(Puzzle.MarksUp(B)))>.05f) {Finish(false,TEXT("a half does not stand at its marks"));return;}
    const bool Level=FMath::Abs(Roof[0]->GetRelativeRotation().Pitch+Roof[1]->GetRelativeRotation().Pitch)<.5;
    if (Level!=Puzzle.Even()) {Finish(false,TEXT("the roofline does not show the two halves as they are"));return;}
    if ((RidgeLatch->GetRelativeLocation().Z<145.)!=Puzzle.Joined) {Finish(false,TEXT("the ridge latch is out of step"));return;}
    // Thirty stands beneath the big top only once the roofline is joined.
    if (!Puzzle.Split && (Units[0]->GetRelativeLocation().Y>40.)!=Puzzle.Joined) {Finish(false,TEXT("Thirty is not where the roofline puts it"));return;}
    // A prop stands at the front left (+X) or the front right of the deck, never at the centre; waiting, it stays on
    // the terrace. The paper stands up only where the screen is set down.
    const auto Stands=[](const FVector& At,ESpot Spot)
    {
        return Spot==ESpot::Left ? At.Y>40. && At.X>40. : Spot==ESpot::Right ? At.Y>40. && At.X<-40. : Spot==ESpot::Waiting && At.Y<20.;
    };
    if (!Stands(Prop[0]->GetRelativeLocation(),Puzzle.Screen) || !Stands(Prop[1]->GetRelativeLocation(),Puzzle.Tray))
    {
        Finish(false,TEXT("a prop is not where the rules put it"));return;
    }
    if ((Unroll>.95f)!=FCoastThirtyPuzzle::Placed(Puzzle.Screen)) {Finish(false,TEXT("the paper screen is rolled or standing out of step"));return;}
    if (ReviewStep==UE_ARRAY_COUNT(Beats))
    {
        FCoastThirtyPuzzle Disk;
        const bool Valid=Restore(Slot,Disk) && Disk.Encode()==Puzzle.Encode() && Disk.Complete() && Disk.MarksUp()==30 && !Disk.Split &&
            Disk.Screen==ESpot::Left && Disk.Tray==ESpot::Right;
        if (!Valid || !MapRoom.IsValid()) {Finish(false,TEXT("saved pavilion differs"));return;}
        Back();
        const bool Reopened=Enter(*MapRoom.Get());
        const bool ReturnValid=Reopened && Puzzle.Encode()==Disk.Encode() && HasSavedPavilion() && RidgeLatch->GetRelativeLocation().Z<145. &&
            Unroll>.95f && Stands(Prop[0]->GetRelativeLocation(),ESpot::Left) && Stands(Prop[1]->GetRelativeLocation(),ESpot::Right);
        LoreCoastPlayRecording::ScriptedAction(TEXT("reopen the pavilion with the roofline joined, the screen on the left and the tray on the right"));
        ReviewStep=UE_ARRAY_COUNT(Beats);
        Finish(ReturnValid,ReturnValid?TEXT("reopened"):TEXT("reopen differs"));
        return;
    }
    const auto& Beat=Beats[ReviewStep];
    // A half needs a Fifteen at its wheel; the latch needs both Fifteens and an even roofline at fifteen; the rehearsal
    // needs Thirty beneath the joined roof; the props need the rehearsal, and the centre spot stays clear.
    if (ReviewStep==1 && (Can(A::RaiseLeft) || Can(A::RaiseRight))) {Finish(false,TEXT("a half rose with no Fifteen at its wheel"));return;}
    if (ReviewStep==5 && (Can(A::Latch) || Can(A::RaiseRight))) {Finish(false,TEXT("the right half or the latch moved with one Fifteen away"));return;}
    if (ReviewStep==9 && (Puzzle.Joined || Puzzle.Refused()!=ERefusal::Uneven)) {Finish(false,TEXT("an uneven roofline was latched"));return;}
    if (ReviewStep==11 && (!Puzzle.Joined || Can(A::Rehearse) || Can(A::LowerLeft))) {Finish(false,TEXT("the rehearsal began without Thirty, or a latched half moved"));return;}
    if (ReviewStep==12 && (Can(A::ScreenLeft) || Can(A::TrayRight))) {Finish(false,TEXT("a prop was set down before the rehearsal"));return;}
    if (ReviewStep==14 && (Puzzle.Screen!=ESpot::Waiting || Puzzle.Refused()!=ERefusal::Blocks)) {Finish(false,TEXT("the centre spot was accepted"));return;}
    if (ReviewStep==15 && Puzzle.Complete()) {Finish(false,TEXT("the pavilion opened with one prop"));return;}
    if (!Can(Beat.Action)) {Finish(false,Beat.Mark);return;}
    if (!LoreCoastPlayRecording::ScriptedAction(Beat.Mark)) {Finish(false,TEXT("recorder refused the action"));return;}
    Use(Beat.Action);
    ++ReviewStep;ReviewTime=0.f;
}
#endif
