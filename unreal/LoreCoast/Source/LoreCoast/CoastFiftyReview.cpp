#include "CoastFiftyPostcard.h"
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
#include "CoastChapters.h"
#include "CoastMapRoom.h"
#include "CoastPlayRecording.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"

// Scripted public review of mission 50 through the same actions as the keys and buttons.
void ACoastFiftyPostcard::Review(float Dt)
{
    using A=FCoastFiftyPuzzle::EAction;
    using C=FCoastFiftyPuzzle::ECue;
    struct FBeat {A Action;const TCHAR* Mark;};
    static const FBeat Beats[]={
        {A::Regroup,TEXT("fifty splits into two Twenty-Fives: 25 + 25 = 50")},
        {A::Step,TEXT("Explorer, step one: the folded waves and their shadow")},
        {A::Step,TEXT("step two: the pier")},
        {A::Step,TEXT("step three: the ferry")},
        {A::Step,TEXT("step four: the lighthouse")},
        {A::Step,TEXT("step five: the gull, and the postcard is whole")},
        {A::Bell,TEXT("Navigator: the harbor bell opens the reply")},
        {A::Knock,TEXT("a rope knock second")},
        {A::Slap,TEXT("a water slap third")},
        {A::Gull,TEXT("a gull fourth")},
        {A::Horn,TEXT("the ferry's horn last: five cues, each used once, and the platform plays the reply through")},
        {A::Regroup,TEXT("fifty rejoins between the two finished projects")},
        {A::Closing,TEXT("fifty plays the closing phrase on guitar: ten notes, and the promenade lights lamp by lamp")}
    };
    ReviewTime+=Dt;
    auto Finish=[&](bool Pass,const TCHAR* Why)
    {
        UE_LOG(LogTemp,Display,TEXT("Fifty postcard review %s beats=%d steps=%d cues=%d parts=%d closed=%d lamps=%d completeArt=%d %s"),
            Pass?TEXT("completed"):TEXT("failed"),ReviewStep,Puzzle.Folded,Puzzle.Placed(),Puzzle.Parts(),int(Puzzle.Closed),Lit,
            int(bArt),Why);
        bReview=false;
        if (Pass && CoastChapters::WantsNextReview(50) && MapRoom.IsValid())
        {
            Back();
            if (CoastChapters::EnterNext(50,*MapRoom.Get())) return;
            Pass=false;
        }
        LoreCoastPlayRecording::FinishPublicFilm(Pass);
    };
    if (ReviewTime>14.f) {Finish(false,TEXT("timed out"));return;}
    // Let the friends arrive, each shadow unfold, each cue settle and Fifty finish playing before the next choice.
    if (ReviewTime<1.1f || Busy>0.f || PlayClock>=0.f) return;
    if (!bArt) {Finish(false,TEXT("art missing"));return;}
    TSet<FIntVector> Places;
    for (const auto& Unit:Units) if (Unit.IsValid()) Places.Add(FIntVector(Unit->GetRelativeLocation()));
    if (Places.Num()!=50) {Finish(false,TEXT("cells overlap or went missing"));return;}
    // What is on screen must be what the rules say: the two Twenty-Fives, every step, every cue and the lamps.
    auto Mismatch=[&]() -> const TCHAR*
    {
        // Apart, the two Twenty-Fives stand at their marks with the deck between them; whole, the halves touch.
        const double Gap=Units[4]->GetRelativeLocation().X-Units[5]->GetRelativeLocation().X;
        if ((Gap>40.)!=Puzzle.Split || Gap<5.) return TEXT("the Twenty-Fives are not where the split says");
        for (int K=0;K<5;++K)
            if (Shadow[K]->IsVisible()!=(K<Puzzle.Folded) || Fold[K]->IsVisible()!=(K<Puzzle.Folded))
                return TEXT("the paper screen shows the wrong steps");
        const auto Near=[](const USceneComponent* Thing,const USceneComponent* Spot)
        {
            const FVector Off=Thing->GetRelativeLocation()-Spot->GetRelativeLocation();
            return FMath::Abs(Off.X)<1. && FMath::Abs(Off.Z)<8.;
        };
        int Seated=0;
        for (int K=0;K<5;++K)
        {
            // Cue K+1 sits in the cup of its place in the reply, or waits on its own place on the shelf.
            int Place=-1;
            for (int I=0;I<5;++I) if (int(Puzzle.Reply[I])==K+1) Place=I;
            const USceneComponent* Seat=Hook[K].Get();
            if (Place>=0) Seat=Cup[Place].Get();
            if (!Near(Token[K].Get(),Seat)) return TEXT("a cue is not where the reply says");
            Seated+=Place>=0;
        }
        if (Seated!=Puzzle.Placed()) return TEXT("the reply has a gap");
        if (Lit!=(Puzzle.Closed ? 10 : 0)) return TEXT("the promenade lamps do not match the performance");
        return nullptr;
    };
    if (const TCHAR* Wrong=Mismatch()) {Finish(false,Wrong);return;}
    if (ReviewStep==UE_ARRAY_COUNT(Beats))
    {
        // The story's last line stays on screen for a few seconds before the deck is closed and reopened.
        if (ReviewTime<PlayLength+3.f) return;
        FCoastFiftyPuzzle Disk;
        const bool Valid=Restore(Slot,Disk) && Disk.Encode()==Puzzle.Encode() && Disk.Complete() && Disk.Parts()==10 &&
            !Disk.Split && Disk.Reply==FCoastFiftyPuzzle::FReply{C::Bell,C::Knock,C::Slap,C::Gull,C::Horn} && PlayLength>0.f && Can(A::Closing);
        if (!Valid || !MapRoom.IsValid()) {Finish(false,TEXT("saved performance differs"));return;}
        Back();
        const bool Reopened=Enter(*MapRoom.Get());
        const bool ReturnValid=Reopened && Puzzle.Encode()==Disk.Encode() && HasSavedPerformance() && Can(A::Closing) && !Mismatch();
        LoreCoastPlayRecording::ScriptedAction(TEXT("reopen the moon deck with both projects on view and the promenade lit"));
        ReviewStep=UE_ARRAY_COUNT(Beats);
        Finish(ReturnValid,ReturnValid?TEXT("reopened"):TEXT("reopen differs"));
        return;
    }
    const auto& Beat=Beats[ReviewStep];
    // Whole, Fifty has no free hands. There is nothing to undo before a first step, the sequence has five steps,
    // a cue is used once, and only the whole Fifty around two finished projects plays the closing phrase.
    if (ReviewStep==0 && (Can(A::Step) || Can(A::Bell) || Can(A::Closing))) {Finish(false,TEXT("a project changed without a split"));return;}
    if (ReviewStep==1 && (Can(A::StepBack) || Can(A::TakeBack) || Can(A::Closing))) {Finish(false,TEXT("something came back from an empty project"));return;}
    if (ReviewStep==6 && (Can(A::Step) || !Can(A::StepBack))) {Finish(false,TEXT("the sequence has a sixth step, or the fifth cannot be undone"));return;}
    for (int K=0;K<Puzzle.Placed();++K)
        if (Can(A(int(A::Knock)+int(Puzzle.Reply[K])-1))) {Finish(false,TEXT("a cue could be used twice"));return;}
    if (ReviewStep>=7 && ReviewStep<=11 && !Can(A::TakeBack)) {Finish(false,TEXT("the last cue could not be taken back"));return;}
    if (ReviewStep==11 && (Can(A::Closing) || Puzzle.Closed || !Puzzle.Ready())) {Finish(false,TEXT("the closing phrase played without Fifty"));return;}
    if (!Can(Beat.Action)) {Finish(false,Beat.Mark);return;}
    if (!LoreCoastPlayRecording::ScriptedAction(Beat.Mark)) {Finish(false,TEXT("recorder refused the action"));return;}
    Use(Beat.Action);
    ++ReviewStep;ReviewTime=0.f;
}
#endif
