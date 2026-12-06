#include "CoastTenWindows.h"
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
#include "CoastMapRoom.h"
#include "CoastPlayRecording.h"
#include "CoastTwelveCrane.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// Scripted public review of mission 10 through the same actions as the keys and buttons.
void ACoastTenWindows::Review(float Dt)
{
    using A=FCoastTenPuzzle::EAction;
    using N=FCoastTenPuzzle::ESound;
    struct FBeat {A Action;const TCHAR* Mark;};
    static const FBeat Beats[]={
        {A::Regroup,TEXT("ten splits into two Fives, one column each")},
        {A::FarFive,TEXT("a Five lies along the right window sill first")},
        {A::NearFive,TEXT("the other Five takes the left window")},
        {A::Knock,TEXT("a rope knock opens the first verse")},
        {A::Next,TEXT("a rest after the knock")},
        {A::Slap,TEXT("a water slap in the middle")},
        {A::Next,TEXT("another rest")},
        {A::Reply,TEXT("the ferry reply ends the first verse")},
        {A::Call,TEXT("call across the quay for the reply")},
        {A::Reply,TEXT("the reply begins with the ferry")},
        {A::Slap,TEXT("a water slap answers")},
        {A::Next,TEXT("a rest in the reply")},
        {A::Knock,TEXT("a rope knock")},
        {A::Knock,TEXT("and a second knock to close")},
        {A::Listen,TEXT("both verses play across the quay")},
        {A::Keep,TEXT("keep both verses")},
        {A::Regroup,TEXT("ten rejoins and plays the duet")}
    };
    ReviewTime+=Dt;
    auto Finish=[&](bool Pass,const TCHAR* Why)
    {
        UE_LOG(LogTemp,Display,TEXT("Ten duet review %s beats=%d kept=%d completeArt=%d %s"),
            Pass?TEXT("completed"):TEXT("failed"),ReviewStep,int(Puzzle.HasKept),int(bArt),Why);
        bReview=false;
        // The combined public review continues from the map room to Twelve's loading bay.
        if (Pass && FParse::Param(FCommandLine::Get(),TEXT("LoreCoastTwelveReview")) && MapRoom.IsValid())
        {
            Back();
            if (ACoastTwelveCrane::Enter(*MapRoom.Get())) return;
            Pass=false;
        }
        LoreCoastPlayRecording::FinishPublicFilm(Pass);
    };
    if (ReviewTime>9.f) {Finish(false,TEXT("timed out"));return;}
    if (ReviewTime<.95f || PlayClock>=0.f) return;
    if (!bArt) {Finish(false,TEXT("art missing"));return;}
    if (ReviewStep==UE_ARRAY_COUNT(Beats))
    {
        FCoastTenPuzzle Disk;
        const FCoastTenPuzzle::FPhrase First{N::Knock,N::Rest,N::Slap,N::Rest,N::Reply},Second{N::Reply,N::Slap,N::Rest,N::Knock,N::Knock};
        const bool Valid=Restore(Slot,Disk) && Disk.Encode()==Puzzle.Encode() && Disk.HasKept &&
            Disk.Kept[0]==First && Disk.Kept[1]==Second && !Disk.Split;
        if (!Valid || !MapRoom.IsValid()) {Finish(false,TEXT("saved verses differ"));return;}
        Back();
        const bool Reopened=Enter(*MapRoom.Get());
        const bool ReturnValid=Reopened && Puzzle.Encode()==Disk.Encode() && Puzzle.Verse==Disk.Kept && HasSavedDuet();
        LoreCoastPlayRecording::ScriptedAction(TEXT("reopen the duet corner with both verses on the sills"));
        ReviewStep=UE_ARRAY_COUNT(Beats);
        Finish(ReturnValid,ReturnValid?TEXT("reopened"):TEXT("reopen differs"));
        return;
    }
    TSet<FIntVector> Places;
    for (const auto& Unit:Units) if (Unit.IsValid()) Places.Add(FIntVector(Unit->GetRelativeLocation()));
    if (Places.Num()!=10) {Finish(false,TEXT("cells overlap or went missing"));return;}
    const auto& Beat=Beats[ReviewStep];
    // A sill takes sounds only when its Five lies there, and the reply waits for a finished verse.
    if (Beat.Action==A::NearFive && Can(A::Knock)) {Finish(false,TEXT("left sill accepted a sound without Five"));return;}
    if (Beat.Action==A::Reply && ReviewStep==7 && Can(A::Call)) {Finish(false,TEXT("call allowed before the verse was finished"));return;}
    if (Beat.Action==A::Listen && Can(A::Keep)) {Finish(false,TEXT("unheard verses could be kept"));return;}
    if (!Can(Beat.Action)) {Finish(false,Beat.Mark);return;}
    if (!LoreCoastPlayRecording::ScriptedAction(Beat.Mark)) {Finish(false,TEXT("recorder refused the action"));return;}
    Use(Beat.Action);
    ++ReviewStep;ReviewTime=0.f;
}
#endif
