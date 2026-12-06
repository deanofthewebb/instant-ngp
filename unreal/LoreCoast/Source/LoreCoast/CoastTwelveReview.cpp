#include "CoastTwelveCrane.h"
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
#include "CoastMapRoom.h"
#include "CoastPlayRecording.h"
#include "CoastFifteenHarbor.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// Scripted public review of mission 12 through the same actions as the keys and buttons.
void ACoastTwelveCrane::Review(float Dt)
{
    using A=FCoastTwelvePuzzle::EAction;
    struct FBeat {A Action;const TCHAR* Mark;};
    static const FBeat Beats[]={
        {A::Regroup,TEXT("twelve splits into two Sixes: 6 + 6 = 12")},
        {A::LeftArm,TEXT("a Six rides the left arm and the beam tips toward her")},
        {A::RightArm,TEXT("the other Six takes the right arm and the beam levels")},
        {A::LeftOut,TEXT("the left Six moves out to mark four and the beam tips left")},
        {A::RightOut,TEXT("the right Six matches her on mark four")},
        {A::Crank,TEXT("turn the handwheel: the crane carries both crates across the dry bay")},
        {A::Release,TEXT("release both crates onto their plinths")},
        {A::Crank,TEXT("turn the handwheel back to the near apron")},
        {A::LeftArm,TEXT("the left Six steps off the crane")},
        {A::RightArm,TEXT("the right Six steps off the crane")},
        {A::Regroup,TEXT("twelve rejoins after the release")},
        {A::Regroup,TEXT("split Twelve again to test the balance")},
        {A::LeftArm,TEXT("a Six returns to the left arm")},
        {A::RightArm,TEXT("and a Six to the right arm")},
        {A::LeftOut,TEXT("an uneven placement: six times four against six times three tips left")},
        {A::LeftOut,TEXT("six times five against six times three tips farther")},
        {A::RightOut,TEXT("the right Six moves out to mark four")},
        {A::RightOut,TEXT("six times five on each arm is level again")},
        {A::RightOut,TEXT("six times six on the right tips the beam right")}
    };
    ReviewTime+=Dt;
    auto Finish=[&](bool Pass,const TCHAR* Why)
    {
        UE_LOG(LogTemp,Display,TEXT("Twelve crane review %s beats=%d delivered=%d tried=%d completeArt=%d %s"),
            Pass?TEXT("completed"):TEXT("failed"),ReviewStep,int(Puzzle.Delivered),Puzzle.TriedCount(),int(bArt),Why);
        bReview=false;
        // The combined public review continues from the map room to Fifteen's quay workbench.
        if (Pass && FParse::Param(FCommandLine::Get(),TEXT("LoreCoastFifteenReview")) && MapRoom.IsValid())
        {
            Back();
            if (ACoastFifteenHarbor::Enter(*MapRoom.Get())) return;
            Pass=false;
        }
        LoreCoastPlayRecording::FinishPublicFilm(Pass);
    };
    if (ReviewTime>9.f) {Finish(false,TEXT("timed out"));return;}
    // Let each move settle, the crane arrive and the beam come to rest before the next choice.
    if (ReviewTime<1.1f || Busy>0.f) return;
    if (!bArt) {Finish(false,TEXT("art missing"));return;}
    TSet<FIntVector> Places;
    for (const auto& Unit:Units) if (Unit.IsValid()) Places.Add(FIntVector(Unit->GetRelativeLocation()));
    if (Places.Num()!=12) {Finish(false,TEXT("cells overlap or went missing"));return;}
    // The visible beam must agree with the arithmetic: level at zero, leaning toward the larger push.
    const int Torque=Puzzle.Torque();
    if ((Torque==0 && FMath::Abs(Tilt)>.5f) || (Torque!=0 && (Tilt*Torque<=0.f || FMath::Abs(Tilt)<3.f)))
    {
        Finish(false,TEXT("the beam does not show the balance"));return;
    }
    if (ReviewStep==UE_ARRAY_COUNT(Beats))
    {
        FCoastTwelvePuzzle Disk;
        const bool Valid=Restore(Slot,Disk) && Disk.Encode()==Puzzle.Encode() && Disk.Delivered && Disk.Regrouped &&
            Disk.Complete() && Disk.TriedCount()==4 && Disk.Torque()<0;
        if (!Valid || !MapRoom.IsValid()) {Finish(false,TEXT("saved crane differs"));return;}
        Back();
        const bool Reopened=Enter(*MapRoom.Get());
        const bool ReturnValid=Reopened && Puzzle.Encode()==Disk.Encode() && HasSavedCrates() &&
            Crate[0].IsValid() && FMath::IsNearlyEqual(Crate[0]->GetRelativeLocation().Z,34.,1.);
        LoreCoastPlayRecording::ScriptedAction(TEXT("reopen the loading bay with both crates on their plinths"));
        ReviewStep=UE_ARRAY_COUNT(Beats);
        Finish(ReturnValid,ReturnValid?TEXT("reopened"):TEXT("reopen differs"));
        return;
    }
    const auto& Beat=Beats[ReviewStep];
    // One rider tips the beam and the crane will not roll; nor will it roll on an uneven beam.
    if (ReviewStep==2 && (Puzzle.Torque()<=0 || Can(A::Crank))) {Finish(false,TEXT("one rider did not tip the beam"));return;}
    if (ReviewStep==4 && Can(A::Crank)) {Finish(false,TEXT("uneven beam allowed the handwheel"));return;}
    if (ReviewStep==10 && !Puzzle.Delivered) {Finish(false,TEXT("crates were not delivered"));return;}
    if (ReviewStep==13 && Puzzle.Tried) {Finish(false,TEXT("an experiment counted before both Sixes rode"));return;}
    if (!Can(Beat.Action)) {Finish(false,Beat.Mark);return;}
    if (!LoreCoastPlayRecording::ScriptedAction(Beat.Mark)) {Finish(false,TEXT("recorder refused the action"));return;}
    Use(Beat.Action);
    ++ReviewStep;ReviewTime=0.f;
}
#endif
