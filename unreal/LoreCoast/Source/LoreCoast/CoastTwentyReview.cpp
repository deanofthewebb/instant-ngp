#include "CoastTwentyGarden.h"
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
#include "CoastMapRoom.h"
#include "CoastPlayRecording.h"
#include "CoastTwentyOneOverlook.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Components/StaticMeshComponent.h"

// Scripted public review of mission 20 through the same actions as the keys and buttons.
void ACoastTwentyGarden::Review(float Dt)
{
    using A=FCoastTwentyPuzzle::EAction;
    struct FBeat {A Action;const TCHAR* Mark;};
    static const FBeat Beats[]={
        {A::Regroup,TEXT("twenty splits into two Tens: 10 + 10 = 20")},
        {A::LeavesEnd,TEXT("a Ten takes the wind-leaves end of the path")},
        {A::RecordWind,TEXT("the Navigator records the wind leaves: a rustle every two stones")},
        {A::RillEnd,TEXT("the other Ten takes the rill end")},
        {A::RecordWater,TEXT("the Navigator records the water rill: a splash every five stones")},
        {A::Listen,TEXT("listen: the rustle and the splash meet on the fourth stone")},
        {A::SlideWind,TEXT("slide the wind strip one stone: the meeting jumps to the ninth stone")},
        {A::SlideWaterLater,TEXT("slide the rill strip one stone: the meeting moves to the fifth stone")},
        {A::SlideWaterLater,TEXT("slide it once more: both patterns start on the first stone")},
        {A::Listen,TEXT("listen to both voices in step")},
        {A::Keep,TEXT("keep the two-part trail")},
        {A::Regroup,TEXT("twenty rejoins with the kept trail")},
        {A::Walk,TEXT("twenty walks the trail there and back: twenty beats")}
    };
    static const int MeetingBefore[]={-1,-1,-1,-1,-1,3,3,8,4,0,0,0,0,0};
    ReviewTime+=Dt;
    auto Finish=[&](bool Pass,const TCHAR* Why)
    {
        UE_LOG(LogTemp,Display,TEXT("Twenty garden review %s beats=%d slides=%d,%d kept=%d walked=%d completeArt=%d %s"),
            Pass?TEXT("completed"):TEXT("failed"),ReviewStep,Puzzle.Shift[0],Puzzle.Shift[1],int(Puzzle.HasKept),int(Puzzle.Walked),int(bArt),Why);
        bReview=false;
        // The combined public review continues from the map room to Twenty-One's overlook.
        if (Pass && FParse::Param(FCommandLine::Get(),TEXT("LoreCoastTwentyOneReview")) && MapRoom.IsValid())
        {
            Back();
            if (ACoastTwentyOneOverlook::Enter(*MapRoom.Get())) return;
            Pass=false;
        }
        LoreCoastPlayRecording::FinishPublicFilm(Pass);
    };
    if (ReviewTime>14.f) {Finish(false,TEXT("timed out"));return;}
    // Let each move settle and every playback finish before the next choice.
    if (ReviewTime<1.1f || PlayClock>=0.f) return;
    if (!bArt) {Finish(false,TEXT("art missing"));return;}
    TSet<FIntVector> Places;
    for (const auto& Unit:Units) if (Unit.IsValid()) Places.Add(FIntVector(Unit->GetRelativeLocation()));
    if (Places.Num()!=20) {Finish(false,TEXT("cells overlap or went missing"));return;}
    // The strips must show what the rules say: five rustles and six water marks once recorded, and one meeting stone.
    int Leaves=0,Drops=0;
    for (int K=0;K<10;++K) {Leaves+=Leaf[K]->IsVisible();Drops+=Drop[K]->IsVisible();}
    if (Leaves!=(Puzzle.Recorded[0] ? 5 : 0) || Drops!=(Puzzle.Recorded[1] ? 6 : 0)) {Finish(false,TEXT("a strip does not show its pattern"));return;}
    if (Puzzle.Meeting()!=MeetingBefore[ReviewStep]) {Finish(false,TEXT("the meeting stone is not where the count says"));return;}
    if (Puzzle.Meeting()>=0 && FMath::Abs(Meet->GetRelativeLocation().X-(126.-28.*Puzzle.Meeting()))>2.) {Finish(false,TEXT("the marker is not over the meeting stone"));return;}
    if (ReviewStep==UE_ARRAY_COUNT(Beats))
    {
        FCoastTwentyPuzzle Disk;
        const bool Valid=Restore(Slot,Disk) && Disk.Encode()==Puzzle.Encode() && Disk.Complete() && Disk.Aligned() && !Disk.Split;
        if (!Valid || !MapRoom.IsValid()) {Finish(false,TEXT("saved trail differs"));return;}
        Back();
        const bool Reopened=Enter(*MapRoom.Get());
        const bool ReturnValid=Reopened && Puzzle.Encode()==Disk.Encode() && HasSavedTrail() &&
            FMath::Abs(FMath::Abs(Gate[0]->GetRelativeRotation().Yaw)-96.f)<1.f;
        LoreCoastPlayRecording::ScriptedAction(TEXT("reopen the garden with the kept trail and the overlook gate open"));
        ReviewStep=UE_ARRAY_COUNT(Beats);
        Finish(ReturnValid,ReturnValid?TEXT("reopened"):TEXT("reopen differs"));
        return;
    }
    const auto& Beat=Beats[ReviewStep];
    // A voice needs its own Ten; an unaligned or unheard trail cannot be kept; only Twenty walks it.
    if (ReviewStep==1 && Can(A::RecordWind)) {Finish(false,TEXT("the wind was recorded without its Ten"));return;}
    if (ReviewStep==3 && Can(A::RecordWater)) {Finish(false,TEXT("the rill was recorded from the wrong end"));return;}
    if (ReviewStep==6 && Can(A::Keep)) {Finish(false,TEXT("an unaligned trail could be kept"));return;}
    if (ReviewStep==9 && Can(A::Keep)) {Finish(false,TEXT("an unheard trail could be kept"));return;}
    if (ReviewStep==11 && Can(A::Walk)) {Finish(false,TEXT("the trail was walked without Twenty"));return;}
    if (!Can(Beat.Action)) {Finish(false,Beat.Mark);return;}
    if (!LoreCoastPlayRecording::ScriptedAction(Beat.Mark)) {Finish(false,TEXT("recorder refused the action"));return;}
    Use(Beat.Action);
    ++ReviewStep;ReviewTime=0.f;
}
#endif
