#include "CoastEightCourtyard.h"
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
#include "CoastMapRoom.h"
#include "CoastPlayRecording.h"
#include "CoastNineBench.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

void ACoastEightCourtyard::Review(float Dt)
{
    using A=FCoastEightPuzzle::EAction;
    struct FBeat {A Action;const TCHAR* Mark;};
    static const FBeat Beats[]={
        {A::Regroup,TEXT("eight splits into two intact squares of four")},
        {A::PortFour,TEXT("the first four takes the harbor-side wheel")},
        {A::PortOut,TEXT("the left cloth edge begins to cover its half of the ferry")},
        {A::PortOut,TEXT("left shade reveals one half; sunlight remains on the other")},
        {A::StarboardFour,TEXT("a second four takes the opposite roller")},
        {A::StarboardOut,TEXT("the right four unrolls the right edge")},
        {A::StarboardOut,TEXT("both halves of the paper ferry read under the canopy")},
        {A::StarboardOut,TEXT("another right detent gives wider shade")},
        {A::StarboardOut,TEXT("the deepest extension crosses the right harbor sight ring")},
        {A::StarboardIn,TEXT("wind the right cloth to reveal the harbor again")},
        {A::Keep,TEXT("keep a shallower left and a wider right canopy")},
        {A::Regroup,TEXT("two fours rejoin Eight while the saved cloth stays up")}
    };
    ReviewTime+=Dt;
    auto Finish=[&](bool Pass)
    {
        UE_LOG(LogTemp,Display,TEXT("Eight courtyard review %s beats=%d kept=%d/%d depths=%.2f/%.2f completeArt=%d"),
            Pass?TEXT("completed"):TEXT("failed"),ReviewStep,Puzzle.Kept[0],Puzzle.Kept[1],Depth[0],Depth[1],int(bArt));
        bReview=false;
        // The combined public review continues from the map room to Nine's listening bench.
        if (Pass && FParse::Param(FCommandLine::Get(),TEXT("LoreCoastNineReview")) && MapRoom.IsValid())
        {
            Back();
            if (ACoastNineBench::Enter(*MapRoom.Get())) return;
            Pass=false;
        }
        LoreCoastPlayRecording::FinishPublicFilm(Pass);
    };
    if (ReviewTime>4.8f) {Finish(false);return;}
    if (ReviewTime<.88f) return;
    if (!bArt || !Projectors[0].HasIntersection() || !Projectors[1].HasIntersection()) {Finish(false);return;}
    if (ReviewStep==UE_ARRAY_COUNT(Beats))
    {
        FCoastEightPuzzle Disk;
        const bool Valid=Restore(Slot,Disk) && Disk.Encode()==Puzzle.Encode() && Disk.Kept[0]==2 && Disk.Kept[1]==3 && !Disk.Split;
        if (!Valid || !MapRoom.IsValid()) {Finish(false);return;}
        // The ordinary doorway reopens from an independently decoded canopy and Seven save.
        Back();const bool Reopened=Enter(*MapRoom.Get());
        const bool ReturnValid=Reopened && Puzzle.Encode()==Disk.Encode() && Depth[0]==42.f && Depth[1]==57.f;
        LoreCoastPlayRecording::ScriptedAction(TEXT("reopen the courtyard with both saved canopy edges and the original beacons"));
        ReviewStep=UE_ARRAY_COUNT(Beats);Finish(ReturnValid);return;
    }
    const auto& Beat=Beats[ReviewStep];
    if (!Puzzle.Can(Beat.Action)) return;
    if (ReviewStep==9 && Puzzle.Can(A::Keep)) {Finish(false);return;}
    if (!LoreCoastPlayRecording::ScriptedAction(Beat.Mark)) {Finish(false);return;}
    if (Beat.Action==A::PortOut || Beat.Action==A::StarboardOut || Beat.Action==A::StarboardIn)
    {
        if (!ReviewWheelPull(Beat.Action!=A::PortOut,Beat.Action==A::StarboardIn ? -1 : 1)) {Finish(false);return;}
    }
    else Use(Beat.Action);
    ++ReviewStep;ReviewTime=0;
}
#endif
