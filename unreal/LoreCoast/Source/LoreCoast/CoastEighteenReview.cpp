#include "CoastEighteenLock.h"
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
#include "CoastMapRoom.h"
#include "CoastPlayRecording.h"
#include "CoastTwentyGarden.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// Scripted public review of mission 18 through the same actions as the keys and buttons.
void ACoastEighteenLock::Review(float Dt)
{
    using A=FCoastEighteenPuzzle::EAction;
    struct FBeat {A Action;const TCHAR* Mark;};
    static const FBeat Beats[]={
        {A::Regroup,TEXT("eighteen splits into two Nines: 9 + 9 = 18")},
        {A::MarketWinch,TEXT("a Nine holds the market winch")},
        {A::Lower,TEXT("three marks out: the market leaf starts down")},
        {A::Lower,TEXT("six marks out")},
        {A::Lower,TEXT("nine marks out: the market leaf is level")},
        {A::GardenWinch,TEXT("the other Nine holds the garden winch")},
        {A::Walk,TEXT("walk the bank path around the lock head to the garden bank")},
        {A::Lower,TEXT("three marks out on the garden winch")},
        {A::Lower,TEXT("six marks out")},
        {A::Lower,TEXT("nine marks out: the leaves meet, eighteen marks in all")},
        {A::Cross,TEXT("cross the bridge to the market")},
        {A::Regroup,TEXT("eighteen rejoins")},
        {A::RaiseAll,TEXT("eighteen raises the whole bridge")},
        {A::Walk,TEXT("with the bridge up the bank path still leads to the garden")},
        {A::LowerAll,TEXT("eighteen lowers the whole bridge: eighteen marks at once")},
        {A::Cross,TEXT("cross the bridge back to the market")}
    };
    ReviewTime+=Dt;
    auto Finish=[&](bool Pass,const TCHAR* Why)
    {
        UE_LOG(LogTemp,Display,TEXT("Eighteen lock review %s beats=%d leaves=%d,%d opened=%d crossed=%d cycled=%d completeArt=%d %s"),
            Pass?TEXT("completed"):TEXT("failed"),ReviewStep,Puzzle.Leaf[0],Puzzle.Leaf[1],int(Puzzle.Opened),int(Puzzle.Crossed),
            int(Puzzle.Cycled),int(bArt),Why);
        bReview=false;
        // The combined public review continues from the map room to Twenty's garden path.
        if (Pass && FParse::Param(FCommandLine::Get(),TEXT("LoreCoastTwentyReview")) && MapRoom.IsValid())
        {
            Back();
            if (ACoastTwentyGarden::Enter(*MapRoom.Get())) return;
            Pass=false;
        }
        LoreCoastPlayRecording::FinishPublicFilm(Pass);
    };
    if (ReviewTime>9.f) {Finish(false,TEXT("timed out"));return;}
    // Let each leaf come to rest and the walker arrive before the next choice.
    if (ReviewTime<1.1f || Busy>0.f) return;
    if (!bArt) {Finish(false,TEXT("art missing"));return;}
    TSet<FIntVector> Places;
    for (const auto& Unit:Units) if (Unit.IsValid()) Places.Add(FIntVector(Unit->GetRelativeLocation()));
    if (Places.Num()!=18) {Finish(false,TEXT("cells overlap or went missing"));return;}
    // Each visible leaf must sit where its winch's marks say, and the walker on the bank the rules say.
    for (int B=0;B<2;++B)
        if (!FMath::IsNearlyEqual(Angle[B],66.f*(1.f-Puzzle.Leaf[B]/3.f),.5f)) {Finish(false,TEXT("a leaf does not show its marks"));return;}
    const double WalkerX=Walker->GetRelativeLocation().X;
    if ((Puzzle.Side==0)!=(WalkerX>0.) || FMath::Abs(FMath::Abs(WalkerX)-88.)>1.) {Finish(false,TEXT("the walker is not on the bank"));return;}
    if (!Can(A::Walk)) {Finish(false,TEXT("the bank path closed"));return;}
    if (ReviewStep==UE_ARRAY_COUNT(Beats))
    {
        FCoastEighteenPuzzle Disk;
        const bool Valid=Restore(Slot,Disk) && Disk.Encode()==Puzzle.Encode() && Disk.Complete() && Disk.Level() &&
            Disk.Crossed && Disk.Side==0 && !Disk.Split;
        if (!Valid || !MapRoom.IsValid()) {Finish(false,TEXT("saved bridge differs"));return;}
        Back();
        const bool Reopened=Enter(*MapRoom.Get());
        const bool ReturnValid=Reopened && Puzzle.Encode()==Disk.Encode() && HasSavedBridge() && Angle[0]<.5f && Angle[1]<.5f;
        LoreCoastPlayRecording::ScriptedAction(TEXT("reopen the lock with the bridge down and the market joined to the garden"));
        ReviewStep=UE_ARRAY_COUNT(Beats);
        Finish(ReturnValid,ReturnValid?TEXT("reopened"):TEXT("reopen differs"));
        return;
    }
    const auto& Beat=Beats[ReviewStep];
    // A leaf needs its own Nine and the walker on its bank; one level leaf is not yet a bridge.
    if (ReviewStep==1 && Can(A::Lower)) {Finish(false,TEXT("a leaf moved without its Nine"));return;}
    if (ReviewStep==5 && Can(A::Cross)) {Finish(false,TEXT("half a bridge could be crossed"));return;}
    if (ReviewStep==6 && (Can(A::Lower) || Puzzle.Opened)) {Finish(false,TEXT("the garden leaf moved from the market bank"));return;}
    if (ReviewStep==11 && Can(A::RaiseAll)) {Finish(false,TEXT("the whole bridge moved without Eighteen"));return;}
    if (ReviewStep==13 && Can(A::Cross)) {Finish(false,TEXT("a raised bridge could be crossed"));return;}
    if (!Can(Beat.Action)) {Finish(false,Beat.Mark);return;}
    if (!LoreCoastPlayRecording::ScriptedAction(Beat.Mark)) {Finish(false,TEXT("recorder refused the action"));return;}
    Use(Beat.Action);
    ++ReviewStep;ReviewTime=0.f;
}
#endif
