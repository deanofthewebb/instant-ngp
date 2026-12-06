#include "CoastFifteenHarbor.h"
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
#include "CoastMapRoom.h"
#include "CoastNineBench.h"
#include "CoastPlayRecording.h"
#include "CoastTenWindows.h"
#include "CoastEighteenLock.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// Scripted public review of mission 15 through the same actions as the keys and buttons.
void ACoastFifteenHarbor::Review(float Dt)
{
    using A=FCoastFifteenPuzzle::EAction;
    struct FBeat {A Action;const TCHAR* Mark;};
    static const FBeat Beats[]={
        {A::Regroup,TEXT("fifteen splits into Ten and the returning Five: 10 + 5 = 15")},
        {A::TenToScreen,TEXT("Ten steadies the ten-panel travel screen")},
        {A::Fold,TEXT("the Explorer folds two panels into the case: 2 of 10")},
        {A::Fold,TEXT("two more: 4 of 10")},
        {A::Unfold,TEXT("unfold two panels again: 2 of 10")},
        {A::Fold,TEXT("fold them back: 4 of 10")},
        {A::Fold,TEXT("6 of 10")},
        {A::Fold,TEXT("8 of 10")},
        {A::Fold,TEXT("10 of 10: the screen fits its case and the lid shuts")},
        {A::FiveToTray,TEXT("Five lies along the five-slot sound tray")},
        {A::NextPhrase,TEXT("the Navigator turns to Ten's first verse")},
        {A::NextPhrase,TEXT("and to Ten's reply")},
        {A::Listen,TEXT("Five checks Ten's reply on the tray")},
        {A::Pack,TEXT("the Navigator packs Ten's reply with the screen")},
        {A::Regroup,TEXT("fifteen rejoins and confirms the complete exhibit")},
        {A::Cart,TEXT("the quay cart takes the portable harbor")}
    };
    ReviewTime+=Dt;
    auto Finish=[&](bool Pass,const TCHAR* Why)
    {
        UE_LOG(LogTemp,Display,TEXT("Fifteen harbor review %s beats=%d folded=%d packed=%d confirmed=%d cart=%d completeArt=%d %s"),
            Pass?TEXT("completed"):TEXT("failed"),ReviewStep,Puzzle.Folded,int(Puzzle.Packed),int(Puzzle.Confirmed),
            int(Puzzle.CartTaken),int(bArt),Why);
        bReview=false;
        // The combined public review continues from the map room to Eighteen's lock bridge.
        if (Pass && FParse::Param(FCommandLine::Get(),TEXT("LoreCoastEighteenReview")) && MapRoom.IsValid())
        {
            Back();
            if (ACoastEighteenLock::Enter(*MapRoom.Get())) return;
            Pass=false;
        }
        LoreCoastPlayRecording::FinishPublicFilm(Pass);
    };
    if (ReviewTime>9.f) {Finish(false,TEXT("timed out"));return;}
    // Let each fold land, each phrase finish and the cart arrive before the next choice.
    if (ReviewTime<1.f || PlayClock>=0.f || Busy>0.f) return;
    if (!bArt) {Finish(false,TEXT("art missing"));return;}
    TSet<FIntVector> Places;
    for (const auto& Unit:Units) if (Unit.IsValid()) Places.Add(FIntVector(Unit->GetRelativeLocation()));
    if (Places.Num()!=15) {Finish(false,TEXT("cells overlap or went missing"));return;}
    // Every folded panel sits in the case and every open panel stands on the bench.
    for (int I=0;I<10;++I)
    {
        const bool InCase=I>=10-2*Puzzle.Folded;
        const double Gap=(Leaf[I]->GetRelativeLocation()-Case->GetRelativeLocation()).Size2D();
        if (InCase!=(Gap<12.)) {Finish(false,TEXT("a panel is not where the count says"));return;}
    }
    if (ReviewStep==UE_ARRAY_COUNT(Beats))
    {
        FCoastFifteenPuzzle Disk;
        std::array<FCoastFifteenPuzzle::FPhrase,2> Verses;
        const bool Valid=Restore(Slot,Disk) && Disk.Encode()==Puzzle.Encode() && Disk.Confirmed && Disk.CartTaken &&
            Disk.PackedFrom==2 && ACoastTenWindows::SavedVerses(Verses) && Disk.Phrase==Verses[1];
        if (!Valid || !MapRoom.IsValid()) {Finish(false,TEXT("saved exhibit differs"));return;}
        Back();
        const bool Reopened=Enter(*MapRoom.Get());
        const bool ReturnValid=Reopened && Puzzle.Encode()==Disk.Encode() && HasSavedExhibit() &&
            FMath::IsNearlyEqual(Cart->GetRelativeLocation().X,135.,1.);
        LoreCoastPlayRecording::ScriptedAction(TEXT("reopen the workbench with the portable harbor on the quay cart"));
        ReviewStep=UE_ARRAY_COUNT(Beats);
        Finish(ReturnValid,ReturnValid?TEXT("reopened"):TEXT("reopen differs"));
        return;
    }
    const auto& Beat=Beats[ReviewStep];
    // The screen folds only with Ten steadying it, and a phrase is packed only after Five has checked it.
    if (ReviewStep==1 && Can(A::Fold)) {Finish(false,TEXT("the screen folded without Ten"));return;}
    if (ReviewStep==12 && Can(A::Pack)) {Finish(false,TEXT("a phrase could be packed unheard"));return;}
    if (ReviewStep==14 && !Puzzle.Exhibit()) {Finish(false,TEXT("the exhibit was incomplete before rejoining"));return;}
    if (!Can(Beat.Action)) {Finish(false,Beat.Mark);return;}
    if (!LoreCoastPlayRecording::ScriptedAction(Beat.Mark)) {Finish(false,TEXT("recorder refused the action"));return;}
    Use(Beat.Action);
    ++ReviewStep;ReviewTime=0.f;
}
#endif
