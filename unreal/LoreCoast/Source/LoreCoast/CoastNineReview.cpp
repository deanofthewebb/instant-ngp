#include "CoastNineBench.h"
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
#include "CoastMapRoom.h"
#include "CoastPlayRecording.h"
#include "CoastTenWindows.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// Scripted public review of mission 9 through the same actions as the keys and buttons.
void ACoastNineBench::Review(float Dt)
{
    using A=FCoastNinePuzzle::EAction;
    using N=FCoastNinePuzzle::ESound;
    struct FBeat {A Action;const TCHAR* Mark;};
    static const FBeat Beats[]={
        {A::Regroup,TEXT("nine splits into a square of four and an L of five")},
        {A::FourToWheel,TEXT("four takes the pulse wheel first")},
        {A::FiveToTray,TEXT("five lies along the five-slot tray")},
        {A::Knock,TEXT("a rope knock in the first slot")},
        {A::Next,TEXT("leave the second slot at rest")},
        {A::Slap,TEXT("a water slap in the third slot")},
        {A::Next,TEXT("leave the fourth slot at rest")},
        {A::Reply,TEXT("the ferry reply in the last slot")},
        {A::Listen,TEXT("four counts in and five plays the tray")},
        {A::Keep,TEXT("keep the harbor phrase")},
        {A::Regroup,TEXT("nine rejoins and plays all nine beats")}
    };
    ReviewTime+=Dt;
    auto Finish=[&](bool Pass,const TCHAR* Why)
    {
        UE_LOG(LogTemp,Display,TEXT("Nine bench review %s beats=%d kept=%d%d%d%d%d completeArt=%d %s"),
            Pass?TEXT("completed"):TEXT("failed"),ReviewStep,int(Puzzle.Kept[0]),int(Puzzle.Kept[1]),int(Puzzle.Kept[2]),
            int(Puzzle.Kept[3]),int(Puzzle.Kept[4]),int(bArt),Why);
        bReview=false;
        // The combined public review continues from the map room to Ten's duet windows.
        if (Pass && FParse::Param(FCommandLine::Get(),TEXT("LoreCoastTenReview")) && MapRoom.IsValid())
        {
            Back();
            if (ACoastTenWindows::Enter(*MapRoom.Get())) return;
            Pass=false;
        }
        LoreCoastPlayRecording::FinishPublicFilm(Pass);
    };
    if (ReviewTime>9.f) {Finish(false,TEXT("timed out"));return;}
    // Let each move settle and every sound finish before the next choice.
    if (ReviewTime<.95f || PlayClock>=0.f) return;
    if (!bArt) {Finish(false,TEXT("art missing"));return;}
    if (ReviewStep==UE_ARRAY_COUNT(Beats))
    {
        FCoastNinePuzzle Disk;
        const FCoastNinePuzzle::FPhrase Expected{N::Knock,N::Rest,N::Slap,N::Rest,N::Reply};
        const bool Valid=Restore(Slot,Disk) && Disk.Encode()==Puzzle.Encode() && Disk.HasKept && Disk.Kept==Expected && !Disk.Split;
        if (!Valid || !MapRoom.IsValid()) {Finish(false,TEXT("saved phrase differs"));return;}
        // The ordinary doorway reopens the bench from the decoded record.
        Back();
        const bool Reopened=Enter(*MapRoom.Get());
        const bool ReturnValid=Reopened && Puzzle.Encode()==Disk.Encode() && Puzzle.Draft==Expected && HasSavedPhrase();
        LoreCoastPlayRecording::ScriptedAction(TEXT("reopen the bench with the kept phrase on the tray"));
        ReviewStep=UE_ARRAY_COUNT(Beats);
        Finish(ReturnValid,ReturnValid?TEXT("reopened"):TEXT("reopen differs"));
        return;
    }
    // Every one of the nine cells is on stage in its own place before each choice.
    TSet<FIntVector> Places;
    for (const auto& Unit:Units) if (Unit.IsValid()) Places.Add(FIntVector(Unit->GetRelativeLocation()));
    if (Places.Num()!=9) {Finish(false,TEXT("cells overlap or went missing"));return;}
    const auto& Beat=Beats[ReviewStep];
    // Before anything is heard the same phrase cannot be kept, and Five's tray takes sounds only once she lies on it.
    if (Beat.Action==A::FiveToTray && Can(A::Knock)) {Finish(false,TEXT("tray accepted a sound without Five"));return;}
    if (Beat.Action==A::Listen && Can(A::Keep)) {Finish(false,TEXT("unheard phrase could be kept"));return;}
    if (!Can(Beat.Action)) {Finish(false,Beat.Mark);return;}
    if (!LoreCoastPlayRecording::ScriptedAction(Beat.Mark)) {Finish(false,TEXT("recorder refused the action"));return;}
    Use(Beat.Action);
    ++ReviewStep;ReviewTime=0.f;
}
#endif
